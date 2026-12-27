#pragma once
#include <access.h>

#include <vector>

// Allowed numbers, kept in RAM and as a JSON array in LittleFS.
namespace storage {

constexpr size_t kMaxEntries = 100;
constexpr size_t kMaxName = 60;

// Call after config::begin(), which mounts the file system.
void begin();
const std::vector<access::Entry>& entries();
// Adds the entry or replaces the one with the same number. Returns an error code or nullptr.
const char* put(const access::Entry& entry);
const char* remove(const std::string& number);
bool clear();

}  // namespace storage
