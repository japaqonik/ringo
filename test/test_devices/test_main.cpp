#include <unity.h>

#include "devices.h"

constexpr uint32_t kNow = 1800000000;

void setUp() {}
void tearDown() {}

void remembers_until_expiry() {
  const std::string list = devices::add("", "aa", kNow + 100, kNow, 5);
  TEST_ASSERT_TRUE(devices::contains(list, "aa", kNow + 99));
  TEST_ASSERT_FALSE(devices::contains(list, "aa", kNow + 100));
  TEST_ASSERT_FALSE(devices::contains(list, "ab", kNow));
  TEST_ASSERT_FALSE(devices::contains(list, "", kNow));
}

void needs_a_clock_but_keeps_entries() {
  const std::string list = devices::add("", "aa", kNow + 100, kNow, 5);
  TEST_ASSERT_FALSE(devices::contains(list, "aa", 0));
  TEST_ASSERT_EQUAL_STRING(list.c_str(), devices::remove(list, "bb", 0).c_str());
}

void removes_only_one_device() {
  std::string list = devices::add("", "aa", kNow + 100, kNow, 5);
  list = devices::add(list, "bb", kNow + 100, kNow, 5);
  list = devices::remove(list, "aa", kNow);
  TEST_ASSERT_FALSE(devices::contains(list, "aa", kNow));
  TEST_ASSERT_TRUE(devices::contains(list, "bb", kNow));
}

void drops_expired_then_oldest() {
  std::string list = devices::add("", "old", kNow + 10, kNow, 2);
  list = devices::add(list, "aa", kNow + 100, kNow, 2);
  list = devices::add(list, "bb", kNow + 100, kNow + 50, 2);
  TEST_ASSERT_TRUE(devices::contains(list, "aa", kNow + 50));
  list = devices::add(list, "cc", kNow + 100, kNow + 50, 2);
  TEST_ASSERT_FALSE(devices::contains(list, "aa", kNow + 50));
  TEST_ASSERT_TRUE(devices::contains(list, "bb", kNow + 50));
  TEST_ASSERT_TRUE(devices::contains(list, "cc", kNow + 50));
}

void ignores_damaged_entries() {
  for (const char* list : {"aa", "aa:,", ":1800000100,", "aa:18000001x0,", "aa:9999999999,",
                           "aa:-1800000100,", ",,,", "aa:1800000100"}) {
    TEST_ASSERT_FALSE(devices::contains(list, "aa", kNow));
  }
  TEST_ASSERT_TRUE(devices::contains("junk,aa:1800000100,", "aa", kNow));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(remembers_until_expiry);
  RUN_TEST(needs_a_clock_but_keeps_entries);
  RUN_TEST(removes_only_one_device);
  RUN_TEST(drops_expired_then_oldest);
  RUN_TEST(ignores_damaged_entries);
  return UNITY_END();
}
