#include "access.h"

namespace access {

std::string normalize(const std::string& raw) {
  std::string digits;
  bool plus = false;
  for (const char c : raw) {
    if (c >= '0' && c <= '9') {
      digits += c;
    } else if (c == '+' && digits.empty() && !plus) {
      plus = true;
    } else if (c != ' ' && c != '-' && c != '.' && c != '(' && c != ')') {
      return "";
    }
  }
  if (!plus) {
    if (digits.compare(0, 2, "00") == 0) {
      digits.erase(0, 2);
    } else if (digits.size() == 9) {
      digits.insert(0, "48");
    }
  }
  // E.164 numbers have at most 15 digits and never start with 0.
  if (digits.size() < 8 || digits.size() > 15 || digits[0] == '0') return "";
  return "+" + digits;
}

bool isValidDate(const std::string& date) {
  if (date.size() != 10 || date[4] != '-' || date[7] != '-') return false;
  for (size_t i = 0; i < date.size(); ++i) {
    if (i != 4 && i != 7 && (date[i] < '0' || date[i] > '9')) return false;
  }
  const auto number = [&date](size_t at, size_t count) {
    int value = 0;
    for (size_t i = at; i < at + count; ++i) value = value * 10 + (date[i] - '0');
    return value;
  };
  const int year = number(0, 4);
  const int month = number(5, 2);
  const int day = number(8, 2);
  if (month < 1 || month > 12 || day < 1) return false;
  static const int kDays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  const bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
  return day <= kDays[month - 1] + (month == 2 && leap ? 1 : 0);
}

Decision decide(const std::vector<Entry>& entries, const std::string& number,
                const std::string& today, bool anyCaller) {
  const std::string caller = normalize(number);
  if (caller.empty()) return Decision::Hidden;
  Decision decision = Decision::Unknown;
  for (const Entry& entry : entries) {
    if (entry.number != caller) continue;
    // ISO dates compare correctly as text.
    if (entry.expires.empty() || (!today.empty() && today <= entry.expires)) {
      return Decision::Allowed;
    }
    decision = Decision::Expired;
  }
  return anyCaller ? Decision::AnyCaller : decision;
}

bool permits(Decision decision) {
  return decision == Decision::Allowed || decision == Decision::AnyCaller;
}

const char* name(Decision decision) {
  switch (decision) {
    case Decision::Allowed: return "allowed";
    case Decision::AnyCaller: return "any_caller";
    case Decision::Hidden: return "hidden";
    case Decision::Expired: return "expired";
    case Decision::Unknown: break;
  }
  return "unknown";
}

}  // namespace access
