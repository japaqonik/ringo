#include "output.h"

#include <Arduino.h>
#include <Ticker.h>

#include "config.h"

namespace {

int pin = -1;
bool activeHigh = true;
volatile bool pulsing = false;
bool triggered = false;
uint32_t lockedFrom = 0;
uint32_t lockedFor = 0;
Ticker pulseEnd;

void write(bool active) { digitalWrite(pin, active == activeHigh ? HIGH : LOW); }

void endPulse() {
  write(false);
  pulsing = false;
}

}  // namespace

namespace output {

void begin() {
  const String number = config::get("output_pin");
  const String level = config::get("output_level");
  if (!config::isValid("output_pin", number) || !config::isValid("output_level", level)) {
    Serial.println("[output] invalid settings, disabled");
    return;
  }
  pin = number.toInt();
  activeHigh = level == "high";
  // Set the idle level before enabling the output, so a reboot never triggers it.
  write(false);
  pinMode(pin, OUTPUT);
  write(false);
}

bool enabled() { return pin >= 0; }

bool locked() { return pulsing || (triggered && millis() - lockedFrom < lockedFor); }

Result trigger() {
  if (!enabled()) return Result::Disabled;
  if (locked()) return Result::Locked;
  const uint32_t length = config::getNumber("pulse_ms");
  triggered = true;
  lockedFrom = millis();
  lockedFor = length + config::getNumber("lockout_ms");
  pulsing = true;
  // A timer ends the pulse, so slow code in loop() cannot prolong it.
  pulseEnd.once_ms(length, endPulse);
  write(true);
  Serial.printf("[output] pulse %u ms\n", static_cast<unsigned>(length));
  return Result::Triggered;
}

const char* name(Result result) {
  switch (result) {
    case Result::Triggered: return "triggered";
    case Result::Locked: return "locked";
    case Result::Disabled: break;
  }
  return "output_disabled";
}

}  // namespace output
