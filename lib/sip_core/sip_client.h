#pragma once
// Receive-only SIP user agent: registers, screens calls and ends them.
// No sockets and no clock inside, so the whole call flow has host tests.
#include <cstdint>
#include <string>
#include <vector>

#include "sip_message.h"

namespace sip {

enum class EndMode { Decline603, Unavailable480, Busy486, AnswerAndHangUp };
enum class State { Idle, Registering, Registered, Failed };

struct Settings {
  std::string server;  // Host name used in SIP URIs
  uint16_t port = 5060;
  std::string user;
  std::string password;
  std::string localIp;
  uint16_t localPort = 5060;
  uint32_t minRingMs = 3000;
  EndMode endMode = EndMode::Decline603;
};

class Handler {
 public:
  virtual ~Handler() = default;
  // Sends a datagram to the server's address.
  virtual void send(const std::string& packet, uint16_t port) = 0;
  virtual uint32_t random() = 0;
  // New call; empty number means hidden. False ends it at once.
  virtual bool screen(const std::string& number) = 0;
  // The caller waited the minimum ring time. Called at most once per Call-ID.
  virtual void ringElapsed(const std::string& number) = 0;
  // The caller hung up before the minimum ring time.
  virtual void cancelled(const std::string& number) = 0;
};

class Client {
 public:
  explicit Client(Handler& handler) : handler_(handler) {}

  // Drops all calls and applies new settings. Call registerNow() next.
  void configure(const Settings& settings);
  // Starts registration with the server at this address. Ongoing calls continue.
  void registerNow(const std::string& serverIp, uint32_t now);
  // True when a failed registration should be retried with registerNow().
  bool retryDue(uint32_t now) const;
  void stop();
  // Forgets ringing calls without triggering, e.g. when the network is lost:
  // a CANCEL could no longer reach us.
  void dropCalls();

  // Pass every waiting datagram here before tick(), so a CANCEL that already
  // arrived always wins over an elapsed ring timer.
  void receive(const std::string& packet, const std::string& sourceIp, uint16_t sourcePort,
               uint32_t now);
  void tick(uint32_t now);

  State state() const { return state_; }
  // English reason code while Failed: no_response, auth_failed or rejected_<status>.
  const std::string& error() const { return error_; }

 private:
  enum class CallState { Ringing, Rejected, Answered, HangingUp, Done };
  struct Call {
    CallState state = CallState::Ringing;
    std::string id, branch, tag, number;
    Message invite;
    uint16_t port = 0;
    std::string last;  // Last response, or BYE while HangingUp
    uint32_t ringEnds = 0, nextSend = 0, interval = 0, deadline = 0;
  };

  void sendRegister(uint32_t now, const std::string& authorization);
  void onRegisterResponse(const Message& message, uint32_t now);
  void fail(const std::string& error, uint32_t retryMs, uint32_t now);
  void onInvite(const Message& message, uint16_t port, uint32_t now);
  void onCancel(const Message& message, uint16_t port, uint32_t now);
  void finish(Call& call, EndMode mode, uint32_t now);
  void sendFinal(Call& call, int status, uint32_t now);
  void hangUp(Call& call, uint32_t now);
  void done(Call& call, uint32_t now);
  void transmit(Call& call, uint32_t now);
  Call* findCall(const std::string& id);
  std::string response(const Message& request, int status, const std::string& tag,
                       const std::string& extra = "", const std::string& body = "") const;
  std::string contact() const;
  std::string token();

  Handler& handler_;
  Settings settings_;
  std::string serverIp_;
  uint16_t sourcePort_ = 0;

  State state_ = State::Idle;
  std::string error_;
  std::string registerId_, registerTag_, registerPacket_;
  uint32_t registerCseq_ = 0;
  uint32_t requestedExpires_ = 300;
  bool registerPending_ = false;
  bool authSent_ = false;
  uint32_t registerNext_ = 0, registerInterval_ = 0, registerDeadline_ = 0;
  uint32_t refreshAt_ = 0, retryAt_ = 0, keepAliveAt_ = 0;

  std::vector<Call> calls_;
  std::vector<std::string> triggered_;  // Recent Call-IDs that already elapsed
};

}  // namespace sip
