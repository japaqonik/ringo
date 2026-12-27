#include "storage.h"

#include <ArduinoJson.h>
#include <LittleFS.h>

namespace {

constexpr char kPath[] = "/numbers.json";
constexpr char kTempPath[] = "/numbers.tmp";

std::vector<access::Entry> list;

// Entries are written and read one by one to keep memory use low.
bool save() {
  File file = LittleFS.open(kTempPath, "w");
  if (!file) return false;
  bool ok = file.print('[') == 1;
  bool first = true;
  for (const access::Entry& entry : list) {
    JsonDocument doc;
    doc["number"] = entry.number;
    doc["name"] = entry.name;
    doc["expires"] = entry.expires;
    if (!first) ok = file.print(",\n") == 2 && ok;
    first = false;
    ok = serializeJson(doc, file) == measureJson(doc) && ok;
  }
  ok = file.print(']') == 1 && ok;
  file.close();
  return ok && LittleFS.rename(kTempPath, kPath);
}

// Saves and restores the previous list when that fails.
const char* commit(std::vector<access::Entry>& previous) {
  if (save()) return nullptr;
  list.swap(previous);
  return "storage_failed";
}

}  // namespace

namespace storage {

void begin() {
  list.clear();
  File file = LittleFS.open(kPath, "r");
  if (!file) return;
  if (file.find("[")) {
    do {
      JsonDocument doc;
      if (deserializeJson(doc, file)) break;
      access::Entry entry;
      entry.number = access::normalize(doc["number"] | "");
      entry.name = doc["name"] | "";
      entry.expires = doc["expires"] | "";
      const bool dateOk = entry.expires.empty() || access::isValidDate(entry.expires);
      if (!entry.number.empty() && dateOk && list.size() < kMaxEntries) list.push_back(entry);
    } while (file.findUntil(",", "]"));
  }
  file.close();
  Serial.printf("[storage] %u numbers\n", static_cast<unsigned>(list.size()));
}

const std::vector<access::Entry>& entries() { return list; }

const char* put(const access::Entry& raw) {
  access::Entry entry = raw;
  entry.number = access::normalize(raw.number);
  if (entry.number.empty()) return "invalid_number";
  if (entry.name.size() > kMaxName) return "invalid_name";
  if (!entry.expires.empty() && !access::isValidDate(entry.expires)) return "invalid_date";
  std::vector<access::Entry> previous = list;
  for (access::Entry& existing : list) {
    if (existing.number == entry.number) {
      existing = entry;
      return commit(previous);
    }
  }
  if (list.size() >= kMaxEntries) return "list_full";
  list.push_back(entry);
  return commit(previous);
}

const char* remove(const std::string& number) {
  for (size_t i = 0; i < list.size(); ++i) {
    if (list[i].number != number) continue;
    std::vector<access::Entry> previous = list;
    list.erase(list.begin() + i);
    return commit(previous);
  }
  return "not_found";
}

bool clear() {
  list.clear();
  return !LittleFS.exists(kPath) || LittleFS.remove(kPath);
}

}  // namespace storage
