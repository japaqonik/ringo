#include "net.h"

#include <DNSServer.h>
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <time.h>

#include "config.h"

namespace {

constexpr uint32_t kPairingMs = 5 * 60 * 1000;
constexpr uint32_t kRetryMs = 60 * 1000;
constexpr time_t kOldestTime = 1767225600;  // 2026-01-01: anything earlier is not set yet

DNSServer dns;
bool active = false;
bool finishing = false;
uint32_t pairingFrom = 0;
uint32_t finishingFrom = 0;
bool wasOnline = false;
uint32_t lastAttempt = 0;

void connect() {
  const String ssid = config::get("wifi_ssid");
  if (ssid.isEmpty()) return;
  lastAttempt = millis();
  WiFi.begin(ssid.c_str(), config::get("wifi_pass").c_str());
  Serial.println("[wifi] connecting");
}

void startStation() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleepMode(WIFI_NONE_SLEEP);  // Incoming calls must not wait for a wake-up
  WiFi.hostname(net::kHostname);
  WiFi.setAutoReconnect(true);
  connect();
}

void stopPairing() {
  active = false;
  finishing = false;
  dns.stop();
  WiFi.scanDelete();
  WiFi.softAPdisconnect(true);
  Serial.println("[wifi] pairing ended");
  startStation();
}

}  // namespace

namespace net {

void begin() {
  WiFi.persistent(false);  // config is the only place that stores credentials
  configTime(config::get("timezone").c_str(), "pool.ntp.org", "time.google.com");
  if (config::get("wifi_ssid").isEmpty()) {
    startPairing();
  } else {
    startStation();
  }
}

void startPairing() {
  if (active) return;
  active = true;
  finishing = false;
  pairingFrom = millis();
  wasOnline = false;
  MDNS.end();
  WiFi.setAutoReconnect(false);
  WiFi.disconnect();
  WiFi.mode(WIFI_AP_STA);  // Station mode is needed to scan for networks
  WiFi.softAP(kSetupSsid);
  dns.setErrorReplyCode(DNSReplyCode::NoError);
  dns.start(53, "*", WiFi.softAPIP());
  Serial.printf("[wifi] pairing on %s, http://%s\n", kSetupSsid,
                WiFi.softAPIP().toString().c_str());
}

bool pairing() { return active; }

bool savePairing(const String& ssid, const String& password) {
  if (!active || ssid.isEmpty()) return false;
  if (!config::set({{"wifi_ssid", ssid}, {"wifi_pass", password}})) return false;
  finishing = true;
  finishingFrom = millis();
  return true;
}

void loop() {
  if (active) {
    dns.processNextRequest();
    if ((finishing && millis() - finishingFrom > 3000) || millis() - pairingFrom > kPairingMs) {
      stopPairing();
    }
    return;
  }
  const bool connected = WiFi.status() == WL_CONNECTED;
  if (connected != wasOnline) {
    wasOnline = connected;
    if (connected) {
      Serial.printf("[wifi] connected, ip=%s\n", WiFi.localIP().toString().c_str());
      MDNS.end();
      if (MDNS.begin(kHostname)) MDNS.addService("http", "tcp", 80);
    } else {
      Serial.println("[wifi] disconnected");
      lastAttempt = millis();
    }
  }
  if (connected) {
    MDNS.update();
  } else if (millis() - lastAttempt > kRetryMs) {
    connect();
  }
}

bool online() { return !active && WiFi.status() == WL_CONNECTED; }

uint32_t now() {
  const time_t current = time(nullptr);
  return current < kOldestTime ? 0 : static_cast<uint32_t>(current);
}

String today() {
  const time_t current = now();
  if (current == 0) return "";
  char text[11];
  strftime(text, sizeof(text), "%Y-%m-%d", localtime(&current));
  return text;
}

}  // namespace net
