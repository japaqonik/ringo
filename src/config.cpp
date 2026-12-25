#include "config.h"

#include <LittleFS.h>

namespace {

struct Field {
  const char* key;
  bool secret;
  const char* fallback;
};

constexpr Field kFields[] = {
    {"wifi_ssid", false, ""},  {"wifi_pass", true, ""},
    {"sip_server", false, ""}, {"sip_port", false, "5060"},
    {"sip_user", false, ""},   {"sip_pass", true, ""},
};
constexpr size_t kFieldCount = sizeof(kFields) / sizeof(kFields[0]);
constexpr size_t kMaxLine = 160;

// One "key=value" per line. Holds passwords: the web server must never serve it.
constexpr char kPath[] = "/settings.txt";
constexpr char kTempPath[] = "/settings.tmp";

String values[kFieldCount];  // Empty means not set
bool mounted = false;
String line;
bool overflow = false;

// Returns kFieldCount for an unknown key.
size_t findField(const String& key) {
  size_t i = 0;
  while (i < kFieldCount && key != kFields[i].key) ++i;
  return i;
}

void load() {
  File file = LittleFS.open(kPath, "r");
  if (!file) return;
  while (file.available()) {
    const String entry = file.readStringUntil('\n');
    const int separator = entry.indexOf('=');
    if (separator < 0) continue;
    const size_t i = findField(entry.substring(0, separator));
    if (i < kFieldCount) values[i] = entry.substring(separator + 1);
  }
  file.close();
}

// Writes a temporary file and renames it, so a power loss keeps the old settings.
bool save() {
  if (!mounted) return false;
  File file = LittleFS.open(kTempPath, "w");
  if (!file) return false;
  bool ok = true;
  for (size_t i = 0; i < kFieldCount; ++i) {
    if (values[i].isEmpty()) continue;
    const String entry = String(kFields[i].key) + '=' + values[i] + '\n';
    ok = file.print(entry) == entry.length() && ok;
  }
  file.close();
  return ok && LittleFS.rename(kTempPath, kPath);
}

bool clear() {
  for (String& value : values) value = "";
  return save();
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
    Serial.println(clear() ? "cleared, type: reboot" : "error: write failed");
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

void begin() {
  // Formats the file system on first boot.
  mounted = LittleFS.begin();
  if (mounted) {
    load();
  } else {
    Serial.println("[config] file system error, settings unavailable");
  }
}

String get(const char* key) {
  const size_t i = findField(key);
  if (i == kFieldCount) return "";
  return values[i].isEmpty() ? String(kFields[i].fallback) : values[i];
}

bool set(const char* key, const String& value) {
  const size_t i = findField(key);
  if (i == kFieldCount || value.indexOf('\n') >= 0) return false;
  const String previous = values[i];
  values[i] = value;
  if (save()) return true;
  values[i] = previous;
  return false;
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
