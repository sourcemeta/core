#include <sourcemeta/core/test.h>

#include <array> // std::array

namespace {

// Standing in for the helper that was meant to check something and does not,
// which is the case a reader of the test body cannot tell apart from one that
// does
auto checks_nothing() -> void {
}

} // namespace

TEST(empty_body) {
}

TEST(helper_checks_nothing) {
  checks_nothing();
}

// Sitting between two tests that check nothing, this one has to pass on its
// own. The runner reads the tally either side of each body rather than once
// for the whole run, so one test checking something cannot cover for another
TEST(checks_something_between_two_that_do_not) {
  EXPECT_EQ(1 + 1, 2);
}

TEST(loop_never_runs) {
  const std::array<int, 3> values{{1, 2, 3}};
  for (const auto value : values) {
    if (value > 10) {
      EXPECT_TRUE(value > 10);
    }
  }
}
