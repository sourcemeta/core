#include <sourcemeta/core/test.h>

#include <cstddef>     // std::size_t
#include <string_view> // std::string_view

struct LengthCase {
  std::string_view name;
  std::string_view value;
  std::size_t expected;
};

struct EmptinessCase {
  std::string_view name;
  std::string_view value;
  bool expected;
};

TEST_TABLE(LengthCase, {.name = "one", .value = "a", .expected = 1},
           {.name = "two", .value = "bb", .expected = 2}) {
  EXPECT_EQ(test_case.value.size(), test_case.expected);
}

TEST_TABLE(EmptinessCase, {.name = "one", .value = "", .expected = true},
           {.name = "two", .value = "x", .expected = false}) {
  EXPECT_EQ(test_case.value.empty(), test_case.expected);
}

TEST(an_individual_test_stands_alongside_a_table) {
  EXPECT_TRUE(true);
}
