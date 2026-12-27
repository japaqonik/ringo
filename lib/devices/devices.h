#pragma once
// List of devices that stay signed in, as "<token hash>:<expiry>," entries, oldest
// first. No Arduino dependencies. `now` and `expires` are seconds since 1970; `now` is
// 0 while the clock is not set.
#include <cstddef>
#include <cstdint>
#include <string>

namespace devices {

// False without a clock: the expiry could not be checked.
bool contains(const std::string& list, const std::string& hash, uint32_t now);
// Adds an entry and drops expired ones, and the oldest above `limit`.
std::string add(const std::string& list, const std::string& hash, uint32_t expires, uint32_t now,
                size_t limit);
// Removes the entry and drops expired ones.
std::string remove(const std::string& list, const std::string& hash, uint32_t now);

}  // namespace devices
