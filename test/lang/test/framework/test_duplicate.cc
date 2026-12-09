#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

struct EmptinessCase {
  std::string_view name;
  std::string_view value;
};

TEST_TABLE(EmptinessCase, {.name = "same", .value = ""},
           {.name = "same", .value = "x"}) {
  EXPECT_TRUE(test_case.value.empty());
}
