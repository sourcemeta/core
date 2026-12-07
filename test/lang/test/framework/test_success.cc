#include <sourcemeta/core/test.h>

#include <stdexcept> // std::runtime_error

namespace {

auto throws_standard_exception() -> void {
  throw std::runtime_error{"something went wrong"};
}

// Reaching an assertion only through a helper is what proves the tally
// follows a call rather than only seeing the body of a test
auto expects_through_a_helper() -> void {
  EXPECT_EQ(1 + 1, 2);
}

} // namespace

TEST(arithmetic) {
  EXPECT_EQ(1 + 1, 2);
}

TEST(truth) {
  EXPECT_TRUE(true);
}

TEST(ordering) {
  EXPECT_LT(1, 2);
}

TEST(double_approximate) {
  EXPECT_DOUBLE_EQ(0.1 + 0.2, 0.3);
}

TEST(float_approximate) {
  EXPECT_FLOAT_EQ(0.1F + 0.2F, 0.3F);
}

TEST(string_equal) {
  EXPECT_STREQ("hello", "hello");
}

TEST(absent_strings_are_equal) {
  EXPECT_STREQ(nullptr, nullptr);
}

TEST(expected_exception) {
  EXPECT_THROW(throws_standard_exception(), std::runtime_error,
               "something went wrong");
}

TEST(assertion_through_a_helper) {
  expects_through_a_helper();
}
