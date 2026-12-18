#include <sourcemeta/core/numeric.h>
#include <sourcemeta/core/test.h>

#include <cfenv> // std::fegetround, std::fesetround, FE_DOWNWARD, FE_TONEAREST
#include <cmath> // std::signbit
#include <cstdint>     // std::int64_t, std::uint64_t
#include <string>      // std::string
#include <string_view> // std::string_view

TEST(to_double_positive_integer) {
  const std::string input{"42"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 42.0);
}

TEST(to_double_negative_integer) {
  const std::string input{"-42"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), -42.0);
}

TEST(to_double_positive_decimal) {
  const std::string input{"3.14159"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_DOUBLE_EQ(result.value(), 3.14159);
}

TEST(to_double_negative_decimal) {
  const std::string input{"-2.71828"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_DOUBLE_EQ(result.value(), -2.71828);
}

TEST(to_double_zero) {
  const std::string input{"0"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 0.0);
}

TEST(to_double_scientific_notation) {
  const std::string input{"1.5e10"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_DOUBLE_EQ(result.value(), 1.5e10);
}

TEST(to_double_negative_scientific_notation) {
  const std::string input{"-2.5e-5"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_DOUBLE_EQ(result.value(), -2.5e-5);
}

TEST(to_double_very_small) {
  const std::string input{"0.000001"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_DOUBLE_EQ(result.value(), 0.000001);
}

TEST(to_double_very_large_with_decimal) {
  const std::string input{"99999999999999999999999999999999999.1"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_DOUBLE_EQ(result.value(), 9.9999999999999997e+34);
}

TEST(to_double_invalid_empty_string) {
  const std::string input{""};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_invalid_non_numeric) {
  const std::string input{"not_a_number"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_invalid_letters) {
  const std::string input{"abc123"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_invalid_only_dot) {
  const std::string input{"."};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_out_of_range_too_large) {
  const std::string input{"1.8e308"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_out_of_range_too_small) {
  const std::string input{"-1.8e308"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_invalid_trailing_junk) {
  const std::string input{"42abc"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_invalid_trailing_decimal_junk) {
  const std::string input{"42.5abc"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_invalid_trailing_whitespace) {
  const std::string input{"42 "};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_invalid_leading_whitespace) {
  const std::string input{" 42"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_invalid_leading_plus) {
  const std::string input{"+1"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_invalid_leading_plus_decimal) {
  const std::string input{"+1.5"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_invalid_hexadecimal) {
  const std::string input{"0x10"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_invalid_infinity_lowercase) {
  const std::string input{"inf"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_invalid_infinity_negative) {
  const std::string input{"-infinity"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_invalid_not_a_number) {
  const std::string input{"nan"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_invalid_incomplete_exponent) {
  const std::string input{"1e"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_exponent_with_explicit_plus) {
  const std::string input{"1e+10"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_DOUBLE_EQ(result.value(), 1e10);
}

TEST(to_double_out_of_range_underflow_to_zero) {
  const std::string input{"1e-400"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_out_of_range_negative_underflow_to_zero) {
  const std::string input{"-1e-400"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_smallest_subnormal) {
  const std::string input{"5e-324"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 5e-324);
}

TEST(to_double_subnormal) {
  const std::string input{"1e-310"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_DOUBLE_EQ(result.value(), 1e-310);
}

TEST(to_double_smallest_normal) {
  const std::string input{"2.2250738585072014e-308"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_DOUBLE_EQ(result.value(), 2.2250738585072014e-308);
}

TEST(to_double_long_input) {
  const std::string input{
      "0.00000000000000000000000000000000000000000000000000000000000000000000"
      "1"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_DOUBLE_EQ(result.value(), 1e-69);
}

// A tenth is not representable, so recovering it by dividing a significand has
// to land on the same bits the compiler reaches when it converts the literal
TEST(to_double_exact_tenth) {
  const std::string input{"0.1"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 0.1);
}

TEST(to_double_exact_many_fraction_digits) {
  const std::string input{"3.14159"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 3.14159);
}

TEST(to_double_exact_largest_power_of_ten) {
  const std::string input{"1e22"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 1e22);
}

TEST(to_double_exact_just_past_the_largest_power_of_ten) {
  const std::string input{"1e23"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 1e23);
}

TEST(to_double_exact_smallest_power_of_ten) {
  const std::string input{"1e-22"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 1e-22);
}

TEST(to_double_exact_just_past_the_smallest_power_of_ten) {
  const std::string input{"1e-23"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 1e-23);
}

TEST(to_double_exact_fraction_shifted_by_a_large_power) {
  const std::string input{"1.5e23"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 1.5e23);
}

TEST(to_double_exact_largest_significand_held_exactly) {
  const std::string input{"9007199254740991"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 9007199254740991.0);
}

TEST(to_double_exact_just_past_the_largest_significand) {
  const std::string input{"9007199254740993"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 9007199254740993.0);
}

TEST(to_double_exact_nineteen_digits) {
  const std::string input{"1234567890123456789"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 1234567890123456789.0);
}

TEST(to_double_exact_twenty_digits) {
  const std::string input{"12345678901234567890"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 12345678901234567890.0);
}

TEST(to_double_exact_negative_zero_keeps_its_sign) {
  const std::string input{"-0.0"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 0.0);
  EXPECT_TRUE(std::signbit(result.value()));
}

TEST(to_double_exact_leading_zeros_before_a_fraction) {
  const std::string input{"000.5"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 0.5);
}

// A fraction that opens with its point is outside the grammar recognised for
// the quick route, and still has to come back with a value
TEST(to_double_fraction_without_leading_digits) {
  const std::string input{".5"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 0.5);
}

TEST(to_double_trailing_decimal_point) {
  const std::string input{"1."};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 1.0);
}

TEST(to_double_negative_fraction_without_leading_digits) {
  const std::string input{"-.5"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), -0.5);
}

TEST(to_double_exponent_without_digits) {
  const std::string input{"1e"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_exponent_with_only_a_sign) {
  const std::string input{"1e+"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_two_decimal_points) {
  const std::string input{"1.2.3"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_int64_t_positive) {
  const std::string input{"123456"};
  const auto result{sourcemeta::core::to_int64_t(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 123456);
}

TEST(to_int64_t_negative) {
  const std::string input{"-987654"};
  const auto result{sourcemeta::core::to_int64_t(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), -987654);
}

TEST(to_int64_t_zero) {
  const std::string input{"0"};
  const auto result{sourcemeta::core::to_int64_t(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 0);
}

TEST(to_int64_t_max_value) {
  const std::string input{"9223372036854775807"};
  const auto result{sourcemeta::core::to_int64_t(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 9223372036854775807LL);
}

TEST(to_int64_t_min_value) {
  const std::string input{"-9223372036854775808"};
  const auto result{sourcemeta::core::to_int64_t(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), -9223372036854775807LL - 1);
}

TEST(to_int64_t_large_positive) {
  const std::string input{"1000000000000"};
  const auto result{sourcemeta::core::to_int64_t(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 1000000000000LL);
}

TEST(to_int64_t_large_negative) {
  const std::string input{"-1000000000000"};
  const auto result{sourcemeta::core::to_int64_t(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), -1000000000000LL);
}

TEST(to_int64_t_invalid_empty_string) {
  const std::string input{""};
  const auto result{sourcemeta::core::to_int64_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_int64_t_invalid_non_numeric) {
  const std::string input{"not_a_number"};
  const auto result{sourcemeta::core::to_int64_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_int64_t_invalid_letters) {
  const std::string input{"abc123"};
  const auto result{sourcemeta::core::to_int64_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_int64_t_out_of_range_too_large) {
  const std::string input{"9223372036854775808"};
  const auto result{sourcemeta::core::to_int64_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_int64_t_out_of_range_too_small) {
  const std::string input{"-9223372036854775809"};
  const auto result{sourcemeta::core::to_int64_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_int64_t_out_of_range_way_too_large) {
  const std::string input{"99999999999999999999"};
  const auto result{sourcemeta::core::to_int64_t(input)};
  EXPECT_FALSE(result.has_value());
}

// Nineteen digits always fit the accumulator that gathers them, but not always
// the signed range they end up in, so the bound still has to be checked
TEST(to_int64_t_nineteen_digits_above_the_signed_range) {
  const std::string input{"9999999999999999999"};
  const auto result{sourcemeta::core::to_int64_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_int64_t_leading_zeros) {
  const std::string input{"007"};
  const auto result{sourcemeta::core::to_int64_t(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 7);
}

TEST(to_int64_t_negative_zero) {
  const std::string input{"-0"};
  const auto result{sourcemeta::core::to_int64_t(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 0);
}

TEST(to_int64_t_invalid_leading_plus) {
  const std::string input{"+7"};
  const auto result{sourcemeta::core::to_int64_t(input)};
  EXPECT_FALSE(result.has_value());
}

// A view that was never given anything carries no pointer at all, which the
// conversion has to answer for rather than reading from nowhere
TEST(to_double_view_over_nothing) {
  const std::string_view input{};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_int64_t_view_over_nothing) {
  const std::string_view input{};
  const auto result{sourcemeta::core::to_int64_t(input)};
  EXPECT_FALSE(result.has_value());
}

// Longer than the quick route can ever recover, so it is handed on and still
// comes back with the value the general routine finds
TEST(to_double_longer_than_the_quick_route) {
  const std::string input{"1.00000000000000000000000000000000000001"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 1.0);
}

TEST(to_int64_t_invalid_trailing_junk) {
  const std::string input{"123abc"};
  const auto result{sourcemeta::core::to_int64_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_int64_t_invalid_trailing_whitespace) {
  const std::string input{"42 "};
  const auto result{sourcemeta::core::to_int64_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_int64_t_base16_lowercase) {
  const std::string input{"ff"};
  const auto result{sourcemeta::core::to_int64_t(input, 16)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 255);
}

TEST(to_int64_t_base16_uppercase) {
  const std::string input{"FF"};
  const auto result{sourcemeta::core::to_int64_t(input, 16)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 255);
}

TEST(to_int64_t_base16_zero) {
  const std::string input{"0"};
  const auto result{sourcemeta::core::to_int64_t(input, 16)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 0);
}

TEST(to_int64_t_base16_large) {
  const std::string input{"7FFFFFFFFFFFFFFF"};
  const auto result{sourcemeta::core::to_int64_t(input, 16)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 9223372036854775807LL);
}

TEST(to_int64_t_base16_invalid) {
  const std::string input{"xyz"};
  const auto result{sourcemeta::core::to_int64_t(input, 16)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_int64_t_base16_out_of_range) {
  const std::string input{"FFFFFFFFFFFFFFFFFFFFFFFF"};
  const auto result{sourcemeta::core::to_int64_t(input, 16)};
  EXPECT_FALSE(result.has_value());
}

// A base outside the range the general reading takes is turned away before it
// reaches the call, since the reading it would make there is undefined
TEST(to_int64_t_base_below_the_smallest) {
  const std::string input{"10"};
  EXPECT_FALSE(sourcemeta::core::to_int64_t(input, 1).has_value());
  EXPECT_FALSE(sourcemeta::core::to_int64_t(input, 0).has_value());
  EXPECT_FALSE(sourcemeta::core::to_int64_t(input, -16).has_value());
}

TEST(to_int64_t_base_above_the_largest) {
  const std::string input{"10"};
  EXPECT_FALSE(sourcemeta::core::to_int64_t(input, 37).has_value());
  EXPECT_FALSE(sourcemeta::core::to_int64_t(input, 100).has_value());
}

// A lone zero digit is the one reading the conversion underneath would still
// answer at a base below the smallest it takes, so it is the input that tells
// the check above apart from no check at all
TEST(to_int64_t_base1_zero_invalid) {
  const std::string input{"0"};
  EXPECT_FALSE(sourcemeta::core::to_int64_t(input, 1).has_value());
}

TEST(to_int64_t_base2_negative) {
  const std::string input{"-101"};
  const auto result{sourcemeta::core::to_int64_t(input, 2)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), -5);
}

TEST(to_int64_t_base36_mixed_case) {
  const std::string input{"zZ"};
  const auto result{sourcemeta::core::to_int64_t(input, 36)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 1295);
}

TEST(to_int64_t_base8_simple) {
  const std::string input{"77"};
  const auto result{sourcemeta::core::to_int64_t(input, 8)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 63);
}

TEST(to_int64_t_base8_zero) {
  const std::string input{"0"};
  const auto result{sourcemeta::core::to_int64_t(input, 8)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 0);
}

TEST(to_int64_t_base8_large) {
  const std::string input{"777777777777777777777"};
  const auto result{sourcemeta::core::to_int64_t(input, 8)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 9223372036854775807LL);
}

TEST(to_int64_t_base8_invalid_digit) {
  const std::string input{"89"};
  const auto result{sourcemeta::core::to_int64_t(input, 8)};
  EXPECT_FALSE(result.has_value());
}

// A digit that is valid for the base followed by one that is not must be
// rejected outright, rather than resolving to the prefix that did parse
TEST(to_int64_t_base8_trailing_invalid_digit) {
  const std::string input{"18"};
  const auto result{sourcemeta::core::to_int64_t(input, 8)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_int64_t_base16_trailing_invalid_digit) {
  const std::string input{"1g"};
  const auto result{sourcemeta::core::to_int64_t(input, 16)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_int64_t_base10_trailing_letters) {
  const std::string input{"123abc"};
  const auto result{sourcemeta::core::to_int64_t(input, 10)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_int64_t_trailing_letters) {
  const std::string input{"123abc"};
  const auto result{sourcemeta::core::to_int64_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_int64_t_trailing_whitespace) {
  const std::string input{"123 "};
  const auto result{sourcemeta::core::to_int64_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_int64_t_base8_out_of_range) {
  const std::string input{"7777777777777777777777777"};
  const auto result{sourcemeta::core::to_int64_t(input, 8)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_int64_t_base10_explicit) {
  const std::string input{"12345"};
  const auto result{sourcemeta::core::to_int64_t(input, 10)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 12345);
}

TEST(to_int64_t_base16_mixed_case) {
  const std::string input{"aB3f"};
  const auto result{sourcemeta::core::to_int64_t(input, 16)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 0xAB3F);
}

TEST(to_int64_t_base16_empty) {
  const std::string input{""};
  const auto result{sourcemeta::core::to_int64_t(input, 16)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_int64_t_base8_empty) {
  const std::string input{""};
  const auto result{sourcemeta::core::to_int64_t(input, 8)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint64_t_zero) {
  const std::string input{"0"};
  const auto result{sourcemeta::core::to_uint64_t(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 0);
}

TEST(to_uint64_t_positive) {
  const std::string input{"42"};
  const auto result{sourcemeta::core::to_uint64_t(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 42);
}

TEST(to_uint64_t_large_positive) {
  const std::string input{"1000000000000"};
  const auto result{sourcemeta::core::to_uint64_t(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 1000000000000ULL);
}

TEST(to_uint64_t_max_value) {
  const std::string input{"18446744073709551615"};
  const auto result{sourcemeta::core::to_uint64_t(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 18446744073709551615ULL);
}

TEST(to_uint64_t_out_of_range_too_large) {
  const std::string input{"18446744073709551616"};
  const auto result{sourcemeta::core::to_uint64_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint64_t_out_of_range_way_too_large) {
  const std::string input{"99999999999999999999999"};
  const auto result{sourcemeta::core::to_uint64_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint64_t_invalid_empty_string) {
  const std::string input{""};
  const auto result{sourcemeta::core::to_uint64_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint64_t_invalid_non_numeric) {
  const std::string input{"not_a_number"};
  const auto result{sourcemeta::core::to_uint64_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint64_t_invalid_letters) {
  const std::string input{"abc123"};
  const auto result{sourcemeta::core::to_uint64_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint64_t_invalid_trailing_junk) {
  const std::string input{"42abc"};
  const auto result{sourcemeta::core::to_uint64_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint64_t_invalid_negative) {
  const std::string input{"-1"};
  const auto result{sourcemeta::core::to_uint64_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint64_t_invalid_leading_plus) {
  const std::string input{"+1"};
  const auto result{sourcemeta::core::to_uint64_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint64_t_leading_zero) {
  const std::string input{"050"};
  const auto result{sourcemeta::core::to_uint64_t(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 50);
}

TEST(to_uint64_t_all_zeros) {
  const std::string input{"00"};
  const auto result{sourcemeta::core::to_uint64_t(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 0);
}

TEST(to_uint64_t_invalid_leading_whitespace) {
  const std::string input{"  42"};
  const auto result{sourcemeta::core::to_uint64_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint64_t_invalid_trailing_whitespace) {
  const std::string input{"42 "};
  const auto result{sourcemeta::core::to_uint64_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_string_view_input) {
  const std::string_view input{"3.14"};
  const auto result{sourcemeta::core::to_double(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_DOUBLE_EQ(result.value(), 3.14);
}

TEST(to_double_string_view_substring_no_terminator) {
  const std::string_view input{"42abc"};
  const auto result{sourcemeta::core::to_double(input.substr(0, 2))};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 42.0);
}

TEST(to_int64_t_string_view_input) {
  const std::string_view input{"-123"};
  const auto result{sourcemeta::core::to_int64_t(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), -123);
}

TEST(to_int64_t_string_view_substring_no_terminator) {
  const std::string_view input{"123abc"};
  const auto result{sourcemeta::core::to_int64_t(input.substr(0, 3))};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 123);
}

TEST(to_int64_t_base16_string_view_input) {
  const std::string_view input{"deadbeef"};
  const auto result{sourcemeta::core::to_int64_t(input, 16)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 0xDEADBEEF);
}

TEST(to_int64_t_base16_string_view_substring_no_terminator) {
  const std::string_view input{"ABCDxyz"};
  const auto result{sourcemeta::core::to_int64_t(input.substr(0, 4), 16)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 0xABCD);
}

TEST(to_uint64_t_string_view_input) {
  const std::string_view input{"42"};
  const auto result{sourcemeta::core::to_uint64_t(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 42);
}

TEST(to_uint64_t_string_view_substring_no_terminator) {
  const std::string_view input{"99xyz"};
  const auto result{sourcemeta::core::to_uint64_t(input.substr(0, 2))};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 99);
}

TEST(to_uint32_t_zero) {
  const std::string input{"0"};
  const auto result{sourcemeta::core::to_uint32_t(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 0);
}

TEST(to_uint32_t_positive) {
  const std::string input{"42"};
  const auto result{sourcemeta::core::to_uint32_t(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 42);
}

TEST(to_uint32_t_max_value) {
  const std::string input{"4294967295"};
  const auto result{sourcemeta::core::to_uint32_t(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 4294967295U);
}

TEST(to_uint32_t_out_of_range_too_large) {
  const std::string input{"4294967296"};
  const auto result{sourcemeta::core::to_uint32_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint32_t_out_of_range_way_too_large) {
  const std::string input{"99999999999"};
  const auto result{sourcemeta::core::to_uint32_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint32_t_invalid_empty_string) {
  const std::string input{""};
  const auto result{sourcemeta::core::to_uint32_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint32_t_invalid_non_numeric) {
  const std::string input{"not_a_number"};
  const auto result{sourcemeta::core::to_uint32_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint32_t_invalid_trailing_junk) {
  const std::string input{"42abc"};
  const auto result{sourcemeta::core::to_uint32_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint32_t_invalid_negative) {
  const std::string input{"-1"};
  const auto result{sourcemeta::core::to_uint32_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint32_t_invalid_leading_plus) {
  const std::string input{"+1"};
  const auto result{sourcemeta::core::to_uint32_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint32_t_invalid_leading_whitespace) {
  const std::string input{" 42"};
  const auto result{sourcemeta::core::to_uint32_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint32_t_invalid_trailing_whitespace) {
  const std::string input{"42 "};
  const auto result{sourcemeta::core::to_uint32_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint32_t_string_view_input) {
  const std::string_view input{"42"};
  const auto result{sourcemeta::core::to_uint32_t(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 42U);
}

TEST(to_uint32_t_string_view_substring_no_terminator) {
  const std::string_view input{"99xyz"};
  const auto result{sourcemeta::core::to_uint32_t(input.substr(0, 2))};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 99U);
}

TEST(to_uint32_t_base16_lowercase) {
  const std::string input{"ff"};
  const auto result{sourcemeta::core::to_uint32_t(input, 16)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 255U);
}

TEST(to_uint32_t_base16_uppercase) {
  const std::string input{"FF"};
  const auto result{sourcemeta::core::to_uint32_t(input, 16)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 255U);
}

TEST(to_uint32_t_base16_max) {
  const std::string input{"FFFFFFFF"};
  const auto result{sourcemeta::core::to_uint32_t(input, 16)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 4294967295U);
}

TEST(to_uint32_t_base16_out_of_range) {
  const std::string input{"100000000"};
  const auto result{sourcemeta::core::to_uint32_t(input, 16)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint32_t_base_below_the_smallest) {
  const std::string input{"10"};
  EXPECT_FALSE(sourcemeta::core::to_uint32_t(input, 1).has_value());
  EXPECT_FALSE(sourcemeta::core::to_uint32_t(input, 0).has_value());
  EXPECT_FALSE(sourcemeta::core::to_uint32_t(input, -16).has_value());
}

TEST(to_uint32_t_base_above_the_largest) {
  const std::string input{"10"};
  EXPECT_FALSE(sourcemeta::core::to_uint32_t(input, 37).has_value());
  EXPECT_FALSE(sourcemeta::core::to_uint32_t(input, 100).has_value());
}

TEST(to_uint32_t_base1_zero_invalid) {
  const std::string input{"0"};
  EXPECT_FALSE(sourcemeta::core::to_uint32_t(input, 1).has_value());
}

TEST(to_uint32_t_base2_simple) {
  const std::string input{"101"};
  const auto result{sourcemeta::core::to_uint32_t(input, 2)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 5U);
}

TEST(to_uint32_t_base36_mixed_case) {
  const std::string input{"zZ"};
  const auto result{sourcemeta::core::to_uint32_t(input, 36)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 1295U);
}

TEST(to_uint32_t_base8_simple) {
  const std::string input{"77"};
  const auto result{sourcemeta::core::to_uint32_t(input, 8)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 63U);
}

TEST(to_uint32_t_base8_invalid_digit) {
  const std::string input{"89"};
  const auto result{sourcemeta::core::to_uint32_t(input, 8)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint32_t_base16_empty) {
  const std::string input{""};
  const auto result{sourcemeta::core::to_uint32_t(input, 16)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint32_t_base16_string_view_substring_no_terminator) {
  const std::string_view input{"ABCDxyz"};
  const auto result{sourcemeta::core::to_uint32_t(input.substr(0, 4), 16)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 0xABCDU);
}

TEST(to_uint32_t_base16_invalid_negative) {
  const std::string input{"-1"};
  const auto result{sourcemeta::core::to_uint32_t(input, 16)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint16_t_zero) {
  const std::string input{"0"};
  const auto result{sourcemeta::core::to_uint16_t(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 0);
}

TEST(to_uint16_t_positive) {
  const std::string input{"42"};
  const auto result{sourcemeta::core::to_uint16_t(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 42);
}

TEST(to_uint16_t_max_value) {
  const std::string input{"65535"};
  const auto result{sourcemeta::core::to_uint16_t(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 65535);
}

TEST(to_uint16_t_out_of_range_too_large) {
  const std::string input{"65536"};
  const auto result{sourcemeta::core::to_uint16_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint16_t_out_of_range_way_too_large) {
  const std::string input{"99999999999"};
  const auto result{sourcemeta::core::to_uint16_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint16_t_invalid_empty_string) {
  const std::string input{""};
  const auto result{sourcemeta::core::to_uint16_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint16_t_invalid_non_numeric) {
  const std::string input{"not_a_number"};
  const auto result{sourcemeta::core::to_uint16_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint16_t_invalid_trailing_junk) {
  const std::string input{"42abc"};
  const auto result{sourcemeta::core::to_uint16_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint16_t_invalid_negative) {
  const std::string input{"-1"};
  const auto result{sourcemeta::core::to_uint16_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint16_t_invalid_leading_plus) {
  const std::string input{"+1"};
  const auto result{sourcemeta::core::to_uint16_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint16_t_invalid_leading_whitespace) {
  const std::string input{" 42"};
  const auto result{sourcemeta::core::to_uint16_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint16_t_invalid_trailing_whitespace) {
  const std::string input{"42 "};
  const auto result{sourcemeta::core::to_uint16_t(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_uint16_t_string_view_input) {
  const std::string_view input{"42"};
  const auto result{sourcemeta::core::to_uint16_t(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 42);
}

TEST(to_uint16_t_string_view_substring_no_terminator) {
  const std::string_view input{"99xyz"};
  const auto result{sourcemeta::core::to_uint16_t(input.substr(0, 2))};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 99);
}

TEST(to_double_exact_binary_fraction) {
  const std::string input{"0.5"};
  const auto result{sourcemeta::core::to_double_exact(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 0.5);
}

TEST(to_double_exact_negative_binary_fraction) {
  const std::string input{"-4.25"};
  const auto result{sourcemeta::core::to_double_exact(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), -4.25);
}

TEST(to_double_exact_integral_with_fraction_zero) {
  const std::string input{"1.0"};
  const auto result{sourcemeta::core::to_double_exact(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 1.0);
}

TEST(to_double_exact_trailing_fraction_zeros) {
  const std::string input{"1.500"};
  const auto result{sourcemeta::core::to_double_exact(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 1.5);
}

TEST(to_double_exact_smallest_fraction_within_the_significand) {
  const std::string input{"0.00048828125"};
  const auto result{sourcemeta::core::to_double_exact(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 0.00048828125);
}

TEST(to_double_exact_integer) {
  const std::string input{"42"};
  const auto result{sourcemeta::core::to_double_exact(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 42.0);
}

TEST(to_double_exact_zero) {
  const std::string input{"0.0"};
  const auto result{sourcemeta::core::to_double_exact(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 0.0);
  EXPECT_FALSE(std::signbit(result.value()));
}

TEST(to_double_exact_negative_zero) {
  const std::string input{"-0.0"};
  const auto result{sourcemeta::core::to_double_exact(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 0.0);
  EXPECT_TRUE(std::signbit(result.value()));
}

TEST(to_double_exact_one_tenth) {
  const std::string input{"0.1"};
  const auto result{sourcemeta::core::to_double_exact(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_exact_two_tenths) {
  const std::string input{"0.2"};
  const auto result{sourcemeta::core::to_double_exact(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_exact_pi_to_two_places) {
  const std::string input{"3.14"};
  const auto result{sourcemeta::core::to_double_exact(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_exact_pi_to_two_places_with_trailing_zeros) {
  const std::string input{"3.1400000000000000"};
  const auto result{sourcemeta::core::to_double_exact(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_exact_past_the_significand) {
  const std::string input{"9007199254740993"};
  const auto result{sourcemeta::core::to_double_exact(input)};
  EXPECT_FALSE(result.has_value());
}

// A spelling longer than the exact reading accounts for is refused on its
// length alone, however plainly the value it names is one a double holds
TEST(to_double_exact_past_the_longest_spelling) {
  const std::string input{"0.500000000000000000000000"};
  const auto result{sourcemeta::core::to_double_exact(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_exact_power_of_two_past_the_significand) {
  const std::string input{"1152921504606846976"};
  const auto result{sourcemeta::core::to_double_exact(input)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 1152921504606846976.0);
}

TEST(to_double_exact_exponent_is_not_fixed_point) {
  const std::string input{"5e-1"};
  const auto result{sourcemeta::core::to_double_exact(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_exact_wider_than_the_accumulator) {
  const std::string input{"0.50000000000000000000"};
  const auto result{sourcemeta::core::to_double_exact(input)};
  EXPECT_FALSE(result.has_value());
}

// A run of digits standing before the point is accounted for the same way as
// one standing after it, however plainly the value it names is one a double
// holds exactly
TEST(to_double_exact_integer_wider_than_the_accumulator) {
  const std::string input{"10000000000000000000"};
  const auto result{sourcemeta::core::to_double_exact(input)};
  EXPECT_FALSE(result.has_value());
}

// The length is the length of the spelling rather than of the digits that
// carry the value, so padding counts towards it
TEST(to_double_exact_padded_past_the_longest_spelling) {
  const std::string input{std::string(28, '0') + ".5"};
  const auto result{sourcemeta::core::to_double_exact(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_exact_empty) {
  const std::string input{""};
  const auto result{sourcemeta::core::to_double_exact(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_exact_not_a_number) {
  const std::string input{"hello"};
  const auto result{sourcemeta::core::to_double_exact(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_exact_trailing_dot) {
  const std::string input{"1."};
  const auto result{sourcemeta::core::to_double_exact(input)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_double_exact_leading_plus) {
  const std::string input{"+1.5"};
  const auto result{sourcemeta::core::to_double_exact(input)};
  EXPECT_FALSE(result.has_value());
}

// The accepted alphabet carries both spellings of the exponent marker
TEST(to_double_uppercase_exponent_marker) {
  const auto result{sourcemeta::core::to_double("1E5")};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 100000.0);
}

// An exponent marker names at least one digit, and the alphabet the reader
// accepts upfront admits characters that are not digits on either side of the
// digit range
TEST(to_double_rejects_an_exponent_followed_by_a_point) {
  EXPECT_FALSE(sourcemeta::core::to_double("1e.").has_value());
}

TEST(to_double_rejects_an_exponent_followed_by_another_marker) {
  EXPECT_FALSE(sourcemeta::core::to_double("1ee").has_value());
}

TEST(to_double_rejects_a_character_outside_the_alphabet) {
  EXPECT_FALSE(sourcemeta::core::to_double("0x1f").has_value());
}

// Scaling a significand is a single rounded operation that obeys the
// environment, so the shortcut stands in for the general conversion only while
// the environment asks for the rounding that conversion gives. A number that
// needs scaling is still read to nearest under another mode, by the general
// conversion rather than the shortcut, and the value it names is one the
// scaling would have rounded the other way
TEST(to_double_scaled_value_under_a_directed_rounding_mode) {
  const auto previous{std::fegetround()};
  std::fesetround(FE_DOWNWARD);
  const auto result{sourcemeta::core::to_double("1.1e-1")};
  const auto rounding{std::fegetround()};
  std::fesetround(previous);
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 0.11);
  EXPECT_EQ(rounding, FE_DOWNWARD);
}

// The environment the caller chose outlives a reading that comes to nothing
TEST(to_double_rejects_text_under_a_directed_rounding_mode) {
  const auto previous{std::fegetround()};
  std::fesetround(FE_DOWNWARD);
  const auto result{sourcemeta::core::to_double("abc")};
  const auto rounding{std::fegetround()};
  std::fesetround(previous);
  EXPECT_FALSE(result.has_value());
  EXPECT_EQ(rounding, FE_DOWNWARD);
}

// A zero is held exactly and needs no scaling, so it is read without being
// rounded at all, and the sign it was written with is the sign it comes back
// with however the environment rounds
TEST(to_double_zero_keeps_its_sign_under_a_directed_rounding_mode) {
  const auto previous{std::fegetround()};
  std::fesetround(FE_DOWNWARD);
  const auto positive{sourcemeta::core::to_double("0")};
  const auto negative{sourcemeta::core::to_double("-0")};
  const auto rounding{std::fegetround()};
  std::fesetround(previous);
  EXPECT_TRUE(positive.has_value());
  EXPECT_TRUE(negative.has_value());
  EXPECT_EQ(positive.value(), 0.0);
  EXPECT_EQ(negative.value(), 0.0);
  EXPECT_FALSE(std::signbit(positive.value()));
  EXPECT_TRUE(std::signbit(negative.value()));
  EXPECT_EQ(rounding, FE_DOWNWARD);
}

// A fraction names digits, so a character below the digit range ends it
TEST(to_double_exact_rejects_a_fraction_followed_by_a_sign) {
  EXPECT_FALSE(sourcemeta::core::to_double_exact("1.-").has_value());
}

// An integer reader takes the whole of its input and nothing less
TEST(to_int64_t_rejects_a_value_it_cannot_read) {
  EXPECT_FALSE(sourcemeta::core::to_int64_t("abc").has_value());
}

TEST(to_int64_t_rejects_trailing_characters) {
  EXPECT_FALSE(sourcemeta::core::to_int64_t("12.5").has_value());
}

TEST(to_uint32_t_with_a_radix_rejects_trailing_characters) {
  EXPECT_FALSE(sourcemeta::core::to_uint32_t("12z", 16).has_value());
}

// A value beyond the exact range leaves the shortcut and reaches the alphabet
// test, which carries the uppercase exponent marker, and then a conversion
// that has no double to answer with
TEST(to_double_rejects_an_uppercase_exponent_beyond_the_range) {
  EXPECT_FALSE(sourcemeta::core::to_double("1E400").has_value());
}

// A fraction names digits, so a character above the digit range ends it
TEST(to_double_exact_rejects_a_fraction_followed_by_a_letter) {
  EXPECT_FALSE(sourcemeta::core::to_double_exact("1.x").has_value());
}

// A run longer than the narrow route could ever hold is handed to the general
// conversion, which reads the whole of it
TEST(to_int64_t_reads_a_padded_value_too_long_for_the_narrow_route) {
  const auto result{sourcemeta::core::to_int64_t("-00000000000000000042")};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), -42);
}
