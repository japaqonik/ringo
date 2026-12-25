#include "config.h"

#include <Preferences.h>

namespace {

struct Field {
  const char* key;  // NVS limits keys to 15 characters
  bool secret;
  const char* fallback;
};

constexpr Field kFields[] = {
    {"wifi_ssid", false, ""},  {"wifi_pass", true, ""},
    {"sip_server", false, ""}, {"sip_port", false, "5060"},
    {"sip_user", false, ""},   {"sip_pass", true, ""},
};
constexpr size_t kMaxLine = 160;

Preferences prefs;
String line;
bool overflow = false;

const Field* findField(const String& key) {
  for (const Field& field : kFields) {
    if (key == field.key) return &field;
  }
  return nullptr;
}

void show() {
  for (const Field& field : kFields) {
    const String value = config::get(field.key);
    const char* text = value.isEmpty() ? "(not set)" : field.secret ? "(set)" : value.c_str();
    Serial.printf("%s = %s\n", field.key, text);
  }
}

void execute(const String& command) {
  if (command == "show") {
    show();
  } else if (command == "clear") {
    prefs.clear();
    Serial.println("cleared, type: reboot");
  } else if (command == "reboot") {
    ESP.restart();
  } else if (command.startsWith("set ")) {
    const String rest = command.substring(4);
    const int space = rest.indexOf(' ');
    const String key = space < 0 ? rest : rest.substring(0, space);
    const String value = space < 0 ? String("") : rest.substring(space + 1);
    // Never echo the value: it may be a password.
    if (config::set(key.c_str(), value)) {
      Serial.println("saved, type reboot to apply");
    } else {
      Serial.println("error: unknown key or write failed");
    }
  } else {
    Serial.println("commands: show | set <key> <value> | clear | reboot");
    show();
  }
}

}  // namespace

namespace config {

void begin() { prefs.begin("ringo", false); }

String get(const char* key) {
  const Field* field = findField(key);
  return prefs.getString(key, field ? field->fallback : "");
}

bool set(const char* key, const String& value) {
  if (!findField(key)) return false;
  if (value.isEmpty()) {
    prefs.remove(key);
    return true;
  }
  return prefs.putString(key, value) == value.length();
}

void pollSerial() {
  while (Serial.available()) {
    const char c = static_cast<char>(Serial.read());
    if (c == '\r' || c == '\n') {
      if (overflow) {
        Serial.println("error: line too long");
      } else if (!line.isEmpty()) {
        execute(line);
      }
      line = "";
      overflow = false;
    } else if (line.length() < kMaxLine) {
      line += c;
    } else {
      overflow = true;
    }
  }
}

}  // namespace config
