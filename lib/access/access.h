#pragma once
// Decides whether a caller may trigger the output. No Arduino dependencies.
#include <string>
#include <vector>

namespace access {

struct Entry {
  std::string number;   // Always normalized, e.g. +48600100200
  std::string name;
  std::string expires;  // Last valid day as YYYY-MM-DD, empty means no expiry
};

enum class Decision { Allowed, AnyCaller, Hidden, Unknown, Expired };

// Converts 600100200, 48600100200 and 0048600100200 to +48600100200.
// Returns an empty string when the input is not a phone number.
std::string normalize(const std::string& raw);

bool isValidDate(const std::string& date);

// `number` is the raw caller number, empty when hidden. `today` is YYYY-MM-DD in
// local time, empty while the clock is not set: entries with an expiry then fail.
Decision decide(const std::vector<Entry>& entries, const std::string& number,
                const std::string& today, bool anyCaller);

bool permits(Decision decision);
const char* name(Decision decision);

}  // namespace access
