#include <sourcemeta/core/test.h>

#include <stdexcept> // std::runtime_error

namespace {

// Not the type the assertion names, and not derived from the standard
// exception type either, so it escapes for the runner to report
struct Alien {};

auto throws_standard_exception() -> void {
  throw std::runtime_error{"something went wrong"};
}

// Throwing outside the standard hierarchy is the point of this one, so the
// check that forbids it is answered rather than obeyed
// NOLINTBEGIN(bugprone-std-exception-baseclass)
auto throws_alien_exception() -> void {
  throw Alien{};
}

// NOLINTEND(bugprone-std-exception-baseclass)

auto throws_nothing() -> void {
}

// The abort that a nested assertion raises travels as an exception of its
// own, which must not be read as the operand throwing
auto fails_a_nested_assertion() -> void {
  EXPECT_TRUE(1 == 2);
}

} // namespace

TEST(throw_absent) {
  EXPECT_THROW(throws_nothing(), std::runtime_error, "something went wrong");
}

TEST(throw_wrong_type) {
  EXPECT_THROW(throws_alien_exception(), std::runtime_error,
               "something went wrong");
}

// The invocation stays on one line on purpose. A wrapped one reports the line
// of the macro name under GCC and the line of its closing parenthesis under
// Clang, which a fixture that compares output byte for byte cannot straddle
TEST(throw_wrong_message) {
  EXPECT_THROW(throws_standard_exception(), std::runtime_error, "something");
}

TEST(throw_nested_assertion) {
  EXPECT_THROW(fails_a_nested_assertion(), std::runtime_error,
               "something went wrong");
}
