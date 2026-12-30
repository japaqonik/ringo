#include <Arduino.h>
#include <firmware_version.h>

#include "button.h"
#include "calls.h"
#include "config.h"
#include "net.h"
#include "output.h"
#include "storage.h"
#include "web.h"

void setup() {
  // The output pin floats until its number is known; its resistor keeps it idle.
  Serial.begin(115200);
  Serial.println("\n[ringo] booted, version " FIRMWARE_COMMIT);
  if (FIRMWARE_MODIFIED) Serial.println("[ringo] built with uncommitted changes");
  config::begin();
  output::begin();
  storage::begin();
  calls::begin();
  button::begin();
  net::begin();
  web::begin();
}

void loop() {
  config::pollSerial();
  button::loop();
  net::loop();
  calls::loop();
  web::loop();
  delay(1);
}
