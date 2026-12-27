#include "devices.h"

#include <vector>

namespace devices {
namespace {

struct Entry {
  std::string hash;
  uint32_t expires;
};

// Skips malformed and, when the clock is set, expired entries.
std::vector<Entry> parse(const std::string& list, uint32_t now) {
  std::vector<Entry> entries;
  size_t from = 0;
  size_t comma;
  while ((comma = list.find(',', from)) != std::string::npos) {
    const std::string text = list.substr(from, comma - from);
    from = comma + 1;
    const size_t colon = text.find(':');
    if (colon == std::string::npos || colon == 0 || text.size() - colon - 1 != 10) continue;
    uint64_t expires = 0;
    bool valid = true;
    for (size_t i = colon + 1; i < text.size(); ++i) {
      if (text[i] < '0' || text[i] > '9') valid = false;
      else expires = expires * 10 + static_cast<uint64_t>(text[i] - '0');
    }
    if (!valid || expires > 0xffffffffULL || (now != 0 && expires <= now)) continue;
    entries.push_back({text.substr(0, colon), static_cast<uint32_t>(expires)});
  }
  return entries;
}

std::string format(const std::vector<Entry>& entries, size_t first) {
  std::string list;
  for (size_t i = first; i < entries.size(); ++i) {
    list += entries[i].hash + ":" + std::to_string(entries[i].expires) + ",";
  }
  return list;
}

// Constant time, so timing reveals nothing about a stored hash.
bool same(const std::string& a, const std::string& b) {
  if (a.size() != b.size()) return false;
  unsigned char difference = 0;
  for (size_t i = 0; i < a.size(); ++i) difference |= static_cast<unsigned char>(a[i] ^ b[i]);
  return difference == 0;
}

}  // namespace

bool contains(const std::string& list, const std::string& hash, uint32_t now) {
  if (now == 0 || hash.empty()) return false;
  for (const Entry& entry : parse(list, now)) {
    if (same(entry.hash, hash)) return true;
  }
  return false;
}

std::string add(const std::string& list, const std::string& hash, uint32_t expires, uint32_t now,
                size_t limit) {
  std::vector<Entry> entries = parse(list, now);
  entries.push_back({hash, expires});
  return format(entries, entries.size() > limit ? entries.size() - limit : 0);
}

std::string remove(const std::string& list, const std::string& hash, uint32_t now) {
  std::vector<Entry> kept;
  for (const Entry& entry : parse(list, now)) {
    if (!same(entry.hash, hash)) kept.push_back(entry);
  }
  return format(kept, 0);
}

}  // namespace devices
