#pragma once
#include <Arduino.h>

#include <utility>
#include <vector>

// Runtime settings kept in a LittleFS file. They survive reboots and firmware updates.
// The serial console, the pairing portal and the admin panel all write here.
namespace config {

enum class Kind {
  Text,
  Token,     // No spaces, quotes or angle brackets: used inside SIP headers
  Number,
  Choice,
  Secret,    // Never displayed
  Internal,  // Never displayed, never set by the user directly
};

struct Field {
  const char* key;
  Kind kind;
  const char* fallback;
  long min;             // Number: range. Text kinds: max is the longest length
  long max;
  const char* choices;  // Choice: values separated by |
};

using Changes = std::vector<std::pair<String, String>>;

// Mounts the file system and loads the settings.
void begin();

const std::vector<const Field*>& fields();
const Field* find(const String& key);
bool isValid(const String& key, const String& value);

// Stored value, or the fallback when not set. May be invalid if the file was edited.
String get(const char* key);
// Number field; the fallback when the stored value is invalid.
long getNumber(const char* key);

// An empty value restores the fallback. All changes are validated, then saved at once.
bool set(const Changes& changes);
bool clear();

// Handles console commands: help, show, set <key> <value>, clear, reboot.
void pollSerial();

}  // namespace config
