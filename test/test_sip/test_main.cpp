#include <unity.h>

#include "md5.h"
#include "sip_client.h"

namespace {

constexpr char kServer[] = "192.0.2.10";

struct Fake : sip::Handler {
  std::vector<std::string> sent;
  int elapsed = 0, cancels = 0;
  bool allow = true;
  std::string number;
  uint32_t seed = 1;
  void send(const std::string& packet, uint16_t) override { sent.push_back(packet); }
  uint32_t random() override { return seed += 0x9e3779b9; }
  bool screen(const std::string& caller) override { number = caller; return allow; }
  void ringElapsed(const std::string&) override { ++elapsed; }
  void cancelled(const std::string&) override { ++cancels; }
  int count(const char* prefix) const {
    int found = 0;
    for (const auto& packet : sent) found += packet.rfind(prefix, 0) == 0;
    return found;
  }
};

std::string request(const std::string& method, const std::string& id = "call-1",
                    const std::string& extra = "", const std::string& branch = "z9hG4bKa") {
  const std::string cseq = "7 " + method;
  return method + " sip:ringo@192.0.2.20 SIP/2.0\r\nVia: SIP/2.0/UDP 192.0.2.10:5060;branch=" +
         branch + ";rport\r\nFrom: \"A <x>\" <sip:+48600100200@example.com>;tag=remote\r\n"
         "To: <sip:ringo@example.com>\r\nCall-ID: " + id + "\r\nCSeq: " + cseq +
         "\r\nContact: <sip:peer@192.0.2.10:5060>\r\n" + extra + "Content-Length: 0\r\n\r\n";
}

struct Rig {
  Fake fake;
  sip::Client client{fake};
  explicit Rig(sip::EndMode mode = sip::EndMode::Decline603) {
    sip::Settings settings;
    settings.server = "example.com";
    settings.user = "ringo";
    settings.password = "secret";
    settings.localIp = "192.0.2.20";
    settings.endMode = mode;
    client.configure(settings);
    client.registerNow(kServer, 0);
  }
  void in(const std::string& packet, uint32_t now, const char* ip = kServer) {
    client.receive(packet, ip, 5060, now);
  }
  // Answers the last REGISTER.
  void reply(const std::string& status, const std::string& extra, uint32_t now) {
    sip::Message last;
    TEST_ASSERT_TRUE(sip::parse(fake.sent.back(), last));
    in("SIP/2.0 " + status + "\r\nVia: " + last.header("via") + "\r\nFrom: " +
           last.header("from") + "\r\nTo: " + last.header("to") + ";tag=s\r\nCall-ID: " +
           last.header("call-id") + "\r\nCSeq: " + last.header("cseq") + "\r\n" + extra +
           "Content-Length: 0\r\n\r\n", now);
  }
};

const std::string kChallenge =
    "WWW-Authenticate: Digest realm=\"a, b\", nonce=\"n1\", qop=\"auth,auth-int\", algorithm=MD5\r\n";

std::string callerOf(const std::string& headers) {
  sip::Message message;
  TEST_ASSERT_TRUE(sip::parse(request("INVITE", "x", headers), message));
  return sip::callerNumber(message);
}

}  // namespace

void setUp() {}
void tearDown() {}

void md5_vectors() {
  TEST_ASSERT_EQUAL_STRING("d41d8cd98f00b204e9800998ecf8427e", md5Hex("").c_str());
  TEST_ASSERT_EQUAL_STRING("57edf4a22be3c955ac49da2e2107b67a",
                           md5Hex("12345678901234567890123456789012345678901234567890"
                                  "123456789012345678901234567890").c_str());
}

void digest_rfc2617_example() {
  sip::Challenge challenge;
  TEST_ASSERT_TRUE(sip::parseChallenge(
      "Digest realm=\"testrealm@host.com\", qop=\"auth,auth-int\", "
      "nonce=\"dcd98b7102dd2f0e8b11d0f600bfb0c093\", opaque=\"5ccc069c403ebaf9f0171e9517f40e41\"",
      challenge));
  const std::string value = sip::authorize(challenge, "GET", "/dir/index.html", "Mufasa",
                                           "Circle Of Life", "0a4f113b");
  TEST_ASSERT_TRUE(value.find("6629fae49393a05397450978507c4ef1") != std::string::npos);
  TEST_ASSERT_FALSE(sip::parseChallenge("Digest realm=\"a\", nonce=\"b\", algorithm=SHA-256", challenge));
}

