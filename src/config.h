#pragma once
#include <Arduino.h>

// Runtime settings kept in a LittleFS file. They survive reboots and firmware updates.
// The serial console, and later the pairing portal and admin panel, all write here.
namespace config {

void begin();
String get(const char* key);
bool set(const char* key, const String& value);

// Handles console commands: help, show, set <key> <value>, clear, reboot.
void pollSerial();

}  // namespace config
