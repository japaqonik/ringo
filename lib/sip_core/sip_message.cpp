#include "sip_message.h"

#include "md5.h"

namespace sip {
namespace {

char lower(char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c; }

std::string toLower(std::string text) {
  for (char& c : text) c = lower(c);
  return text;
}

std::string trim(const std::string& text) {
  const size_t first = text.find_first_not_of(" \t");
  if (first == std::string::npos) return "";
  return text.substr(first, text.find_last_not_of(" \t") - first + 1);
}

bool startsWith(const std::string& text, const char* prefix) {
  return text.compare(0, std::char_traits<char>::length(prefix), prefix) == 0;
}

std::string longName(const std::string& name) {
  if (name.size() != 1) return name;
  switch (name[0]) {
    case 'v': return "via";
    case 'f': return "from";
    case 't': return "to";
    case 'i': return "call-id";
    case 'm': return "contact";
    case 'l': return "content-length";
    case 'c': return "content-type";
    default: return name;
  }
}

// Parses digits only; false on anything else or on overflow.
bool parseNumber(const std::string& text, uint32_t& out) {
  if (text.empty() || text.size() > 10) return false;
  uint64_t value = 0;
  for (const char c : text) {
    if (c < '0' || c > '9') return false;
    value = value * 10 + static_cast<uint64_t>(c - '0');
  }
  if (value > 0xffffffffULL) return false;
  out = static_cast<uint32_t>(value);
  return true;
}

// User part when it looks like a phone number, else empty.
std::string numberFromUri(const std::string& uri) {
  const size_t colon = uri.find(':');
  if (colon == std::string::npos) return "";
  const std::string scheme = toLower(uri.substr(0, colon));
  std::string user = uri.substr(colon + 1);
  if (scheme == "sip" || scheme == "sips") {
    const size_t at = user.find('@');
    if (at == std::string::npos) return "";
    user.erase(at);
  } else if (scheme != "tel") {
    return "";
  }
  user = user.substr(0, user.find(';'));
  if (startsWith(user, "%2B") || startsWith(user, "%2b")) user.replace(0, 3, "+");
  size_t digits = 0;
  for (size_t i = 0; i < user.size(); ++i) {
    const char c = user[i];
    if (c >= '0' && c <= '9') {
      ++digits;
    } else if (!(c == '+' && i == 0) && c != '-' && c != '.' && c != '(' && c != ')') {
      return "";
    }
  }
  return digits > 0 ? user : "";
}

}  // namespace

const std::string& Message::header(const char* name) const {
  static const std::string kEmpty;
  for (const auto& entry : headers) {
    if (entry.first == name) return entry.second;
  }
  return kEmpty;
}

bool parse(const std::string& packet, Message& out) {
  out = Message();
  size_t at = 0;
  bool first = true;
  bool complete = false;
  std::string start;
  while (at < packet.size()) {
    size_t end = packet.find('\n', at);
    if (end == std::string::npos) return false;
    std::string line = packet.substr(at, end - at);
    at = end + 1;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (first) {
      start = line;
      first = false;
    } else if (line.empty()) {
      complete = true;
      break;
    } else if (line[0] == ' ' || line[0] == '\t') {
      if (out.headers.empty()) return false;
      out.headers.back().second += " " + trim(line);
    } else {
      const size_t colon = line.find(':');
      if (colon == std::string::npos) return false;
      out.headers.emplace_back(longName(toLower(trim(line.substr(0, colon)))),
                               trim(line.substr(colon + 1)));
    }
  }
  if (!complete) return false;

  if (startsWith(start, "SIP/2.0 ")) {
    uint32_t status;
    if (!parseNumber(start.substr(8, 3), status) || status < 100 || status > 699) return false;
    out.status = static_cast<int>(status);
  } else {
    const size_t space = start.find(' ');
    const size_t last = start.rfind(' ');
    if (space == std::string::npos || last == space || start.substr(last + 1) != "SIP/2.0") {
      return false;
    }
    out.isRequest = true;
    out.method = start.substr(0, space);
    out.requestUri = start.substr(space + 1, last - space - 1);
  }

  const std::string& cseq = out.header("cseq");
  const size_t gap = cseq.find_first_of(" \t");
  if (gap == std::string::npos || !parseNumber(cseq.substr(0, gap), out.cseq)) return false;
  const std::string method = trim(cseq.substr(gap));
  if (out.isRequest && method != out.method) return false;
  out.method = method;
  if (out.header("via").empty() || out.header("from").empty() || out.header("to").empty() ||
      out.header("call-id").empty()) {
    return false;
  }

  out.body = packet.substr(at);
  uint32_t length;
  if (parseNumber(out.header("content-length"), length)) {
    if (length > out.body.size()) return false;  // Truncated datagram
    out.body.resize(length);
  }
  return true;
}

std::string headerParam(const std::string& value, const char* name) {
  const std::string wanted = name;
  bool quoted = false;
  int depth = 0;
  size_t at = 0;
  while (at < value.size()) {
    const char c = value[at];
    if (quoted) {
      if (c == '\\') ++at;
      else if (c == '"') quoted = false;
    } else if (c == '"') {
      quoted = true;
    } else if (c == '<') {
      ++depth;
    } else if (c == '>') {
      --depth;
    } else if (c == ',' && depth == 0) {
      break;  // Only the first element of a list
    } else if (c == ';' && depth == 0) {
      size_t end = value.find_first_of(";,", at + 1);
      if (end == std::string::npos) end = value.size();
      const std::string param = value.substr(at + 1, end - at - 1);
      const size_t equals = param.find('=');
      if (toLower(trim(param.substr(0, equals))) == wanted) {
        if (equals == std::string::npos) return "";
        std::string text = trim(param.substr(equals + 1));
        if (text.size() >= 2 && text.front() == '"' && text.back() == '"') {
          text = text.substr(1, text.size() - 2);
        }
        return text;
      }
      at = end;
      continue;
    }
    ++at;
  }
  return "";
}

std::string headerUri(const std::string& value) {
  // Skip a quoted display name first: it may contain '<'.
  size_t from = 0;
  if (!value.empty() && value[0] == '"') {
    size_t i = 1;
    while (i < value.size() && value[i] != '"') i += value[i] == '\\' ? 2 : 1;
    if (i >= value.size()) return "";
    from = i + 1;
  }
  const size_t open = value.find('<', from);
  if (open != std::string::npos) {
    const size_t close = value.find('>', open);
    return close == std::string::npos ? "" : value.substr(open + 1, close - open - 1);
  }
  return trim(value.substr(from, value.find_first_of(";,", from) - from));
}

std::string callerNumber(const Message& invite) {
  const std::string privacy = toLower(invite.header("privacy"));
  if (privacy.find("id") != std::string::npos || privacy.find("user") != std::string::npos ||
      privacy.find("header") != std::string::npos) {
    return "";
  }
  const std::string& asserted = invite.header("p-asserted-identity");
  // An asserted identity that is not a number must not fall back to the weaker From.
  return numberFromUri(headerUri(asserted.empty() ? invite.header("from") : asserted));
}

bool parseChallenge(const std::string& value, Challenge& out) {
  out = Challenge();
  if (toLower(value.substr(0, 7)) != "digest ") return false;
  size_t at = 7;
  bool hasQop = false;
  while (at < value.size()) {
    const size_t equals = value.find('=', at);
    if (equals == std::string::npos) break;
    const std::string key = toLower(trim(value.substr(at, equals - at)));
    std::string text;
    at = value.find_first_not_of(" \t", equals + 1);
    if (at == std::string::npos) break;
    if (value[at] == '"') {
      ++at;
      while (at < value.size() && value[at] != '"') {
        if (value[at] == '\\' && at + 1 < value.size()) ++at;
        text += value[at++];
      }
      at = value.find(',', at);
    } else {
      const size_t end = value.find(',', at);
      text = trim(value.substr(at, end == std::string::npos ? end : end - at));
      at = end;
    }
    at = at == std::string::npos ? value.size() : at + 1;

    if (key == "realm") out.realm = text;
    else if (key == "nonce") out.nonce = text;
    else if (key == "opaque") out.opaque = text;
    else if (key == "algorithm") out.algorithm = text;
    else if (key == "stale") out.stale = toLower(text) == "true";
    else if (key == "qop") {
      hasQop = true;
      const std::string options = "," + toLower(text) + ",";
      size_t from = 0;
      while (from < options.size()) {
        const size_t comma = options.find(',', from);
        if (trim(options.substr(from, comma - from)) == "auth") out.qopAuth = true;
        from = comma + 1;
      }
    }
  }
  return !out.nonce.empty() && (out.algorithm.empty() || toLower(out.algorithm) == "md5") &&
         (!hasQop || out.qopAuth);
}

std::string authorize(const Challenge& challenge, const std::string& method,
                      const std::string& uri, const std::string& user,
                      const std::string& password, const std::string& cnonce) {
  const std::string ha1 = md5Hex(user + ":" + challenge.realm + ":" + password);
  const std::string ha2 = md5Hex(method + ":" + uri);
  std::string response = ha1 + ":" + challenge.nonce + ":";
  if (challenge.qopAuth) response += "00000001:" + cnonce + ":auth:";
  response = md5Hex(response + ha2);

  std::string value = "Digest username=\"" + user + "\", realm=\"" + challenge.realm +
                      "\", nonce=\"" + challenge.nonce + "\", uri=\"" + uri + "\", response=\"" +
                      response + "\", algorithm=MD5";
  if (challenge.qopAuth) value += ", qop=auth, nc=00000001, cnonce=\"" + cnonce + "\"";
  if (!challenge.opaque.empty()) value += ", opaque=\"" + challenge.opaque + "\"";
  return value;
}

std::string sdpAnswer(const std::string& offer, const std::string& localIp) {
  std::string media;
  bool audio = false;
  size_t at = 0;
  while (at < offer.size()) {
    size_t end = offer.find('\n', at);
    if (end == std::string::npos) end = offer.size();
    std::string line = offer.substr(at, end - at);
    at = end + 1;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (!startsWith(line, "m=")) continue;
    // m=<media> <port> <proto> <format> ...
    std::vector<std::string> parts;
    size_t from = 2;
    while (from < line.size()) {
      size_t space = line.find(' ', from);
      if (space == std::string::npos) space = line.size();
      if (space > from) parts.push_back(line.substr(from, space - from));
      from = space + 1;
    }
    if (parts.size() < 4) continue;
    if (parts[0] == "audio" && !audio) {
      audio = true;
      media += "m=audio 4000 " + parts[2] + " " + parts[3] + "\r\na=inactive\r\n";
    } else {
      media += "m=" + parts[0] + " 0 " + parts[2] + " " + parts[3] + "\r\n";
    }
  }
  if (media.empty()) media = "m=audio 4000 RTP/AVP 8\r\na=inactive\r\n";
  return "v=0\r\no=ringo 1 1 IN IP4 " + localIp + "\r\ns=-\r\nc=IN IP4 " + localIp +
         "\r\nt=0 0\r\n" + media;
}

}  // namespace sip