void caller_number() {
  TEST_ASSERT_EQUAL_STRING("+48600100200", callerOf("").c_str());
  TEST_ASSERT_EQUAL_STRING("600100201",
                           callerOf("P-Asserted-Identity: <sip:600100201@example.com>\r\n").c_str());
  TEST_ASSERT_EQUAL_STRING("+48600100201",
                           callerOf("P-Asserted-Identity: <tel:+48600100201>\r\n").c_str());
  TEST_ASSERT_EQUAL_STRING("", callerOf("Privacy: id\r\n").c_str());
  TEST_ASSERT_EQUAL_STRING("+48600100200", callerOf("Privacy: none\r\n").c_str());
  TEST_ASSERT_EQUAL_STRING(
      "", callerOf("P-Asserted-Identity: <sip:anonymous@anonymous.invalid>\r\n").c_str());
}

void parser_rejects_garbage() {
  sip::Message message;
  const std::string good = request("INVITE");
  for (size_t length = 0; length < good.size(); ++length) {
    TEST_ASSERT_FALSE(sip::parse(good.substr(0, length), message));
  }
  TEST_ASSERT_FALSE(sip::parse("\r\n\r\n", message));
  std::string longer = good;
  longer.replace(longer.find("Length: 0"), 9, "Length: 9");
  TEST_ASSERT_FALSE(sip::parse(longer, message));
}

void registers_with_digest() {
  Rig rig;
  rig.reply("401 Unauthorized", kChallenge, 10);
  TEST_ASSERT_EQUAL(2, rig.fake.sent.size());
  TEST_ASSERT_TRUE(rig.fake.sent[1].find("Authorization: Digest username=\"ringo\", realm=\"a, b\"") !=
                   std::string::npos);
  TEST_ASSERT_TRUE(rig.fake.sent[1].find("secret") == std::string::npos);
  rig.reply("200 OK", "Contact: <sip:ringo@192.0.2.20:5060>;expires=100\r\n", 20);
  TEST_ASSERT_TRUE(rig.client.state() == sip::State::Registered);
  rig.client.tick(25100);
  TEST_ASSERT_EQUAL_STRING("\r\n\r\n", rig.fake.sent.back().c_str());
  rig.client.tick(50020);
  TEST_ASSERT_EQUAL(3, rig.fake.count("REGISTER"));
}

void bad_password_retries_slowly() {
  Rig rig;
  rig.reply("401 Unauthorized", kChallenge, 10);
  rig.reply("401 Unauthorized", kChallenge, 20);
  TEST_ASSERT_TRUE(rig.client.state() == sip::State::Failed);
  TEST_ASSERT_EQUAL_STRING("auth_failed", rig.client.error().c_str());
  TEST_ASSERT_FALSE(rig.client.retryDue(60000));
  TEST_ASSERT_TRUE(rig.client.retryDue(300020));
}

void no_response_fails_then_retries() {
  Rig rig;
  for (uint32_t now = 0; now <= 32000; now += 100) rig.client.tick(now);
  TEST_ASSERT_EQUAL_STRING("no_response", rig.client.error().c_str());
  TEST_ASSERT_TRUE(rig.client.retryDue(62000));
}

void rings_then_triggers_once() {
  Rig rig;
  rig.in(request("INVITE"), 1000);
  TEST_ASSERT_EQUAL(1, rig.fake.count("SIP/2.0 180"));
  rig.in(request("INVITE"), 1500);
  rig.client.tick(3999);
  TEST_ASSERT_EQUAL(0, rig.fake.elapsed);
  rig.client.tick(4000);
  TEST_ASSERT_EQUAL(1, rig.fake.elapsed);
  TEST_ASSERT_EQUAL(1, rig.fake.count("SIP/2.0 603"));
  rig.in(request("INVITE"), 4100);
  rig.client.tick(4600);
  TEST_ASSERT_EQUAL(3, rig.fake.count("SIP/2.0 603"));  // Retransmitted until ACK
  rig.in(request("ACK"), 4700);
  for (uint32_t now = 4700; now < 100000; now += 500) rig.client.tick(now);
  TEST_ASSERT_EQUAL(3, rig.fake.count("SIP/2.0 603"));
  // The call is forgotten by now, but the Call-ID still must not trigger again.
  rig.in(request("INVITE"), 100000);
  rig.client.tick(110000);
  TEST_ASSERT_EQUAL(1, rig.fake.elapsed);
}

void cancel_prevents_trigger() {
  Rig rig;
  rig.in(request("INVITE"), 1000);
  rig.in(request("CANCEL"), 9000);  // Late processing: packets come before tick()
  rig.client.tick(9000);
  TEST_ASSERT_EQUAL(0, rig.fake.elapsed);
  TEST_ASSERT_EQUAL(1, rig.fake.cancels);
  TEST_ASSERT_EQUAL(1, rig.fake.count("SIP/2.0 200"));
  TEST_ASSERT_EQUAL(1, rig.fake.count("SIP/2.0 487"));
}

