#include <unity.h>

#include "access.h"

using access::Decision;

void setUp() {}
void tearDown() {}

void normalizes_polish_variants() {
  for (const char* raw : {"600100200", "48600100200", "0048600100200", "+48600100200",
                          "+48 600-100-200", "(600) 100.200"}) {
    TEST_ASSERT_EQUAL_STRING("+48600100200", access::normalize(raw).c_str());
  }
  TEST_ASSERT_EQUAL_STRING("+4915112345678", access::normalize("004915112345678").c_str());
}

void rejects_invalid_numbers() {
  for (const char* raw : {"", "+", "112", "anonymous", "600100200x", "+0600100200",
                          "+1234567890123456", "6+00100200"}) {
    TEST_ASSERT_EQUAL_STRING("", access::normalize(raw).c_str());
  }
}

void validates_dates() {
  TEST_ASSERT_TRUE(access::isValidDate("2028-02-29"));
  TEST_ASSERT_FALSE(access::isValidDate("2027-02-29"));
  TEST_ASSERT_FALSE(access::isValidDate("2027-13-01"));
  TEST_ASSERT_FALSE(access::isValidDate("2027-1-01"));
  TEST_ASSERT_FALSE(access::isValidDate("2027-00-10"));
}

void decides() {
  const std::vector<access::Entry> entries = {
      {"+48600100200", "A", ""}, {"+48600100201", "B", "2027-01-10"}};
  const auto decide = [&](const char* number, const char* today, bool anyCaller) {
    return static_cast<int>(access::decide(entries, number, today, anyCaller));
  };
  const auto is = [](Decision d) { return static_cast<int>(d); };
  TEST_ASSERT_EQUAL(is(Decision::Allowed), decide("600100200", "", false));
  TEST_ASSERT_EQUAL(is(Decision::Allowed), decide("600100201", "2027-01-10", false));
  TEST_ASSERT_EQUAL(is(Decision::Expired), decide("600100201", "2027-01-11", false));
  TEST_ASSERT_EQUAL(is(Decision::Expired), decide("600100201", "", false));
  TEST_ASSERT_EQUAL(is(Decision::Unknown), decide("600100202", "2027-01-01", false));
  TEST_ASSERT_EQUAL(is(Decision::AnyCaller), decide("600100202", "2027-01-01", true));
  TEST_ASSERT_EQUAL(is(Decision::Hidden), decide("", "2027-01-01", true));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(normalizes_polish_variants);
  RUN_TEST(rejects_invalid_numbers);
  RUN_TEST(validates_dates);
  RUN_TEST(decides);
  return UNITY_END();
}
