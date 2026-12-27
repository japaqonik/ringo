#pragma once
#include <Arduino.h>

#include <deque>

// Connects the SIP client with the allowed numbers and the output.
namespace calls {

struct Record {
  uint32_t time;  // Seconds since 1970, 0 when the clock was not set
  String number;  // Empty when hidden
  String result;  // English code, e.g. triggered, cancelled, unknown
};

void loop();
// Applies changed SIP settings.
void restart();
// Ends SIP until restart(), e.g. during a firmware update.
void stop();

// Lets every visible number in for a while. 0 ends it. Does not survive a reboot.
void setAnyCaller(uint32_t minutes);
uint32_t anyCallerSecondsLeft();

// not_configured, offline, registering, registered or failed.
const char* state();
String error();

const std::deque<Record>& log();
void addRecord(const String& number, const char* result);

}  // namespace calls
