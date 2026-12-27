#include "sip_client.h"

#include <algorithm>
#include <cstdlib>

namespace sip {
namespace {

constexpr uint32_t kT1 = 500;
constexpr uint32_t kT2 = 4000;
constexpr uint32_t kTransactionMs = 32000;
constexpr uint32_t kKeepAliveMs = 25000;
constexpr uint32_t kRememberMs = 64000;
constexpr size_t kMaxCalls = 6;
constexpr size_t kMaxTriggered = 16;
constexpr char kAllow[] = "Allow: INVITE, ACK, CANCEL, BYE, OPTIONS\r\n";

// Safe across millis() wrap-around.
bool reached(uint32_t now, uint32_t when) { return static_cast<int32_t>(now - when) >= 0; }

const char* reason(int status) {
  switch (status) {
    case 180: return "Ringing";
    case 200: return "OK";
    case 405: return "Method Not Allowed";
    case 480: return "Temporarily Unavailable";
    case 481: return "Call/Transaction Does Not Exist";
    case 482: return "Loop Detected";
    case 486: return "Busy Here";
    case 487: return "Request Terminated";
    case 488: return "Not Acceptable Here";
    default: return "Decline";
  }
}

}  // namespace

void Client::configure(const Settings& settings) {
  stop();
  settings_ = settings;
  registerId_ = token() + token() + "@ringo";
  registerTag_ = token();
  requestedExpires_ = 300;
}

void Client::stop() {
  dropCalls();
  calls_.clear();
  state_ = State::Idle;
  error_.clear();
  registerPending_ = false;
}

void Client::dropCalls() {
  for (Call& call : calls_) {
    if (call.state == CallState::Ringing) call.state = CallState::Done;
  }
}

std::string Client::token() {
  static const char kHex[] = "0123456789abcdef";
  uint32_t value = handler_.random();
  std::string text;
  for (int i = 0; i < 8; ++i, value >>= 4) text += kHex[value & 15];
  return text;
}

std::string Client::contact() const {
  return "<sip:" + settings_.user + "@" + settings_.localIp + ":" +
         std::to_string(settings_.localPort) + ">";
}

// --- Registration ---

void Client::registerNow(const std::string& serverIp, uint32_t now) {
  serverIp_ = serverIp;
  state_ = State::Registering;
  authSent_ = false;
  sendRegister(now, "");
}

void Client::sendRegister(uint32_t now, const std::string& authorization) {
  const std::string address = "<sip:" + settings_.user + "@" + settings_.server + ">";
  registerPacket_ = "REGISTER sip:" + settings_.server + " SIP/2.0\r\nVia: SIP/2.0/UDP " +
                    settings_.localIp + ":" + std::to_string(settings_.localPort) +
                    ";branch=z9hG4bK" + token() + ";rport\r\nMax-Forwards: 70\r\nFrom: " + address +
                    ";tag=" + registerTag_ + "\r\nTo: " + address + "\r\nCall-ID: " + registerId_ +
                    "\r\nCSeq: " + std::to_string(++registerCseq_) + " REGISTER\r\nContact: " +
                    contact() + "\r\nExpires: " + std::to_string(requestedExpires_) + "\r\n" +
                    authorization + kAllow + "User-Agent: Ringo\r\nContent-Length: 0\r\n\r\n";
  registerPending_ = true;
  registerInterval_ = kT1;
  registerNext_ = now + kT1;
  registerDeadline_ = now + kTransactionMs;
  handler_.send(registerPacket_, settings_.port);
}

void Client::fail(const std::string& error, uint32_t retryMs, uint32_t now) {
  state_ = State::Failed;
  error_ = error;
  registerPending_ = false;
  retryAt_ = now + retryMs;
}

bool Client::retryDue(uint32_t now) const {
  return state_ == State::Failed && reached(now, retryAt_);
}

void Client::onRegisterResponse(const Message& message, uint32_t now) {
  if (!registerPending_ || message.header("call-id") != registerId_ ||
      message.cseq != registerCseq_ || message.status < 200) {
    return;
  }
  registerPending_ = false;

  if (message.status == 401 || message.status == 407) {
    const bool proxy = message.status == 407;
    const char* wanted = proxy ? "proxy-authenticate" : "www-authenticate";
    // Servers may offer several algorithms, one header each.
    Challenge challenge;
    bool supported = false;
    for (const auto& header : message.headers) {
      if (header.first == wanted && parseChallenge(header.second, challenge)) {
        supported = true;
        break;
      }
    }
    if (!supported || (authSent_ && !challenge.stale)) {
      // Retry slowly: providers block accounts after repeated bad passwords.
      fail("auth_failed", 300000, now);
      return;
    }
    authSent_ = true;
    const std::string value = authorize(challenge, "REGISTER", "sip:" + settings_.server,
                                        settings_.user, settings_.password, token());
    sendRegister(now, (proxy ? "Proxy-Authorization: " : "Authorization: ") + value + "\r\n");
    return;
  }
  if (message.status == 423) {
    const unsigned long minimum = std::strtoul(message.header("min-expires").c_str(), nullptr, 10);
    if (minimum > requestedExpires_ && minimum <= 86400) {
      requestedExpires_ = static_cast<uint32_t>(minimum);
      authSent_ = false;
      sendRegister(now, "");
      return;
    }
  }
  if (message.status >= 300) {
    fail("rejected_" + std::to_string(message.status), 60000, now);
    return;
  }

  // Our own Contact carries the granted time; the Expires header is the fallback.
  std::string granted = message.header("expires");
  const std::string own = settings_.localIp + ":" + std::to_string(settings_.localPort);
  for (const auto& header : message.headers) {
    if (header.first != "contact") continue;
    const size_t at = header.second.find(own);
    if (at == std::string::npos) continue;
    const size_t close = header.second.find('>', at);
    const std::string value =
        headerParam(header.second.substr(close == std::string::npos ? at : close + 1), "expires");
    if (!value.empty()) granted = value;
  }
  unsigned long expires = std::strtoul(granted.c_str(), nullptr, 10);
  if (expires == 0 || expires > 86400) expires = requestedExpires_;
  state_ = State::Registered;
  error_.clear();
  refreshAt_ = now + static_cast<uint32_t>(std::max(expires / 2, 15UL)) * 1000;
  keepAliveAt_ = now + kKeepAliveMs;
}

// --- Calls ---

std::string Client::response(const Message& request, int status, const std::string& tag,
                             const std::string& extra, const std::string& body) const {
  std::string text = "SIP/2.0 " + std::to_string(status) + " " + reason(status) + "\r\n";
  bool top = true;
  for (const auto& header : request.headers) {
    if (header.first == "via") {
      std::string value = header.second;
      // Tell the server which address we saw (RFC 3581).
      const size_t rport = top ? value.find(";rport") : std::string::npos;
      if (rport != std::string::npos && (rport + 6 == value.size() || value[rport + 6] != '=')) {
        value.replace(rport, 6,
                      ";received=" + serverIp_ + ";rport=" + std::to_string(sourcePort_));
      }
      text += "Via: " + value + "\r\n";
      top = false;
    } else if (header.first == "record-route") {
      text += "Record-Route: " + header.second + "\r\n";
    }
  }
  std::string to = request.header("to");
  if (!tag.empty() && headerParam(to, "tag").empty()) to += ";tag=" + tag;
  text += "From: " + request.header("from") + "\r\nTo: " + to + "\r\nCall-ID: " +
          request.header("call-id") + "\r\nCSeq: " + std::to_string(request.cseq) + " " +
          request.method + "\r\n" + extra + "User-Agent: Ringo\r\nContent-Length: " +
          std::to_string(body.size()) + "\r\n\r\n" + body;
  return text;
}

Client::Call* Client::findCall(const std::string& id) {
  for (Call& call : calls_) {
    if (call.id == id) return &call;
  }
  return nullptr;
}

void Client::receive(const std::string& packet, const std::string& sourceIp, uint16_t sourcePort,
                     uint32_t now) {
  // Anything else on the network could forge a call.
  if (state_ == State::Idle || sourceIp != serverIp_) return;
  Message message;
  if (!parse(packet, message)) return;
  sourcePort_ = sourcePort;

  if (!message.isRequest) {
    if (message.method == "REGISTER") {
      onRegisterResponse(message, now);
    } else if (message.method == "BYE" && message.status >= 200) {
      Call* call = findCall(message.header("call-id"));
      if (call && call->state == CallState::HangingUp) done(*call, now);
    }
    return;
  }

  if (message.method == "INVITE") {
    onInvite(message, sourcePort, now);
  } else if (message.method == "CANCEL") {
    onCancel(message, sourcePort, now);
  } else if (message.method == "ACK") {
    Call* call = findCall(message.header("call-id"));
    if (!call || message.cseq != call->invite.cseq) return;
    if (call->state == CallState::Answered) hangUp(*call, now);
    else if (call->state == CallState::Rejected) done(*call, now);
  } else if (message.method == "BYE") {
    Call* call = findCall(message.header("call-id"));
    const bool active =
        call && (call->state == CallState::Answered || call->state == CallState::HangingUp);
    handler_.send(response(message, active ? 200 : 481, token()), sourcePort);
    if (active) done(*call, now);
  } else {
    const int status = message.method == "OPTIONS" ? 200 : 405;
    handler_.send(response(message, status, token(), kAllow), sourcePort);
  }
}

void Client::onInvite(const Message& message, uint16_t port, uint32_t now) {
  const std::string& id = message.header("call-id");
  const std::string branch = headerParam(message.header("via"), "branch");
  Call* known = findCall(id);
  if (known) {
    if (known->branch == branch && known->invite.cseq == message.cseq) {
      // Retransmission. While HangingUp `last` is our BYE and must not be sent as an answer.
      if (known->state != CallState::HangingUp && !known->last.empty()) {
        handler_.send(known->last, port);
      }
    } else {
      const bool inDialog = !headerParam(message.header("to"), "tag").empty();
      handler_.send(response(message, inDialog ? 488 : 482, token()), port);
    }
    return;
  }
  if (!headerParam(message.header("to"), "tag").empty()) {
    handler_.send(response(message, 481, token()), port);
    return;
  }
  if (std::find(triggered_.begin(), triggered_.end(), id) != triggered_.end()) {
    handler_.send(response(message, 482, token()), port);
    return;
  }
  if (calls_.size() >= kMaxCalls) {
    const auto old = std::find_if(calls_.begin(), calls_.end(), [](const Call& call) {
      return call.state == CallState::Done;
    });
    if (old == calls_.end()) {
      handler_.send(response(message, 486, token()), port);
      return;
    }
    calls_.erase(old);
  }

  Call call;
  call.id = id;
  call.branch = branch;
  call.tag = token();
  call.number = callerNumber(message);
  call.invite = message;
  call.port = port;
  calls_.push_back(call);
  Call& added = calls_.back();
  if (!handler_.screen(added.number)) {
    // Never answer strangers: they would pay for the call.
    const bool answer = settings_.endMode == EndMode::AnswerAndHangUp;
    finish(added, answer ? EndMode::Decline603 : settings_.endMode, now);
    return;
  }
  added.ringEnds = now + settings_.minRingMs;
  added.last = response(added.invite, 180, added.tag, "Contact: " + contact() + "\r\n");
  handler_.send(added.last, port);
}

void Client::onCancel(const Message& message, uint16_t port, uint32_t now) {
  Call* call = findCall(message.header("call-id"));
  if (!call || call->invite.cseq != message.cseq ||
      call->branch != headerParam(message.header("via"), "branch")) {
    handler_.send(response(message, 481, token()), port);
    return;
  }
  handler_.send(response(message, 200, call->tag), port);
  if (call->state != CallState::Ringing) return;
  sendFinal(*call, 487, now);
  handler_.cancelled(call->number);
}

void Client::finish(Call& call, EndMode mode, uint32_t now) {
  switch (mode) {
    case EndMode::Decline603: sendFinal(call, 603, now); break;
    case EndMode::Unavailable480: sendFinal(call, 480, now); break;
    case EndMode::Busy486: sendFinal(call, 486, now); break;
    case EndMode::AnswerAndHangUp:
      call.state = CallState::Answered;
      call.last = response(call.invite, 200, call.tag,
                           "Contact: " + contact() + "\r\n" + kAllow +
                               "Content-Type: application/sdp\r\n",
                           sdpAnswer(call.invite.body, settings_.localIp));
      transmit(call, now);
      break;
  }
}

void Client::sendFinal(Call& call, int status, uint32_t now) {
  call.state = CallState::Rejected;
  call.last = response(call.invite, status, call.tag);
  transmit(call, now);
}

void Client::transmit(Call& call, uint32_t now) {
  call.interval = kT1;
  call.nextSend = now + kT1;
  call.deadline = now + kTransactionMs;
  handler_.send(call.last, call.port);
}

void Client::hangUp(Call& call, uint32_t now) {
  std::string target = headerUri(call.invite.header("contact"));
  if (target.empty()) target = headerUri(call.invite.header("from"));
  std::string routes;
  for (const auto& header : call.invite.headers) {
    if (header.first == "record-route") routes += "Route: " + header.second + "\r\n";
  }
  std::string from = call.invite.header("to");
  from += ";tag=" + call.tag;
  call.state = CallState::HangingUp;
  call.last = "BYE " + target + " SIP/2.0\r\nVia: SIP/2.0/UDP " + settings_.localIp + ":" +
              std::to_string(settings_.localPort) + ";branch=z9hG4bK" + token() +
              ";rport\r\nMax-Forwards: 70\r\n" + routes + "From: " + from + "\r\nTo: " +
              call.invite.header("from") + "\r\nCall-ID: " + call.id +
              "\r\nCSeq: 1 BYE\r\nUser-Agent: Ringo\r\nContent-Length: 0\r\n\r\n";
  transmit(call, now);
}

void Client::done(Call& call, uint32_t now) {
  call.state = CallState::Done;
  call.deadline = now + kRememberMs;
}

void Client::tick(uint32_t now) {
  if (state_ == State::Idle) return;

  if (registerPending_) {
    if (reached(now, registerDeadline_)) {
      fail("no_response", 30000, now);
    } else if (reached(now, registerNext_)) {
      registerInterval_ = std::min(registerInterval_ * 2, kT2);
      registerNext_ = now + registerInterval_;
      handler_.send(registerPacket_, settings_.port);
    }
  } else if (state_ == State::Registered) {
    if (reached(now, refreshAt_)) {
      authSent_ = false;
      sendRegister(now, "");  // State stays Registered while refreshing
    } else if (reached(now, keepAliveAt_)) {
      keepAliveAt_ = now + kKeepAliveMs;
      handler_.send("\r\n\r\n", settings_.port);
    }
  }

  for (Call& call : calls_) {
    switch (call.state) {
      case CallState::Ringing:
        if (!reached(now, call.ringEnds)) break;
        // Remember first: whatever happens next, this Call-ID never elapses again.
        if (triggered_.size() >= kMaxTriggered) triggered_.erase(triggered_.begin());
        triggered_.push_back(call.id);
        handler_.ringElapsed(call.number);
        finish(call, settings_.endMode, now);
        break;
      case CallState::Rejected:
      case CallState::Answered:
      case CallState::HangingUp:
        if (reached(now, call.deadline)) {
          if (call.state == CallState::Answered) hangUp(call, now);
          else done(call, now);
        } else if (reached(now, call.nextSend)) {
          call.interval = std::min(call.interval * 2, kT2);
          call.nextSend = now + call.interval;
          handler_.send(call.last, call.port);
        }
        break;
      case CallState::Done:
        break;
    }
  }
  calls_.erase(std::remove_if(calls_.begin(), calls_.end(),
                              [now](const Call& call) {
                                return call.state == CallState::Done && reached(now, call.deadline);
                              }),
               calls_.end());
}

}  // namespace sip
