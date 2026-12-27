#pragma once
// Minimal SIP message parser. No Arduino dependencies.
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace sip {

struct Message {
  bool isRequest = false;
  std::string method;      // Requests; for responses the CSeq method
  std::string requestUri;  // Requests only
  int status = 0;          // Responses only
  uint32_t cseq = 0;
  std::vector<std::pair<std::string, std::string>> headers;  // Lowercase long names
  std::string body;

  // First value of a header, empty when missing. `name` must be lowercase.
  const std::string& header(const char* name) const;
};

// Returns false for anything that is not a complete, usable SIP message.
bool parse(const std::string& packet, Message& out);

// Value of ";name=value" outside the <uri> part, without quotes.
std::string headerParam(const std::string& value, const char* name);

// URI from `"Name" <sip:user@host>;tag=x` or a bare `sip:user@host;tag=x`.
std::string headerUri(const std::string& value);

// Caller number from P-Asserted-Identity, else From. Empty when hidden or not a number.
std::string callerNumber(const Message& invite);

struct Challenge {
  std::string realm, nonce, opaque, algorithm;
  bool qopAuth = false;
  bool stale = false;
};

// Parses a Digest challenge. Returns false when it is unsupported (only MD5 is).
bool parseChallenge(const std::string& value, Challenge& out);

// Value for the Authorization header.
std::string authorize(const Challenge& challenge, const std::string& method,
                      const std::string& uri, const std::string& user,
                      const std::string& password, const std::string& cnonce);

// Answer to the SDP offer that accepts one audio stream and never uses it.
std::string sdpAnswer(const std::string& offer, const std::string& localIp);

}  // namespace sip