void cancel_of_other_call_is_ignored() {
  Rig rig;
  rig.in(request("INVITE", "one"), 1000);
  rig.in(request("INVITE", "two", "", "z9hG4bKb"), 2000);
  rig.in(request("CANCEL", "two", "", "z9hG4bKb"), 2500);
  rig.client.tick(4000);
  rig.client.tick(5000);
  TEST_ASSERT_EQUAL(1, rig.fake.elapsed);
  TEST_ASSERT_EQUAL(1, rig.fake.cancels);
}

void forked_invite_does_not_ring_twice() {
  Rig rig;
  rig.in(request("INVITE"), 1000);
  rig.in(request("INVITE", "call-1", "", "z9hG4bKother"), 1100);
  TEST_ASSERT_EQUAL(1, rig.fake.count("SIP/2.0 482"));
  rig.client.tick(4000);
  rig.client.tick(5000);
  TEST_ASSERT_EQUAL(1, rig.fake.elapsed);
}

void foreign_address_is_ignored() {
  Rig rig;
  const size_t before = rig.fake.sent.size();
  rig.in(request("INVITE"), 100, "192.0.2.99");
  rig.in(request("OPTIONS"), 100, "192.0.2.99");
  TEST_ASSERT_EQUAL(before, rig.fake.sent.size());
}

void screened_caller_is_rejected_at_once() {
  Rig rig(sip::EndMode::AnswerAndHangUp);
  rig.fake.allow = false;
  rig.in(request("INVITE"), 100);
  TEST_ASSERT_EQUAL(1, rig.fake.count("SIP/2.0 603"));
  rig.client.tick(10000);
  TEST_ASSERT_EQUAL(0, rig.fake.elapsed);
}

void answers_and_hangs_up() {
  Rig rig(sip::EndMode::AnswerAndHangUp);
  rig.in(request("INVITE", "call-1", "Record-Route: <sip:192.0.2.10;lr>\r\n"), 0);
  rig.client.tick(3000);
  TEST_ASSERT_EQUAL(1, rig.fake.count("SIP/2.0 200"));
  TEST_ASSERT_TRUE(rig.fake.sent.back().find("m=audio 4000") != std::string::npos);
  rig.in(request("ACK"), 3100);
  TEST_ASSERT_EQUAL(1, rig.fake.count("BYE sip:peer@192.0.2.10:5060"));
  TEST_ASSERT_TRUE(rig.fake.sent.back().find("Route: <sip:192.0.2.10;lr>") != std::string::npos);
  rig.client.tick(3700);
  TEST_ASSERT_EQUAL(2, rig.fake.count("BYE"));
  std::string ok = rig.fake.sent.back();
  ok.replace(0, ok.find("\r\n"), "SIP/2.0 200 OK");
  rig.in(ok, 3800);
  rig.client.tick(9000);
  TEST_ASSERT_EQUAL(2, rig.fake.count("BYE"));
}

void lost_network_drops_ringing_call() {
  Rig rig;
  rig.in(request("INVITE"), 0);
  rig.client.dropCalls();
  rig.client.tick(5000);
  TEST_ASSERT_EQUAL(0, rig.fake.elapsed);
}

void survives_clock_wrap() {
  Rig rig;
  rig.in(request("INVITE"), 0xfffffc00);
  rig.client.tick(0xffffffff);
  TEST_ASSERT_EQUAL(0, rig.fake.elapsed);
  rig.client.tick(0xfffffc00 + 3000);
  TEST_ASSERT_EQUAL(1, rig.fake.elapsed);
}

void sdp_answer_keeps_stream_count() {
  const std::string answer = sip::sdpAnswer(
      "v=0\r\nm=audio 9000 RTP/AVP 18 8\r\nm=video 9002 RTP/AVP 96\r\n", "192.0.2.20");
  TEST_ASSERT_TRUE(answer.find("m=audio 4000 RTP/AVP 18\r\n") != std::string::npos);
  TEST_ASSERT_TRUE(answer.find("m=video 0 RTP/AVP 96\r\n") != std::string::npos);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(md5_vectors);
  RUN_TEST(digest_rfc2617_example);
  RUN_TEST(caller_number);
  RUN_TEST(parser_rejects_garbage);
  RUN_TEST(registers_with_digest);
  RUN_TEST(bad_password_retries_slowly);
  RUN_TEST(no_response_fails_then_retries);
  RUN_TEST(rings_then_triggers_once);
  RUN_TEST(cancel_prevents_trigger);
  RUN_TEST(cancel_of_other_call_is_ignored);
  RUN_TEST(forked_invite_does_not_ring_twice);
  RUN_TEST(foreign_address_is_ignored);
  RUN_TEST(screened_caller_is_rejected_at_once);
  RUN_TEST(answers_and_hangs_up);
  RUN_TEST(lost_network_drops_ringing_call);
  RUN_TEST(survives_clock_wrap);
  RUN_TEST(sdp_answer_keeps_stream_count);
  return UNITY_END();
}
