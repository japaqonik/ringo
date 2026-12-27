#include "button.h"

#include <Arduino.h>

#include "net.h"
#include "web.h"

namespace {

constexpr int kButtonPin = 0;  // FLASH, active low
constexpr int kLedPin = 2;     // Blue LED, active low
constexpr uint32_t kDebounceMs = 50;
constexpr uint32_t kPairingMs = 5000;
constexpr uint32_t kResetMs = 15000;

bool armed = false;  // False until released once: ignore a button stuck since boot
bool pressed = false;
uint32_t pressedFrom = 0;

void led(bool on) { digitalWrite(kLedPin, on ? LOW : HIGH); }

}  // namespace

namespace button {

void begin() {
  led(false);
  pinMode(kLedPin, OUTPUT);
  pinMode(kButtonPin, INPUT_PULLUP);
}

void loop() {
  static bool lastRaw = false;
  static uint32_t changedAt = 0;
  const bool raw = digitalRead(kButtonPin) == LOW;
  if (raw != lastRaw) {
    lastRaw = raw;
    changedAt = millis();
  }
  const bool stable = millis() - changedAt >= kDebounceMs;
  if (stable && !raw) armed = true;

  if (stable && armed && raw != pressed) {
    pressed = raw;
    if (pressed) {
      pressedFrom = changedAt;
    } else {
      const uint32_t held = changedAt - pressedFrom;
      if (held >= kResetMs) {
        web::resetPassword();
      } else if (held >= kPairingMs) {
        net::startPairing();
      }
    }
  }

  const uint32_t held = pressed ? millis() - pressedFrom : 0;
  if (held >= kResetMs) {
    led(millis() / 100 % 2);
  } else if (held >= kPairingMs) {
    led(true);
  } else {
    led(net::pairing() && millis() / 500 % 2);
  }
}

}  // namespace button
