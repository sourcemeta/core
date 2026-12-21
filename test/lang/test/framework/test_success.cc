#include <sourcemeta/core/test.h>

#include <stdexcept> // std::runtime_error
#include <string>    // std::string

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

TEST(assertions_evaluate_each_operand_once_in_order) {
  int index{0};
  EXPECT_DOUBLE_EQ(++index, index);
  EXPECT_EQ(index, 1);
  EXPECT_FLOAT_EQ(++index, index);
  EXPECT_EQ(index, 2);
  EXPECT_TRUE(++index == 3);
  EXPECT_FALSE(++index == 3);
  EXPECT_EQ(index, 4);
}

TEST(c_string_comparison_keeps_temporary_operands_alive) {
  EXPECT_STREQ(std::string{"alpha"}.c_str(), std::string{"alpha"}.c_str());
}

TEST(exception_message_is_evaluated_once_after_the_throw) {
  int operand_calls{0};
  int message_calls{0};
  EXPECT_THROW((++operand_calls, throws_standard_exception()),
               std::runtime_error, (++message_calls, "something went wrong"));
  EXPECT_EQ(operand_calls, 1);
  EXPECT_EQ(message_calls, 1);
}

TEST(suite_names_strip_only_a_suffix_after_a_name) {
  EXPECT_EQ(sourcemeta::core::test_suite_from_path("_test.cc"), "_test");
  EXPECT_EQ(sourcemeta::core::test_suite_from_path("example_test.cc"),
            "example");
  EXPECT_EQ(sourcemeta::core::test_suite_from_path("example.cc"), "example");
}
