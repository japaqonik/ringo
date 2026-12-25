#include <Arduino.h>
#include <ESP8266WiFi.h>

#include "config.h"

namespace {

constexpr int kOutputPin = 5;  // D1, stays low while the board boots
constexpr bool kOutputActiveHigh = true;

void setOutput(bool active) {
  digitalWrite(kOutputPin, active == kOutputActiveHigh ? HIGH : LOW);
}

void connectWifi() {
  const String ssid = config::get("wifi_ssid");
  if (ssid.isEmpty()) {
    Serial.println("[wifi] not configured, type: help");
    return;
  }
  WiFi.persistent(false);  // config is the only place that stores credentials
  WiFi.mode(WIFI_STA);
  WiFi.hostname("ringo");
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid.c_str(), config::get("wifi_pass").c_str());
  Serial.println("[wifi] connecting");
}

}  // namespace

void setup() {
  // Set the idle level before enabling the output, so a reboot never triggers it.
  setOutput(false);
  pinMode(kOutputPin, OUTPUT);
  setOutput(false);

  Serial.begin(115200);
  config::begin();
  Serial.println("[ringo] booted");
  connectWifi();
}

void loop() {
  config::pollSerial();

  static bool wasConnected = false;
  const bool connected = WiFi.status() == WL_CONNECTED;
  if (connected != wasConnected) {
    wasConnected = connected;
    if (connected) {
      Serial.printf("[wifi] connected, ip=%s\n", WiFi.localIP().toString().c_str());
    } else {
      Serial.println("[wifi] disconnected");
    }
  }
  // Stage 1 starts here: SIP client.
  delay(10);
}
