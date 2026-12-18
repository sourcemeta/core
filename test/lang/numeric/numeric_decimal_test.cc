#include <sourcemeta/core/numeric.h>
#include <sourcemeta/core/test.h>

#include <cfenv>   // std::fegetround, std::fesetround, FE_DOWNWARD, FE_UPWARD
#include <cmath>   // std::isnan, std::isinf, std::nextafter
#include <cstdint> // std::uint*_t, std::int*_t
#include <limits>  // std::numeric_limits
#include <locale>  // std::locale, std::numpunct
#include <string>  // std::string
#include <string_view> // std::string_view
#include <thread>      // std::thread
#include <vector>      // std::vector

namespace {

// Holds the rounding mode a conversion reads for as long as it lives, and puts
// back the one it replaced however the scope ends
class ScopedRoundingMode {
public:
  explicit ScopedRoundingMode(const int mode) : previous_{std::fegetround()} {
    std::fesetround(mode);
  }

  ~ScopedRoundingMode() {
    std::fesetround(this->previous_);
  }

  ScopedRoundingMode(const ScopedRoundingMode &) = delete;
  ScopedRoundingMode(ScopedRoundingMode &&) = delete;
  auto operator=(const ScopedRoundingMode &) -> ScopedRoundingMode & = delete;
  auto operator=(ScopedRoundingMode &&) -> ScopedRoundingMode & = delete;

private:
  const int previous_;
};

// A locale that names the comma as its decimal separator, which the standard
// ones of several languages do
class CommaDecimalPoint : public std::numpunct<char> {
protected:
  [[nodiscard]] auto do_decimal_point() const -> char override {
    return ',';
  }
};

// Holds the global locale to one that separates decimals with a comma for as
// long as it lives, and puts back the one it replaced however the scope ends
class ScopedCommaLocale {
public:
  ScopedCommaLocale()
      : previous_{std::locale::global(
            std::locale{std::locale::classic(), new CommaDecimalPoint})} {
  }

  ~ScopedCommaLocale() {
    std::locale::global(this->previous_);
  }

  ScopedCommaLocale(const ScopedCommaLocale &) = delete;
  ScopedCommaLocale(ScopedCommaLocale &&) = delete;
  auto operator=(const ScopedCommaLocale &) -> ScopedCommaLocale & = delete;
  auto operator=(ScopedCommaLocale &&) -> ScopedCommaLocale & = delete;

private:
  const std::locale previous_;
};

} // namespace

TEST(add_small_integers) {
  const sourcemeta::core::Decimal left{2};
  const sourcemeta::core::Decimal right{3};
  const sourcemeta::core::Decimal result{5};
  EXPECT_EQ(left + right, result);
}

TEST(add_large_integers) {
  const sourcemeta::core::Decimal left{1000000000};
  const sourcemeta::core::Decimal right{2000000000};
  const sourcemeta::core::Decimal result{3000000000};
  EXPECT_EQ(left + right, result);
}

// Lining two coefficients up scales one of them, and a coefficient that no
// longer fits the compact storage once scaled is carried in the wide one
// instead, whichever side of the sum it came from
TEST(add_where_scaling_the_right_overflows_the_compact_storage) {
  const sourcemeta::core::Decimal left{"900000000000000000"};
  const sourcemeta::core::Decimal right{"0.1"};
  const sourcemeta::core::Decimal result{"900000000000000000.1"};
  EXPECT_EQ(left + right, result);
}

TEST(add_where_scaling_the_left_overflows_the_compact_storage) {
  const sourcemeta::core::Decimal left{"0.1"};
  const sourcemeta::core::Decimal right{"900000000000000000"};
  const sourcemeta::core::Decimal result{"900000000000000000.1"};
  EXPECT_EQ(left + right, result);
}

TEST(add_negative_integers) {
  const sourcemeta::core::Decimal left{-5};
  const sourcemeta::core::Decimal right{-10};
  const sourcemeta::core::Decimal result{-15};
  EXPECT_EQ(left + right, result);
}

TEST(add_mixed_sign_integers) {
  const sourcemeta::core::Decimal left{100};
  const sourcemeta::core::Decimal right{-50};
  const sourcemeta::core::Decimal result{50};
  EXPECT_EQ(left + right, result);
}

TEST(add_decimals) {
  const sourcemeta::core::Decimal left{"1.5"};
  const sourcemeta::core::Decimal right{"2.3"};
  const sourcemeta::core::Decimal result{"3.8"};
  EXPECT_EQ(left + right, result);
}

TEST(add_very_large_numbers) {
  const sourcemeta::core::Decimal left{"999999999999999999999999999999"};
  const sourcemeta::core::Decimal right{"1"};
  const sourcemeta::core::Decimal result{"1000000000000000000000000000000"};
  EXPECT_EQ(left + right, result);
}

TEST(add_high_precision_decimals) {
  const sourcemeta::core::Decimal left{"0.123456789012345"};
  const sourcemeta::core::Decimal right{"0.987654321098765"};
  const sourcemeta::core::Decimal result{"1.111111110111110"};
  EXPECT_EQ(left + right, result);
}

TEST(subtract_small_integers) {
  const sourcemeta::core::Decimal left{10};
  const sourcemeta::core::Decimal right{3};
  const sourcemeta::core::Decimal result{7};
  EXPECT_EQ(left - right, result);
}

TEST(subtract_to_negative) {
  const sourcemeta::core::Decimal left{5};
  const sourcemeta::core::Decimal right{15};
  const sourcemeta::core::Decimal result{-10};
  EXPECT_EQ(left - right, result);
}

TEST(subtract_decimals) {
  const sourcemeta::core::Decimal left{"10.5"};
  const sourcemeta::core::Decimal right{"3.2"};
  const sourcemeta::core::Decimal result{"7.3"};
  EXPECT_EQ(left - right, result);
}

TEST(subtract_negative_numbers) {
  const sourcemeta::core::Decimal left{-5};
  const sourcemeta::core::Decimal right{-3};
  const sourcemeta::core::Decimal result{-2};
  EXPECT_EQ(left - right, result);
}

TEST(multiply_small_integers) {
  const sourcemeta::core::Decimal left{7};
  const sourcemeta::core::Decimal right{8};
  const sourcemeta::core::Decimal result{56};
  EXPECT_EQ(left * right, result);
}

TEST(multiply_by_zero) {
  const sourcemeta::core::Decimal left{12345};
  const sourcemeta::core::Decimal right{0};
  const sourcemeta::core::Decimal result{0};
  EXPECT_EQ(left * right, result);
}

TEST(multiply_negative_numbers) {
  const sourcemeta::core::Decimal left{-5};
  const sourcemeta::core::Decimal right{-4};
  const sourcemeta::core::Decimal result{20};
  EXPECT_EQ(left * right, result);
}

TEST(multiply_mixed_sign) {
  const sourcemeta::core::Decimal left{6};
  const sourcemeta::core::Decimal right{-7};
  const sourcemeta::core::Decimal result{-42};
  EXPECT_EQ(left * right, result);
}

TEST(multiply_decimals) {
  const sourcemeta::core::Decimal left{"2.5"};
  const sourcemeta::core::Decimal right{"4.0"};
  const sourcemeta::core::Decimal result{"10.0"};
  EXPECT_EQ(left * right, result);
}

TEST(multiply_large_numbers) {
  const sourcemeta::core::Decimal left{"123456789"};
  const sourcemeta::core::Decimal right{"987654321"};
  const sourcemeta::core::Decimal result{"121932631112635269"};
  EXPECT_EQ(left * right, result);
}

TEST(divide_exact) {
  const sourcemeta::core::Decimal left{15};
  const sourcemeta::core::Decimal right{3};
  const sourcemeta::core::Decimal result{5};
  EXPECT_EQ(left / right, result);
}

TEST(divide_decimals) {
  const sourcemeta::core::Decimal left{"10.0"};
  const sourcemeta::core::Decimal right{"4.0"};
  const sourcemeta::core::Decimal result{"2.5"};
  EXPECT_EQ(left / right, result);
}

TEST(divide_negative_numbers) {
  const sourcemeta::core::Decimal left{-20};
  const sourcemeta::core::Decimal right{4};
  const sourcemeta::core::Decimal result{-5};
  EXPECT_EQ(left / right, result);
}

TEST(divide_both_negative) {
  const sourcemeta::core::Decimal left{-30};
  const sourcemeta::core::Decimal right{-6};
  const sourcemeta::core::Decimal result{5};
  EXPECT_EQ(left / right, result);
}

TEST(divide_one) {
  const sourcemeta::core::Decimal left{"7.5"};
  const sourcemeta::core::Decimal right{1};
  const sourcemeta::core::Decimal result{"7.5"};
  EXPECT_EQ(left / right, result);
}

TEST(modulo_basic) {
  const sourcemeta::core::Decimal left{17};
  const sourcemeta::core::Decimal right{5};
  const sourcemeta::core::Decimal result{2};
  EXPECT_EQ(left % right, result);
}

TEST(modulo_exact) {
  const sourcemeta::core::Decimal left{20};
  const sourcemeta::core::Decimal right{4};
  const sourcemeta::core::Decimal result{0};
  EXPECT_EQ(left % right, result);
}

TEST(modulo_negative_dividend) {
  const sourcemeta::core::Decimal left{-17};
  const sourcemeta::core::Decimal right{5};
  const sourcemeta::core::Decimal result{-2};
  EXPECT_EQ(left % right, result);
}

TEST(equal_integers) {
  const sourcemeta::core::Decimal left{42};
  const sourcemeta::core::Decimal right{42};
  EXPECT_EQ(left, right);
  EXPECT_FALSE(left != right);
}

TEST(not_equal_integers) {
  const sourcemeta::core::Decimal left{42};
  const sourcemeta::core::Decimal right{43};
  EXPECT_NE(left, right);
  EXPECT_FALSE(left == right);
}

TEST(less_than) {
  const sourcemeta::core::Decimal left{10};
  const sourcemeta::core::Decimal right{20};
  EXPECT_TRUE(left < right);
  EXPECT_FALSE(right < left);
}

TEST(less_than_or_equal) {
  const sourcemeta::core::Decimal left{10};
  const sourcemeta::core::Decimal right{10};
  EXPECT_TRUE(left <= right);
  EXPECT_TRUE(left <= sourcemeta::core::Decimal{11});
}

TEST(greater_than) {
  const sourcemeta::core::Decimal left{50};
  const sourcemeta::core::Decimal right{25};
  EXPECT_TRUE(left > right);
  EXPECT_FALSE(right > left);
}

TEST(greater_than_or_equal) {
  const sourcemeta::core::Decimal left{100};
  const sourcemeta::core::Decimal right{100};
  EXPECT_TRUE(left >= right);
  EXPECT_TRUE(left >= sourcemeta::core::Decimal{99});
}

TEST(compare_decimals) {
  const sourcemeta::core::Decimal left{"1.5"};
  const sourcemeta::core::Decimal right{"1.6"};
  EXPECT_TRUE(left < right);
  EXPECT_TRUE(right > left);
}

TEST(compare_negative_numbers) {
  const sourcemeta::core::Decimal left{-10};
  const sourcemeta::core::Decimal right{-5};
  EXPECT_TRUE(left < right);
  EXPECT_TRUE(right > left);
}

TEST(unary_minus) {
  const sourcemeta::core::Decimal value{42};
  const sourcemeta::core::Decimal result{-42};
  EXPECT_EQ(-value, result);
}

TEST(unary_minus_negative) {
  const sourcemeta::core::Decimal value{-42};
  const sourcemeta::core::Decimal result{42};
  EXPECT_EQ(-value, result);
}

TEST(unary_plus) {
  const sourcemeta::core::Decimal value{42};
  EXPECT_EQ(+value, value);
}

TEST(parse_integer_string) {
  const sourcemeta::core::Decimal value{"12345"};
  const sourcemeta::core::Decimal expected{12345};
  EXPECT_EQ(value, expected);
}

TEST(parse_decimal_string) {
  const sourcemeta::core::Decimal value{"123.456"};
  const std::string str{value.to_scientific_string()};
  EXPECT_EQ(str, "1.23456e+2");
}

TEST(parse_negative_string) {
  const sourcemeta::core::Decimal value{"-987.654"};
  const std::string str{value.to_scientific_string()};
  EXPECT_EQ(str, "-9.87654e+2");
}

TEST(parse_scientific_notation) {
  const sourcemeta::core::Decimal value{"1.23E+10"};
  const sourcemeta::core::Decimal expected{"12300000000"};
  EXPECT_EQ(value, expected);
}

TEST(parse_negative_exponent) {
  const sourcemeta::core::Decimal value{"1.23E-3"};
  const sourcemeta::core::Decimal expected{"0.00123"};
  EXPECT_EQ(value, expected);
}

TEST(parse_zero) {
  const sourcemeta::core::Decimal value{"0"};
  const sourcemeta::core::Decimal expected{0};
  EXPECT_EQ(value, expected);
  EXPECT_TRUE(value.is_zero());
}

TEST(parse_very_small_number) {
  const sourcemeta::core::Decimal value{"0.000000001"};
  const std::string str{value.to_scientific_string()};
  EXPECT_EQ(str, "1e-9");
}

TEST(convert_to_int64) {
  const sourcemeta::core::Decimal value{123456789};
  EXPECT_EQ(value.to_int64(), 123456789);
}

TEST(convert_to_int32) {
  const sourcemeta::core::Decimal value{12345};
  EXPECT_EQ(value.to_int32(), 12345);
}

TEST(convert_to_uint64) {
  const sourcemeta::core::Decimal value{987654321};
  EXPECT_EQ(value.to_uint64(), 987654321ULL);
}

TEST(convert_to_uint32) {
  const sourcemeta::core::Decimal value{54321};
  EXPECT_EQ(value.to_uint32(), 54321U);
}

TEST(convert_negative_to_int64) {
  const sourcemeta::core::Decimal value{-999999};
  EXPECT_EQ(value.to_int64(), -999999);
}

TEST(very_large_integer) {
  const sourcemeta::core::Decimal value{
      "99999999999999999999999999999999999999"};
  const sourcemeta::core::Decimal increment{1};
  const sourcemeta::core::Decimal expected{
      "100000000000000000000000000000000000000"};
  EXPECT_EQ(value + increment, expected);
}

TEST(large_multiplication) {
  const sourcemeta::core::Decimal left{"999999999999999999"};
  const sourcemeta::core::Decimal right{"999999999999999999"};
  const sourcemeta::core::Decimal expected{
      "999999999999999998000000000000000001"};
  EXPECT_EQ(left * right, expected);
}

TEST(high_precision_addition) {
  const sourcemeta::core::Decimal left{"0.1111111111111111111111111111"};
  const sourcemeta::core::Decimal right{"0.2222222222222222222222222222"};
  const sourcemeta::core::Decimal expected{"0.3333333333333333333333333333"};
  EXPECT_EQ(left + right, expected);
}

TEST(preserve_trailing_zeros) {
  const sourcemeta::core::Decimal value{"1.000"};
  const std::string str{value.to_scientific_string()};
  EXPECT_EQ(str, "1.000e+0");
}

TEST(add_zero) {
  const sourcemeta::core::Decimal value{42};
  const sourcemeta::core::Decimal zero{0};
  EXPECT_EQ(value + zero, value);
}

TEST(multiply_by_one) {
  const sourcemeta::core::Decimal value{"12.34"};
  const sourcemeta::core::Decimal one{1};
  EXPECT_EQ(value * one, value);
}

TEST(subtract_self) {
  const sourcemeta::core::Decimal value{123};
  const sourcemeta::core::Decimal zero{0};
  EXPECT_EQ(value - value, zero);
}

TEST(is_zero_predicate) {
  const sourcemeta::core::Decimal zero{0};
  const sourcemeta::core::Decimal nonzero{1};
  EXPECT_TRUE(zero.is_zero());
  EXPECT_FALSE(nonzero.is_zero());
}

TEST(is_integer_predicate) {
  const sourcemeta::core::Decimal integer{42};
  const sourcemeta::core::Decimal decimal{"42.5"};
  EXPECT_TRUE(integer.is_integer());
  EXPECT_FALSE(decimal.is_integer());
}

TEST(is_integer_real_with_zero_positive) {
  const sourcemeta::core::Decimal value{"42.0"};
  EXPECT_FALSE(value.is_integer());
}

TEST(is_integer_real_with_zero_negative) {
  const sourcemeta::core::Decimal value{"-42.0"};
  EXPECT_FALSE(value.is_integer());
}

TEST(is_integer_real_with_zero_zero) {
  const sourcemeta::core::Decimal value{"0.0"};
  EXPECT_FALSE(value.is_integer());
}

TEST(is_integral_integer) {
  const sourcemeta::core::Decimal value{3};
  EXPECT_TRUE(value.is_integral());
}

TEST(is_integral_integer_negative) {
  const sourcemeta::core::Decimal value{-42};
  EXPECT_TRUE(value.is_integral());
}

TEST(is_integral_real_with_zero_positive) {
  const sourcemeta::core::Decimal value{"3.0"};
  EXPECT_TRUE(value.is_integral());
}

TEST(is_integral_real_with_zero_negative) {
  const sourcemeta::core::Decimal value{"-42.0"};
  EXPECT_TRUE(value.is_integral());
}

TEST(is_integral_real_with_zero_zero) {
  const sourcemeta::core::Decimal value{"0.0"};
  EXPECT_TRUE(value.is_integral());
}

TEST(is_integral_non_integral_positive) {
  const sourcemeta::core::Decimal value{"3.1"};
  EXPECT_FALSE(value.is_integral());
}

TEST(is_integral_non_integral_negative) {
  const sourcemeta::core::Decimal value{"-42.5"};
  EXPECT_FALSE(value.is_integral());
}

TEST(is_integral_large_integer) {
  const sourcemeta::core::Decimal value{"999999999999999999999"};
  EXPECT_TRUE(value.is_integral());
}

TEST(is_integral_large_real_with_zero) {
  const sourcemeta::core::Decimal value{"999999999999999999999.0"};
  EXPECT_TRUE(value.is_integral());
}

TEST(is_integral_large_non_integral) {
  const sourcemeta::core::Decimal value{"999999999999999999999.1"};
  EXPECT_FALSE(value.is_integral());
}

TEST(is_finite_predicate) {
  const sourcemeta::core::Decimal value{123};
  EXPECT_TRUE(value.is_finite());
}

TEST(is_real_not_integer) {
  const sourcemeta::core::Decimal positive{3};
  const sourcemeta::core::Decimal negative{-5};
  const sourcemeta::core::Decimal zero{0};
  EXPECT_FALSE(positive.is_real());
  EXPECT_FALSE(negative.is_real());
  EXPECT_FALSE(zero.is_real());
}

TEST(is_real_decimal) {
  const sourcemeta::core::Decimal value1{"3.1"};
  const sourcemeta::core::Decimal value2{"-2.5"};
  EXPECT_TRUE(value1.is_real());
  EXPECT_TRUE(value2.is_real());
}

TEST(is_real_decimal_with_zero_fraction) {
  const sourcemeta::core::Decimal value{"3.0"};
  EXPECT_FALSE(value.is_real());
}

TEST(is_real_special_values) {
  const sourcemeta::core::Decimal nan_value{"NaN"};
  const sourcemeta::core::Decimal inf_value{"Infinity"};
  const sourcemeta::core::Decimal neg_inf_value{"-Infinity"};
  EXPECT_FALSE(nan_value.is_real());
  EXPECT_FALSE(inf_value.is_real());
  EXPECT_FALSE(neg_inf_value.is_real());
}

TEST(is_nan_predicate) {
  const sourcemeta::core::Decimal nan_value{"NaN"};
  const sourcemeta::core::Decimal normal_value{42};
  EXPECT_TRUE(nan_value.is_nan());
  EXPECT_FALSE(normal_value.is_nan());
}

TEST(is_infinite_predicate) {
  const sourcemeta::core::Decimal inf_value{"Infinity"};
  const sourcemeta::core::Decimal normal_value{42};
  EXPECT_TRUE(inf_value.is_infinite());
  EXPECT_FALSE(normal_value.is_infinite());
}

TEST(is_signed_predicate) {
  const sourcemeta::core::Decimal positive{42};
  const sourcemeta::core::Decimal negative{-42};
  const sourcemeta::core::Decimal zero{0};
  const sourcemeta::core::Decimal negative_zero{"-0"};
  EXPECT_FALSE(positive.is_signed());
  EXPECT_TRUE(negative.is_signed());
  EXPECT_FALSE(zero.is_signed());
  EXPECT_TRUE(negative_zero.is_signed());
}

TEST(to_integral_rounds_down) {
  const sourcemeta::core::Decimal value{"42.3"};
  const sourcemeta::core::Decimal expected{42};
  EXPECT_EQ(value.to_integral(), expected);
}

TEST(to_integral_rounds_up) {
  const sourcemeta::core::Decimal value{"42.7"};
  const sourcemeta::core::Decimal expected{43};
  EXPECT_EQ(value.to_integral(), expected);
}

TEST(to_integral_half_even) {
  const sourcemeta::core::Decimal value1{"42.5"};
  const sourcemeta::core::Decimal expected1{42};
  const sourcemeta::core::Decimal value2{"43.5"};
  const sourcemeta::core::Decimal expected2{44};
  EXPECT_EQ(value1.to_integral(), expected1);
  EXPECT_EQ(value2.to_integral(), expected2);
}

TEST(to_integral_already_integer) {
  const sourcemeta::core::Decimal value{100};
  const sourcemeta::core::Decimal expected{100};
  EXPECT_EQ(value.to_integral(), expected);
}

// Rounding up the last nine of a coefficient carries into a digit that was not
// there before, so the result is one digit wider than what it came from
TEST(to_integral_rounds_up_into_an_extra_digit) {
  EXPECT_EQ(sourcemeta::core::Decimal{"9.5"}.to_integral(),
            sourcemeta::core::Decimal{10});
  EXPECT_EQ(sourcemeta::core::Decimal{"9.9"}.to_integral(),
            sourcemeta::core::Decimal{10});
  EXPECT_EQ(sourcemeta::core::Decimal{"99.9"}.to_integral(),
            sourcemeta::core::Decimal{100});
}

TEST(to_integral_below_the_tie_keeps_the_digit_count) {
  EXPECT_EQ(sourcemeta::core::Decimal{"9.4"}.to_integral(),
            sourcemeta::core::Decimal{9});
}

TEST(to_integral_rounds_a_negative_up_into_an_extra_digit) {
  EXPECT_EQ(sourcemeta::core::Decimal{"-9.5"}.to_integral(),
            sourcemeta::core::Decimal{-10});
  EXPECT_EQ(sourcemeta::core::Decimal{"-9.9"}.to_integral(),
            sourcemeta::core::Decimal{-10});
  EXPECT_EQ(sourcemeta::core::Decimal{"-99.9"}.to_integral(),
            sourcemeta::core::Decimal{-100});
}

TEST(factory_nan) {
  const auto nan_value{sourcemeta::core::Decimal::nan()};
  EXPECT_TRUE(nan_value.is_nan());
  EXPECT_FALSE(nan_value.is_finite());
  EXPECT_FALSE(nan_value.is_infinite());
}

TEST(factory_infinity) {
  const auto inf_value{sourcemeta::core::Decimal::infinity()};
  EXPECT_TRUE(inf_value.is_infinite());
  EXPECT_FALSE(inf_value.is_nan());
  EXPECT_FALSE(inf_value.is_finite());
  EXPECT_FALSE(inf_value.is_signed());
}

TEST(factory_negative_infinity) {
  const auto neg_inf{sourcemeta::core::Decimal::negative_infinity()};
  EXPECT_TRUE(neg_inf.is_infinite());
  EXPECT_FALSE(neg_inf.is_nan());
  EXPECT_FALSE(neg_inf.is_finite());
  EXPECT_TRUE(neg_inf.is_signed());
}

TEST(is_float_simple_values) {
  const sourcemeta::core::Decimal value1{3};
  const sourcemeta::core::Decimal value2{"3.14"};
  const sourcemeta::core::Decimal value3{"-2.5"};
  EXPECT_TRUE(value1.is_float());
  EXPECT_FALSE(value2.is_float());
  EXPECT_TRUE(value3.is_float());
}

TEST(is_float_special_values) {
  const auto nan_value{sourcemeta::core::Decimal::nan()};
  const auto inf_value{sourcemeta::core::Decimal::infinity()};
  const auto neg_inf{sourcemeta::core::Decimal::negative_infinity()};
  EXPECT_TRUE(nan_value.is_float());
  EXPECT_TRUE(inf_value.is_float());
  EXPECT_TRUE(neg_inf.is_float());
}

TEST(is_float_high_precision_loss) {
  const sourcemeta::core::Decimal value{"3.141592653589793238462643383279"};
  EXPECT_FALSE(value.is_float());
}

TEST(is_float_large_exponent_in_range) {
  const sourcemeta::core::Decimal value{"1.5e30"};
  EXPECT_FALSE(value.is_float());
}

TEST(is_float_negative_exponent_keeps_a_factor_of_five) {
  const sourcemeta::core::Decimal value{"1.5e-30"};
  EXPECT_FALSE(value.is_float());
}

TEST(is_float_too_large) {
  const sourcemeta::core::Decimal value{"1e100"};
  EXPECT_FALSE(value.is_float());
}

TEST(is_float_too_small) {
  const sourcemeta::core::Decimal value{"1e-100"};
  EXPECT_FALSE(value.is_float());
}

TEST(is_float_near_max_float) {
  const sourcemeta::core::Decimal value{"3.4e38"};
  EXPECT_FALSE(value.is_float());
}

TEST(is_float_exceeds_max_float) {
  const sourcemeta::core::Decimal value{"4e38"};
  EXPECT_FALSE(value.is_float());
}

TEST(is_float_near_min_float) {
  const sourcemeta::core::Decimal value{"1.2e-38"};
  EXPECT_FALSE(value.is_float());
}

TEST(is_float_below_min_float) {
  const sourcemeta::core::Decimal value{"1e-50"};
  EXPECT_FALSE(value.is_float());
}

TEST(is_float_6_significant_digits) {
  const sourcemeta::core::Decimal value{"1.234375"};
  EXPECT_TRUE(value.is_float());
}

TEST(is_float_7_significant_digits_no_loss) {
  const sourcemeta::core::Decimal value{"1.2343750"};
  EXPECT_TRUE(value.is_float());
}

TEST(is_float_many_digits_with_loss) {
  const sourcemeta::core::Decimal value{"1.23456789"};
  EXPECT_FALSE(value.is_float());
}

TEST(is_float_big_integer_in_float_range) {
  const sourcemeta::core::Decimal value{"16777216"};
  EXPECT_TRUE(value.is_float());
}

TEST(is_float_big_integer_exceeds_precision) {
  const sourcemeta::core::Decimal value{"16777217"};
  EXPECT_FALSE(value.is_float());
}

TEST(is_float_small_value_with_exponent) {
  const sourcemeta::core::Decimal value{"1.0e-10"};
  EXPECT_FALSE(value.is_float());
}

TEST(is_float_zero) {
  const sourcemeta::core::Decimal value{"0.0"};
  EXPECT_TRUE(value.is_float());
}

TEST(is_float_negative_zero) {
  const sourcemeta::core::Decimal value{"-0.0"};
  EXPECT_TRUE(value.is_float());
}

TEST(is_double_simple_values) {
  const sourcemeta::core::Decimal value1{3};
  const sourcemeta::core::Decimal value2{"3.14"};
  const sourcemeta::core::Decimal value3{"-2.5"};
  EXPECT_TRUE(value1.is_double());
  EXPECT_FALSE(value2.is_double());
  EXPECT_TRUE(value3.is_double());
}

TEST(is_double_special_values) {
  const auto nan_value{sourcemeta::core::Decimal::nan()};
  const auto inf_value{sourcemeta::core::Decimal::infinity()};
  const auto neg_inf{sourcemeta::core::Decimal::negative_infinity()};
  EXPECT_TRUE(nan_value.is_double());
  EXPECT_TRUE(inf_value.is_double());
  EXPECT_TRUE(neg_inf.is_double());
}

TEST(is_double_high_precision_loss) {
  const sourcemeta::core::Decimal value{
      "3.14159265358979323846264338327950288419716939937510"};
  EXPECT_FALSE(value.is_double());
}

TEST(is_double_large_exponent_in_range) {
  const sourcemeta::core::Decimal value{"1.5e100"};
  EXPECT_FALSE(value.is_double());
}

TEST(is_double_negative_exponent_keeps_a_factor_of_five) {
  const sourcemeta::core::Decimal value{"1.5e-100"};
  EXPECT_FALSE(value.is_double());
}

TEST(is_double_too_large) {
  const sourcemeta::core::Decimal value{"1e500"};
  EXPECT_FALSE(value.is_double());
}

TEST(is_double_too_small) {
  const sourcemeta::core::Decimal value{"1e-500"};
  EXPECT_FALSE(value.is_double());
}

TEST(is_double_near_max_double) {
  const sourcemeta::core::Decimal value{"1.7e308"};
  EXPECT_FALSE(value.is_double());
}

TEST(is_double_exceeds_max_double) {
  const sourcemeta::core::Decimal value{"2e308"};
  EXPECT_FALSE(value.is_double());
}

TEST(is_double_near_min_double) {
  const sourcemeta::core::Decimal value{"2.2e-308"};
  EXPECT_FALSE(value.is_double());
}

TEST(is_double_below_min_double) {
  const sourcemeta::core::Decimal value{"1e-400"};
  EXPECT_FALSE(value.is_double());
}

TEST(is_double_15_significant_digits_keep_a_factor_of_five) {
  const sourcemeta::core::Decimal value{"1.23456789012345"};
  EXPECT_FALSE(value.is_double());
}

TEST(is_double_16_significant_digits_keep_a_factor_of_five) {
  const sourcemeta::core::Decimal value{"1.234567890123456"};
  EXPECT_FALSE(value.is_double());
}

TEST(is_double_many_digits_with_loss) {
  const sourcemeta::core::Decimal value{"1.234567890123456789"};
  EXPECT_FALSE(value.is_double());
}

TEST(is_double_big_integer_in_double_range) {
  const sourcemeta::core::Decimal value{"9007199254740992"};
  EXPECT_TRUE(value.is_double());
}

TEST(is_double_big_integer_exceeds_precision) {
  const sourcemeta::core::Decimal value{"9007199254740993"};
  EXPECT_FALSE(value.is_double());
}

TEST(is_double_small_value_with_exponent) {
  const sourcemeta::core::Decimal value{"1.0e-28"};
  EXPECT_FALSE(value.is_double());
}

TEST(is_double_zero) {
  const sourcemeta::core::Decimal value{"0.0"};
  EXPECT_TRUE(value.is_double());
}

TEST(is_double_negative_zero) {
  const sourcemeta::core::Decimal value{"-0.0"};
  EXPECT_TRUE(value.is_double());
}

TEST(is_double_one_half) {
  const sourcemeta::core::Decimal value{"0.5"};
  EXPECT_TRUE(value.is_double());
}

TEST(is_double_one_quarter) {
  const sourcemeta::core::Decimal value{"0.25"};
  EXPECT_TRUE(value.is_double());
}

TEST(is_double_one_tenth) {
  const sourcemeta::core::Decimal value{"0.1"};
  EXPECT_FALSE(value.is_double());
}

TEST(is_double_largest_exact_power_of_ten) {
  const sourcemeta::core::Decimal value{"1e22"};
  EXPECT_TRUE(value.is_double());
}

TEST(is_double_first_inexact_power_of_ten) {
  const sourcemeta::core::Decimal value{"1e23"};
  EXPECT_FALSE(value.is_double());
}

TEST(is_float_largest_exact_power_of_ten) {
  const sourcemeta::core::Decimal value{"1e10"};
  EXPECT_TRUE(value.is_float());
}

TEST(is_float_first_inexact_power_of_ten) {
  const sourcemeta::core::Decimal value{"1e11"};
  EXPECT_FALSE(value.is_float());
}

TEST(is_double_power_of_two_past_the_significand) {
  const sourcemeta::core::Decimal value{
      "1606938044258990275541962092341162602522202993782792835301376"};
  EXPECT_TRUE(value.is_double());
}

TEST(is_double_exact_expansion_of_a_double) {
  const auto value{sourcemeta::core::Decimal::exact_from(3.2)};
  EXPECT_TRUE(value.is_double());
}

TEST(is_double_shortest_form_of_a_double) {
  const sourcemeta::core::Decimal value{3.2};
  EXPECT_FALSE(value.is_double());
}

TEST(is_double_largest_finite) {
  const auto value{sourcemeta::core::Decimal::exact_from(
      std::numeric_limits<double>::max())};
  EXPECT_TRUE(value.is_double());
}

TEST(is_double_smallest_subnormal) {
  const auto value{sourcemeta::core::Decimal::exact_from(
      std::numeric_limits<double>::denorm_min())};
  EXPECT_TRUE(value.is_double());
}

TEST(is_float_largest_finite) {
  const auto value{sourcemeta::core::Decimal::exact_from(
      static_cast<double>(std::numeric_limits<float>::max()))};
  EXPECT_TRUE(value.is_float());
}

TEST(is_float_smallest_subnormal) {
  const auto value{sourcemeta::core::Decimal::exact_from(
      static_cast<double>(std::numeric_limits<float>::denorm_min()))};
  EXPECT_TRUE(value.is_float());
}

TEST(is_float_subnormal_below_the_float_range) {
  const auto value{sourcemeta::core::Decimal::exact_from(
      std::numeric_limits<double>::denorm_min())};
  EXPECT_FALSE(value.is_float());
}

TEST(is_double_negative_binary_fraction) {
  const sourcemeta::core::Decimal value{"-0.5"};
  EXPECT_TRUE(value.is_double());
}

TEST(is_double_negative_one_tenth) {
  const sourcemeta::core::Decimal value{"-0.1"};
  EXPECT_FALSE(value.is_double());
}

TEST(is_double_widest_odd_significand) {
  const sourcemeta::core::Decimal value{"9007199254740991"};
  EXPECT_TRUE(value.is_double());
}

TEST(is_double_reciprocal_power_of_ten) {
  const sourcemeta::core::Decimal value{"1e-22"};
  EXPECT_FALSE(value.is_double());
}

TEST(is_double_seventeen_digits_that_are_exact) {
  const sourcemeta::core::Decimal value{"1.1920928955078125e-7"};
  EXPECT_TRUE(value.is_double());
}

TEST(is_float_seventeen_digits_that_are_exact) {
  const sourcemeta::core::Decimal value{"1.1920928955078125e-7"};
  EXPECT_TRUE(value.is_float());
}

TEST(is_double_highest_reachable_power_of_two) {
  const sourcemeta::core::Decimal value{
      "8988465674311579538646525953945123668089884894711532863671504057886633"
      "7902750481566354238661203768010560056939935696678829394884407208311246"
      "4237153197370621888839467124327426381511098006230470597265414760425028"
      "84419075341171231440736956555270413618581675255342293149119973622969239"
      "858152417678164812112068608"};
  EXPECT_TRUE(value.is_double());
}

TEST(is_double_one_power_of_two_too_far) {
  const sourcemeta::core::Decimal value{
      "1797693134862315907729305190789024733617976978942306572734300811577326"
      "7580550096313270847732240753602112011387987139335765878976881441662249"
      "2847430639474124377767893424865485276302219601246094119453082952085005"
      "76883815068234246288147391311054082723716335051068458629823994724593847"
      "9716304835356329624224137216"};
  EXPECT_FALSE(value.is_double());
}

TEST(is_double_smallest_normal) {
  const auto value{sourcemeta::core::Decimal::exact_from(
      std::numeric_limits<double>::min())};
  EXPECT_TRUE(value.is_double());
}

TEST(is_double_big_coefficient_with_a_positive_exponent) {
  const sourcemeta::core::Decimal value{
      "1606938044258990275541962092341162602522202993782792835301376e2"};
  EXPECT_TRUE(value.is_double());
}

TEST(is_double_big_coefficient_with_too_large_an_exponent) {
  const sourcemeta::core::Decimal value{
      "1606938044258990275541962092341162602522202993782792835301376e30"};
  EXPECT_FALSE(value.is_double());
}

TEST(is_double_long_odd_coefficient) {
  const sourcemeta::core::Decimal value{
      "10000000000000000000000000000000000000001"};
  EXPECT_FALSE(value.is_double());
}

TEST(is_double_power_of_two_far_past_the_exponent_range) {
  const sourcemeta::core::Decimal value{
      "13582985290493858492773514283592667786034938469317445497485196697278"
      "13092754241848720539208320756059229857826295384738347503872554323492"
      "99711555483428006287218857634994063903317828641441646807307668371605"
      "26223176512798435772129956553355286032203080380775759732320198985094"
      "884004069116123084147875437183658467465148948790552744165376"};
  EXPECT_FALSE(value.is_double());
}

TEST(to_float_simple) {
  const sourcemeta::core::Decimal value{"3.14"};
  EXPECT_FLOAT_EQ(value.to_float(), 3.14f);
}

TEST(to_float_integer) {
  const sourcemeta::core::Decimal value{42};
  EXPECT_FLOAT_EQ(value.to_float(), 42.0f);
}

TEST(to_double_simple) {
  const sourcemeta::core::Decimal value{"3.5"};
  EXPECT_DOUBLE_EQ(value.to_double(), 3.5);
}

TEST(to_double_integer) {
  const sourcemeta::core::Decimal value{42};
  EXPECT_DOUBLE_EQ(value.to_double(), 42.0);
}

TEST(to_float_nan) {
  const auto nan_value{sourcemeta::core::Decimal::nan()};
  const float result{nan_value.to_float()};
  EXPECT_TRUE(std::isnan(result));
}

TEST(to_float_infinity) {
  const auto inf_value{sourcemeta::core::Decimal::infinity()};
  const float result{inf_value.to_float()};
  EXPECT_TRUE(std::isinf(result));
  EXPECT_GT(result, 0.0f);
}

TEST(to_float_negative_infinity) {
  const auto neg_inf{sourcemeta::core::Decimal::negative_infinity()};
  const float result{neg_inf.to_float()};
  EXPECT_TRUE(std::isinf(result));
  EXPECT_LT(result, 0.0f);
}

TEST(to_double_nan) {
  const auto nan_value{sourcemeta::core::Decimal::nan()};
  const double result{nan_value.to_double()};
  EXPECT_TRUE(std::isnan(result));
}

TEST(to_float_signaling_nan) {
  const auto nan_value{sourcemeta::core::Decimal::snan()};
  const float result{nan_value.to_float()};
  EXPECT_TRUE(std::isnan(result));
}

TEST(to_double_signaling_nan) {
  const auto nan_value{sourcemeta::core::Decimal::snan()};
  const double result{nan_value.to_double()};
  EXPECT_TRUE(std::isnan(result));
}

TEST(to_double_infinity) {
  const auto inf_value{sourcemeta::core::Decimal::infinity()};
  const double result{inf_value.to_double()};
  EXPECT_TRUE(std::isinf(result));
  EXPECT_GT(result, 0.0);
}

TEST(to_double_negative_infinity) {
  const auto neg_inf{sourcemeta::core::Decimal::negative_infinity()};
  const double result{neg_inf.to_double()};
  EXPECT_TRUE(std::isinf(result));
  EXPECT_LT(result, 0.0);
}

TEST(to_float_not_exactly_representable_gets_rounded) {
  const sourcemeta::core::Decimal value{"3.2"};
  EXPECT_FALSE(value.is_float());
  const float result{value.to_float()};
  EXPECT_FLOAT_EQ(result, 3.2f);
}

TEST(to_double_not_exactly_representable_gets_rounded) {
  const sourcemeta::core::Decimal value{"3.2"};
  EXPECT_FALSE(value.is_double());
  const double result{value.to_double()};
  EXPECT_DOUBLE_EQ(result, 3.2);
}

TEST(to_float_subnormal_result) {
  const sourcemeta::core::Decimal value{"1e-40"};
  EXPECT_EQ(value.to_float(), 1e-40F);
}

TEST(to_float_negative_subnormal_result) {
  const sourcemeta::core::Decimal value{"-1e-40"};
  EXPECT_EQ(value.to_float(), -1e-40F);
}

TEST(to_float_smallest_subnormal_result) {
  const sourcemeta::core::Decimal value{"1e-45"};
  EXPECT_EQ(value.to_float(), std::numeric_limits<float>::denorm_min());
}

TEST(to_float_exceeds_max_float_throws) {
  const sourcemeta::core::Decimal value{"1e100"};
  EXPECT_FALSE(value.is_float());
  try {
    [[maybe_unused]] const float result = value.to_float();
    FAIL();
  } catch (const sourcemeta::core::NumericOutOfRangeError &error) {
    EXPECT_STREQ(error.what(), "Numeric value is out of range");
  }
}

TEST(to_double_exceeds_max_double_throws) {
  const sourcemeta::core::Decimal value{"1e500"};
  EXPECT_FALSE(value.is_double());
  try {
    [[maybe_unused]] const double result = value.to_double();
    FAIL();
  } catch (const sourcemeta::core::NumericOutOfRangeError &error) {
    EXPECT_STREQ(error.what(), "Numeric value is out of range");
  }
}

TEST(to_float_below_min_float_throws) {
  const sourcemeta::core::Decimal value{"1e-100"};
  EXPECT_FALSE(value.is_float());
  try {
    [[maybe_unused]] const float result = value.to_float();
    FAIL();
  } catch (const sourcemeta::core::NumericOutOfRangeError &error) {
    EXPECT_STREQ(error.what(), "Numeric value is out of range");
  }
}

TEST(to_double_below_min_double_throws) {
  const sourcemeta::core::Decimal value{"1e-500"};
  EXPECT_FALSE(value.is_double());
  try {
    [[maybe_unused]] const double result = value.to_double();
    FAIL();
  } catch (const sourcemeta::core::NumericOutOfRangeError &error) {
    EXPECT_STREQ(error.what(), "Numeric value is out of range");
  }
}

TEST(to_float_high_precision_gets_rounded) {
  const sourcemeta::core::Decimal value{"1.23456789"};
  EXPECT_FALSE(value.is_float());
  const float result{value.to_float()};
  EXPECT_FLOAT_EQ(result, 1.23456789f);
}

TEST(to_double_high_precision_gets_rounded) {
  const sourcemeta::core::Decimal value{"1.234567890123456789"};
  EXPECT_FALSE(value.is_double());
  const double result{value.to_double()};
  EXPECT_DOUBLE_EQ(result, 1.234567890123456789);
}

// A conversion reads to nearest whatever rounding the environment asks for, so
// a negative value lands where it lands under the nearest mode rather than
// away from zero with its magnitude. The environment the caller chose outlives
// the call
TEST(to_float_negative_value_under_upward_rounding) {
  const sourcemeta::core::Decimal value{"-1.0000001"};
  const ScopedRoundingMode rounding{FE_UPWARD};
  const auto result{value.to_float()};
  EXPECT_EQ(result, std::nextafter(-1.0F, -2.0F));
  EXPECT_EQ(std::fegetround(), FE_UPWARD);
}

TEST(to_float_negative_value_under_downward_rounding) {
  const sourcemeta::core::Decimal value{"-1.00000001"};
  const ScopedRoundingMode rounding{FE_DOWNWARD};
  const auto result{value.to_float()};
  EXPECT_EQ(result, -1.0F);
  EXPECT_EQ(std::fegetround(), FE_DOWNWARD);
}

// A value the format cannot hold is out of range under every rounding mode,
// including the ones that answer with the largest value the format holds
// rather than with an infinity
TEST(to_float_exceeds_max_float_under_downward_rounding) {
  const sourcemeta::core::Decimal value{"1e100"};
  const ScopedRoundingMode rounding{FE_DOWNWARD};
  auto out_of_range{false};
  try {
    [[maybe_unused]] const float result = value.to_float();
  } catch (const sourcemeta::core::NumericOutOfRangeError &) {
    out_of_range = true;
  }

  EXPECT_TRUE(out_of_range);
  EXPECT_EQ(std::fegetround(), FE_DOWNWARD);
}

TEST(to_float_negative_exceeds_max_float_under_upward_rounding) {
  const sourcemeta::core::Decimal value{"-1e100"};
  const ScopedRoundingMode rounding{FE_UPWARD};
  auto out_of_range{false};
  try {
    [[maybe_unused]] const float result = value.to_float();
  } catch (const sourcemeta::core::NumericOutOfRangeError &) {
    out_of_range = true;
  }

  EXPECT_TRUE(out_of_range);
  EXPECT_EQ(std::fegetround(), FE_UPWARD);
}

TEST(divisible_by_integer_true) {
  const sourcemeta::core::Decimal dividend{10};
  const sourcemeta::core::Decimal divisor{5};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_integer_false) {
  const sourcemeta::core::Decimal dividend{10};
  const sourcemeta::core::Decimal divisor{3};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

TEST(divisible_by_zero) {
  const sourcemeta::core::Decimal dividend{10};
  const sourcemeta::core::Decimal divisor{0};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

TEST(divisible_by_nan_divisor_with_zero_dividend) {
  const sourcemeta::core::Decimal dividend{0};
  EXPECT_FALSE(dividend.divisible_by(sourcemeta::core::Decimal::nan()));
}

TEST(divisible_by_signaling_nan_divisor_with_zero_dividend) {
  const sourcemeta::core::Decimal dividend{0};
  EXPECT_FALSE(dividend.divisible_by(sourcemeta::core::Decimal::snan()));
}

TEST(divisible_by_infinite_divisor_with_zero_dividend) {
  const sourcemeta::core::Decimal dividend{0};
  EXPECT_FALSE(dividend.divisible_by(sourcemeta::core::Decimal::infinity()));
}

TEST(divisible_by_finite_divisor_with_zero_dividend) {
  const sourcemeta::core::Decimal dividend{0};
  const sourcemeta::core::Decimal divisor{3};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(to_int64_fractional_zeros_beyond_uint128) {
  const sourcemeta::core::Decimal value{"3." + std::string(50, '0')};
  EXPECT_EQ(value.to_int64(), 3);
}

TEST(to_uint64_fractional_zeros_beyond_uint128) {
  const sourcemeta::core::Decimal value{"3." + std::string(50, '0')};
  EXPECT_EQ(value.to_uint64(), 3U);
}

TEST(divide_small_quotient_with_full_digit_divisor) {
  const sourcemeta::core::Decimal dividend{1};
  const sourcemeta::core::Decimal divisor{"100000000000000000000"};
  const auto result{dividend / divisor};
  EXPECT_EQ(result, sourcemeta::core::Decimal{"1e-20"});
}

TEST(divide_full_digit_divisor_matches_exponent_form) {
  const sourcemeta::core::Decimal dividend{1};
  const auto full{dividend /
                  sourcemeta::core::Decimal{"100000000000000000000"}};
  const auto exponential{dividend / sourcemeta::core::Decimal{"1e20"}};
  EXPECT_EQ(full, exponential);
}

TEST(divide_near_minimum_exponent_keeps_representable_quotient) {
  const sourcemeta::core::Decimal dividend{"1e-2147483632"};
  const sourcemeta::core::Decimal divisor{3};
  const auto result{dividend / divisor};
  EXPECT_EQ(result, sourcemeta::core::Decimal{"3333333333333333e-2147483648"});
}

// The exponent of a product is the sum of the two exponents, so a sum past
// what the exponent holds is what a product has to turn away
TEST(multiply_past_the_widest_exponent_overflows_cleanly) {
  const sourcemeta::core::Decimal left{"1e2147483647"};
  const sourcemeta::core::Decimal right{"1e1"};
  try {
    const auto result{left * right};
    FAIL();
  } catch (const sourcemeta::core::NumericOverflowError &error) {
    EXPECT_STREQ(error.what(), "Numeric overflow");
  }
}

// The exponent is weighed before the operand gives up what it held, so an
// operand turned away is the one it was
TEST(multiply_exponent_overflow_leaves_the_operand_alone) {
  const sourcemeta::core::Decimal original{"1e2147483647"};
  sourcemeta::core::Decimal left{original};
  try {
    left *= sourcemeta::core::Decimal{"1e1"};
    FAIL();
  } catch (const sourcemeta::core::NumericOverflowError &) {
    EXPECT_EQ(left, original);
    EXPECT_TRUE(left.same_quantum(original));
    EXPECT_EQ(left.to_string(), original.to_string());
  }
}

// A wide coefficient takes the same route, so the sum is weighed there too
TEST(multiply_past_the_widest_exponent_overflows_with_a_wide_coefficient) {
  const sourcemeta::core::Decimal left{"1" + std::string(79, '0') + "7" +
                                       "e2147483647"};
  try {
    const auto result{left * sourcemeta::core::Decimal{"1e1"}};
    FAIL();
  } catch (const sourcemeta::core::NumericOverflowError &error) {
    EXPECT_STREQ(error.what(), "Numeric overflow");
  }
}

TEST(divide_rounding_overflow_leaves_the_operand_alone) {
  const sourcemeta::core::Decimal original{"10e2147483646"};
  sourcemeta::core::Decimal dividend{original};
  try {
    dividend /= sourcemeta::core::Decimal{"3e-17"};
    FAIL();
  } catch (const sourcemeta::core::NumericOverflowError &) {
    EXPECT_EQ(dividend, original);
    EXPECT_TRUE(dividend.same_quantum(original));
    EXPECT_EQ(dividend.to_string(), original.to_string());
  }
}

TEST(divide_rounding_past_maximum_exponent_overflows_cleanly) {
  const sourcemeta::core::Decimal dividend{"10e2147483646"};
  const sourcemeta::core::Decimal divisor{"3e-17"};
  try {
    const auto result{dividend / divisor};
    FAIL();
  } catch (const sourcemeta::core::NumericOverflowError &error) {
    EXPECT_STREQ(error.what(), "Numeric overflow");
  }
}

TEST(divide_rounding_within_maximum_exponent_succeeds) {
  const sourcemeta::core::Decimal dividend{"1e2147483630"};
  const sourcemeta::core::Decimal divisor{3};
  const auto result{dividend / divisor};
  EXPECT_EQ(result, sourcemeta::core::Decimal{"3333333333333333e2147483614"});
}

TEST(minimum_exponent_round_trips_through_string) {
  const sourcemeta::core::Decimal value{"1e-2147483648"};
  const sourcemeta::core::Decimal roundtrip{value.to_string()};
  EXPECT_EQ(roundtrip, value);
}

TEST(scale_by_above_int32_scale_offset_by_negative_exponent) {
  const sourcemeta::core::Decimal value{"1e-1"};
  const auto result{value.scale_by(sourcemeta::core::Decimal{2147483648LL})};
  const sourcemeta::core::Decimal expected{"1e2147483647"};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.same_quantum(expected));
}

TEST(scale_by_below_int32_scale_offset_by_positive_exponent) {
  const sourcemeta::core::Decimal value{"1e1"};
  const auto result{value.scale_by(sourcemeta::core::Decimal{-2147483649LL})};
  const sourcemeta::core::Decimal expected{"1e-2147483648"};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.same_quantum(expected));
}

TEST(scale_by_above_int32_scale_without_offset_overflows) {
  const sourcemeta::core::Decimal value{"1e1"};
  try {
    const auto result{value.scale_by(sourcemeta::core::Decimal{2147483648LL})};
    FAIL();
  } catch (const sourcemeta::core::NumericOverflowError &error) {
    EXPECT_STREQ(error.what(), "Numeric overflow");
  }
}

TEST(scale_by_maximum_integer_scale_overflows) {
  const sourcemeta::core::Decimal value{"1e1"};
  try {
    const auto result{value.scale_by(
        sourcemeta::core::Decimal{std::numeric_limits<std::int64_t>::max()})};
    FAIL();
  } catch (const sourcemeta::core::NumericOverflowError &error) {
    EXPECT_STREQ(error.what(), "Numeric overflow");
  }
}

TEST(scale_by_minimum_integer_scale_overflows) {
  const sourcemeta::core::Decimal value{"1e-1"};
  try {
    const auto result{value.scale_by(
        sourcemeta::core::Decimal{std::numeric_limits<std::int64_t>::min()})};
    FAIL();
  } catch (const sourcemeta::core::NumericOverflowError &error) {
    EXPECT_STREQ(error.what(), "Numeric overflow");
  }
}

TEST(to_int64_normalizes_trailing_zero_fractional_string) {
  const sourcemeta::core::Decimal value{"3.0"};
  EXPECT_TRUE(value.is_integral());
  EXPECT_TRUE(value.is_int64());
  EXPECT_EQ(value.to_int64(), 3);
}

TEST(to_int64_normalizes_multiple_trailing_zeros_fractional_string) {
  const sourcemeta::core::Decimal value{"30.00"};
  EXPECT_TRUE(value.is_integral());
  EXPECT_TRUE(value.is_int64());
  EXPECT_EQ(value.to_int64(), 30);
}

TEST(to_int64_normalizes_negative_exponent_form_string) {
  const sourcemeta::core::Decimal value{"30e-1"};
  EXPECT_TRUE(value.is_integral());
  EXPECT_TRUE(value.is_int64());
  EXPECT_EQ(value.to_int64(), 3);
}

TEST(to_int64_normalizes_negative_trailing_zero_fractional_string) {
  const sourcemeta::core::Decimal value{"-3.0"};
  EXPECT_TRUE(value.is_integral());
  EXPECT_TRUE(value.is_int64());
  EXPECT_EQ(value.to_int64(), -3);
}

TEST(to_uint64_normalizes_negative_exponent_form_string) {
  const sourcemeta::core::Decimal value{"1000e-2"};
  EXPECT_TRUE(value.is_integral());
  EXPECT_TRUE(value.is_uint64());
  EXPECT_EQ(value.to_uint64(), 10U);
}

TEST(strict_from_double_maximum) {
  const auto value{sourcemeta::core::Decimal::strict_from(
      std::numeric_limits<double>::max())};
  EXPECT_TRUE(value.is_finite());
  EXPECT_FALSE(value.is_zero());
  EXPECT_FALSE(value.is_signed());
}

TEST(strict_from_double_lowest) {
  const auto value{sourcemeta::core::Decimal::strict_from(
      std::numeric_limits<double>::lowest())};
  EXPECT_TRUE(value.is_finite());
  EXPECT_FALSE(value.is_zero());
  EXPECT_TRUE(value.is_signed());
  EXPECT_EQ(value, sourcemeta::core::Decimal{"-1.7976931348623157e+308"});
}

TEST(strict_from_double_denormal_minimum) {
  const auto value{sourcemeta::core::Decimal::strict_from(
      std::numeric_limits<double>::denorm_min())};
  EXPECT_TRUE(value.is_finite());
  EXPECT_FALSE(value.is_zero());
  EXPECT_FALSE(value.is_signed());
  EXPECT_EQ(value, sourcemeta::core::Decimal{"5e-324"});
}

TEST(divisible_by_hundred_digit_coefficient) {
  const sourcemeta::core::Decimal dividend{
      "1234567890123456789012345678901234567890"
      "1234567890123456789012345678901234567890"
      "12345678901234567890"};
  const sourcemeta::core::Decimal divisor{"1234567890"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(modulo_small_dividend_above_a_large_divisor_exponent) {
  const sourcemeta::core::Decimal dividend{"1e1"};
  const sourcemeta::core::Decimal divisor{"10000000000000000"};
  EXPECT_EQ(dividend % divisor, sourcemeta::core::Decimal{10});
}

TEST(modulo_decimal_dividend_by_integer_divisor_aligns_exponent) {
  const sourcemeta::core::Decimal dividend{"3.0"};
  const sourcemeta::core::Decimal divisor{2};
  const sourcemeta::core::Decimal expected{"1.0"};
  const auto result{dividend % divisor};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.same_quantum(expected));
}

TEST(reduce_negative_zero_preserves_sign) {
  const auto reduced{sourcemeta::core::Decimal{"-0.00"}.reduce()};
  EXPECT_TRUE(reduced.is_zero());
  EXPECT_TRUE(reduced.is_signed());
}

TEST(reduce_multi_limb_preserves_value) {
  const sourcemeta::core::Decimal original{"2000000000000000010"};
  const auto reduced{original.reduce()};
  EXPECT_EQ(reduced, original);
  EXPECT_FALSE(reduced.same_quantum(original));
}

TEST(multiply_negative_zero_by_negative_produces_positive_zero) {
  const auto result{sourcemeta::core::Decimal{"-0"} *
                    sourcemeta::core::Decimal{"-1"}};
  EXPECT_TRUE(result.is_zero());
  EXPECT_FALSE(result.is_signed());
}

TEST(multiply_positive_by_negative_zero_produces_negative_zero) {
  const auto result{sourcemeta::core::Decimal{1} *
                    sourcemeta::core::Decimal{"-0"}};
  EXPECT_TRUE(result.is_zero());
  EXPECT_TRUE(result.is_signed());
}

TEST(add_two_limbs_below_the_base_carries_correctly) {
  const sourcemeta::core::Decimal left{"9500000000000000000"};
  const sourcemeta::core::Decimal right{"9500000000000000000"};
  EXPECT_EQ(left + right, sourcemeta::core::Decimal{"19000000000000000000"});
}

TEST(divide_by_a_power_of_ten_is_exact) {
  const sourcemeta::core::Decimal dividend{"1000000000000000501"};
  const sourcemeta::core::Decimal divisor{"1000000000000000000"};
  EXPECT_EQ(dividend / divisor,
            sourcemeta::core::Decimal{"1.000000000000000501"});
}

TEST(divide_by_a_power_of_ten_keeps_the_trailing_digits) {
  const sourcemeta::core::Decimal dividend{"1234567890123455499"};
  const sourcemeta::core::Decimal divisor{"1000000000000000000"};
  EXPECT_EQ(dividend / divisor,
            sourcemeta::core::Decimal{"1.234567890123455499"});
}

TEST(divide_negative_by_a_power_of_ten_is_exact) {
  const sourcemeta::core::Decimal dividend{"-1000000000000000501"};
  const sourcemeta::core::Decimal divisor{"1000000000000000000"};
  EXPECT_EQ(dividend / divisor,
            sourcemeta::core::Decimal{"-1.000000000000000501"});
}

TEST(compound_divide_by_a_power_of_ten_is_exact) {
  sourcemeta::core::Decimal dividend{"1000000000000000501"};
  dividend /= sourcemeta::core::Decimal{"1000000000000000000"};
  EXPECT_EQ(dividend, sourcemeta::core::Decimal{"1.000000000000000501"});
}

TEST(divide_inexact_does_not_strip_zeros) {
  const sourcemeta::core::Decimal expected{"0.6666666666666667"};
  const auto result{sourcemeta::core::Decimal{2} /
                    sourcemeta::core::Decimal{3}};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.same_quantum(expected));
}

TEST(divide_exact_integer_quotient_has_integer_quantum) {
  const sourcemeta::core::Decimal expected{3};
  const auto result{sourcemeta::core::Decimal{6} /
                    sourcemeta::core::Decimal{2}};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.same_quantum(expected));
}

TEST(divisible_by_nan_divisor_with_negative_zero_dividend) {
  const sourcemeta::core::Decimal negative_zero{"-0"};
  EXPECT_FALSE(negative_zero.divisible_by(sourcemeta::core::Decimal::nan(42)));
}

TEST(negate_negative_scaled_zero_preserves_quantum) {
  const sourcemeta::core::Decimal expected{"0.0000"};
  const auto result{-sourcemeta::core::Decimal{"-0.0000"}};
  EXPECT_EQ(result, expected);
  EXPECT_FALSE(result.is_signed());
  EXPECT_TRUE(result.same_quantum(expected));
}

TEST(negate_positive_scaled_zero_preserves_quantum) {
  const sourcemeta::core::Decimal expected{"-0.0000"};
  const auto result{-sourcemeta::core::Decimal{"0.0000"}};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.is_zero());
  EXPECT_TRUE(result.is_signed());
  EXPECT_TRUE(result.same_quantum(expected));
}

TEST(divide_residue_breaks_the_tie_above_the_midpoint) {
  const sourcemeta::core::Decimal dividend{1};
  const sourcemeta::core::Decimal divisor{7};
  EXPECT_EQ((dividend / divisor).to_string(), "0.1428571428571429");
}

TEST(divide_residue_breaks_the_tie_on_a_wider_divisor) {
  const sourcemeta::core::Decimal dividend{1};
  const sourcemeta::core::Decimal divisor{17};
  EXPECT_EQ((dividend / divisor).to_string(), "0.05882352941176471");
}

TEST(halving_an_odd_coefficient_keeps_the_half) {
  const sourcemeta::core::Decimal dividend{2469135780246913LL};
  const sourcemeta::core::Decimal divisor{2};
  EXPECT_EQ((dividend / divisor).to_string(), "1234567890123456.5");
}

TEST(halving_an_odd_coefficient_past_the_working_precision_keeps_the_half) {
  const sourcemeta::core::Decimal dividend{2469135780246915LL};
  const sourcemeta::core::Decimal divisor{2};
  EXPECT_EQ((dividend / divisor).to_string(), "1234567890123457.5");
}

TEST(divide_zero_by_many_digit_divisor) {
  const sourcemeta::core::Decimal dividend{0};
  const sourcemeta::core::Decimal divisor{std::string(2000, '9')};
  const auto result{dividend / divisor};
  EXPECT_TRUE(result.is_zero());
}

TEST(divide_rounds_half_even_on_inexact_quotient) {
  const sourcemeta::core::Decimal dividend{2};
  const sourcemeta::core::Decimal divisor{3};
  const auto result{dividend / divisor};
  EXPECT_EQ(result.to_string(), "0.6666666666666667");
}

TEST(divide_rounds_half_even_on_negative_inexact_quotient) {
  const sourcemeta::core::Decimal dividend{-2};
  const sourcemeta::core::Decimal divisor{3};
  const auto result{dividend / divisor};
  EXPECT_EQ(result.to_string(), "-0.6666666666666667");
}

TEST(divisible_by_decimal_true) {
  const sourcemeta::core::Decimal dividend{"4.5"};
  const sourcemeta::core::Decimal divisor{"1.5"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_decimal_false) {
  const sourcemeta::core::Decimal dividend{"5.0"};
  const sourcemeta::core::Decimal divisor{"1.3"};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

TEST(divisible_by_half) {
  const sourcemeta::core::Decimal dividend{7};
  const sourcemeta::core::Decimal divisor{"0.5"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_half_odd) {
  const sourcemeta::core::Decimal dividend{8};
  const sourcemeta::core::Decimal divisor{"0.5"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_self) {
  const sourcemeta::core::Decimal value{"3.14159"};
  EXPECT_TRUE(value.divisible_by(value));
}

TEST(divisible_by_one) {
  const sourcemeta::core::Decimal dividend{123};
  const sourcemeta::core::Decimal divisor{1};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_negative) {
  const sourcemeta::core::Decimal dividend{-10};
  const sourcemeta::core::Decimal divisor{5};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_huge_exponent_power_of_two) {
  const sourcemeta::core::Decimal dividend{"1e100001"};
  const sourcemeta::core::Decimal divisor{2};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_huge_exponent_power_of_five) {
  const sourcemeta::core::Decimal dividend{"1e100001"};
  const sourcemeta::core::Decimal divisor{5};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_huge_exponent_product_of_two_and_five) {
  const sourcemeta::core::Decimal dividend{"1e100001"};
  const sourcemeta::core::Decimal divisor{20};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_huge_exponent_multiple_of_eleven_is_false) {
  const sourcemeta::core::Decimal dividend{"1e100001"};
  const sourcemeta::core::Decimal divisor{22};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

TEST(divisible_by_million_exponent_power_of_two) {
  const sourcemeta::core::Decimal dividend{"1e1000001"};
  const sourcemeta::core::Decimal divisor{2};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_million_exponent_multiple_of_eleven_is_false) {
  const sourcemeta::core::Decimal dividend{"1e1000001"};
  const sourcemeta::core::Decimal divisor{22};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

TEST(divisible_by_ten_million_exponent_power_of_two) {
  const sourcemeta::core::Decimal dividend{"1e10000001"};
  const sourcemeta::core::Decimal divisor{2};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_ten_million_exponent_multiple_of_eleven_is_false) {
  const sourcemeta::core::Decimal dividend{"1e10000001"};
  const sourcemeta::core::Decimal divisor{22};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

TEST(divisible_by_very_large_number_not_divisible_false) {
  const sourcemeta::core::Decimal dividend{"1e308"};
  const sourcemeta::core::Decimal divisor{"0.123456789"};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

TEST(divisible_by_very_large_number_divisible_true) {
  const sourcemeta::core::Decimal dividend{"1e308"};
  const sourcemeta::core::Decimal divisor{"1e154"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_very_large_negative_number_not_divisible_false) {
  const sourcemeta::core::Decimal dividend{"-1e308"};
  const sourcemeta::core::Decimal divisor{"0.123456789"};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

TEST(divisible_by_very_large_negative_number_divisible_true) {
  const sourcemeta::core::Decimal dividend{"-1e308"};
  const sourcemeta::core::Decimal divisor{"-1e154"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_very_small_fractional_not_divisible_false) {
  const sourcemeta::core::Decimal dividend{"1e-100"};
  const sourcemeta::core::Decimal divisor{"3e-101"};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

TEST(divisible_by_very_small_fractional_divisible_true) {
  const sourcemeta::core::Decimal dividend{"1e-100"};
  const sourcemeta::core::Decimal divisor{"1e-200"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_large_fractional_not_divisible_false) {
  const sourcemeta::core::Decimal dividend{"9999999999999999.9999999999999999"};
  const sourcemeta::core::Decimal divisor{"0.33333333333333"};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

TEST(divisible_by_mixed_scale_not_divisible_false) {
  const sourcemeta::core::Decimal dividend{"1e100"};
  const sourcemeta::core::Decimal divisor{"0.3"};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

TEST(divisible_by_mixed_scale_divisible_true) {
  const sourcemeta::core::Decimal dividend{"1e100"};
  const sourcemeta::core::Decimal divisor{"0.5"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(add_integer_to_decimal) {
  const sourcemeta::core::Decimal left{10};
  const sourcemeta::core::Decimal right{"2.5"};
  const sourcemeta::core::Decimal expected{"12.5"};
  EXPECT_EQ(left + right, expected);
}

TEST(multiply_integer_by_decimal) {
  const sourcemeta::core::Decimal left{5};
  const sourcemeta::core::Decimal right{"1.5"};
  const sourcemeta::core::Decimal expected{"7.5"};
  EXPECT_EQ(left * right, expected);
}

TEST(add_plain_int_to_decimal) {
  const sourcemeta::core::Decimal value{"10.5"};
  const sourcemeta::core::Decimal expected{"15.5"};
  EXPECT_EQ(value + 5, expected);
}

TEST(add_decimal_to_plain_int) {
  const sourcemeta::core::Decimal value{"3.5"};
  const sourcemeta::core::Decimal expected{"13.5"};
  EXPECT_EQ(10 + value, expected);
}

TEST(subtract_plain_int_from_decimal) {
  const sourcemeta::core::Decimal value{"20.5"};
  const sourcemeta::core::Decimal expected{"10.5"};
  EXPECT_EQ(value - 10, expected);
}

TEST(subtract_decimal_from_plain_int) {
  const sourcemeta::core::Decimal value{"3.5"};
  const sourcemeta::core::Decimal expected{"6.5"};
  EXPECT_EQ(10 - value, expected);
}

TEST(multiply_decimal_by_plain_int) {
  const sourcemeta::core::Decimal value{"4.5"};
  const sourcemeta::core::Decimal expected{"13.5"};
  EXPECT_EQ(value * 3, expected);
}

TEST(multiply_plain_int_by_decimal) {
  const sourcemeta::core::Decimal value{"2.5"};
  const sourcemeta::core::Decimal expected{"10.0"};
  EXPECT_EQ(4 * value, expected);
}

TEST(divide_decimal_by_plain_int) {
  const sourcemeta::core::Decimal value{"15.0"};
  const sourcemeta::core::Decimal expected{"3.0"};
  EXPECT_EQ(value / 5, expected);
}

TEST(divide_plain_int_by_decimal) {
  const sourcemeta::core::Decimal value{"4.0"};
  const sourcemeta::core::Decimal expected{"5.0"};
  EXPECT_EQ(20 / value, expected);
}

TEST(modulo_decimal_by_plain_int) {
  const sourcemeta::core::Decimal value{17};
  const sourcemeta::core::Decimal expected{2};
  EXPECT_EQ(value % 5, expected);
}

TEST(modulo_plain_int_by_decimal) {
  const sourcemeta::core::Decimal value{5};
  const sourcemeta::core::Decimal expected{2};
  EXPECT_EQ(17 % value, expected);
}

TEST(compare_decimal_equal_plain_int) {
  const sourcemeta::core::Decimal value{42};
  EXPECT_EQ(value, 42);
  EXPECT_EQ(42, value);
}

TEST(compare_decimal_not_equal_plain_int) {
  const sourcemeta::core::Decimal value{42};
  EXPECT_NE(value, 43);
  EXPECT_NE(43, value);
}

TEST(compare_decimal_less_than_plain_int) {
  const sourcemeta::core::Decimal value{10};
  EXPECT_TRUE(value < 20);
  EXPECT_TRUE(5 < value);
}

TEST(compare_decimal_greater_than_plain_int) {
  const sourcemeta::core::Decimal value{50};
  EXPECT_TRUE(value > 25);
  EXPECT_TRUE(75 > value);
}

TEST(compare_decimal_with_negative_int) {
  const sourcemeta::core::Decimal value{10};
  EXPECT_TRUE(value > -5);
  EXPECT_TRUE(-5 < value);
}

TEST(mixed_operation_with_int64) {
  const sourcemeta::core::Decimal value{"1000000000000"};
  const int64_t large{1000000000000LL};
  const sourcemeta::core::Decimal expected{"2000000000000"};
  EXPECT_EQ(value + large, expected);
}

TEST(mixed_operation_with_uint32) {
  const sourcemeta::core::Decimal value{"100.5"};
  const uint32_t integer{50U};
  const sourcemeta::core::Decimal expected{"150.5"};
  EXPECT_EQ(value + integer, expected);
}

TEST(prefix_increment_integer) {
  sourcemeta::core::Decimal value{10};
  const sourcemeta::core::Decimal result{++value};
  EXPECT_EQ(value, sourcemeta::core::Decimal{11});
  EXPECT_EQ(result, sourcemeta::core::Decimal{11});
}

TEST(postfix_increment_integer) {
  sourcemeta::core::Decimal value{10};
  const sourcemeta::core::Decimal result{value++};
  EXPECT_EQ(value, sourcemeta::core::Decimal{11});
  EXPECT_EQ(result, sourcemeta::core::Decimal{10});
}

TEST(prefix_decrement_integer) {
  sourcemeta::core::Decimal value{10};
  const sourcemeta::core::Decimal result{--value};
  EXPECT_EQ(value, sourcemeta::core::Decimal{9});
  EXPECT_EQ(result, sourcemeta::core::Decimal{9});
}

TEST(postfix_decrement_integer) {
  sourcemeta::core::Decimal value{10};
  const sourcemeta::core::Decimal result{value--};
  EXPECT_EQ(value, sourcemeta::core::Decimal{9});
  EXPECT_EQ(result, sourcemeta::core::Decimal{10});
}

TEST(prefix_increment_decimal) {
  sourcemeta::core::Decimal value{"5.5"};
  ++value;
  EXPECT_EQ(value, sourcemeta::core::Decimal{"6.5"});
}

TEST(postfix_increment_decimal) {
  sourcemeta::core::Decimal value{"5.5"};
  value++;
  EXPECT_EQ(value, sourcemeta::core::Decimal{"6.5"});
}

TEST(prefix_decrement_decimal) {
  sourcemeta::core::Decimal value{"5.5"};
  --value;
  EXPECT_EQ(value, sourcemeta::core::Decimal{"4.5"});
}

TEST(postfix_decrement_decimal) {
  sourcemeta::core::Decimal value{"5.5"};
  value--;
  EXPECT_EQ(value, sourcemeta::core::Decimal{"4.5"});
}

TEST(multiple_increments) {
  sourcemeta::core::Decimal value{0};
  ++value;
  ++value;
  ++value;
  EXPECT_EQ(value, sourcemeta::core::Decimal{3});
}

TEST(multiple_decrements) {
  sourcemeta::core::Decimal value{10};
  value--;
  value--;
  value--;
  EXPECT_EQ(value, sourcemeta::core::Decimal{7});
}

TEST(increment_negative_to_zero) {
  sourcemeta::core::Decimal value{-1};
  ++value;
  EXPECT_TRUE(value.is_zero());
}

TEST(decrement_to_negative) {
  sourcemeta::core::Decimal value{0};
  --value;
  EXPECT_EQ(value, sourcemeta::core::Decimal{-1});
}

TEST(chained_prefix_operations) {
  sourcemeta::core::Decimal value{5};
  const sourcemeta::core::Decimal result{++(++value)};
  EXPECT_EQ(value, sourcemeta::core::Decimal{7});
  EXPECT_EQ(result, sourcemeta::core::Decimal{7});
}

TEST(default_constructor) {
  const sourcemeta::core::Decimal value;
  EXPECT_TRUE(value.is_zero());
  EXPECT_EQ(value, sourcemeta::core::Decimal{0});
}

TEST(copy_constructor) {
  const sourcemeta::core::Decimal original{42};
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
  const sourcemeta::core::Decimal copy{original};
  EXPECT_EQ(copy, original);
  EXPECT_EQ(copy, sourcemeta::core::Decimal{42});
}

TEST(copy_constructor_decimal_value) {
  const sourcemeta::core::Decimal original{"3.14159"};
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
  const sourcemeta::core::Decimal copy{original};
  EXPECT_EQ(copy, original);
}

TEST(copy_assignment) {
  const sourcemeta::core::Decimal original{100};
  sourcemeta::core::Decimal copy{0};
  copy = original;
  EXPECT_EQ(copy, original);
  EXPECT_EQ(copy, sourcemeta::core::Decimal{100});
}

TEST(move_constructor) {
  sourcemeta::core::Decimal original{999};
  const sourcemeta::core::Decimal moved{std::move(original)};
  EXPECT_EQ(moved, sourcemeta::core::Decimal{999});
}

TEST(move_constructor_decimal_value) {
  sourcemeta::core::Decimal original{"2.71828"};
  const sourcemeta::core::Decimal moved{std::move(original)};
  EXPECT_EQ(moved, sourcemeta::core::Decimal{"2.71828"});
}

TEST(move_assignment) {
  sourcemeta::core::Decimal original{500};
  sourcemeta::core::Decimal moved{0};
  moved = std::move(original);
  EXPECT_EQ(moved, sourcemeta::core::Decimal{500});
}

TEST(copy_then_modify) {
  const sourcemeta::core::Decimal original{10};
  sourcemeta::core::Decimal copy{original};
  copy += sourcemeta::core::Decimal{5};
  EXPECT_EQ(original, sourcemeta::core::Decimal{10});
  EXPECT_EQ(copy, sourcemeta::core::Decimal{15});
}

TEST(multiple_copies) {
  const sourcemeta::core::Decimal value1{7};
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
  const sourcemeta::core::Decimal value2{value1};
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
  const sourcemeta::core::Decimal value3{value2};
  EXPECT_EQ(value1, value2);
  EXPECT_EQ(value2, value3);
  EXPECT_EQ(value1, value3);
}

TEST(compound_assignment_add) {
  sourcemeta::core::Decimal value{10};
  value += sourcemeta::core::Decimal{5};
  EXPECT_EQ(value, sourcemeta::core::Decimal{15});
}

TEST(compound_assignment_subtract) {
  sourcemeta::core::Decimal value{20};
  value -= sourcemeta::core::Decimal{8};
  EXPECT_EQ(value, sourcemeta::core::Decimal{12});
}

TEST(compound_assignment_multiply) {
  sourcemeta::core::Decimal value{6};
  value *= sourcemeta::core::Decimal{7};
  EXPECT_EQ(value, sourcemeta::core::Decimal{42});
}

TEST(compound_assignment_divide) {
  sourcemeta::core::Decimal value{100};
  value /= sourcemeta::core::Decimal{5};
  EXPECT_EQ(value, sourcemeta::core::Decimal{20});
}

TEST(compound_assignment_modulo) {
  sourcemeta::core::Decimal value{17};
  value %= sourcemeta::core::Decimal{5};
  EXPECT_EQ(value, sourcemeta::core::Decimal{2});
}

TEST(compound_assignment_chain) {
  sourcemeta::core::Decimal value{10};
  value += sourcemeta::core::Decimal{5};
  value *= sourcemeta::core::Decimal{2};
  value -= sourcemeta::core::Decimal{10};
  EXPECT_EQ(value, sourcemeta::core::Decimal{20});
}

TEST(to_string_integer) {
  const sourcemeta::core::Decimal value{12345};
  EXPECT_EQ(value.to_string(), "12345");
}

TEST(to_string_decimal) {
  const sourcemeta::core::Decimal value{"123.456"};
  EXPECT_EQ(value.to_string(), "123.456");
}

TEST(to_string_negative) {
  const sourcemeta::core::Decimal value{-999};
  EXPECT_EQ(value.to_string(), "-999");
}

TEST(to_string_negative_decimal) {
  const sourcemeta::core::Decimal value{"-67.89"};
  EXPECT_EQ(value.to_string(), "-67.89");
}

TEST(to_string_zero_fractional) {
  const sourcemeta::core::Decimal value{"7.0"};
  EXPECT_EQ(value.to_string(), "7.0");
}

TEST(to_string_large_number) {
  const sourcemeta::core::Decimal value{"123456789012345678901234567890"};
  EXPECT_EQ(value.to_string(), "123456789012345678901234567890");
}

TEST(construct_from_string_view) {
  const std::string_view view{"42.5"};
  const sourcemeta::core::Decimal value{view};
  EXPECT_EQ(value, sourcemeta::core::Decimal{"42.5"});
}

TEST(construct_from_string_view_large) {
  const std::string_view view{"999999999999999999999"};
  const sourcemeta::core::Decimal value{view};
  EXPECT_EQ(value.to_string(), "999999999999999999999");
}

TEST(is_int32_true) {
  const sourcemeta::core::Decimal value{1000};
  EXPECT_TRUE(value.is_int32());
}

TEST(is_int32_false_too_large) {
  const sourcemeta::core::Decimal value{"3000000000"};
  EXPECT_FALSE(value.is_int32());
}

TEST(is_int32_false_fraction) {
  const sourcemeta::core::Decimal value{"1.5"};
  EXPECT_FALSE(value.is_int32());
}

TEST(is_int32_min_max) {
  const sourcemeta::core::Decimal min{-2147483648LL};
  const sourcemeta::core::Decimal max{2147483647};
  EXPECT_TRUE(min.is_int32());
  EXPECT_TRUE(max.is_int32());
}

TEST(is_int64_true) {
  const sourcemeta::core::Decimal value{123456789012345LL};
  EXPECT_TRUE(value.is_int64());
}

TEST(is_int64_false_too_large) {
  const sourcemeta::core::Decimal value{"99999999999999999999"};
  EXPECT_FALSE(value.is_int64());
}

TEST(is_int64_false_fraction) {
  const sourcemeta::core::Decimal value{"1.5"};
  EXPECT_FALSE(value.is_int64());
}

TEST(is_uint32_true) {
  const sourcemeta::core::Decimal value{4000000000U};
  EXPECT_TRUE(value.is_uint32());
}

TEST(is_uint32_false_negative) {
  const sourcemeta::core::Decimal value{-1};
  EXPECT_FALSE(value.is_uint32());
}

TEST(is_uint32_false_too_large) {
  const sourcemeta::core::Decimal value{"5000000000"};
  EXPECT_FALSE(value.is_uint32());
}

TEST(is_uint32_false_fraction) {
  const sourcemeta::core::Decimal value{"1.5"};
  EXPECT_FALSE(value.is_uint32());
}

TEST(is_uint32_max) {
  const sourcemeta::core::Decimal max{4294967295U};
  EXPECT_TRUE(max.is_uint32());
}

TEST(is_uint64_true) {
  const sourcemeta::core::Decimal value{"18446744073709551615"};
  EXPECT_TRUE(value.is_uint64());
}

TEST(is_uint64_false_fraction) {
  const sourcemeta::core::Decimal value{"1.5"};
  EXPECT_FALSE(value.is_uint64());
}

TEST(is_uint64_false_negative) {
  const sourcemeta::core::Decimal value{-100};
  EXPECT_FALSE(value.is_uint64());
}

TEST(is_uint64_false_too_large) {
  const sourcemeta::core::Decimal value{"18446744073709551616"};
  EXPECT_FALSE(value.is_uint64());
}

TEST(exception_conversion_syntax_invalid_string) {
  try {
    const sourcemeta::core::Decimal value{"not_a_number"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(nan_with_non_digit_payload_is_invalid) {
  // The diagnostic payload of a NaN must be digits, so a non-digit payload is
  // rejected rather than silently accepted
  try {
    const sourcemeta::core::Decimal value{"NaNxyz"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(nan_with_digit_payload_is_valid) {
  const sourcemeta::core::Decimal value{"NaN123"};
  EXPECT_TRUE(value.is_nan());
}

TEST(snan_with_non_digit_payload_is_invalid) {
  try {
    const sourcemeta::core::Decimal value{"sNaNz"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(exception_conversion_syntax_empty_string) {
  try {
    const sourcemeta::core::Decimal value{""};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(exception_conversion_syntax_invalid_exponent) {
  try {
    const sourcemeta::core::Decimal value{"123e"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

// A view carries its own length and need not end on a terminator, so the
// spelling a view hands over is read to that length and no further, and an
// exponent marker standing last leaves no exponent for the reading to find
TEST(exception_conversion_syntax_exponent_marker_last_in_a_view) {
  const std::vector<char> spelling{'1', 'e'};
  try {
    const sourcemeta::core::Decimal value{
        std::string_view{spelling.data(), spelling.size()}};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(exception_conversion_syntax_exponent_sign_last_in_a_view) {
  const std::vector<char> spelling{'1', 'e', '-'};
  try {
    const sourcemeta::core::Decimal value{
        std::string_view{spelling.data(), spelling.size()}};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(conversion_of_an_exponent_in_a_view) {
  const std::vector<char> spelling{'1', 'e', '2'};
  const sourcemeta::core::Decimal value{
      std::string_view{spelling.data(), spelling.size()}};
  EXPECT_EQ(value, sourcemeta::core::Decimal{100});
}

TEST(exception_conversion_syntax_multiple_dots) {
  try {
    const sourcemeta::core::Decimal value{"12.34.56"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(exception_division_by_zero_divide) {
  const sourcemeta::core::Decimal numerator{10};
  const sourcemeta::core::Decimal denominator{0};
  try {
    const auto result = numerator / denominator;
    FAIL();
  } catch (const sourcemeta::core::NumericDivisionByZeroError &error) {
    EXPECT_STREQ(error.what(), "Division by zero");
  }
}

TEST(exception_division_by_zero_divide_assign) {
  sourcemeta::core::Decimal numerator{10};
  const sourcemeta::core::Decimal denominator{0};
  try {
    numerator /= denominator;
    FAIL();
  } catch (const sourcemeta::core::NumericDivisionByZeroError &error) {
    EXPECT_STREQ(error.what(), "Division by zero");
  }
}

TEST(exception_invalid_operation_modulo_by_zero) {
  const sourcemeta::core::Decimal numerator{10};
  const sourcemeta::core::Decimal denominator{0};
  try {
    const auto result = numerator % denominator;
    FAIL();
  } catch (const sourcemeta::core::NumericInvalidOperationError &error) {
    EXPECT_STREQ(error.what(), "Invalid numeric operation");
  }
}

TEST(exception_invalid_operation_modulo_assign_by_zero) {
  sourcemeta::core::Decimal numerator{10};
  const sourcemeta::core::Decimal denominator{0};
  try {
    numerator %= denominator;
    FAIL();
  } catch (const sourcemeta::core::NumericInvalidOperationError &error) {
    EXPECT_STREQ(error.what(), "Invalid numeric operation");
  }
}

TEST(exception_invalid_operation_zero_divided_by_zero) {
  const sourcemeta::core::Decimal zero{0};
  try {
    const auto result = zero / zero;
    FAIL();
  } catch (const sourcemeta::core::NumericInvalidOperationError &error) {
    EXPECT_STREQ(error.what(), "Invalid numeric operation");
  }
}

TEST(exception_invalid_operation_zero_modulo_zero) {
  const sourcemeta::core::Decimal zero{0};
  try {
    const auto result = zero % zero;
    FAIL();
  } catch (const sourcemeta::core::NumericInvalidOperationError &error) {
    EXPECT_STREQ(error.what(), "Invalid numeric operation");
  }
}

TEST(exception_overflow_multiplication) {
  const sourcemeta::core::Decimal large{"9e2147483647"};
  const sourcemeta::core::Decimal multiplier{"1e10"};
  try {
    const auto result = large * multiplier;
    FAIL();
  } catch (const sourcemeta::core::NumericOverflowError &error) {
    EXPECT_STREQ(error.what(), "Numeric overflow");
  }
}

TEST(copy_constructor_preserves_negative_sign) {
  const sourcemeta::core::Decimal original{"-123.456"};
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
  const sourcemeta::core::Decimal copy{original};
  EXPECT_EQ(copy.to_string(), "-123.456");
  EXPECT_TRUE(copy.is_signed());
}

TEST(move_constructor_preserves_negative_sign) {
  sourcemeta::core::Decimal original{"-789.012"};
  const sourcemeta::core::Decimal moved{std::move(original)};
  EXPECT_EQ(moved.to_string(), "-789.012");
  EXPECT_TRUE(moved.is_signed());
}

TEST(copy_assignment_preserves_negative_sign) {
  const sourcemeta::core::Decimal original{"-999.999"};
  sourcemeta::core::Decimal target{42};
  target = original;
  EXPECT_EQ(target.to_string(), "-999.999");
  EXPECT_TRUE(target.is_signed());
}

TEST(move_assignment_preserves_negative_sign) {
  sourcemeta::core::Decimal original{"-111.222"};
  sourcemeta::core::Decimal target{99};
  target = std::move(original);
  EXPECT_EQ(target.to_string(), "-111.222");
  EXPECT_TRUE(target.is_signed());
}

TEST(multiple_copies_preserve_negative_sign) {
  const sourcemeta::core::Decimal first{"-55.55"};
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
  const sourcemeta::core::Decimal second{first};
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
  const sourcemeta::core::Decimal third{second};
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
  const sourcemeta::core::Decimal fourth{third};
  EXPECT_EQ(fourth.to_string(), "-55.55");
  EXPECT_TRUE(fourth.is_signed());
}

TEST(copy_then_move_preserves_negative_sign) {
  const sourcemeta::core::Decimal original{"-333.333"};
  sourcemeta::core::Decimal copy{original};
  const sourcemeta::core::Decimal moved{std::move(copy)};
  EXPECT_EQ(moved.to_string(), "-333.333");
  EXPECT_TRUE(moved.is_signed());
}

TEST(move_then_copy_preserves_negative_sign) {
  sourcemeta::core::Decimal original{"-444.444"};
  const sourcemeta::core::Decimal moved{std::move(original)};
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
  const sourcemeta::core::Decimal copy{moved};
  EXPECT_EQ(copy.to_string(), "-444.444");
  EXPECT_TRUE(copy.is_signed());
}

TEST(negative_integer_copy) {
  const sourcemeta::core::Decimal original{-12345};
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
  const sourcemeta::core::Decimal copy{original};
  EXPECT_EQ(copy.to_int64(), -12345);
  EXPECT_TRUE(copy.is_signed());
}

TEST(negative_integer_move) {
  sourcemeta::core::Decimal original{-98765};
  const sourcemeta::core::Decimal moved{std::move(original)};
  EXPECT_EQ(moved.to_int64(), -98765);
  EXPECT_TRUE(moved.is_signed());
}

TEST(very_small_negative_copy) {
  const sourcemeta::core::Decimal original{"-0.000000000000001"};
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
  const sourcemeta::core::Decimal copy{original};
  EXPECT_TRUE(copy.is_signed());
  EXPECT_TRUE(copy < sourcemeta::core::Decimal{0});
}

TEST(very_small_negative_move) {
  sourcemeta::core::Decimal original{"-0.000000000000001"};
  const sourcemeta::core::Decimal moved{std::move(original)};
  EXPECT_TRUE(moved.is_signed());
  EXPECT_TRUE(moved < sourcemeta::core::Decimal{0});
}

TEST(large_negative_number_copy) {
  const sourcemeta::core::Decimal original{"-999999999999999999999999999999"};
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
  const sourcemeta::core::Decimal copy{original};
  EXPECT_EQ(copy.to_string(), "-999999999999999999999999999999");
  EXPECT_TRUE(copy.is_signed());
}

TEST(large_negative_number_move) {
  sourcemeta::core::Decimal original{"-888888888888888888888888888888"};
  const sourcemeta::core::Decimal moved{std::move(original)};
  EXPECT_EQ(moved.to_string(), "-888888888888888888888888888888");
  EXPECT_TRUE(moved.is_signed());
}

TEST(negative_scientific_notation_copy) {
  const sourcemeta::core::Decimal original{"-1.23e50"};
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
  const sourcemeta::core::Decimal copy{original};
  EXPECT_TRUE(copy.is_signed());
  EXPECT_TRUE(copy < sourcemeta::core::Decimal{0});
}

TEST(negative_scientific_notation_move) {
  sourcemeta::core::Decimal original{"-9.87e-20"};
  const sourcemeta::core::Decimal moved{std::move(original)};
  EXPECT_TRUE(moved.is_signed());
  EXPECT_TRUE(moved < sourcemeta::core::Decimal{0});
}

TEST(assignment_chain_with_negative) {
  const sourcemeta::core::Decimal original{"-777.777"};
  sourcemeta::core::Decimal first{1};
  sourcemeta::core::Decimal second{2};
  sourcemeta::core::Decimal third{3};
  first = original;
  second = first;
  third = second;
  EXPECT_EQ(third.to_string(), "-777.777");
  EXPECT_TRUE(third.is_signed());
}

TEST(positive_not_signed_after_copy) {
  const sourcemeta::core::Decimal original{"123.456"};
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
  const sourcemeta::core::Decimal copy{original};
  EXPECT_FALSE(copy.is_signed());
}

TEST(positive_not_signed_after_move) {
  sourcemeta::core::Decimal original{"789.012"};
  const sourcemeta::core::Decimal moved{std::move(original)};
  EXPECT_FALSE(moved.is_signed());
}

TEST(zero_not_signed_after_copy) {
  const sourcemeta::core::Decimal original{0};
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
  const sourcemeta::core::Decimal copy{original};
  EXPECT_FALSE(copy.is_signed());
}

TEST(negative_zero_preserves_sign) {
  const sourcemeta::core::Decimal original{"-0"};
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
  const sourcemeta::core::Decimal copy{original};
  EXPECT_TRUE(copy.is_signed());
  EXPECT_TRUE(copy.is_zero());
}

TEST(construct_from_float_simple) {
  const float value{3.5f};
  const sourcemeta::core::Decimal decimal{value};
  EXPECT_TRUE(decimal.is_float());
  EXPECT_TRUE(decimal.is_double());
  EXPECT_EQ(decimal.to_float(), 3.5f);
  EXPECT_EQ(decimal.to_double(), 3.5);
  EXPECT_EQ(decimal.to_string(), "3.5");
}

TEST(construct_from_float_negative) {
  const float value{-7.25f};
  const sourcemeta::core::Decimal decimal{value};
  EXPECT_TRUE(decimal.is_float());
  EXPECT_TRUE(decimal.is_double());
  EXPECT_EQ(decimal.to_float(), -7.25f);
  EXPECT_EQ(decimal.to_double(), -7.25);
  EXPECT_EQ(decimal.to_string(), "-7.25");
}

TEST(construct_from_float_zero) {
  const float value{0.0f};
  const sourcemeta::core::Decimal decimal{value};
  EXPECT_TRUE(decimal.is_float());
  EXPECT_TRUE(decimal.is_double());
  EXPECT_TRUE(decimal.is_zero());
  EXPECT_EQ(decimal.to_float(), 0.0f);
  EXPECT_EQ(decimal.to_double(), 0.0);
}

TEST(construct_from_float_very_small) {
  const float value{0.125f};
  const sourcemeta::core::Decimal decimal{value};
  EXPECT_TRUE(decimal.is_float());
  EXPECT_TRUE(decimal.is_double());
  EXPECT_EQ(decimal.to_float(), 0.125f);
  EXPECT_EQ(decimal.to_double(), 0.125);
  EXPECT_EQ(decimal.to_string(), "0.125");
}

TEST(construct_from_double_simple) {
  const double value{3.5};
  const sourcemeta::core::Decimal decimal{value};
  EXPECT_TRUE(decimal.is_double());
  EXPECT_EQ(decimal.to_double(), 3.5);
  EXPECT_EQ(decimal.to_string(), "3.5");
}

TEST(construct_from_double_negative) {
  const double value{-7.25};
  const sourcemeta::core::Decimal decimal{value};
  EXPECT_TRUE(decimal.is_double());
  EXPECT_EQ(decimal.to_double(), -7.25);
  EXPECT_EQ(decimal.to_string(), "-7.25");
}

TEST(construct_from_double_zero) {
  const double value{0.0};
  const sourcemeta::core::Decimal decimal{value};
  EXPECT_TRUE(decimal.is_double());
  EXPECT_TRUE(decimal.is_zero());
  EXPECT_EQ(decimal.to_double(), 0.0);
}

TEST(construct_from_double_very_small) {
  const double value{0.125};
  const sourcemeta::core::Decimal decimal{value};
  EXPECT_TRUE(decimal.is_double());
  EXPECT_EQ(decimal.to_double(), 0.125);
  EXPECT_EQ(decimal.to_string(), "0.125");
}

TEST(construct_from_double_roundtrip) {
  const double value{3.2};
  const sourcemeta::core::Decimal decimal{value};
  const double roundtrip{decimal.to_double()};
  EXPECT_EQ(roundtrip, value);
}

TEST(construct_from_float_roundtrip) {
  const float value{3.2f};
  const sourcemeta::core::Decimal decimal{value};
  const float roundtrip{decimal.to_float()};
  EXPECT_EQ(roundtrip, value);
}

TEST(construct_from_double_high_precision) {
  const double value{1.234567890123456};
  const sourcemeta::core::Decimal decimal{value};
  const double roundtrip{decimal.to_double()};
  EXPECT_EQ(roundtrip, value);
}

TEST(construct_from_float_high_precision) {
  const float value{1.234567f};
  const sourcemeta::core::Decimal decimal{value};
  const float roundtrip{decimal.to_float()};
  EXPECT_EQ(roundtrip, value);
}

TEST(multithreaded_construction) {
  constexpr int NUMBER_OF_THREADS{4};
  std::vector<std::thread> threads;
  threads.reserve(NUMBER_OF_THREADS);

  for (int index = 0; index < NUMBER_OF_THREADS; index++) {
    threads.emplace_back([] {
      const sourcemeta::core::Decimal value{42};
      const sourcemeta::core::Decimal result{value +
                                             sourcemeta::core::Decimal{1}};
      EXPECT_EQ(result, sourcemeta::core::Decimal{43});
    });
  }

  for (auto &thread : threads) {
    thread.join();
  }
}

TEST(factory_snan) {
  const auto snan_value{sourcemeta::core::Decimal::snan()};
  EXPECT_TRUE(snan_value.is_nan());
  EXPECT_TRUE(snan_value.is_snan());
  EXPECT_FALSE(snan_value.is_qnan());
  EXPECT_FALSE(snan_value.is_finite());
  EXPECT_FALSE(snan_value.is_infinite());
}

TEST(factory_nan_with_payload) {
  const auto nan_value{sourcemeta::core::Decimal::nan(123)};
  EXPECT_TRUE(nan_value.is_nan());
  EXPECT_TRUE(nan_value.is_qnan());
  EXPECT_FALSE(nan_value.is_snan());
  EXPECT_EQ(nan_value.nan_payload(), 123);
}

TEST(factory_snan_with_payload) {
  const auto snan_value{sourcemeta::core::Decimal::snan(456)};
  EXPECT_TRUE(snan_value.is_nan());
  EXPECT_TRUE(snan_value.is_snan());
  EXPECT_FALSE(snan_value.is_qnan());
  EXPECT_EQ(snan_value.nan_payload(), 456);
}

TEST(is_snan_false_for_qnan) {
  const auto nan_value{sourcemeta::core::Decimal::nan()};
  EXPECT_FALSE(nan_value.is_snan());
  EXPECT_TRUE(nan_value.is_qnan());
}

TEST(is_qnan_false_for_snan) {
  const auto snan_value{sourcemeta::core::Decimal::snan()};
  EXPECT_FALSE(snan_value.is_qnan());
  EXPECT_TRUE(snan_value.is_snan());
}

TEST(is_nan_true_for_both) {
  EXPECT_TRUE(sourcemeta::core::Decimal::nan().is_nan());
  EXPECT_TRUE(sourcemeta::core::Decimal::snan().is_nan());
}

TEST(add_propagates_left_nan_payload) {
  const auto result{sourcemeta::core::Decimal::nan(1) +
                    -sourcemeta::core::Decimal::infinity()};
  EXPECT_TRUE(result.is_qnan());
  EXPECT_EQ(result.nan_payload(), 1);
  EXPECT_FALSE(result.is_signed());
}

TEST(add_propagates_right_nan_payload) {
  const auto result{-sourcemeta::core::Decimal::infinity() +
                    sourcemeta::core::Decimal::nan(7)};
  EXPECT_TRUE(result.is_qnan());
  EXPECT_EQ(result.nan_payload(), 7);
  EXPECT_FALSE(result.is_signed());
}

TEST(add_selects_the_first_nan_when_both_are_quiet) {
  const auto result{sourcemeta::core::Decimal::nan(5) +
                    sourcemeta::core::Decimal::nan(6)};
  EXPECT_TRUE(result.is_qnan());
  EXPECT_EQ(result.nan_payload(), 5);
}

TEST(add_selects_the_signaling_nan_over_a_leading_quiet_nan) {
  const auto result{sourcemeta::core::Decimal::nan(16) +
                    sourcemeta::core::Decimal::snan(191)};
  EXPECT_TRUE(result.is_qnan());
  EXPECT_FALSE(result.is_snan());
  EXPECT_EQ(result.nan_payload(), 191);
}

TEST(add_propagates_the_left_nan_sign) {
  const auto result{-sourcemeta::core::Decimal::nan(26) +
                    sourcemeta::core::Decimal::nan(28)};
  EXPECT_TRUE(result.is_qnan());
  EXPECT_EQ(result.nan_payload(), 26);
  EXPECT_TRUE(result.is_signed());
}

TEST(add_propagates_the_right_nan_sign) {
  const auto result{sourcemeta::core::Decimal{1000} +
                    -sourcemeta::core::Decimal::nan(30)};
  EXPECT_TRUE(result.is_qnan());
  EXPECT_EQ(result.nan_payload(), 30);
  EXPECT_TRUE(result.is_signed());
}

TEST(add_quiets_a_signaling_nan_and_keeps_its_payload) {
  const auto result{sourcemeta::core::Decimal::snan(11) +
                    -sourcemeta::core::Decimal::infinity()};
  EXPECT_TRUE(result.is_qnan());
  EXPECT_FALSE(result.is_snan());
  EXPECT_EQ(result.nan_payload(), 11);
}

TEST(subtract_does_not_flip_the_right_nan_sign) {
  const auto result{-sourcemeta::core::Decimal::infinity() -
                    -sourcemeta::core::Decimal::nan(71)};
  EXPECT_TRUE(result.is_qnan());
  EXPECT_EQ(result.nan_payload(), 71);
  EXPECT_TRUE(result.is_signed());
}

TEST(subtract_right_signaling_nan_payload_wins_over_left_quiet) {
  const auto result{sourcemeta::core::Decimal::nan(1) -
                    sourcemeta::core::Decimal::snan(2)};
  EXPECT_TRUE(result.is_nan());
  EXPECT_EQ(result.nan_payload(), 2);
}

TEST(subtract_left_signaling_nan_payload_wins_over_right_quiet) {
  const auto result{sourcemeta::core::Decimal::snan(2) -
                    sourcemeta::core::Decimal::nan(1)};
  EXPECT_TRUE(result.is_nan());
  EXPECT_EQ(result.nan_payload(), 2);
}

TEST(compound_subtract_right_signaling_nan_payload_wins) {
  auto left{sourcemeta::core::Decimal::nan(1)};
  left -= sourcemeta::core::Decimal::snan(2);
  EXPECT_TRUE(left.is_nan());
  EXPECT_EQ(left.nan_payload(), 2);
}

TEST(multiply_propagates_the_nan_payload_and_sign) {
  const auto result{-sourcemeta::core::Decimal::nan(9) *
                    -sourcemeta::core::Decimal::infinity()};
  EXPECT_TRUE(result.is_qnan());
  EXPECT_EQ(result.nan_payload(), 9);
  EXPECT_TRUE(result.is_signed());
}

TEST(divide_propagates_the_nan_payload_and_sign) {
  const auto result{sourcemeta::core::Decimal{-1000} /
                    -sourcemeta::core::Decimal::nan(3)};
  EXPECT_TRUE(result.is_qnan());
  EXPECT_EQ(result.nan_payload(), 3);
  EXPECT_TRUE(result.is_signed());
}

TEST(remainder_propagates_the_nan_payload_and_sign) {
  const auto result{sourcemeta::core::Decimal{1} %
                    -sourcemeta::core::Decimal::nan(4)};
  EXPECT_TRUE(result.is_qnan());
  EXPECT_EQ(result.nan_payload(), 4);
  EXPECT_TRUE(result.is_signed());
}

TEST(divide_integer_propagates_the_nan_payload_and_sign) {
  const auto result{sourcemeta::core::Decimal::infinity().divide_integer(
      -sourcemeta::core::Decimal::nan(2))};
  EXPECT_TRUE(result.is_qnan());
  EXPECT_EQ(result.nan_payload(), 2);
  EXPECT_TRUE(result.is_signed());
}

TEST(nan_payload_zero_for_plain_nan) {
  EXPECT_EQ(sourcemeta::core::Decimal::nan().nan_payload(), 0);
}

TEST(nan_payload_zero_for_plain_snan) {
  EXPECT_EQ(sourcemeta::core::Decimal::snan().nan_payload(), 0);
}

TEST(parse_snan_string) {
  const sourcemeta::core::Decimal value{"sNaN"};
  EXPECT_TRUE(value.is_nan());
  EXPECT_TRUE(value.is_snan());
  EXPECT_EQ(value.nan_payload(), 0);
}

TEST(parse_nan_with_payload_string) {
  const sourcemeta::core::Decimal value{"NaN123"};
  EXPECT_TRUE(value.is_nan());
  EXPECT_TRUE(value.is_qnan());
  EXPECT_EQ(value.nan_payload(), 123);
}

TEST(parse_snan_with_payload_string) {
  const sourcemeta::core::Decimal value{"sNaN789"};
  EXPECT_TRUE(value.is_nan());
  EXPECT_TRUE(value.is_snan());
  EXPECT_EQ(value.nan_payload(), 789);
}

TEST(snan_arithmetic_produces_qnan) {
  const auto snan_value{sourcemeta::core::Decimal::snan()};
  const auto result{snan_value + sourcemeta::core::Decimal{1}};
  EXPECT_TRUE(result.is_nan());
  EXPECT_TRUE(result.is_qnan());
  EXPECT_FALSE(result.is_snan());
}

TEST(equal_different_scale_integer) {
  EXPECT_EQ(sourcemeta::core::Decimal{"1.0"}, sourcemeta::core::Decimal{1});
  EXPECT_EQ(sourcemeta::core::Decimal{"2.00"}, sourcemeta::core::Decimal{2});
}

TEST(equal_different_scale_decimal) {
  EXPECT_EQ(sourcemeta::core::Decimal{"0.10"},
            sourcemeta::core::Decimal{"0.1"});
}

TEST(equal_different_scale_zero) {
  EXPECT_EQ(sourcemeta::core::Decimal{"0.0"}, sourcemeta::core::Decimal{0});
  EXPECT_EQ(sourcemeta::core::Decimal{"0.00"}, sourcemeta::core::Decimal{0});
}

TEST(equal_integer_vs_exponent_form) {
  EXPECT_EQ(sourcemeta::core::Decimal{100}, sourcemeta::core::Decimal{"1e2"});
}

TEST(equal_decimal_vs_exponent_form) {
  EXPECT_EQ(sourcemeta::core::Decimal{"0.1"},
            sourcemeta::core::Decimal{"1e-1"});
}

TEST(compare_nan_not_equal_to_self) {
  const auto nan_value{sourcemeta::core::Decimal::nan()};
  EXPECT_FALSE(nan_value == nan_value);
}

TEST(compare_nan_not_equal_to_nan) {
  EXPECT_FALSE(sourcemeta::core::Decimal::nan() ==
               sourcemeta::core::Decimal::nan());
}

TEST(compare_nan_not_less_than_anything) {
  const auto nan_value{sourcemeta::core::Decimal::nan()};
  EXPECT_FALSE(nan_value < sourcemeta::core::Decimal{5});
  EXPECT_FALSE(nan_value < sourcemeta::core::Decimal::infinity());
}

TEST(compare_nan_not_greater_than_anything) {
  const auto nan_value{sourcemeta::core::Decimal::nan()};
  EXPECT_FALSE(nan_value > sourcemeta::core::Decimal{5});
  EXPECT_FALSE(nan_value > sourcemeta::core::Decimal::negative_infinity());
}

TEST(compare_nan_not_less_equal_anything) {
  const auto nan_value{sourcemeta::core::Decimal::nan()};
  EXPECT_FALSE(nan_value <= sourcemeta::core::Decimal{5});
}

TEST(compare_nan_not_greater_equal_anything) {
  const auto nan_value{sourcemeta::core::Decimal::nan()};
  EXPECT_FALSE(nan_value >= sourcemeta::core::Decimal{5});
}

TEST(compare_nan_not_equal_finite) {
  const auto nan_value{sourcemeta::core::Decimal::nan()};
  EXPECT_NE(nan_value, sourcemeta::core::Decimal{0});
  EXPECT_NE(nan_value, sourcemeta::core::Decimal{42});
}

TEST(compare_nan_not_equal_infinity) {
  const auto nan_value{sourcemeta::core::Decimal::nan()};
  EXPECT_NE(nan_value, sourcemeta::core::Decimal::infinity());
  EXPECT_NE(nan_value, sourcemeta::core::Decimal::negative_infinity());
}

TEST(compare_infinity_equal_infinity) {
  EXPECT_EQ(sourcemeta::core::Decimal::infinity(),
            sourcemeta::core::Decimal::infinity());
}

TEST(compare_negative_infinity_equal_negative_infinity) {
  EXPECT_EQ(sourcemeta::core::Decimal::negative_infinity(),
            sourcemeta::core::Decimal::negative_infinity());
}

TEST(compare_infinity_not_equal_negative_infinity) {
  EXPECT_NE(sourcemeta::core::Decimal::infinity(),
            sourcemeta::core::Decimal::negative_infinity());
}

TEST(compare_infinity_greater_than_finite) {
  EXPECT_TRUE(sourcemeta::core::Decimal::infinity() >
              sourcemeta::core::Decimal{999999});
}

TEST(compare_negative_infinity_less_than_finite) {
  EXPECT_TRUE(sourcemeta::core::Decimal::negative_infinity() <
              sourcemeta::core::Decimal{-999999});
}

TEST(compare_infinity_greater_than_large_number) {
  EXPECT_TRUE(sourcemeta::core::Decimal::infinity() >
              sourcemeta::core::Decimal{"9e999999"});
}

TEST(compare_negative_infinity_less_than_large_negative) {
  EXPECT_TRUE(sourcemeta::core::Decimal::negative_infinity() <
              sourcemeta::core::Decimal{"-9e999999"});
}

TEST(compare_negative_zero_equal_zero) {
  EXPECT_EQ(sourcemeta::core::Decimal{"-0"}, sourcemeta::core::Decimal{0});
}

TEST(compare_negative_zero_less_equal_zero) {
  EXPECT_TRUE(sourcemeta::core::Decimal{"-0"} <= sourcemeta::core::Decimal{0});
}

TEST(compare_negative_zero_greater_equal_zero) {
  EXPECT_TRUE(sourcemeta::core::Decimal{"-0"} >= sourcemeta::core::Decimal{0});
}

TEST(compare_very_different_magnitudes) {
  EXPECT_TRUE(sourcemeta::core::Decimal{"1e-300"} <
              sourcemeta::core::Decimal{"1e300"});
}

TEST(compare_adjacent_values) {
  EXPECT_TRUE(sourcemeta::core::Decimal{"1.000000000000000"} <
              sourcemeta::core::Decimal{"1.000000000000001"});
}

TEST(compare_sign_difference) {
  EXPECT_TRUE(sourcemeta::core::Decimal{5} > sourcemeta::core::Decimal{-5});
  EXPECT_TRUE(sourcemeta::core::Decimal{-5} < sourcemeta::core::Decimal{5});
}

TEST(compare_reflexive_zero) {
  const sourcemeta::core::Decimal value{0};
  EXPECT_EQ(value, value);
}

TEST(compare_reflexive_positive) {
  const sourcemeta::core::Decimal value{42};
  EXPECT_EQ(value, value);
}

TEST(compare_reflexive_negative) {
  const sourcemeta::core::Decimal value{-1};
  EXPECT_EQ(value, value);
}

TEST(compare_reflexive_decimal) {
  const sourcemeta::core::Decimal value{"3.14"};
  EXPECT_EQ(value, value);
}

TEST(compare_symmetric) {
  const sourcemeta::core::Decimal small{3};
  const sourcemeta::core::Decimal large{7};
  EXPECT_TRUE(small < large);
  EXPECT_TRUE(large > small);
}

TEST(compare_transitive) {
  const sourcemeta::core::Decimal first{1};
  const sourcemeta::core::Decimal second{5};
  const sourcemeta::core::Decimal third{10};
  EXPECT_TRUE(first < second);
  EXPECT_TRUE(second < third);
  EXPECT_TRUE(first < third);
}

TEST(compare_positive_greater_than_zero) {
  EXPECT_TRUE(sourcemeta::core::Decimal{1} > sourcemeta::core::Decimal{0});
}

TEST(compare_negative_less_than_zero) {
  EXPECT_TRUE(sourcemeta::core::Decimal{-1} < sourcemeta::core::Decimal{0});
}

TEST(compare_zero_equals_zero) {
  EXPECT_EQ(sourcemeta::core::Decimal{0}, sourcemeta::core::Decimal{0});
}

TEST(divisible_by_zero_dividend_nonzero_divisor) {
  const sourcemeta::core::Decimal dividend{0};
  const sourcemeta::core::Decimal divisor{5};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_zero_dividend_zero_divisor) {
  const sourcemeta::core::Decimal dividend{0};
  const sourcemeta::core::Decimal divisor{0};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

TEST(divisible_by_negative_divisor_true) {
  const sourcemeta::core::Decimal dividend{10};
  const sourcemeta::core::Decimal divisor{-5};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_negative_divisor_false) {
  const sourcemeta::core::Decimal dividend{10};
  const sourcemeta::core::Decimal divisor{-3};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

TEST(divisible_by_both_negative_true) {
  const sourcemeta::core::Decimal dividend{-10};
  const sourcemeta::core::Decimal divisor{-5};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_both_negative_false) {
  const sourcemeta::core::Decimal dividend{-7};
  const sourcemeta::core::Decimal divisor{-3};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

TEST(divisible_by_fractional_tenth_true) {
  const sourcemeta::core::Decimal dividend{"1.0"};
  const sourcemeta::core::Decimal divisor{"0.1"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_fractional_tenth_false_repeating) {
  const sourcemeta::core::Decimal dividend{"1.0"};
  const sourcemeta::core::Decimal divisor{"0.3"};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

TEST(divisible_by_fractional_quarter_true) {
  const sourcemeta::core::Decimal dividend{"0.75"};
  const sourcemeta::core::Decimal divisor{"0.25"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_fractional_hundredth_true) {
  const sourcemeta::core::Decimal dividend{"0.1"};
  const sourcemeta::core::Decimal divisor{"0.01"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_one_tenth) {
  const sourcemeta::core::Decimal dividend{1};
  const sourcemeta::core::Decimal divisor{"0.1"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_two_tenths) {
  const sourcemeta::core::Decimal dividend{2};
  const sourcemeta::core::Decimal divisor{"0.1"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_three_tenths_true) {
  const sourcemeta::core::Decimal dividend{"0.3"};
  const sourcemeta::core::Decimal divisor{"0.1"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_six_tenths_by_two_tenths_true) {
  const sourcemeta::core::Decimal dividend{"0.6"};
  const sourcemeta::core::Decimal divisor{"0.2"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_twelve_tenths_by_four_tenths_true) {
  const sourcemeta::core::Decimal dividend{"1.2"};
  const sourcemeta::core::Decimal divisor{"0.4"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_ten_by_tenth_true) {
  const sourcemeta::core::Decimal dividend{10};
  const sourcemeta::core::Decimal divisor{"0.1"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_ten_by_third_false) {
  const sourcemeta::core::Decimal dividend{10};
  const sourcemeta::core::Decimal divisor{"0.3"};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

TEST(divisible_by_one_by_thousandth_true) {
  const sourcemeta::core::Decimal dividend{1};
  const sourcemeta::core::Decimal divisor{"0.001"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_hundredths_true) {
  const sourcemeta::core::Decimal dividend{"0.0075"};
  const sourcemeta::core::Decimal divisor{"0.0001"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_hundredths_false) {
  const sourcemeta::core::Decimal dividend{"0.00751"};
  const sourcemeta::core::Decimal divisor{"0.0001"};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

TEST(divisible_by_hundred_by_hundredth_true) {
  const sourcemeta::core::Decimal dividend{100};
  const sourcemeta::core::Decimal divisor{"0.01"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_tiny_self_divisible) {
  const sourcemeta::core::Decimal dividend{"0.0000001"};
  const sourcemeta::core::Decimal divisor{"0.0000001"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_large_integer_by_three_true) {
  const sourcemeta::core::Decimal dividend{"999999999999999999"};
  const sourcemeta::core::Decimal divisor{3};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_large_integer_by_three_false) {
  const sourcemeta::core::Decimal dividend{"999999999999999997"};
  const sourcemeta::core::Decimal divisor{3};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

TEST(divisible_by_large_quotient_exceeding_int64) {
  const sourcemeta::core::Decimal dividend{"99999999999999999999999999"};
  const sourcemeta::core::Decimal divisor{1};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_different_scale_alignment) {
  const sourcemeta::core::Decimal dividend{"1000000.000000"};
  const sourcemeta::core::Decimal divisor{"0.000001"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_seven_point_five_by_two_point_five_true) {
  const sourcemeta::core::Decimal dividend{"7.5"};
  const sourcemeta::core::Decimal divisor{"2.5"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_mixed_integer_decimal_true) {
  const sourcemeta::core::Decimal dividend{10};
  const sourcemeta::core::Decimal divisor{"2.5"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_mixed_integer_decimal_false) {
  const sourcemeta::core::Decimal dividend{10};
  const sourcemeta::core::Decimal divisor{"3.3"};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

TEST(divisible_by_point_zero_zero_seven_five_by_point_zero_zero_zero_one_true) {
  const sourcemeta::core::Decimal dividend{"0.0075"};
  const sourcemeta::core::Decimal divisor{"0.0001"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(
    divisible_by_point_zero_zero_seven_five_one_by_point_zero_zero_zero_one_false) {
  const sourcemeta::core::Decimal dividend{"0.00751"};
  const sourcemeta::core::Decimal divisor{"0.0001"};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

TEST(divisible_by_infinity_dividend) {
  const auto dividend{sourcemeta::core::Decimal::infinity()};
  const sourcemeta::core::Decimal divisor{5};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

TEST(divisible_by_infinity_divisor) {
  const sourcemeta::core::Decimal dividend{5};
  const auto divisor{sourcemeta::core::Decimal::infinity()};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

TEST(divisible_by_nan_dividend) {
  const auto dividend{sourcemeta::core::Decimal::nan()};
  const sourcemeta::core::Decimal divisor{5};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

TEST(parse_leading_zeros) {
  const sourcemeta::core::Decimal value{"007"};
  EXPECT_EQ(value, sourcemeta::core::Decimal{7});
}

TEST(parse_leading_zeros_decimal) {
  const sourcemeta::core::Decimal value{"00.5"};
  EXPECT_EQ(value, sourcemeta::core::Decimal{"0.5"});
}

TEST(parse_explicit_plus_sign) {
  const sourcemeta::core::Decimal value{"+123"};
  EXPECT_EQ(value, sourcemeta::core::Decimal{123});
}

TEST(parse_explicit_plus_zero) {
  const sourcemeta::core::Decimal value{"+0"};
  EXPECT_EQ(value, sourcemeta::core::Decimal{0});
}

TEST(parse_explicit_plus_decimal) {
  const sourcemeta::core::Decimal value{"+1.5"};
  EXPECT_EQ(value, sourcemeta::core::Decimal{"1.5"});
}

TEST(parse_scientific_uppercase_no_sign) {
  const sourcemeta::core::Decimal value{"1E10"};
  EXPECT_EQ(value, sourcemeta::core::Decimal{"10000000000"});
}

TEST(parse_scientific_lowercase_no_sign) {
  const sourcemeta::core::Decimal value{"1e10"};
  EXPECT_EQ(value, sourcemeta::core::Decimal{"10000000000"});
}

TEST(parse_scientific_uppercase_plus) {
  const sourcemeta::core::Decimal value{"1E+10"};
  EXPECT_EQ(value, sourcemeta::core::Decimal{"10000000000"});
}

TEST(parse_scientific_lowercase_plus) {
  const sourcemeta::core::Decimal value{"1e+10"};
  EXPECT_EQ(value, sourcemeta::core::Decimal{"10000000000"});
}

TEST(parse_scientific_uppercase_minus) {
  const sourcemeta::core::Decimal value{"1E-10"};
  EXPECT_EQ(value, sourcemeta::core::Decimal{"0.0000000001"});
}

TEST(parse_scientific_lowercase_minus) {
  const sourcemeta::core::Decimal value{"1e-10"};
  EXPECT_EQ(value, sourcemeta::core::Decimal{"0.0000000001"});
}

TEST(parse_bare_decimal_point_leading) {
  const sourcemeta::core::Decimal value{".5"};
  EXPECT_EQ(value, sourcemeta::core::Decimal{"0.5"});
}

TEST(parse_bare_decimal_point_leading_negative) {
  const sourcemeta::core::Decimal value{"-.5"};
  EXPECT_EQ(value, sourcemeta::core::Decimal{"-0.5"});
}

TEST(parse_bare_decimal_point_trailing) {
  const sourcemeta::core::Decimal value{"5."};
  EXPECT_EQ(value, sourcemeta::core::Decimal{5});
}

TEST(parse_bare_decimal_point_trailing_negative) {
  const sourcemeta::core::Decimal value{"-5."};
  EXPECT_EQ(value, sourcemeta::core::Decimal{-5});
}

TEST(parse_zero_point_zero) {
  const sourcemeta::core::Decimal value{"0.0"};
  EXPECT_TRUE(value.is_zero());
}

TEST(parse_zero_point_zero_zero) {
  const sourcemeta::core::Decimal value{"0.00"};
  EXPECT_TRUE(value.is_zero());
}

TEST(parse_zero_e_zero) {
  const sourcemeta::core::Decimal value{"0e0"};
  EXPECT_TRUE(value.is_zero());
}

TEST(parse_negative_zero) {
  const sourcemeta::core::Decimal value{"-0"};
  EXPECT_TRUE(value.is_signed());
  EXPECT_TRUE(value.is_zero());
}

TEST(parse_negative_zero_point_zero) {
  const sourcemeta::core::Decimal value{"-0.0"};
  EXPECT_TRUE(value.is_signed());
  EXPECT_TRUE(value.is_zero());
}

TEST(parse_plus_zero) {
  const sourcemeta::core::Decimal value{"+0"};
  EXPECT_EQ(value, sourcemeta::core::Decimal{0});
  EXPECT_FALSE(value.is_signed());
}

TEST(parse_zero_with_large_positive_exponent) {
  const sourcemeta::core::Decimal value{"0e100"};
  EXPECT_TRUE(value.is_zero());
}

TEST(parse_zero_with_large_negative_exponent) {
  const sourcemeta::core::Decimal value{"0e-100"};
  EXPECT_TRUE(value.is_zero());
}

TEST(parse_special_nan) {
  EXPECT_TRUE(sourcemeta::core::Decimal{"NaN"}.is_nan());
  EXPECT_TRUE(sourcemeta::core::Decimal{"nan"}.is_nan());
  EXPECT_TRUE(sourcemeta::core::Decimal{"NAN"}.is_nan());
}

TEST(parse_special_infinity) {
  EXPECT_TRUE(sourcemeta::core::Decimal{"Infinity"}.is_infinite());
  EXPECT_TRUE(sourcemeta::core::Decimal{"infinity"}.is_infinite());
  EXPECT_TRUE(sourcemeta::core::Decimal{"INFINITY"}.is_infinite());
}

TEST(parse_special_negative_infinity) {
  const sourcemeta::core::Decimal value{"-Infinity"};
  EXPECT_TRUE(value.is_infinite());
  EXPECT_TRUE(value.is_signed());
}

TEST(parse_special_inf_shorthand) {
  EXPECT_TRUE(sourcemeta::core::Decimal{"Inf"}.is_infinite());
}

TEST(parse_special_negative_inf_shorthand) {
  const sourcemeta::core::Decimal value{"-Inf"};
  EXPECT_TRUE(value.is_infinite());
  EXPECT_TRUE(value.is_signed());
}

TEST(parse_special_plus_infinity) {
  EXPECT_TRUE(sourcemeta::core::Decimal{"+Infinity"}.is_infinite());
  EXPECT_TRUE(sourcemeta::core::Decimal{"+Inf"}.is_infinite());
}

TEST(parse_many_digits_integer) {
  const sourcemeta::core::Decimal value{
      "12345678901234567890123456789012345678901234567890"};
  EXPECT_FALSE(value.is_zero());
  EXPECT_TRUE(value.is_finite());
}

TEST(parse_many_digits_fractional) {
  const sourcemeta::core::Decimal value{
      "0.12345678901234567890123456789012345678901234567890"};
  EXPECT_FALSE(value.is_zero());
  EXPECT_TRUE(value.is_finite());
}

TEST(parse_very_large_exponent) {
  const sourcemeta::core::Decimal value{"1e999999"};
  EXPECT_FALSE(value.is_zero());
  EXPECT_TRUE(value.is_finite());
}

TEST(parse_very_large_negative_exponent) {
  const sourcemeta::core::Decimal value{"1e-999999"};
  EXPECT_FALSE(value.is_zero());
  EXPECT_TRUE(value.is_finite());
}

TEST(parse_reject_whitespace_leading) {
  try {
    const sourcemeta::core::Decimal value{" 123"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(parse_reject_whitespace_trailing) {
  try {
    const sourcemeta::core::Decimal value{"123 "};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(parse_reject_whitespace_both) {
  try {
    const sourcemeta::core::Decimal value{" 123 "};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(parse_reject_bare_dot) {
  try {
    const sourcemeta::core::Decimal value{"."};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(parse_reject_bare_e) {
  try {
    const sourcemeta::core::Decimal value{"e5"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(parse_reject_double_dots) {
  try {
    const sourcemeta::core::Decimal value{"1.2.3"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(parse_reject_double_negative) {
  try {
    const sourcemeta::core::Decimal value{"--1"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(parse_reject_double_plus) {
  try {
    const sourcemeta::core::Decimal value{"++1"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(parse_reject_e_plus_only) {
  try {
    const sourcemeta::core::Decimal value{"1e+"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(parse_reject_e_minus_only) {
  try {
    const sourcemeta::core::Decimal value{"1e-"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(parse_reject_double_e) {
  try {
    const sourcemeta::core::Decimal value{"1ee5"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(parse_reject_trailing_alpha) {
  try {
    const sourcemeta::core::Decimal value{"123abc"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(to_string_zero) {
  const sourcemeta::core::Decimal value{0};
  EXPECT_EQ(value.to_string(), "0");
}

TEST(to_string_negative_zero) {
  const sourcemeta::core::Decimal value{"-0"};
  EXPECT_EQ(value.to_string(), "-0");
}

TEST(to_string_zero_point_zero) {
  const sourcemeta::core::Decimal value{"0.0"};
  EXPECT_EQ(value.to_string(), "0.0");
}

TEST(to_string_trailing_zeros_preserved) {
  const sourcemeta::core::Decimal value{"1.000"};
  EXPECT_EQ(value.to_string(), "1.000");
}

TEST(to_string_very_small_decimal) {
  const sourcemeta::core::Decimal value{"0.000000001"};
  EXPECT_EQ(value.to_string(), "1e-9");
}

TEST(to_string_nan) {
  EXPECT_EQ(sourcemeta::core::Decimal::nan().to_string(), "NaN");
}

TEST(to_string_infinity) {
  EXPECT_EQ(sourcemeta::core::Decimal::infinity().to_string(), "Infinity");
}

TEST(to_string_negative_infinity) {
  EXPECT_EQ(sourcemeta::core::Decimal::negative_infinity().to_string(),
            "-Infinity");
}

TEST(to_string_from_exponent_form) {
  const sourcemeta::core::Decimal value{"1e5"};
  EXPECT_EQ(value.to_string(), "100e+3");
}

TEST(to_scientific_string_large_integer) {
  const sourcemeta::core::Decimal value{1000000};
  EXPECT_EQ(value.to_scientific_string(), "1.000000e+6");
}

TEST(to_scientific_string_small_decimal) {
  const sourcemeta::core::Decimal value{"0.001"};
  EXPECT_EQ(value.to_scientific_string(), "1e-3");
}

TEST(to_scientific_string_negative) {
  const sourcemeta::core::Decimal value{-42};
  EXPECT_EQ(value.to_scientific_string(), "-4.2e+1");
}

TEST(to_scientific_string_nan) {
  EXPECT_EQ(sourcemeta::core::Decimal::nan().to_scientific_string(), "NaN");
}

TEST(to_scientific_string_infinity) {
  EXPECT_EQ(sourcemeta::core::Decimal::infinity().to_scientific_string(),
            "Infinity");
}

TEST(to_scientific_string_negative_infinity) {
  EXPECT_EQ(
      sourcemeta::core::Decimal::negative_infinity().to_scientific_string(),
      "-Infinity");
}

TEST(to_scientific_string_zero) {
  const sourcemeta::core::Decimal value{0};
  EXPECT_EQ(value.to_scientific_string(), "0e+0");
}

TEST(roundtrip_to_string_parse_integer) {
  const sourcemeta::core::Decimal value{42};
  EXPECT_EQ(sourcemeta::core::Decimal{value.to_string()}, value);
}

TEST(roundtrip_to_string_parse_decimal) {
  const sourcemeta::core::Decimal value{"3.14"};
  EXPECT_EQ(sourcemeta::core::Decimal{value.to_string()}, value);
}

TEST(roundtrip_to_string_parse_negative) {
  const sourcemeta::core::Decimal value{"-999.999"};
  EXPECT_EQ(sourcemeta::core::Decimal{value.to_string()}, value);
}

TEST(roundtrip_to_string_parse_large) {
  const sourcemeta::core::Decimal value{"123456789012345678901234567890"};
  EXPECT_EQ(sourcemeta::core::Decimal{value.to_string()}, value);
}

TEST(roundtrip_to_string_parse_small) {
  const sourcemeta::core::Decimal value{"0.000000001"};
  EXPECT_EQ(sourcemeta::core::Decimal{value.to_string()}, value);
}

TEST(add_infinity_to_infinity) {
  const auto result{sourcemeta::core::Decimal::infinity() +
                    sourcemeta::core::Decimal::infinity()};
  EXPECT_TRUE(result.is_infinite());
  EXPECT_FALSE(result.is_signed());
}

TEST(add_infinity_to_finite) {
  const auto result{sourcemeta::core::Decimal::infinity() +
                    sourcemeta::core::Decimal{5}};
  EXPECT_TRUE(result.is_infinite());
  EXPECT_FALSE(result.is_signed());
}

TEST(add_negative_infinity_to_negative_infinity) {
  const auto result{sourcemeta::core::Decimal::negative_infinity() +
                    sourcemeta::core::Decimal::negative_infinity()};
  EXPECT_TRUE(result.is_infinite());
  EXPECT_TRUE(result.is_signed());
}

TEST(subtract_infinity_from_infinity_produces_nan) {
  const auto result{sourcemeta::core::Decimal::infinity() -
                    sourcemeta::core::Decimal::infinity()};
  EXPECT_TRUE(result.is_nan());
}

TEST(multiply_infinity_by_positive) {
  const auto result{sourcemeta::core::Decimal::infinity() *
                    sourcemeta::core::Decimal{5}};
  EXPECT_TRUE(result.is_infinite());
  EXPECT_FALSE(result.is_signed());
}

TEST(multiply_infinity_by_negative) {
  const auto result{sourcemeta::core::Decimal::infinity() *
                    sourcemeta::core::Decimal{-5}};
  EXPECT_TRUE(result.is_infinite());
  EXPECT_TRUE(result.is_signed());
}

TEST(multiply_infinity_by_zero_produces_nan) {
  const auto result{sourcemeta::core::Decimal::infinity() *
                    sourcemeta::core::Decimal{0}};
  EXPECT_TRUE(result.is_nan());
}

TEST(divide_finite_by_infinity) {
  const auto result{sourcemeta::core::Decimal{5} /
                    sourcemeta::core::Decimal::infinity()};
  EXPECT_TRUE(result.is_zero());
}

TEST(divide_infinity_by_finite) {
  const auto result{sourcemeta::core::Decimal::infinity() /
                    sourcemeta::core::Decimal{5}};
  EXPECT_TRUE(result.is_infinite());
  EXPECT_FALSE(result.is_signed());
}

TEST(divide_infinity_by_infinity_throws) {
  try {
    const auto result{sourcemeta::core::Decimal::infinity() /
                      sourcemeta::core::Decimal::infinity()};
    FAIL();
  } catch (const sourcemeta::core::NumericInvalidOperationError &error) {
    EXPECT_STREQ(error.what(), "Invalid numeric operation");
  }
}

TEST(add_nan_propagates) {
  const auto result{sourcemeta::core::Decimal::nan() +
                    sourcemeta::core::Decimal{5}};
  EXPECT_TRUE(result.is_nan());
}

TEST(multiply_nan_propagates) {
  const auto result{sourcemeta::core::Decimal::nan() *
                    sourcemeta::core::Decimal{5}};
  EXPECT_TRUE(result.is_nan());
}

TEST(divide_nan_propagates) {
  const auto result{sourcemeta::core::Decimal::nan() /
                    sourcemeta::core::Decimal{5}};
  EXPECT_TRUE(result.is_nan());
}

TEST(subtract_nan_propagates) {
  const auto result{sourcemeta::core::Decimal::nan() -
                    sourcemeta::core::Decimal{5}};
  EXPECT_TRUE(result.is_nan());
}

TEST(add_different_scales) {
  EXPECT_EQ(sourcemeta::core::Decimal{"1.0"} + sourcemeta::core::Decimal{2},
            sourcemeta::core::Decimal{3});
  EXPECT_EQ(sourcemeta::core::Decimal{"10.00"} -
                sourcemeta::core::Decimal{"9.9"},
            sourcemeta::core::Decimal{"0.10"});
}

TEST(subtract_different_scales) {
  EXPECT_EQ(sourcemeta::core::Decimal{"10.000"} -
                sourcemeta::core::Decimal{"0.1"},
            sourcemeta::core::Decimal{"9.900"});
}

TEST(add_classic_fp_trouble_exact_in_decimal) {
  const auto result{sourcemeta::core::Decimal{"0.1"} +
                    sourcemeta::core::Decimal{"0.2"}};
  EXPECT_EQ(result, sourcemeta::core::Decimal{"0.3"});
}

TEST(commutativity_addition) {
  const sourcemeta::core::Decimal first{"3.14"};
  const sourcemeta::core::Decimal second{"2.71"};
  EXPECT_EQ(first + second, second + first);
}

TEST(commutativity_multiplication) {
  const sourcemeta::core::Decimal first{"3.14"};
  const sourcemeta::core::Decimal second{"2.71"};
  EXPECT_EQ(first * second, second * first);
}

TEST(additive_identity_positive) {
  EXPECT_EQ(sourcemeta::core::Decimal{42} + sourcemeta::core::Decimal{0},
            sourcemeta::core::Decimal{42});
}

TEST(additive_identity_negative) {
  EXPECT_EQ(sourcemeta::core::Decimal{-17} + sourcemeta::core::Decimal{0},
            sourcemeta::core::Decimal{-17});
}

TEST(additive_identity_decimal) {
  EXPECT_EQ(sourcemeta::core::Decimal{"3.14"} + sourcemeta::core::Decimal{0},
            sourcemeta::core::Decimal{"3.14"});
}

TEST(additive_identity_large) {
  EXPECT_EQ(sourcemeta::core::Decimal{"1e100"} + sourcemeta::core::Decimal{0},
            sourcemeta::core::Decimal{"1e100"});
}

TEST(multiplicative_identity_positive) {
  EXPECT_EQ(sourcemeta::core::Decimal{42} * sourcemeta::core::Decimal{1},
            sourcemeta::core::Decimal{42});
}

TEST(multiplicative_identity_negative) {
  EXPECT_EQ(sourcemeta::core::Decimal{-17} * sourcemeta::core::Decimal{1},
            sourcemeta::core::Decimal{-17});
}

TEST(multiplicative_identity_decimal) {
  EXPECT_EQ(sourcemeta::core::Decimal{"3.14"} * sourcemeta::core::Decimal{1},
            sourcemeta::core::Decimal{"3.14"});
}

TEST(multiplicative_identity_large) {
  EXPECT_EQ(sourcemeta::core::Decimal{"1e100"} * sourcemeta::core::Decimal{1},
            sourcemeta::core::Decimal{"1e100"});
}

TEST(subtract_from_zero_equals_negation) {
  const sourcemeta::core::Decimal zero{0};
  const sourcemeta::core::Decimal value{42};
  EXPECT_EQ(zero - value, -value);
}

TEST(divide_self_equals_one_positive) {
  const sourcemeta::core::Decimal value{42};
  EXPECT_EQ(value / value, sourcemeta::core::Decimal{1});
}

TEST(divide_self_equals_one_negative) {
  const sourcemeta::core::Decimal value{-17};
  EXPECT_EQ(value / value, sourcemeta::core::Decimal{1});
}

TEST(divide_self_equals_one_decimal) {
  const sourcemeta::core::Decimal value{"3.14"};
  EXPECT_EQ(value / value, sourcemeta::core::Decimal{1});
}

TEST(divide_self_equals_one_small) {
  const sourcemeta::core::Decimal value{"0.001"};
  EXPECT_EQ(value / value, sourcemeta::core::Decimal{1});
}

TEST(modulo_negative_divisor) {
  const sourcemeta::core::Decimal result{sourcemeta::core::Decimal{17} %
                                         sourcemeta::core::Decimal{-5}};
  EXPECT_EQ(result, sourcemeta::core::Decimal{2});
}

TEST(modulo_both_negative) {
  const sourcemeta::core::Decimal result{sourcemeta::core::Decimal{-17} %
                                         sourcemeta::core::Decimal{-5}};
  EXPECT_EQ(result, sourcemeta::core::Decimal{-2});
}

TEST(modulo_decimal_operands) {
  EXPECT_EQ(sourcemeta::core::Decimal{"10.5"} % sourcemeta::core::Decimal{3},
            sourcemeta::core::Decimal{"1.5"});
  EXPECT_EQ(sourcemeta::core::Decimal{"7.5"} % sourcemeta::core::Decimal{"2.5"},
            sourcemeta::core::Decimal{"0.0"});
}

TEST(modulo_result_zero) {
  EXPECT_EQ(sourcemeta::core::Decimal{100} % sourcemeta::core::Decimal{25},
            sourcemeta::core::Decimal{0});
}

TEST(modulo_zero_dividend) {
  EXPECT_EQ(sourcemeta::core::Decimal{0} % sourcemeta::core::Decimal{5},
            sourcemeta::core::Decimal{0});
}

TEST(modulo_dividend_less_than_divisor) {
  EXPECT_EQ(sourcemeta::core::Decimal{3} % sourcemeta::core::Decimal{7},
            sourcemeta::core::Decimal{3});
}

TEST(modulo_dividend_equals_divisor) {
  EXPECT_EQ(sourcemeta::core::Decimal{7} % sourcemeta::core::Decimal{7},
            sourcemeta::core::Decimal{0});
}

TEST(is_int32_below_min_boundary) {
  const sourcemeta::core::Decimal value{"-2147483649"};
  EXPECT_FALSE(value.is_int32());
}

TEST(is_int32_above_max_boundary) {
  const sourcemeta::core::Decimal value{"2147483648"};
  EXPECT_FALSE(value.is_int32());
}

TEST(is_int64_at_min_boundary) {
  const sourcemeta::core::Decimal value{"-9223372036854775808"};
  EXPECT_TRUE(value.is_int64());
}

TEST(is_int64_below_min_boundary) {
  const sourcemeta::core::Decimal value{"-9223372036854775809"};
  EXPECT_FALSE(value.is_int64());
}

TEST(is_int64_at_max_boundary) {
  const sourcemeta::core::Decimal value{"9223372036854775807"};
  EXPECT_TRUE(value.is_int64());
}

TEST(is_int64_above_max_boundary) {
  const sourcemeta::core::Decimal value{"9223372036854775808"};
  EXPECT_FALSE(value.is_int64());
}

TEST(is_uint32_at_zero) {
  const sourcemeta::core::Decimal value{0};
  EXPECT_TRUE(value.is_uint32());
}

TEST(is_uint64_at_zero) {
  const sourcemeta::core::Decimal value{0};
  EXPECT_TRUE(value.is_uint64());
}

TEST(to_int32_at_boundaries) {
  const sourcemeta::core::Decimal min_value{
      static_cast<std::int64_t>(std::numeric_limits<std::int32_t>::min())};
  const sourcemeta::core::Decimal max_value{
      std::numeric_limits<std::int32_t>::max()};
  EXPECT_EQ(min_value.to_int32(), std::numeric_limits<std::int32_t>::min());
  EXPECT_EQ(max_value.to_int32(), std::numeric_limits<std::int32_t>::max());
}

TEST(to_int64_at_boundaries) {
  const sourcemeta::core::Decimal min_value{"-9223372036854775808"};
  const sourcemeta::core::Decimal max_value{"9223372036854775807"};
  EXPECT_EQ(min_value.to_int64(), std::numeric_limits<std::int64_t>::min());
  EXPECT_EQ(max_value.to_int64(), std::numeric_limits<std::int64_t>::max());
}

TEST(to_uint32_at_boundaries) {
  const sourcemeta::core::Decimal zero{0};
  const sourcemeta::core::Decimal max_value{
      std::numeric_limits<std::uint32_t>::max()};
  EXPECT_EQ(zero.to_uint32(), 0U);
  EXPECT_EQ(max_value.to_uint32(), std::numeric_limits<std::uint32_t>::max());
}

TEST(to_uint64_at_boundaries) {
  const sourcemeta::core::Decimal zero{0};
  const sourcemeta::core::Decimal max_value{"18446744073709551615"};
  EXPECT_EQ(zero.to_uint64(), 0ULL);
  EXPECT_EQ(max_value.to_uint64(), std::numeric_limits<std::uint64_t>::max());
}

TEST(int_conversion_value_with_exponent_resolves_to_boundary) {
  const sourcemeta::core::Decimal value{"1e19"};
  EXPECT_FALSE(value.is_integer());
  EXPECT_TRUE(value.is_integral());
  EXPECT_FALSE(value.is_int64());
  EXPECT_TRUE(value.is_uint64());
}

TEST(int_conversion_negative_zero_gives_zero) {
  const sourcemeta::core::Decimal value{"-0"};
  EXPECT_TRUE(value.is_integer());
  EXPECT_EQ(value.to_int64(), 0);
}

TEST(int_conversion_power_of_ten_boundaries) {
  const sourcemeta::core::Decimal value{"10000000000000000000"};
  EXPECT_TRUE(value.is_integer());
  EXPECT_FALSE(value.is_int64());
  EXPECT_TRUE(value.is_uint64());
}

TEST(construct_from_int64_min) {
  const sourcemeta::core::Decimal value{
      std::numeric_limits<std::int64_t>::min()};
  EXPECT_TRUE(value.is_signed());
  EXPECT_TRUE(value.is_integer());
  EXPECT_TRUE(value.is_int64());
  EXPECT_EQ(value.to_int64(), std::numeric_limits<std::int64_t>::min());
}

TEST(construct_from_int64_max) {
  const sourcemeta::core::Decimal value{
      std::numeric_limits<std::int64_t>::max()};
  EXPECT_FALSE(value.is_signed());
  EXPECT_TRUE(value.is_integer());
  EXPECT_TRUE(value.is_int64());
  EXPECT_EQ(value.to_int64(), std::numeric_limits<std::int64_t>::max());
}

TEST(construct_from_uint64_max) {
  const sourcemeta::core::Decimal value{
      std::numeric_limits<std::uint64_t>::max()};
  EXPECT_FALSE(value.is_signed());
  EXPECT_TRUE(value.is_integer());
  EXPECT_TRUE(value.is_uint64());
  EXPECT_EQ(value.to_uint64(), std::numeric_limits<std::uint64_t>::max());
}

TEST(construct_from_int8) {
  const sourcemeta::core::Decimal value{static_cast<std::int8_t>(-42)};
  EXPECT_EQ(value, sourcemeta::core::Decimal{-42});
}

TEST(construct_from_int16) {
  const sourcemeta::core::Decimal value{static_cast<std::int16_t>(-1000)};
  EXPECT_EQ(value, sourcemeta::core::Decimal{-1000});
}

TEST(construct_from_uint8) {
  const sourcemeta::core::Decimal value{static_cast<std::uint8_t>(255)};
  EXPECT_EQ(value, sourcemeta::core::Decimal{255});
}

TEST(construct_from_uint16) {
  const sourcemeta::core::Decimal value{static_cast<std::uint16_t>(65535)};
  EXPECT_EQ(value, sourcemeta::core::Decimal{65535});
}

TEST(construct_from_int32) {
  const sourcemeta::core::Decimal value{static_cast<std::int32_t>(-2000000)};
  EXPECT_EQ(value, sourcemeta::core::Decimal{-2000000});
}

TEST(construct_from_uint32_explicit) {
  const sourcemeta::core::Decimal value{static_cast<std::uint32_t>(4000000000)};
  EXPECT_EQ(value.to_string(), "4000000000");
}

TEST(construct_from_float_nan) {
  const sourcemeta::core::Decimal value{std::nanf("")};
  EXPECT_TRUE(value.is_nan());
}

TEST(construct_from_float_infinity) {
  const sourcemeta::core::Decimal value{INFINITY};
  EXPECT_TRUE(value.is_infinite());
  EXPECT_FALSE(value.is_signed());
}

TEST(construct_from_double_nan) {
  const sourcemeta::core::Decimal value{std::nan("")};
  EXPECT_TRUE(value.is_nan());
}

TEST(construct_from_double_infinity) {
  const sourcemeta::core::Decimal value{static_cast<double>(INFINITY)};
  EXPECT_TRUE(value.is_infinite());
  EXPECT_FALSE(value.is_signed());
}

TEST(self_copy_assignment) {
  sourcemeta::core::Decimal value{42};
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wself-assign-overloaded"
#endif
  value = value;
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
  EXPECT_EQ(value, sourcemeta::core::Decimal{42});
}

TEST(self_move_assignment) {
  sourcemeta::core::Decimal value{42};
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wself-move"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wself-move"
#endif
  value = std::move(value);
#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
  EXPECT_EQ(value, sourcemeta::core::Decimal{42});
}

// A coefficient too wide for the inline storage keeps its digits elsewhere,
// and assigning one onto itself has to leave those digits where they are
TEST(self_move_assignment_of_a_wide_coefficient) {
  const std::string digits{"123456789012345678901234567890123456789"};
  sourcemeta::core::Decimal value{digits};
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wself-move"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wself-move"
#endif
  value = std::move(value);
#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
  EXPECT_EQ(value, sourcemeta::core::Decimal{digits});
}

TEST(move_from_state_is_valid) {
  sourcemeta::core::Decimal original{42};
  const sourcemeta::core::Decimal moved{std::move(original)};
  EXPECT_EQ(moved, sourcemeta::core::Decimal{42});
  original = sourcemeta::core::Decimal{99};
  EXPECT_EQ(original, sourcemeta::core::Decimal{99});
}

TEST(unary_minus_zero) {
  const sourcemeta::core::Decimal value{0};
  const auto result{-value};
  EXPECT_TRUE(result.is_zero());
}

TEST(unary_minus_negative_zero) {
  const sourcemeta::core::Decimal value{"-0"};
  const auto result{-value};
  EXPECT_TRUE(result.is_zero());
  EXPECT_FALSE(result.is_signed());
}

TEST(unary_minus_nan) {
  const auto result{-sourcemeta::core::Decimal::nan()};
  EXPECT_TRUE(result.is_nan());
}

TEST(unary_minus_infinity) {
  const auto result{-sourcemeta::core::Decimal::infinity()};
  EXPECT_TRUE(result.is_infinite());
  EXPECT_TRUE(result.is_signed());
}

TEST(unary_minus_negative_infinity) {
  const auto result{-sourcemeta::core::Decimal::negative_infinity()};
  EXPECT_TRUE(result.is_infinite());
  EXPECT_FALSE(result.is_signed());
}

TEST(unary_plus_negative) {
  const sourcemeta::core::Decimal value{-5};
  EXPECT_EQ(+value, sourcemeta::core::Decimal{-5});
}

TEST(unary_plus_nan) {
  const auto result{+sourcemeta::core::Decimal::nan()};
  EXPECT_TRUE(result.is_nan());
}

TEST(unary_plus_infinity) {
  const auto result{+sourcemeta::core::Decimal::infinity()};
  EXPECT_TRUE(result.is_infinite());
  EXPECT_FALSE(result.is_signed());
}

TEST(double_negation_identity_positive) {
  const sourcemeta::core::Decimal value{42};
  EXPECT_EQ(-(-value), value);
}

TEST(double_negation_identity_negative) {
  const sourcemeta::core::Decimal value{-17};
  EXPECT_EQ(-(-value), value);
}

TEST(double_negation_identity_decimal) {
  const sourcemeta::core::Decimal value{"3.14"};
  EXPECT_EQ(-(-value), value);
}

TEST(double_negation_identity_zero) {
  const sourcemeta::core::Decimal value{0};
  EXPECT_EQ(-(-value), value);
}

TEST(is_zero_zero_point_zero) {
  EXPECT_TRUE(sourcemeta::core::Decimal{"0.0"}.is_zero());
}

TEST(is_zero_zero_point_zero_zero) {
  EXPECT_TRUE(sourcemeta::core::Decimal{"0.00"}.is_zero());
}

TEST(is_zero_zero_e_five) {
  EXPECT_TRUE(sourcemeta::core::Decimal{"0e5"}.is_zero());
}

TEST(is_zero_negative_zero) {
  EXPECT_TRUE(sourcemeta::core::Decimal{"-0"}.is_zero());
}

TEST(is_zero_negative_zero_point_zero) {
  EXPECT_TRUE(sourcemeta::core::Decimal{"-0.0"}.is_zero());
}

TEST(is_zero_zero_e_hundred) {
  EXPECT_TRUE(sourcemeta::core::Decimal{"0e100"}.is_zero());
}

TEST(is_zero_zero_e_negative_hundred) {
  EXPECT_TRUE(sourcemeta::core::Decimal{"0e-100"}.is_zero());
}

TEST(is_integral_via_positive_exponent) {
  const sourcemeta::core::Decimal value{"1e10"};
  EXPECT_TRUE(value.is_integral());
}

TEST(is_integral_via_negative_exponent_resolving) {
  const sourcemeta::core::Decimal value{"100e-2"};
  EXPECT_TRUE(value.is_integral());
}

TEST(is_integral_via_negative_exponent_not_resolving) {
  const sourcemeta::core::Decimal value{"123e-3"};
  EXPECT_FALSE(value.is_integral());
}

TEST(is_integer_vs_integral_distinction) {
  const sourcemeta::core::Decimal value{"3.0"};
  EXPECT_TRUE(value.is_integral());
  EXPECT_FALSE(value.is_integer());
}

TEST(is_finite_nan) {
  EXPECT_FALSE(sourcemeta::core::Decimal::nan().is_finite());
}

TEST(is_finite_infinity) {
  EXPECT_FALSE(sourcemeta::core::Decimal::infinity().is_finite());
}

TEST(is_finite_negative_infinity) {
  EXPECT_FALSE(sourcemeta::core::Decimal::negative_infinity().is_finite());
}

TEST(is_signed_nan) {
  EXPECT_FALSE(sourcemeta::core::Decimal::nan().is_signed());
}

TEST(is_signed_infinity) {
  EXPECT_FALSE(sourcemeta::core::Decimal::infinity().is_signed());
}

TEST(is_signed_negative_infinity) {
  EXPECT_TRUE(sourcemeta::core::Decimal::negative_infinity().is_signed());
}

TEST(compound_add_self_doubles) {
  sourcemeta::core::Decimal value{25};
  value += value;
  EXPECT_EQ(value, sourcemeta::core::Decimal{50});
}

TEST(compound_subtract_self_zeros) {
  sourcemeta::core::Decimal value{25};
  value -= value;
  EXPECT_TRUE(value.is_zero());
}

TEST(compound_multiply_self_squares) {
  sourcemeta::core::Decimal value{5};
  value *= value;
  EXPECT_EQ(value, sourcemeta::core::Decimal{25});
}

TEST(compound_divide_self_gives_one) {
  sourcemeta::core::Decimal value{42};
  value /= value;
  EXPECT_EQ(value, sourcemeta::core::Decimal{1});
}

TEST(compound_modulo_self_gives_zero) {
  sourcemeta::core::Decimal value{42};
  value %= value;
  EXPECT_TRUE(value.is_zero());
}

TEST(multithreaded_parsing) {
  constexpr int NUMBER_OF_THREADS{16};
  std::vector<std::thread> threads;
  threads.reserve(NUMBER_OF_THREADS);

  for (int index = 0; index < NUMBER_OF_THREADS; index++) {
    threads.emplace_back([] {
      const sourcemeta::core::Decimal value{"3.14159265358979"};
      EXPECT_FALSE(value.is_zero());
      EXPECT_TRUE(value.is_finite());
    });
  }

  for (auto &thread : threads) {
    thread.join();
  }
}

TEST(multithreaded_stringification) {
  constexpr int NUMBER_OF_THREADS{16};
  std::vector<std::thread> threads;
  threads.reserve(NUMBER_OF_THREADS);

  for (int index = 0; index < NUMBER_OF_THREADS; index++) {
    threads.emplace_back([] {
      const sourcemeta::core::Decimal value{12345};
      EXPECT_EQ(value.to_string(), "12345");
    });
  }

  for (auto &thread : threads) {
    thread.join();
  }
}

TEST(multithreaded_comparison) {
  constexpr int NUMBER_OF_THREADS{16};
  std::vector<std::thread> threads;
  threads.reserve(NUMBER_OF_THREADS);

  for (int index = 0; index < NUMBER_OF_THREADS; index++) {
    threads.emplace_back([] {
      const sourcemeta::core::Decimal left{100};
      const sourcemeta::core::Decimal right{200};
      EXPECT_TRUE(left < right);
      EXPECT_TRUE(right > left);
      EXPECT_EQ(left, left);
    });
  }

  for (auto &thread : threads) {
    thread.join();
  }
}

TEST(multithreaded_divisibility) {
  constexpr int NUMBER_OF_THREADS{16};
  std::vector<std::thread> threads;
  threads.reserve(NUMBER_OF_THREADS);

  for (int index = 0; index < NUMBER_OF_THREADS; index++) {
    threads.emplace_back([] {
      const sourcemeta::core::Decimal dividend{100};
      const sourcemeta::core::Decimal divisor{5};
      EXPECT_TRUE(dividend.divisible_by(divisor));
    });
  }

  for (auto &thread : threads) {
    thread.join();
  }
}

TEST(multithreaded_mixed_operations) {
  constexpr int NUMBER_OF_THREADS{16};
  std::vector<std::thread> threads;
  threads.reserve(NUMBER_OF_THREADS);

  for (int index = 0; index < NUMBER_OF_THREADS; index++) {
    threads.emplace_back([index] {
      if (index % 4 == 0) {
        EXPECT_EQ(sourcemeta::core::Decimal{10} + sourcemeta::core::Decimal{5},
                  sourcemeta::core::Decimal{15});
      } else if (index % 4 == 1) {
        EXPECT_EQ(sourcemeta::core::Decimal{10} * sourcemeta::core::Decimal{3},
                  sourcemeta::core::Decimal{30});
      } else if (index % 4 == 2) {
        EXPECT_EQ(sourcemeta::core::Decimal{10} / sourcemeta::core::Decimal{2},
                  sourcemeta::core::Decimal{5});
      } else {
        EXPECT_EQ(sourcemeta::core::Decimal{"3.14"}.to_string(), "3.14");
      }
    });
  }

  for (auto &thread : threads) {
    thread.join();
  }
}

TEST(multithreaded_high_thread_count) {
  constexpr int NUMBER_OF_THREADS{32};
  std::vector<std::thread> threads;
  threads.reserve(NUMBER_OF_THREADS);

  for (int index = 0; index < NUMBER_OF_THREADS; index++) {
    threads.emplace_back([] {
      const sourcemeta::core::Decimal value{42};
      const sourcemeta::core::Decimal result{value +
                                             sourcemeta::core::Decimal{1}};
      EXPECT_EQ(result, sourcemeta::core::Decimal{43});
    });
  }

  for (auto &thread : threads) {
    thread.join();
  }
}

TEST(reduce_strips_trailing_zeros) {
  const sourcemeta::core::Decimal value{"1.200"};
  const sourcemeta::core::Decimal expected{"1.2"};
  EXPECT_EQ(value.reduce(), expected);
}

TEST(reduce_zero) {
  const sourcemeta::core::Decimal value{"0.00"};
  const sourcemeta::core::Decimal expected{0};
  EXPECT_EQ(value.reduce(), expected);
}

TEST(reduce_integer) {
  const sourcemeta::core::Decimal value{"1200"};
  const sourcemeta::core::Decimal expected{"12E+2"};
  EXPECT_EQ(value.reduce(), expected);
}

TEST(reduce_negative) {
  const sourcemeta::core::Decimal value{"-1.200"};
  const sourcemeta::core::Decimal expected{"-1.2"};
  EXPECT_EQ(value.reduce(), expected);
}

// Stripping a trailing zero from a multiple word coefficient must borrow the
// low digit of every higher word into the word below
TEST(reduce_big_coefficient_trailing_zero) {
  const sourcemeta::core::Decimal value{"123456789012345678901234567890"};
  const auto result{value.reduce()};
  EXPECT_EQ(result, value);
  EXPECT_EQ(result.to_scientific_string(),
            "1.2345678901234567890123456789e+29");
}

TEST(reduce_big_coefficient_zero_low_word) {
  const sourcemeta::core::Decimal value{"123456789012000000000000000000000"};
  const auto result{value.reduce()};
  EXPECT_EQ(result, value);
  EXPECT_EQ(result.to_scientific_string(), "1.23456789012e+32");
}

TEST(reduce_heap_coefficient_trailing_zeros) {
  const sourcemeta::core::Decimal value{
      "55555555555555555555555555555555555555500"};
  const auto result{value.reduce()};
  EXPECT_EQ(result, value);
  EXPECT_EQ(result.to_scientific_string(),
            "5.55555555555555555555555555555555555555e+40");
}

TEST(reduce_infinity) {
  EXPECT_TRUE(sourcemeta::core::Decimal::infinity().reduce().is_infinite());
}

TEST(reduce_nan) {
  EXPECT_TRUE(sourcemeta::core::Decimal::nan().reduce().is_nan());
}

TEST(logb_positive) {
  const sourcemeta::core::Decimal value{"250"};
  EXPECT_EQ(value.logb(), sourcemeta::core::Decimal{2});
}

TEST(logb_one) {
  const sourcemeta::core::Decimal value{1};
  EXPECT_EQ(value.logb(), sourcemeta::core::Decimal{0});
}

TEST(logb_fraction) {
  const sourcemeta::core::Decimal value{"0.001"};
  EXPECT_EQ(value.logb(), sourcemeta::core::Decimal{-3});
}

TEST(logb_infinity) {
  EXPECT_TRUE(sourcemeta::core::Decimal::infinity().logb().is_infinite());
  EXPECT_FALSE(sourcemeta::core::Decimal::infinity().logb().is_signed());
}

TEST(logb_zero_throws) {
  try {
    [[maybe_unused]] const auto result{sourcemeta::core::Decimal{0}.logb()};
    FAIL();
  } catch (const sourcemeta::core::NumericDivisionByZeroError &error) {
    EXPECT_STREQ(error.what(), "Division by zero");
  }
}

TEST(logb_nan) {
  EXPECT_TRUE(sourcemeta::core::Decimal::nan().logb().is_nan());
}

TEST(scale_by_positive) {
  const sourcemeta::core::Decimal value{"1.23"};
  const sourcemeta::core::Decimal scale{2};
  const sourcemeta::core::Decimal expected{"123"};
  EXPECT_EQ(value.scale_by(scale), expected);
}

TEST(scale_by_negative) {
  const sourcemeta::core::Decimal value{"123"};
  const sourcemeta::core::Decimal scale{-2};
  const sourcemeta::core::Decimal expected{"1.23"};
  EXPECT_EQ(value.scale_by(scale), expected);
}

TEST(scale_by_zero) {
  const sourcemeta::core::Decimal value{"1.23"};
  const sourcemeta::core::Decimal scale{0};
  EXPECT_EQ(value.scale_by(scale), value);
}

TEST(scale_by_infinity_passthrough) {
  const sourcemeta::core::Decimal scale{0};
  EXPECT_TRUE(
      sourcemeta::core::Decimal::infinity().scale_by(scale).is_infinite());
}

TEST(scale_by_snan_throws) {
  const sourcemeta::core::Decimal value{1};
  try {
    [[maybe_unused]] const auto result{
        value.scale_by(sourcemeta::core::Decimal::snan())};
    FAIL();
  } catch (const sourcemeta::core::NumericInvalidOperationError &error) {
    EXPECT_STREQ(error.what(), "Invalid numeric operation");
  }
}

TEST(scale_by_huge_scale_throws) {
  const sourcemeta::core::Decimal value{"1.23"};
  const sourcemeta::core::Decimal scale{"99999999999999999999"};
  try {
    [[maybe_unused]] const auto result{value.scale_by(scale)};
    FAIL();
  } catch (const sourcemeta::core::NumericOverflowError &error) {
    EXPECT_STREQ(error.what(), "Numeric overflow");
  }
}

// The scale is read before the value is, so a scale outside the range it has to
// fall inside is refused whatever it was handed, rather than an infinity coming
// back as though the scale had been a usable one
TEST(scale_by_an_oversized_scale_on_an_infinity_throws) {
  const sourcemeta::core::Decimal scale{"2147483648"};
  try {
    [[maybe_unused]] const auto result{
        sourcemeta::core::Decimal::infinity().scale_by(scale)};
    FAIL();
  } catch (const sourcemeta::core::NumericOverflowError &error) {
    EXPECT_STREQ(error.what(), "Numeric overflow");
  }
}

TEST(scale_by_an_undersized_scale_on_a_negative_infinity_throws) {
  const sourcemeta::core::Decimal scale{"-2147483649"};
  try {
    [[maybe_unused]] const auto result{
        sourcemeta::core::Decimal::negative_infinity().scale_by(scale)};
    FAIL();
  } catch (const sourcemeta::core::NumericOverflowError &error) {
    EXPECT_STREQ(error.what(), "Numeric overflow");
  }
}

TEST(scale_by_a_scale_wider_than_an_integer_on_an_infinity_throws) {
  const sourcemeta::core::Decimal scale{"99999999999999999999"};
  try {
    [[maybe_unused]] const auto result{
        sourcemeta::core::Decimal::infinity().scale_by(scale)};
    FAIL();
  } catch (const sourcemeta::core::NumericOverflowError &error) {
    EXPECT_STREQ(error.what(), "Numeric overflow");
  }
}

TEST(scale_by_a_scale_the_range_holds_on_an_infinity_passes_it_through) {
  const sourcemeta::core::Decimal scale{"2147483647"};
  EXPECT_TRUE(
      sourcemeta::core::Decimal::infinity().scale_by(scale).is_infinite());
  const sourcemeta::core::Decimal lowest{"-2147483648"};
  const auto result{
      sourcemeta::core::Decimal::negative_infinity().scale_by(lowest)};
  EXPECT_TRUE(result.is_infinite());
  EXPECT_TRUE(result.is_signed());
}

TEST(scale_by_a_non_integer_scale_on_an_infinity_throws) {
  const sourcemeta::core::Decimal scale{"1.5"};
  try {
    [[maybe_unused]] const auto result{
        sourcemeta::core::Decimal::infinity().scale_by(scale)};
    FAIL();
  } catch (const sourcemeta::core::NumericInvalidOperationError &error) {
    EXPECT_STREQ(error.what(), "Invalid numeric operation");
  }
}

TEST(same_quantum_same_exponent) {
  const sourcemeta::core::Decimal left{"1.23"};
  const sourcemeta::core::Decimal right{"4.56"};
  EXPECT_TRUE(left.same_quantum(right));
}

TEST(same_quantum_different_exponent) {
  const sourcemeta::core::Decimal left{"1.2"};
  const sourcemeta::core::Decimal right{"1.23"};
  EXPECT_FALSE(left.same_quantum(right));
}

TEST(same_quantum_both_nan) {
  EXPECT_TRUE(sourcemeta::core::Decimal::nan().same_quantum(
      sourcemeta::core::Decimal::nan()));
}

TEST(same_quantum_both_infinity) {
  EXPECT_TRUE(sourcemeta::core::Decimal::infinity().same_quantum(
      sourcemeta::core::Decimal::negative_infinity()));
}

TEST(same_quantum_nan_and_number) {
  EXPECT_FALSE(sourcemeta::core::Decimal::nan().same_quantum(
      sourcemeta::core::Decimal{1}));
}

TEST(compare_total_positive_ordering) {
  const sourcemeta::core::Decimal left{7};
  const sourcemeta::core::Decimal right{10};
  EXPECT_EQ(left.compare_total(right), sourcemeta::core::Decimal{-1});
}

TEST(compare_total_equal) {
  const sourcemeta::core::Decimal value{5};
  EXPECT_EQ(value.compare_total(value), sourcemeta::core::Decimal{0});
}

TEST(compare_total_same_value_different_exponent) {
  const sourcemeta::core::Decimal left{"7.0"};
  const sourcemeta::core::Decimal right{7};
  EXPECT_EQ(left.compare_total(right), sourcemeta::core::Decimal{-1});
}

// Lining two coefficients up means scaling one of them, and a gap of more
// than eighteen steps is wider than the scaling can hold, so the exponents
// settle the order between them on their own
TEST(compare_total_across_a_gap_too_wide_to_scale) {
  const sourcemeta::core::Decimal left{"1"};
  const sourcemeta::core::Decimal right{"1E+20"};
  EXPECT_EQ(left.compare_total(right), sourcemeta::core::Decimal{-1});
}

TEST(compare_total_across_a_gap_too_wide_to_scale_reversed) {
  const sourcemeta::core::Decimal left{"1E+20"};
  const sourcemeta::core::Decimal right{"1"};
  EXPECT_EQ(left.compare_total(right), sourcemeta::core::Decimal{1});
}

TEST(compare_total_negative_less_than_positive) {
  const sourcemeta::core::Decimal left{-1};
  const sourcemeta::core::Decimal right{1};
  EXPECT_EQ(left.compare_total(right), sourcemeta::core::Decimal{-1});
}

TEST(compare_total_nan_ordering) {
  EXPECT_EQ(sourcemeta::core::Decimal::nan().compare_total(
                sourcemeta::core::Decimal{1}),
            sourcemeta::core::Decimal{1});
}

TEST(divide_integer_exact) {
  const sourcemeta::core::Decimal left{7};
  const sourcemeta::core::Decimal right{2};
  EXPECT_EQ(left.divide_integer(right), sourcemeta::core::Decimal{3});
}

TEST(divide_integer_negative) {
  const sourcemeta::core::Decimal left{-7};
  const sourcemeta::core::Decimal right{2};
  EXPECT_EQ(left.divide_integer(right), sourcemeta::core::Decimal{-3});
}

TEST(divide_integer_by_larger) {
  const sourcemeta::core::Decimal left{2};
  const sourcemeta::core::Decimal right{7};
  EXPECT_EQ(left.divide_integer(right), sourcemeta::core::Decimal{0});
}

TEST(divide_integer_by_zero_throws) {
  try {
    [[maybe_unused]] const auto result{
        sourcemeta::core::Decimal{1}.divide_integer(
            sourcemeta::core::Decimal{0})};
    FAIL();
  } catch (const sourcemeta::core::NumericDivisionByZeroError &error) {
    EXPECT_STREQ(error.what(), "Division by zero");
  }
}

TEST(divide_integer_infinity_by_infinity_throws) {
  try {
    [[maybe_unused]] const auto result{
        sourcemeta::core::Decimal::infinity().divide_integer(
            sourcemeta::core::Decimal::infinity())};
    FAIL();
  } catch (const sourcemeta::core::NumericInvalidOperationError &error) {
    EXPECT_STREQ(error.what(), "Invalid numeric operation");
  }
}

TEST(divide_integer_with_decimals) {
  const sourcemeta::core::Decimal left{"10.5"};
  const sourcemeta::core::Decimal right{"3.1"};
  EXPECT_EQ(left.divide_integer(right), sourcemeta::core::Decimal{3});
}

TEST(strict_from_positive_integer) {
  const auto result{sourcemeta::core::Decimal::strict_from(5.0)};
  EXPECT_EQ(result, sourcemeta::core::Decimal{5});
}

TEST(strict_from_negative_integer) {
  const auto result{sourcemeta::core::Decimal::strict_from(-3.0)};
  EXPECT_EQ(result, sourcemeta::core::Decimal{-3});
}

TEST(strict_from_zero) {
  const auto result{sourcemeta::core::Decimal::strict_from(0.0)};
  EXPECT_EQ(result, sourcemeta::core::Decimal{0});
}

TEST(strict_from_positive_fractional) {
  const auto result{sourcemeta::core::Decimal::strict_from(1.5)};
  EXPECT_EQ(result, sourcemeta::core::Decimal{"1.5"});
}

TEST(strict_from_negative_fractional) {
  const auto result{sourcemeta::core::Decimal::strict_from(-2.75)};
  EXPECT_EQ(result, sourcemeta::core::Decimal{"-2.75"});
}

TEST(strict_from_0_1) {
  const auto result{sourcemeta::core::Decimal::strict_from(0.1)};
  EXPECT_EQ(result, sourcemeta::core::Decimal{"0.1"});
}

TEST(strict_from_0_01) {
  const auto result{sourcemeta::core::Decimal::strict_from(0.01)};
  EXPECT_EQ(result, sourcemeta::core::Decimal{"0.01"});
}

TEST(strict_from_0_001) {
  const auto result{sourcemeta::core::Decimal::strict_from(0.001)};
  EXPECT_EQ(result, sourcemeta::core::Decimal{"0.001"});
}

TEST(strict_from_0_0001) {
  const auto result{sourcemeta::core::Decimal::strict_from(0.0001)};
  EXPECT_EQ(result, sourcemeta::core::Decimal{"0.0001"});
}

TEST(strict_from_1280_32) {
  const auto result{sourcemeta::core::Decimal::strict_from(1280.32)};
  EXPECT_EQ(result, sourcemeta::core::Decimal{"1280.32"});
}

TEST(strict_from_99_99) {
  const auto result{sourcemeta::core::Decimal::strict_from(99.99)};
  EXPECT_EQ(result, sourcemeta::core::Decimal{"99.99"});
}

TEST(strict_from_large_value) {
  const auto result{sourcemeta::core::Decimal::strict_from(999999.99)};
  EXPECT_EQ(result, sourcemeta::core::Decimal{"999999.99"});
}

TEST(strict_from_negative_1280_32) {
  const auto result{sourcemeta::core::Decimal::strict_from(-1280.32)};
  EXPECT_EQ(result, sourcemeta::core::Decimal{"-1280.32"});
}

TEST(is_integer_string_lexical_positive) {
  EXPECT_TRUE(sourcemeta::core::Decimal{"5"}.is_integer());
}

TEST(is_integer_string_lexical_negative) {
  EXPECT_TRUE(sourcemeta::core::Decimal{"-5"}.is_integer());
}

TEST(is_integer_string_lexical_zero) {
  EXPECT_TRUE(sourcemeta::core::Decimal{"0"}.is_integer());
}

TEST(is_integer_string_lexical_negative_zero) {
  EXPECT_TRUE(sourcemeta::core::Decimal{"-0"}.is_integer());
}

TEST(is_integer_string_lexical_explicit_plus) {
  EXPECT_TRUE(sourcemeta::core::Decimal{"+5"}.is_integer());
}

TEST(is_integer_string_lexical_bignum) {
  const sourcemeta::core::Decimal value{
      "12345678910111213141516171819202122232425262728293031"};
  EXPECT_TRUE(value.is_integer());
}

TEST(is_integer_string_exponent_lower_zero) {
  EXPECT_FALSE(sourcemeta::core::Decimal{"1e0"}.is_integer());
}

TEST(is_integer_string_exponent_lower_positive) {
  EXPECT_FALSE(sourcemeta::core::Decimal{"1e2"}.is_integer());
}

TEST(is_integer_string_exponent_lower_negative) {
  EXPECT_FALSE(sourcemeta::core::Decimal{"1e-2"}.is_integer());
}

TEST(is_integer_string_exponent_upper) {
  EXPECT_FALSE(sourcemeta::core::Decimal{"1E5"}.is_integer());
}

TEST(is_integer_string_dot_with_exponent) {
  EXPECT_FALSE(sourcemeta::core::Decimal{"1.5e2"}.is_integer());
}

TEST(is_integer_string_resolved_via_negative_exponent) {
  EXPECT_FALSE(sourcemeta::core::Decimal{"30e-1"}.is_integer());
}

TEST(is_integer_string_dot_zero_fraction) {
  EXPECT_FALSE(sourcemeta::core::Decimal{"1.0"}.is_integer());
}

TEST(is_integer_string_dot_non_zero_fraction) {
  EXPECT_FALSE(sourcemeta::core::Decimal{"3.5"}.is_integer());
}

TEST(is_integer_string_dot_high_precision) {
  EXPECT_FALSE(sourcemeta::core::Decimal{"1.000000000000000001"}.is_integer());
}

TEST(is_integer_int_typed_constructor_int) {
  EXPECT_TRUE(sourcemeta::core::Decimal{42}.is_integer());
}

TEST(is_integer_int_typed_constructor_negative) {
  EXPECT_TRUE(sourcemeta::core::Decimal{-1}.is_integer());
}

TEST(is_integer_int_typed_constructor_int64_max) {
  EXPECT_TRUE(
      sourcemeta::core::Decimal{std::numeric_limits<std::int64_t>::max()}
          .is_integer());
}

TEST(is_integer_int_typed_constructor_int64_min) {
  EXPECT_TRUE(
      sourcemeta::core::Decimal{std::numeric_limits<std::int64_t>::min()}
          .is_integer());
}

TEST(is_integer_int_typed_constructor_uint64) {
  EXPECT_TRUE(
      sourcemeta::core::Decimal{std::numeric_limits<std::uint64_t>::max()}
          .is_integer());
}

TEST(is_integer_double_constructor_integer_valued) {
  EXPECT_FALSE(sourcemeta::core::Decimal{3.0}.is_integer());
}

TEST(is_integer_double_constructor_fractional) {
  EXPECT_FALSE(sourcemeta::core::Decimal{3.14}.is_integer());
}

TEST(is_integer_strict_from_double_integer_valued) {
  EXPECT_FALSE(sourcemeta::core::Decimal::strict_from(3.0).is_integer());
}

TEST(is_integer_arithmetic_clears_flag) {
  const sourcemeta::core::Decimal sum{sourcemeta::core::Decimal{"5"} +
                                      sourcemeta::core::Decimal{"3"}};
  EXPECT_FALSE(sum.is_integer());
  EXPECT_TRUE(sum.is_integral());
}

TEST(is_integer_scale_by_to_a_fraction_clears_flag) {
  const sourcemeta::core::Decimal value{5};
  const auto result{value.scale_by(sourcemeta::core::Decimal{-1})};
  EXPECT_EQ(result.to_string(), "0.5");
  EXPECT_FALSE(result.is_integer());
  EXPECT_FALSE(result.is_integral());
}

TEST(is_integer_scale_by_to_an_integer_clears_flag) {
  const sourcemeta::core::Decimal value{5};
  const auto result{value.scale_by(sourcemeta::core::Decimal{2})};
  EXPECT_FALSE(result.is_integer());
  EXPECT_TRUE(result.is_integral());
}

TEST(construct_from_double_under_a_comma_decimal_locale) {
  const ScopedCommaLocale locale;
  const sourcemeta::core::Decimal value{3.5};
  EXPECT_EQ(value.to_string(), "3.5");
}

TEST(construct_from_float_under_a_comma_decimal_locale) {
  const ScopedCommaLocale locale;
  const sourcemeta::core::Decimal value{0.5F};
  EXPECT_EQ(value.to_string(), "0.5");
}

TEST(is_integer_nan) {
  EXPECT_FALSE(sourcemeta::core::Decimal::nan().is_integer());
}

TEST(is_integer_snan) {
  EXPECT_FALSE(sourcemeta::core::Decimal::snan().is_integer());
}

TEST(is_integer_infinity) {
  EXPECT_FALSE(sourcemeta::core::Decimal::infinity().is_integer());
}

TEST(is_integer_negative_infinity) {
  EXPECT_FALSE(sourcemeta::core::Decimal::negative_infinity().is_integer());
}

TEST(is_integer_implies_is_integral) {
  const sourcemeta::core::Decimal value{42};
  EXPECT_TRUE(value.is_integer());
  EXPECT_TRUE(value.is_integral());
}

TEST(parse_digit_string_longer_than_inline_buffer) {
  const std::string digits(1100, '9');
  const sourcemeta::core::Decimal value{digits};
  EXPECT_EQ(value.to_string(), digits);
  const sourcemeta::core::Decimal again{value.to_string()};
  EXPECT_EQ(value, again);
}

TEST(big_integral_with_negative_exponent_to_uint64) {
  const sourcemeta::core::Decimal value{"10000000000000000000e-1"};
  EXPECT_TRUE(value.is_integral());
  EXPECT_TRUE(value.is_uint64());
  EXPECT_EQ(value.to_uint64(), 1000000000000000000ULL);
}

TEST(big_integral_with_negative_exponent_to_int64) {
  const sourcemeta::core::Decimal value{"-10000000000000000000e-1"};
  EXPECT_TRUE(value.is_integral());
  EXPECT_EQ(value.to_int64(), -1000000000000000000LL);
}

TEST(small_integral_with_negative_exponent_to_int64) {
  const sourcemeta::core::Decimal value{"2.0"};
  EXPECT_TRUE(value.is_integral());
  EXPECT_TRUE(value.is_int64());
  EXPECT_EQ(value.to_int64(), 2);
}

TEST(small_negative_integral_with_negative_exponent_to_int64) {
  const sourcemeta::core::Decimal value{"-2.0"};
  EXPECT_TRUE(value.is_integral());
  EXPECT_TRUE(value.is_int64());
  EXPECT_EQ(value.to_int64(), -2);
}

TEST(small_integral_with_negative_exponent_to_uint64) {
  const sourcemeta::core::Decimal value{"2.0"};
  EXPECT_TRUE(value.is_integral());
  EXPECT_TRUE(value.is_uint64());
  EXPECT_EQ(value.to_uint64(), 2ULL);
}

TEST(zero_with_extreme_negative_exponent_to_int64) {
  const sourcemeta::core::Decimal value{"0e-2147483648"};
  EXPECT_TRUE(value.is_integral());
  EXPECT_TRUE(value.is_int64());
  EXPECT_EQ(value.to_int64(), 0);
}

TEST(zero_with_extreme_negative_exponent_to_uint64) {
  const sourcemeta::core::Decimal value{"0e-2147483648"};
  EXPECT_TRUE(value.is_integral());
  EXPECT_TRUE(value.is_uint64());
  EXPECT_EQ(value.to_uint64(), 0ULL);
}

TEST(zero_with_extreme_positive_exponent_to_int64) {
  const sourcemeta::core::Decimal value{"0e2147483647"};
  EXPECT_TRUE(value.is_integral());
  EXPECT_TRUE(value.is_int64());
  EXPECT_EQ(value.to_int64(), 0);
}

// The widest integer this module works a magnitude out in wraps at two to the
// hundred and twenty-eighth, so a value standing at or past that boundary is
// where reading one out through it would hand back a small number and call it a
// fit
TEST(two_to_the_hundred_and_twenty_eighth_fits_no_integer_type) {
  const sourcemeta::core::Decimal value{
      "340282366920938463463374607431768211456"};
  EXPECT_TRUE(value.is_integral());
  EXPECT_FALSE(value.is_int32());
  EXPECT_FALSE(value.is_int64());
  EXPECT_FALSE(value.is_uint32());
  EXPECT_FALSE(value.is_uint64());
}

TEST(one_past_two_to_the_hundred_and_twenty_eighth_fits_no_integer_type) {
  const sourcemeta::core::Decimal value{
      "340282366920938463463374607431768211457"};
  EXPECT_TRUE(value.is_integral());
  EXPECT_FALSE(value.is_int64());
  EXPECT_FALSE(value.is_uint64());
}

TEST(negative_two_to_the_hundred_and_twenty_eighth_fits_no_integer_type) {
  const sourcemeta::core::Decimal value{
      "-340282366920938463463374607431768211456"};
  EXPECT_TRUE(value.is_integral());
  EXPECT_FALSE(value.is_int32());
  EXPECT_FALSE(value.is_int64());
  EXPECT_FALSE(value.is_uint32());
  EXPECT_FALSE(value.is_uint64());
}

TEST(two_to_the_hundred_and_twenty_eighth_written_with_a_point_fits_nothing) {
  const sourcemeta::core::Decimal value{
      "34028236692093846346337460743176821145.6e1"};
  EXPECT_TRUE(value.is_integral());
  EXPECT_FALSE(value.is_int64());
  EXPECT_FALSE(value.is_uint64());
}

TEST(zero_with_extreme_positive_exponent_to_uint64) {
  const sourcemeta::core::Decimal value{"0e2147483647"};
  EXPECT_TRUE(value.is_integral());
  EXPECT_TRUE(value.is_uint64());
  EXPECT_EQ(value.to_uint64(), 0ULL);
}

TEST(nan_with_payload_longer_than_storage_is_rejected) {
  try {
    const sourcemeta::core::Decimal value{"NaN99999999999999999999999"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(nan_with_the_longest_payload_the_storage_holds) {
  const sourcemeta::core::Decimal value{"NaN18446744073709551615"};
  EXPECT_TRUE(value.is_nan());
  EXPECT_TRUE(value.is_qnan());
  EXPECT_EQ(value.nan_payload(), std::numeric_limits<std::uint64_t>::max());
}

TEST(nan_one_past_the_longest_payload_the_storage_holds_is_rejected) {
  try {
    const sourcemeta::core::Decimal value{"NaN18446744073709551616"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(signaling_nan_with_the_longest_payload_the_storage_holds) {
  const sourcemeta::core::Decimal value{"sNaN18446744073709551615"};
  EXPECT_TRUE(value.is_snan());
  EXPECT_EQ(value.nan_payload(), std::numeric_limits<std::uint64_t>::max());
}

TEST(signed_nan_with_a_payload_longer_than_the_storage_is_rejected) {
  try {
    const sourcemeta::core::Decimal value{"-sNaN99999999999999999999"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(parse_minimum_exponent) {
  const sourcemeta::core::Decimal value{"1e-2147483648"};
  EXPECT_TRUE(value.is_finite());
  EXPECT_EQ(value.to_string(), "10e-2147483649");
}

TEST(parse_maximum_exponent) {
  const sourcemeta::core::Decimal value{"1e2147483647"};
  EXPECT_TRUE(value.is_finite());
  EXPECT_EQ(value.to_string(), "10e+2147483646");
}

TEST(parse_exponent_past_maximum_rejected) {
  try {
    const sourcemeta::core::Decimal value{"1e2147483648"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(parse_exponent_past_minimum_rejected) {
  try {
    const sourcemeta::core::Decimal value{"1e-2147483649"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(parse_fractional_adjustment_past_minimum_rejected) {
  try {
    const sourcemeta::core::Decimal value{"1.5e-2147483648"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(parse_exponent_beyond_suffix_cap_rejected) {
  try {
    const sourcemeta::core::Decimal value{"1e999999999999999999"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(exact_from_integer_one) {
  const auto value{sourcemeta::core::Decimal::exact_from(1.0)};
  EXPECT_EQ(value.to_string(), "1");
  EXPECT_EQ(value, sourcemeta::core::Decimal{"1"});
}

TEST(exact_from_integer_five) {
  const auto value{sourcemeta::core::Decimal::exact_from(5.0)};
  EXPECT_EQ(value.to_string(), "5");
}

TEST(exact_from_integer_negative) {
  const auto value{sourcemeta::core::Decimal::exact_from(-3.0)};
  EXPECT_EQ(value.to_string(), "-3");
}

TEST(exact_from_integer_is_not_integer_literal_but_is_integral) {
  const auto value{sourcemeta::core::Decimal::exact_from(5.0)};
  EXPECT_FALSE(value.is_integer());
  EXPECT_TRUE(value.is_integral());
}

TEST(exact_from_zero) {
  const auto value{sourcemeta::core::Decimal::exact_from(0.0)};
  EXPECT_TRUE(value.is_zero());
  EXPECT_FALSE(value.is_signed());
  EXPECT_EQ(value.to_string(), "0");
}

TEST(exact_from_negative_zero) {
  const auto value{sourcemeta::core::Decimal::exact_from(-0.0)};
  EXPECT_TRUE(value.is_zero());
  EXPECT_TRUE(value.is_signed());
  EXPECT_EQ(value.to_string(), "-0");
  EXPECT_EQ(value, sourcemeta::core::Decimal{0});
  EXPECT_EQ(value, sourcemeta::core::Decimal{"-0"});
}

TEST(exact_from_dyadic_half) {
  const auto value{sourcemeta::core::Decimal::exact_from(0.5)};
  EXPECT_EQ(value.to_string(), "0.5");
}

TEST(exact_from_dyadic_quarter) {
  const auto value{sourcemeta::core::Decimal::exact_from(0.25)};
  EXPECT_EQ(value.to_string(), "0.25");
}

TEST(exact_from_dyadic_eighth) {
  const auto value{sourcemeta::core::Decimal::exact_from(0.125)};
  EXPECT_EQ(value.to_string(), "0.125");
}

TEST(exact_from_dyadic_three_and_a_half) {
  const auto value{sourcemeta::core::Decimal::exact_from(3.5)};
  EXPECT_EQ(value.to_string(), "3.5");
}

TEST(exact_from_dyadic_negative) {
  const auto value{sourcemeta::core::Decimal::exact_from(-7.25)};
  EXPECT_EQ(value.to_string(), "-7.25");
}

TEST(exact_from_two_pow_53) {
  const auto value{sourcemeta::core::Decimal::exact_from(9007199254740992.0)};
  EXPECT_EQ(value.to_string(), "9007199254740992");
}

TEST(exact_from_two_pow_63) {
  const auto value{
      sourcemeta::core::Decimal::exact_from(9223372036854775808.0)};
  EXPECT_EQ(value.to_string(), "9223372036854775808");
  EXPECT_EQ(value, sourcemeta::core::Decimal{"9223372036854775808"});
}

TEST(exact_from_one_tenth_full_expansion) {
  const auto value{sourcemeta::core::Decimal::exact_from(0.1)};
  EXPECT_EQ(value.to_string(),
            "0.1000000000000000055511151231257827021181583404541015625");
}

TEST(exact_from_one_tenth_differs_from_clean_decimal) {
  const auto value{sourcemeta::core::Decimal::exact_from(0.1)};
  EXPECT_FALSE(value == sourcemeta::core::Decimal{"0.1"});
  EXPECT_TRUE(value > sourcemeta::core::Decimal{"0.1"});
}

TEST(exact_from_two_point_one_differs_from_clean_decimal) {
  const auto value{sourcemeta::core::Decimal::exact_from(2.1)};
  EXPECT_FALSE(value == sourcemeta::core::Decimal{"2.1"});
  EXPECT_TRUE(value > sourcemeta::core::Decimal{"2.1"});
}

TEST(exact_from_roundtrips_one_tenth) {
  const auto value{sourcemeta::core::Decimal::exact_from(0.1)};
  EXPECT_EQ(value.to_double(), 0.1);
}

TEST(exact_from_roundtrips_two_point_one) {
  const auto value{sourcemeta::core::Decimal::exact_from(2.1)};
  EXPECT_EQ(value.to_double(), 2.1);
}

TEST(exact_from_roundtrips_negative_fraction) {
  const auto value{sourcemeta::core::Decimal::exact_from(-3.2)};
  EXPECT_EQ(value.to_double(), -3.2);
}

TEST(exact_from_roundtrips_large_magnitude) {
  const auto value{sourcemeta::core::Decimal::exact_from(1e300)};
  EXPECT_EQ(value.to_double(), 1e300);
}

TEST(exact_from_smallest_subnormal_is_exact) {
  // The smallest positive double is 2^-1074, roughly 4.9407e-324, so its exact
  // expansion is tightly bracketed here without a lossy round-trip
  const double subnormal{std::numeric_limits<double>::denorm_min()};
  const auto value{sourcemeta::core::Decimal::exact_from(subnormal)};
  EXPECT_TRUE(value.is_finite());
  EXPECT_FALSE(value.is_zero());
  EXPECT_TRUE(value > sourcemeta::core::Decimal{"4e-324"});
  EXPECT_TRUE(value < sourcemeta::core::Decimal{"5e-324"});
}

TEST(exact_from_nan) {
  const auto value{sourcemeta::core::Decimal::exact_from(
      std::numeric_limits<double>::quiet_NaN())};
  EXPECT_TRUE(value.is_nan());
}

TEST(exact_from_positive_infinity) {
  const auto value{sourcemeta::core::Decimal::exact_from(
      std::numeric_limits<double>::infinity())};
  EXPECT_TRUE(value.is_infinite());
  EXPECT_FALSE(value.is_signed());
}

TEST(exact_from_negative_infinity) {
  const auto value{sourcemeta::core::Decimal::exact_from(
      -std::numeric_limits<double>::infinity())};
  EXPECT_TRUE(value.is_infinite());
  EXPECT_TRUE(value.is_signed());
}

TEST(signalling_nan_payload_string) {
  EXPECT_EQ(sourcemeta::core::Decimal::snan(123).to_string(), "sNaN123");
}

TEST(negative_signalling_nan_round_trip) {
  const sourcemeta::core::Decimal value{"-sNaN123"};
  EXPECT_TRUE(value.is_nan());
  EXPECT_TRUE(value.is_signed());
  EXPECT_EQ(value.to_string(), "-sNaN123");
}

TEST(quiet_nan_payload_string) {
  EXPECT_EQ(sourcemeta::core::Decimal::nan(456).to_string(), "NaN456");
}

TEST(big_coefficient_copy_assignment) {
  const sourcemeta::core::Decimal source{"12345678901234567890123456789"};
  sourcemeta::core::Decimal target{"98765432109876543210987654321"};
  target = source;
  EXPECT_EQ(target, source);
  EXPECT_EQ(target.to_string(), "12345678901234567890123456789");
}

TEST(big_coefficient_copy_assignment_over_small) {
  const sourcemeta::core::Decimal source{"12345678901234567890123456789"};
  sourcemeta::core::Decimal target{42};
  target = source;
  EXPECT_EQ(target.to_string(), "12345678901234567890123456789");
}

TEST(engineering_string_of_zero_with_positive_exponent) {
  const sourcemeta::core::Decimal value{"0E+5"};
  EXPECT_EQ(value.to_string(), "0.0e+6");
}

TEST(divide_integer_by_one_preserves_a_hundred_thousand_digits) {
  const std::string digits(100001, '9');
  const sourcemeta::core::Decimal value{digits};
  const auto quotient{value.divide_integer(sourcemeta::core::Decimal{1})};
  EXPECT_FALSE(quotient.is_nan());
  EXPECT_EQ(quotient, value);
}

TEST(divide_integer_by_one_preserves_a_two_million_exponent) {
  const sourcemeta::core::Decimal value{"1e2000001"};
  const auto quotient{value.divide_integer(sourcemeta::core::Decimal{1})};
  EXPECT_FALSE(quotient.is_nan());
  EXPECT_EQ(quotient, value);
}

TEST(divide_integer_with_big_quotient) {
  const sourcemeta::core::Decimal dividend{"100000000000000000000000000000"};
  const sourcemeta::core::Decimal divisor{7};
  EXPECT_EQ(dividend.divide_integer(divisor).to_string(),
            "14285714285714285714285714285");
}

TEST(divide_integer_negative_big_quotient) {
  const sourcemeta::core::Decimal dividend{"-100000000000000000000000000000"};
  const sourcemeta::core::Decimal divisor{7};
  EXPECT_EQ(dividend.divide_integer(divisor).to_string(),
            "-14285714285714285714285714285");
}

TEST(subtract_with_borrow_cascade) {
  const sourcemeta::core::Decimal left{"1000000000000000000000000000000"};
  const sourcemeta::core::Decimal right{1};
  EXPECT_EQ((left - right).to_string(), "999999999999999999999999999999");
}

TEST(subtract_bigs_to_small_result) {
  const sourcemeta::core::Decimal left{"12345678901234567890123456790"};
  const sourcemeta::core::Decimal right{"12345678901234567890123456789"};
  EXPECT_EQ((left - right).to_string(), "1");
}

TEST(compare_equal_length_bigs_differing_in_last_digit) {
  const sourcemeta::core::Decimal left{"12345678901234567890123456788"};
  const sourcemeta::core::Decimal right{"12345678901234567890123456789"};
  EXPECT_LT(left, right);
  EXPECT_FALSE(right < left);
}

TEST(positive_exponent_to_uint64) {
  const sourcemeta::core::Decimal value{"12E+3"};
  EXPECT_EQ(value.to_uint64(), 12000);
}

TEST(positive_exponent_is_integral) {
  const sourcemeta::core::Decimal value{"123E+2"};
  EXPECT_TRUE(value.is_integral());
}

// Rounding a run of nines carries into a new digit, and the round operation of
// the decimal arithmetic specification then shortens the result by one digit
// and raises the exponent to match, leaving sixteen of them here rather than
// seventeen. The same value written one digit longer compares equal, so only
// the written form shows whether that happened.
TEST(multiply_bigs_with_carry) {
  const sourcemeta::core::Decimal left{"99999999999999999999"};
  const sourcemeta::core::Decimal right{"99999999999999999999"};
  EXPECT_EQ((left * right).to_string(),
            "9999999999999999999800000000000000000001");
}

TEST(to_integral_of_big_fraction) {
  const sourcemeta::core::Decimal value{"12345678901234567890123456789.5"};
  EXPECT_EQ(value.to_integral().to_string(), "12345678901234567890123456790");
}

TEST(remainder_of_sixteen_digit_dividend) {
  EXPECT_EQ((sourcemeta::core::Decimal{"9999999999999999"} %
             sourcemeta::core::Decimal{7})
                .to_string(),
            "3");
}

TEST(divisible_by_at_seventeen_digits) {
  EXPECT_TRUE(sourcemeta::core::Decimal{"99999999999999999"}.divisible_by(
      sourcemeta::core::Decimal{3}));
}

TEST(heap_coefficient_to_string_round_trip) {
  const sourcemeta::core::Decimal value{
      "123456789012345678901234567890123456789012345"};
  EXPECT_EQ(value.to_string(), "123456789012345678901234567890123456789012345");
}

TEST(heap_coefficient_copy_assignment) {
  const sourcemeta::core::Decimal source{
      "123456789012345678901234567890123456789012345"};
  sourcemeta::core::Decimal target{
      "987654321098765432109876543210987654321098765"};
  target = source;
  EXPECT_EQ(target, source);
  EXPECT_EQ(target.to_string(),
            "123456789012345678901234567890123456789012345");
}

TEST(heap_coefficient_copy_assignment_over_small) {
  const sourcemeta::core::Decimal source{
      "123456789012345678901234567890123456789012345"};
  sourcemeta::core::Decimal target{42};
  target = source;
  EXPECT_EQ(target.to_string(),
            "123456789012345678901234567890123456789012345");
}

TEST(heap_coefficient_copy_construction) {
  const sourcemeta::core::Decimal source{
      "123456789012345678901234567890123456789012345"};
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
  const sourcemeta::core::Decimal copy{source};
  EXPECT_EQ(copy, source);
  EXPECT_EQ(copy.to_string(), "123456789012345678901234567890123456789012345");
}

TEST(heap_coefficient_comparison) {
  const sourcemeta::core::Decimal left{
      "12345678901234567890123456789012345678901234"};
  const sourcemeta::core::Decimal right{
      "98765432109876543210987654321098765432109876"};
  EXPECT_LT(left, right);
  EXPECT_FALSE(right < left);
  EXPECT_NE(left, right);
}

TEST(heap_coefficient_divide_integer) {
  const sourcemeta::core::Decimal dividend{
      "999999999999999999999999999999999999999999999"};
  const sourcemeta::core::Decimal divisor{7};
  EXPECT_EQ(dividend.divide_integer(divisor).to_string(),
            "142857142857142857142857142857142857142857142");
}

TEST(heap_coefficient_negation) {
  const sourcemeta::core::Decimal value{
      "123456789012345678901234567890123456789012345"};
  EXPECT_EQ((-value).to_string(),
            "-123456789012345678901234567890123456789012345");
}

TEST(heap_coefficient_to_integral_rounds) {
  const sourcemeta::core::Decimal value{
      "123456789012345678901234567890123456789012345.75"};
  EXPECT_EQ(value.to_integral().to_string(),
            "123456789012345678901234567890123456789012346");
}

TEST(heap_coefficient_is_integral) {
  const sourcemeta::core::Decimal value{
      "123456789012345678901234567890123456789012345"};
  EXPECT_TRUE(value.is_integral());
  const sourcemeta::core::Decimal fractional{
      "123456789012345678901234567890123456789012345.5"};
  EXPECT_FALSE(fractional.is_integral());
}

TEST(heap_coefficient_reduce) {
  const sourcemeta::core::Decimal value{
      "123456789012345678901234567890123456789000000"};
  EXPECT_EQ(value.reduce().to_string(),
            "123.456789012345678901234567890123456789e+42");
}

TEST(heap_subtraction_to_zero) {
  const sourcemeta::core::Decimal value{
      "123456789012345678901234567890123456789012345"};
  EXPECT_EQ((value - value).to_string(), "0");
  EXPECT_TRUE((value - value).is_zero());
}

TEST(heap_move_assignment) {
  sourcemeta::core::Decimal source{
      "123456789012345678901234567890123456789012345"};
  sourcemeta::core::Decimal target{
      "987654321098765432109876543210987654321098765"};
  target = std::move(source);
  EXPECT_EQ(target.to_string(),
            "123456789012345678901234567890123456789012345");
}

TEST(heap_move_construction) {
  sourcemeta::core::Decimal source{
      "123456789012345678901234567890123456789012345"};
  const sourcemeta::core::Decimal target{std::move(source)};
  EXPECT_EQ(target.to_string(),
            "123456789012345678901234567890123456789012345");
}

TEST(divide_integer_equal_word_length_operands) {
  const sourcemeta::core::Decimal dividend{"123456789012345678901234567"};
  const sourcemeta::core::Decimal divisor{"123456789012345678901"};
  EXPECT_EQ(dividend.divide_integer(divisor).to_string(), "1000000");
}

TEST(divide_integer_shifted_estimate_small_quotient) {
  const sourcemeta::core::Decimal dividend{
      "999999999999999999999999999999999999999999999"};
  const sourcemeta::core::Decimal divisor{
      "1000000000000000000000000000000000000000000"};
  EXPECT_EQ(dividend.divide_integer(divisor).to_string(), "999");
}

TEST(divide_integer_multi_word_divisor_large_quotient) {
  const sourcemeta::core::Decimal dividend{
      "999999999999999999999999999999999999999999999"};
  const sourcemeta::core::Decimal divisor{"1234567890123456789012345"};
  EXPECT_EQ(dividend.divide_integer(divisor).to_string(),
            "810000007290000066339");
}

TEST(divide_integer_multi_word_divisor_exact_multiple) {
  const sourcemeta::core::Decimal dividend{
      "999999999999999999999998704799994976289954955"};
  const sourcemeta::core::Decimal divisor{"1234567890123456789012345"};
  EXPECT_EQ(dividend.divide_integer(divisor).to_string(),
            "810000007290000066339");
}

TEST(divide_integer_two_word_divisor_power_of_ten_quotient) {
  const sourcemeta::core::Decimal dividend{
      "999999999999999999999999999999999999999999999"};
  const sourcemeta::core::Decimal divisor{
      "999999999999999999000000000000000005"};
  EXPECT_EQ(dividend.divide_integer(divisor).to_string(), "1000000000");
}

TEST(divide_integer_heap_dividend_multi_word_divisor) {
  const sourcemeta::core::Decimal dividend{
      "1428571428571428571428571428571428571428571428571428571428571428571428"
      "57142857142857142857142857142"};
  const sourcemeta::core::Decimal divisor{
      "9999999999999999999999999999999999999997"};
  EXPECT_EQ(dividend.divide_integer(divisor).to_string(),
            "14285714285714285714285714285714285714290000000000000000000");
}

TEST(divide_multi_word_divisor_large_quotient) {
  const sourcemeta::core::Decimal dividend{
      "999999999999999999999999999999999999999999999"};
  const sourcemeta::core::Decimal divisor{"1234567890123456789012345"};
  EXPECT_EQ(dividend / divisor,
            sourcemeta::core::Decimal{"8.100000072900001e+20"});
}

TEST(divisible_by_multi_word_divisor_false) {
  const sourcemeta::core::Decimal dividend{
      "999999999999999999999999999999999999999999999"};
  const sourcemeta::core::Decimal divisor{"1234567890123456789012345"};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

TEST(divisible_by_multi_word_divisor_true) {
  const sourcemeta::core::Decimal dividend{
      "999999999999999999999998704799994976289954955"};
  const sourcemeta::core::Decimal divisor{"1234567890123456789012345"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

// The trial quotient word passes the two word correction test because the
// middle divisor word is zero, yet is still one in excess due to the lowest
// divisor word, forcing the rare add back step of the long division
TEST(divide_integer_trial_word_excess_add_back) {
  const sourcemeta::core::Decimal dividend{
      "499999999999999999500000000000000000000000000000000000"
      "999999999999999998"};
  const sourcemeta::core::Decimal divisor{
      "500000000000000000000000000000000000000000000000000001"};
  EXPECT_EQ(dividend.divide_integer(divisor).to_string(), "999999999999999998");
}

// Adding the divisor back has to carry out of the top word to cancel the
// borrow, which does not mean every word below it carries as well
TEST(divide_integer_trial_word_excess_add_back_without_a_carry) {
  const sourcemeta::core::Decimal dividend{
      "499999999999999999500000000000000000000000000000000000"
      "999999999999999994"};
  const sourcemeta::core::Decimal divisor{
      "500000000000000000000000000000000000000000000000000001"};
  EXPECT_EQ(dividend.divide_integer(divisor).to_string(), "999999999999999998");
}

// A dividend one short of the divisor times the base leaves the leading word
// of the one standing against the leading word of the other, so the trial
// quotient word opens at the base itself and is walked back from there until
// the correction test runs out of room
TEST(divide_integer_trial_word_opening_at_the_base) {
  const sourcemeta::core::Decimal dividend{
      "1000000000000000004999999999999999999"};
  const sourcemeta::core::Decimal divisor{"1000000000000000005"};
  EXPECT_EQ(dividend.divide_integer(divisor).to_string(), "999999999999999999");
}

TEST(modulo_trial_word_excess_add_back) {
  const sourcemeta::core::Decimal dividend{
      "499999999999999999500000000000000000000000000000000000"
      "999999999999999998"};
  const sourcemeta::core::Decimal divisor{
      "500000000000000000000000000000000000000000000000000001"};
  EXPECT_EQ((dividend % divisor).to_string(),
            "500000000000000000000000000000000000000000000000000000");
}

TEST(modulo_eighteen_digit_exact_multiple) {
  const sourcemeta::core::Decimal dividend{"999999999999999999"};
  const sourcemeta::core::Decimal divisor{7};
  EXPECT_EQ((dividend % divisor).to_string(), "0");
}

TEST(modulo_seventeen_digit_dividend) {
  const sourcemeta::core::Decimal dividend{"99999999999999999"};
  const sourcemeta::core::Decimal divisor{7};
  EXPECT_EQ((dividend % divisor).to_string(), "4");
}

TEST(modulo_negative_seventeen_digit_dividend) {
  const sourcemeta::core::Decimal dividend{"-99999999999999999"};
  const sourcemeta::core::Decimal divisor{7};
  EXPECT_EQ((dividend % divisor).to_string(), "-4");
}

TEST(modulo_exact_multiple_takes_dividend_sign) {
  const sourcemeta::core::Decimal dividend{"-999999999999999999"};
  const sourcemeta::core::Decimal divisor{7};
  const sourcemeta::core::Decimal result{dividend % divisor};
  EXPECT_TRUE(result.is_zero());
  EXPECT_TRUE(result.is_signed());
}

TEST(modulo_multi_word_divisor) {
  const sourcemeta::core::Decimal dividend{
      "999999999999999999999999999999999999999999999"};
  const sourcemeta::core::Decimal divisor{"1234567890123456789012345"};
  EXPECT_EQ((dividend % divisor).to_string(), "1295200005023710045044");
}

TEST(modulo_multi_word_divisor_exact_multiple) {
  const sourcemeta::core::Decimal dividend{
      "999999999999999999999998704799994976289954955"};
  const sourcemeta::core::Decimal divisor{"1234567890123456789012345"};
  EXPECT_EQ((dividend % divisor).to_string(), "0");
}

TEST(modulo_heap_dividend_multi_word_divisor) {
  const sourcemeta::core::Decimal dividend{
      "1428571428571428571428571428571428571428571428571428571428571428571428"
      "57142857142857142857142857142"};
  const sourcemeta::core::Decimal divisor{
      "9999999999999999999999999999999999999997"};
  EXPECT_EQ((dividend % divisor).to_string(), "12857142857142857142");
}

TEST(modulo_high_precision_fractional_operands) {
  const sourcemeta::core::Decimal dividend{"1.000000000000000001"};
  const sourcemeta::core::Decimal divisor{"0.000000000000000002"};
  EXPECT_EQ(dividend % divisor,
            sourcemeta::core::Decimal{"0.000000000000000001"});
}

TEST(modulo_huge_divisor_returns_dividend) {
  const sourcemeta::core::Decimal dividend{"0.5"};
  const sourcemeta::core::Decimal divisor{"1e+100"};
  EXPECT_EQ(dividend % divisor, sourcemeta::core::Decimal{"0.5"});
}

TEST(modulo_extreme_positive_dividend_exponent) {
  const sourcemeta::core::Decimal dividend{"1e+2147483647"};
  const sourcemeta::core::Decimal divisor{1};
  EXPECT_TRUE((dividend % divisor).is_zero());
}

TEST(modulo_huge_exponent_multi_word_divisor) {
  const sourcemeta::core::Decimal dividend{"1e+1000000"};
  const sourcemeta::core::Decimal divisor{"1234567890123456789012345"};
  EXPECT_EQ((dividend % divisor).to_string(), "140735615018817496539760");
}

TEST(modulo_opposite_extreme_exponents) {
  const sourcemeta::core::Decimal dividend{"1e+2147483647"};
  const sourcemeta::core::Decimal divisor{"1e-2147483648"};
  EXPECT_TRUE((dividend % divisor).is_zero());
}

TEST(divisible_by_huge_exponent_multi_word_divisor) {
  const sourcemeta::core::Decimal dividend{"1e+1000000"};
  const sourcemeta::core::Decimal divisor{"1234567890123456789012345"};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

TEST(divisible_by_huge_exponent_power_of_ten_divisor) {
  const sourcemeta::core::Decimal dividend{"1e+1000000"};
  const sourcemeta::core::Decimal divisor{
      "1000000000000000000000000000000000000000"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(add_exact_below_int64_minimum) {
  const sourcemeta::core::Decimal left{
      std::numeric_limits<std::int64_t>::min()};
  const sourcemeta::core::Decimal right{-1};
  EXPECT_EQ((left + right).to_string(), "-9223372036854775809");
}

TEST(subtract_exact_above_int64_maximum) {
  const sourcemeta::core::Decimal left{
      std::numeric_limits<std::int64_t>::max()};
  const sourcemeta::core::Decimal right{-1};
  EXPECT_EQ((left - right).to_string(), "9223372036854775808");
}

TEST(subtract_exact_twenty_five_digit_result) {
  const sourcemeta::core::Decimal left{"10000000000000000000000000"};
  const sourcemeta::core::Decimal right{1};
  EXPECT_EQ((left - right).to_string(), "9999999999999999999999999");
}

TEST(add_exact_heap_operands) {
  const sourcemeta::core::Decimal left{
      "999999999999999999999999999999999999999999999"};
  const sourcemeta::core::Decimal right{
      "123456789012345678901234567890123456789012345"};
  EXPECT_EQ((left + right).to_string(),
            "1123456789012345678901234567890123456789012344");
}

TEST(add_exact_fractional_carry_chain) {
  const sourcemeta::core::Decimal left{"9999999999999999.9999999999999999"};
  const sourcemeta::core::Decimal right{"0.0000000000000001"};
  EXPECT_EQ(left + right, sourcemeta::core::Decimal{"10000000000000000"});
}

// Replacing what a value holds on the heap with something else held there goes
// through storage of its own, so these walk a receiver that already carries one
// through each operator that hands it a replacement
TEST(add_assign_replaces_a_heap_coefficient_with_another) {
  sourcemeta::core::Decimal accumulator{
      "999999999999999999999999999999999999999999999"};
  accumulator += sourcemeta::core::Decimal{
      "123456789012345678901234567890123456789012345"};
  EXPECT_EQ(accumulator.to_string(),
            "1123456789012345678901234567890123456789012344");
  accumulator += sourcemeta::core::Decimal{
      "123456789012345678901234567890123456789012345"};
  EXPECT_EQ(accumulator.to_string(),
            "1246913578024691357802469135780246913578024689");
}

TEST(subtract_assign_replaces_a_heap_coefficient_with_another) {
  sourcemeta::core::Decimal accumulator{
      "999999999999999999999999999999999999999999999"};
  accumulator -= sourcemeta::core::Decimal{
      "123456789012345678901234567890123456789012345"};
  EXPECT_EQ(accumulator.to_string(),
            "876543210987654321098765432109876543210987654");
}

TEST(modulo_assign_replaces_a_heap_coefficient_with_another) {
  sourcemeta::core::Decimal dividend{
      "1428571428571428571428571428571428571428571428571428571428571428571428"
      "57142857142857142857142857142"};
  dividend %=
      sourcemeta::core::Decimal{"9999999999999999999999999999999999999997"};
  EXPECT_EQ(dividend.to_string(), "12857142857142857142");
}

TEST(modulo_assign_of_a_heap_dividend_leaving_a_heap_remainder) {
  sourcemeta::core::Decimal dividend{
      "123456789012345678901234567890123456789012345"};
  dividend %= sourcemeta::core::Decimal{
      "1000000000000000000000000000000000000000000000"};
  EXPECT_EQ(dividend.to_string(),
            "123456789012345678901234567890123456789012345");
}

TEST(parse_two_thousand_one_digit_literal) {
  const std::string digits(2001, '1');
  const sourcemeta::core::Decimal value{digits};
  EXPECT_EQ(value.to_string(), digits);
  EXPECT_EQ(value.to_scientific_string(),
            "1." + std::string(2000, '1') + "e+2000");
  EXPECT_TRUE(value.is_integer());
  EXPECT_FALSE(value.is_zero());
  EXPECT_FALSE(value.is_signed());
}

TEST(compare_two_thousand_digit_literals) {
  const sourcemeta::core::Decimal shorter{std::string(2000, '1')};
  const sourcemeta::core::Decimal longer{std::string(2001, '1')};
  EXPECT_TRUE(shorter < longer);
  EXPECT_TRUE(longer > shorter);
  EXPECT_FALSE(shorter == longer);
  EXPECT_EQ((longer - shorter).to_string(), "1" + std::string(2000, '0'));
}

TEST(reduce_big_coefficient_low_word_borrow) {
  const sourcemeta::core::Decimal value{"2000000000000000010"};
  const auto result{value.reduce()};
  EXPECT_EQ(result, value);
  EXPECT_EQ(result.to_string(), "2.00000000000000001e+18");
  EXPECT_EQ((result - value).to_string(), "0");
  EXPECT_FALSE(result.is_signed());
}

TEST(multithreaded_special_construction) {
  std::vector<std::thread> threads;
  threads.reserve(8);

  threads.emplace_back([] {
    const sourcemeta::core::Decimal value{"NaN"};
    EXPECT_TRUE(value.is_qnan());
    EXPECT_FALSE(value.is_signed());
    EXPECT_EQ(value.nan_payload(), 0U);
    EXPECT_EQ(value.to_string(), "NaN");
  });
  threads.emplace_back([] {
    const sourcemeta::core::Decimal value{"-NaN"};
    EXPECT_TRUE(value.is_qnan());
    EXPECT_TRUE(value.is_signed());
    EXPECT_EQ(value.nan_payload(), 0U);
    EXPECT_EQ(value.to_string(), "-NaN");
  });
  threads.emplace_back([] {
    const sourcemeta::core::Decimal value{"sNaN"};
    EXPECT_TRUE(value.is_snan());
    EXPECT_FALSE(value.is_signed());
    EXPECT_EQ(value.nan_payload(), 0U);
    EXPECT_EQ(value.to_string(), "sNaN");
  });
  threads.emplace_back([] {
    const sourcemeta::core::Decimal value{"-sNaN456"};
    EXPECT_TRUE(value.is_snan());
    EXPECT_TRUE(value.is_signed());
    EXPECT_EQ(value.nan_payload(), 456U);
    EXPECT_EQ(value.to_string(), "-sNaN456");
  });
  threads.emplace_back([] {
    const sourcemeta::core::Decimal value{"Infinity"};
    EXPECT_TRUE(value.is_infinite());
    EXPECT_FALSE(value.is_signed());
    EXPECT_EQ(value.to_string(), "Infinity");
  });
  threads.emplace_back([] {
    const sourcemeta::core::Decimal value{"-Infinity"};
    EXPECT_TRUE(value.is_infinite());
    EXPECT_TRUE(value.is_signed());
    EXPECT_EQ(value.to_string(), "-Infinity");
  });
  threads.emplace_back([] {
    const sourcemeta::core::Decimal value{"NaN123"};
    EXPECT_TRUE(value.is_qnan());
    EXPECT_FALSE(value.is_signed());
    EXPECT_EQ(value.nan_payload(), 123U);
    EXPECT_EQ(value.to_string(), "NaN123");
  });
  threads.emplace_back([] {
    const sourcemeta::core::Decimal value{"-Infinity"};
    EXPECT_TRUE(value.is_infinite());
    EXPECT_TRUE(value.is_signed());
    EXPECT_EQ(value.to_string(), "-Infinity");
  });

  for (auto &thread : threads) {
    thread.join();
  }
}

TEST(multiply_negative_zero_by_one) {
  const sourcemeta::core::Decimal left{"-0"};
  const sourcemeta::core::Decimal right{1};
  const auto result{left * right};
  EXPECT_EQ(result, sourcemeta::core::Decimal{"-0"});
  EXPECT_EQ(result.to_string(), "-0");
  EXPECT_TRUE(result.is_zero());
  EXPECT_TRUE(result.is_signed());
}

TEST(multiply_one_by_negative_zero) {
  const sourcemeta::core::Decimal left{1};
  const sourcemeta::core::Decimal right{"-0"};
  const auto result{left * right};
  EXPECT_EQ(result, sourcemeta::core::Decimal{"-0"});
  EXPECT_EQ(result.to_string(), "-0");
  EXPECT_TRUE(result.is_zero());
  EXPECT_TRUE(result.is_signed());
}

TEST(multiply_negative_one_by_zero) {
  const sourcemeta::core::Decimal left{-1};
  const sourcemeta::core::Decimal right{0};
  const auto result{left * right};
  EXPECT_EQ(result, sourcemeta::core::Decimal{"-0"});
  EXPECT_EQ(result.to_string(), "-0");
  EXPECT_TRUE(result.is_zero());
  EXPECT_TRUE(result.is_signed());
}

TEST(multiply_negative_scaled_by_zero) {
  const sourcemeta::core::Decimal left{"-1.20"};
  const sourcemeta::core::Decimal right{0};
  const auto result{left * right};
  EXPECT_EQ(result, sourcemeta::core::Decimal{"-0.00"});
  EXPECT_EQ(result.to_string(), "-0.00");
  EXPECT_TRUE(result.is_zero());
  EXPECT_TRUE(result.is_signed());
}

TEST(multiply_negative_scaled_zeros) {
  const sourcemeta::core::Decimal left{"-0.00"};
  const sourcemeta::core::Decimal right{"0.0"};
  const auto result{left * right};
  EXPECT_EQ(result, sourcemeta::core::Decimal{"-0.000"});
  EXPECT_EQ(result.to_string(), "-0.000");
  EXPECT_TRUE(result.is_zero());
  EXPECT_TRUE(result.is_signed());
}

TEST(multiply_negative_zero_by_negative_one) {
  const sourcemeta::core::Decimal left{"-0"};
  const sourcemeta::core::Decimal right{-1};
  const auto result{left * right};
  EXPECT_EQ(result, sourcemeta::core::Decimal{0});
  EXPECT_EQ(result.to_string(), "0");
  EXPECT_TRUE(result.is_zero());
  EXPECT_FALSE(result.is_signed());
}

TEST(multiply_negative_big_coefficient_by_zero) {
  const sourcemeta::core::Decimal left{"-123456789012345678901234567890"};
  const sourcemeta::core::Decimal right{0};
  const auto result{left * right};
  EXPECT_EQ(result, sourcemeta::core::Decimal{"-0"});
  EXPECT_EQ(result.to_string(), "-0");
  EXPECT_TRUE(result.is_zero());
  EXPECT_TRUE(result.is_signed());
}

TEST(divide_negative_zero_by_one) {
  const sourcemeta::core::Decimal left{"-0"};
  const sourcemeta::core::Decimal right{1};
  const auto result{left / right};
  EXPECT_EQ(result, sourcemeta::core::Decimal{0});
  EXPECT_TRUE(result.is_zero());
  EXPECT_TRUE(result.is_signed());
}

TEST(divide_zero_by_negative_one) {
  const sourcemeta::core::Decimal left{0};
  const sourcemeta::core::Decimal right{-1};
  const auto result{left / right};
  EXPECT_EQ(result, sourcemeta::core::Decimal{0});
  EXPECT_TRUE(result.is_zero());
  EXPECT_TRUE(result.is_signed());
}

TEST(divide_negative_zero_by_negative_one) {
  const sourcemeta::core::Decimal left{"-0"};
  const sourcemeta::core::Decimal right{-1};
  const auto result{left / right};
  EXPECT_EQ(result, sourcemeta::core::Decimal{0});
  EXPECT_TRUE(result.is_zero());
  EXPECT_FALSE(result.is_signed());
}

TEST(add_negative_zero_to_negative_zero) {
  const sourcemeta::core::Decimal left{"-0"};
  const sourcemeta::core::Decimal right{"-0"};
  const auto result{left + right};
  EXPECT_EQ(result, sourcemeta::core::Decimal{"-0"});
  EXPECT_EQ(result.to_string(), "-0");
  EXPECT_TRUE(result.is_zero());
  EXPECT_TRUE(result.is_signed());
}

TEST(add_negative_zero_to_positive_zero) {
  const sourcemeta::core::Decimal left{"-0"};
  const sourcemeta::core::Decimal right{"0"};
  const auto result{left + right};
  EXPECT_EQ(result, sourcemeta::core::Decimal{0});
  EXPECT_EQ(result.to_string(), "0");
  EXPECT_TRUE(result.is_zero());
  EXPECT_FALSE(result.is_signed());
}

TEST(add_positive_zero_to_negative_zero) {
  const sourcemeta::core::Decimal left{"0"};
  const sourcemeta::core::Decimal right{"-0"};
  const auto result{left + right};
  EXPECT_EQ(result, sourcemeta::core::Decimal{0});
  EXPECT_EQ(result.to_string(), "0");
  EXPECT_TRUE(result.is_zero());
  EXPECT_FALSE(result.is_signed());
}

TEST(add_negative_scaled_zero_to_positive_zero) {
  const sourcemeta::core::Decimal left{"-0.00"};
  const sourcemeta::core::Decimal right{"0.0"};
  const auto result{left + right};
  EXPECT_EQ(result, sourcemeta::core::Decimal{0});
  EXPECT_EQ(result.to_string(), "0.00");
  EXPECT_TRUE(result.is_zero());
  EXPECT_FALSE(result.is_signed());
}

// A sum of zeros is positive unless both operands were negative, and the
// quantum it keeps is the finer of the two, even with one operand stored at the
// top of the exponent range and the other at the bottom
TEST(add_a_negative_zero_far_below_a_zero_gives_a_positive_zero) {
  const sourcemeta::core::Decimal left{"0e2147483647"};
  const sourcemeta::core::Decimal right{"-0e-2147483648"};
  const sourcemeta::core::Decimal quantum{"0e-2147483648"};
  const auto forward{left + right};
  const auto reverse{right + left};
  EXPECT_TRUE(forward.is_zero());
  EXPECT_FALSE(forward.is_signed());
  EXPECT_FALSE(forward.is_integer());
  EXPECT_TRUE(forward.same_quantum(quantum));
  EXPECT_TRUE(reverse.is_zero());
  EXPECT_FALSE(reverse.is_signed());
  EXPECT_FALSE(reverse.is_integer());
  EXPECT_TRUE(reverse.same_quantum(quantum));
}

TEST(add_a_zero_far_below_a_negative_zero_gives_a_positive_zero) {
  const sourcemeta::core::Decimal left{"-0e2147483647"};
  const sourcemeta::core::Decimal right{"0e-2147483648"};
  const sourcemeta::core::Decimal quantum{"0e-2147483648"};
  const auto forward{left + right};
  const auto reverse{right + left};
  EXPECT_TRUE(forward.is_zero());
  EXPECT_FALSE(forward.is_signed());
  EXPECT_FALSE(forward.is_integer());
  EXPECT_TRUE(forward.same_quantum(quantum));
  EXPECT_TRUE(reverse.is_zero());
  EXPECT_FALSE(reverse.is_signed());
  EXPECT_FALSE(reverse.is_integer());
  EXPECT_TRUE(reverse.same_quantum(quantum));
}

TEST(add_two_negative_zeros_at_opposite_ends_of_the_exponent_range) {
  const sourcemeta::core::Decimal left{"-0e2147483647"};
  const sourcemeta::core::Decimal right{"-0e-2147483648"};
  const sourcemeta::core::Decimal quantum{"0e-2147483648"};
  const auto forward{left + right};
  const auto reverse{right + left};
  EXPECT_TRUE(forward.is_zero());
  EXPECT_TRUE(forward.is_signed());
  EXPECT_FALSE(forward.is_integer());
  EXPECT_TRUE(forward.same_quantum(quantum));
  EXPECT_TRUE(reverse.is_zero());
  EXPECT_TRUE(reverse.is_signed());
  EXPECT_FALSE(reverse.is_integer());
  EXPECT_TRUE(reverse.same_quantum(quantum));
}

TEST(add_opposite_signs_gives_positive_zero) {
  const sourcemeta::core::Decimal left{-5};
  const sourcemeta::core::Decimal right{5};
  const auto result{left + right};
  EXPECT_EQ(result, sourcemeta::core::Decimal{0});
  EXPECT_EQ(result.to_string(), "0");
  EXPECT_TRUE(result.is_zero());
  EXPECT_FALSE(result.is_signed());
}

TEST(add_negative_zero_to_positive_value) {
  const sourcemeta::core::Decimal left{"-0"};
  const sourcemeta::core::Decimal right{5};
  const auto result{left + right};
  EXPECT_EQ(result, sourcemeta::core::Decimal{5});
  EXPECT_EQ(result.to_string(), "5");
  EXPECT_FALSE(result.is_zero());
  EXPECT_FALSE(result.is_signed());
}

TEST(subtract_positive_zero_from_negative_zero) {
  const sourcemeta::core::Decimal left{"-0"};
  const sourcemeta::core::Decimal right{"0"};
  const auto result{left - right};
  EXPECT_EQ(result, sourcemeta::core::Decimal{"-0"});
  EXPECT_EQ(result.to_string(), "-0");
  EXPECT_TRUE(result.is_zero());
  EXPECT_TRUE(result.is_signed());
}

TEST(subtract_negative_zero_from_positive_zero) {
  const sourcemeta::core::Decimal left{"0"};
  const sourcemeta::core::Decimal right{"-0"};
  const auto result{left - right};
  EXPECT_EQ(result, sourcemeta::core::Decimal{0});
  EXPECT_EQ(result.to_string(), "0");
  EXPECT_TRUE(result.is_zero());
  EXPECT_FALSE(result.is_signed());
}

TEST(subtract_equal_negative_values_gives_positive_zero) {
  const sourcemeta::core::Decimal left{-5};
  const sourcemeta::core::Decimal right{-5};
  const auto result{left - right};
  EXPECT_EQ(result, sourcemeta::core::Decimal{0});
  EXPECT_EQ(result.to_string(), "0");
  EXPECT_TRUE(result.is_zero());
  EXPECT_FALSE(result.is_signed());
}

TEST(divide_integer_hundred_digit_dividend_by_one) {
  const sourcemeta::core::Decimal value{
      "1234567890123456789012345678901234567890"
      "1234567890123456789012345678901234567890"
      "12345678901234567890"};
  const auto quotient{value.divide_integer(sourcemeta::core::Decimal{1})};
  EXPECT_EQ(quotient, value);
  EXPECT_EQ(quotient.to_string(), value.to_string());
  EXPECT_FALSE(quotient.is_nan());
}

TEST(divide_integer_thirty_six_digits_by_single_limb) {
  const sourcemeta::core::Decimal dividend{
      "999999999999999999999999999999999999"};
  const sourcemeta::core::Decimal divisor{"1000000000000000000"};
  const auto quotient{dividend.divide_integer(divisor)};
  EXPECT_EQ(quotient, sourcemeta::core::Decimal{"999999999999999999"});
  EXPECT_EQ(quotient.to_string(), "999999999999999999");
}

TEST(divide_integer_thirty_six_digits_by_nearby_divisor) {
  const sourcemeta::core::Decimal dividend{
      "999999999999999999999999999999999999"};
  const sourcemeta::core::Decimal divisor{"1000000000000000001"};
  const auto quotient{dividend.divide_integer(divisor)};
  EXPECT_TRUE(quotient.is_finite());
  EXPECT_EQ(quotient, sourcemeta::core::Decimal{"999999999999999999"});
  EXPECT_EQ(quotient.to_string(), "999999999999999999");
}

TEST(nan_with_oversized_payload_is_rejected) {
  try {
    const sourcemeta::core::Decimal value{"NaN99999999999999999999"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

// A payload is counted over the whole width of the coefficient it is held in,
// so one past the signed half of that width is still written out in full and
// read back as it was
TEST(nan_with_a_payload_past_the_signed_half_of_the_storage_round_trips) {
  const auto value{sourcemeta::core::Decimal::nan(
      std::numeric_limits<std::uint64_t>::max())};
  EXPECT_EQ(value.nan_payload(), std::numeric_limits<std::uint64_t>::max());
  EXPECT_EQ(value.to_string(), "NaN18446744073709551615");
  EXPECT_EQ(value.to_scientific_string(), "NaN18446744073709551615");

  const sourcemeta::core::Decimal round_trip{value.to_string()};
  EXPECT_TRUE(round_trip.is_qnan());
  EXPECT_EQ(round_trip.nan_payload(),
            std::numeric_limits<std::uint64_t>::max());
}

TEST(signaling_nan_with_a_payload_past_the_signed_half_round_trips) {
  const auto value{sourcemeta::core::Decimal::snan(
      std::numeric_limits<std::uint64_t>::max())};
  EXPECT_EQ(value.to_string(), "sNaN18446744073709551615");

  const sourcemeta::core::Decimal round_trip{value.to_scientific_string()};
  EXPECT_TRUE(round_trip.is_snan());
  EXPECT_EQ(round_trip.nan_payload(),
            std::numeric_limits<std::uint64_t>::max());
}

TEST(negative_nan_with_a_payload_past_the_signed_half_round_trips) {
  auto value{sourcemeta::core::Decimal::nan(
      std::numeric_limits<std::uint64_t>::max())};
  value = -value;
  EXPECT_EQ(value.to_string(), "-NaN18446744073709551615");

  const sourcemeta::core::Decimal round_trip{value.to_string()};
  EXPECT_TRUE(round_trip.is_qnan());
  EXPECT_TRUE(round_trip.is_signed());
  EXPECT_EQ(round_trip.nan_payload(),
            std::numeric_limits<std::uint64_t>::max());
}

TEST(nan_payload_past_the_signed_half_survives_arithmetic) {
  const auto left{sourcemeta::core::Decimal::nan(
      std::numeric_limits<std::uint64_t>::max())};
  const sourcemeta::core::Decimal right{1};
  const auto result{left + right};
  EXPECT_TRUE(result.is_qnan());
  EXPECT_EQ(result.nan_payload(), std::numeric_limits<std::uint64_t>::max());
}

TEST(is_integer_add_zero_clears_flag) {
  auto value{sourcemeta::core::Decimal{3}};
  EXPECT_TRUE(value.is_integer());
  value += sourcemeta::core::Decimal{0};
  EXPECT_FALSE(value.is_integer());
  EXPECT_TRUE(value.is_integral());
  EXPECT_EQ(value.to_string(), "3");
}

TEST(is_integer_zero_plus_integer_clears_flag) {
  auto value{sourcemeta::core::Decimal{0}};
  value += sourcemeta::core::Decimal{3};
  EXPECT_FALSE(value.is_integer());
  EXPECT_TRUE(value.is_integral());
  EXPECT_EQ(value.to_string(), "3");
}

TEST(is_integer_subtract_zero_clears_flag) {
  auto value{sourcemeta::core::Decimal{3}};
  value -= sourcemeta::core::Decimal{0};
  EXPECT_FALSE(value.is_integer());
  EXPECT_TRUE(value.is_integral());
  EXPECT_EQ(value.to_string(), "3");
}

TEST(is_integer_modulo_smaller_dividend_clears_flag) {
  const sourcemeta::core::Decimal dividend{3};
  const sourcemeta::core::Decimal divisor{5};
  const auto result{dividend % divisor};
  EXPECT_FALSE(result.is_integer());
  EXPECT_TRUE(result.is_integral());
  EXPECT_EQ(result.to_string(), "3");
}

TEST(is_integer_modulo_larger_dividend_clears_flag) {
  const sourcemeta::core::Decimal dividend{7};
  const sourcemeta::core::Decimal divisor{5};
  const auto result{dividend % divisor};
  EXPECT_FALSE(result.is_integer());
  EXPECT_TRUE(result.is_integral());
  EXPECT_EQ(result.to_string(), "2");
}

TEST(is_integer_to_integral_of_integer_clears_flag) {
  const sourcemeta::core::Decimal value{3};
  const auto result{value.to_integral()};
  EXPECT_FALSE(result.is_integer());
  EXPECT_TRUE(result.is_integral());
  EXPECT_EQ(result.to_string(), "3");
}

TEST(is_integer_to_integral_of_real_clears_flag) {
  const sourcemeta::core::Decimal value{"3.7"};
  const auto result{value.to_integral()};
  EXPECT_FALSE(result.is_integer());
  EXPECT_TRUE(result.is_integral());
  EXPECT_EQ(result.to_string(), "4");
}

TEST(is_integer_to_integral_of_big_real_clears_flag) {
  const sourcemeta::core::Decimal value{"123456789012345678901234567890.7"};
  const auto result{value.to_integral()};
  EXPECT_FALSE(result.is_integer());
  EXPECT_TRUE(result.is_integral());
  EXPECT_EQ(result.to_string(), "123456789012345678901234567891");
}

TEST(to_integral_rounds_fraction_below_one_up) {
  const sourcemeta::core::Decimal value{"0.7"};
  const auto result{value.to_integral()};
  EXPECT_EQ(result, sourcemeta::core::Decimal{1});
  EXPECT_EQ(result.to_string(), "1");
}

TEST(to_integral_rounds_fraction_below_one_down) {
  const sourcemeta::core::Decimal value{"0.4"};
  const auto result{value.to_integral()};
  EXPECT_EQ(result, sourcemeta::core::Decimal{0});
  EXPECT_EQ(result.to_string(), "0");
}

TEST(to_integral_rounds_half_to_even_below_one) {
  const sourcemeta::core::Decimal value{"0.5"};
  const auto result{value.to_integral()};
  EXPECT_EQ(result, sourcemeta::core::Decimal{0});
  EXPECT_EQ(result.to_string(), "0");
}

TEST(to_integral_rounds_half_to_even_above_one) {
  const sourcemeta::core::Decimal value{"1.5"};
  const auto result{value.to_integral()};
  EXPECT_EQ(result, sourcemeta::core::Decimal{2});
  EXPECT_EQ(result.to_string(), "2");
}

TEST(to_integral_negative_fraction_below_one_keeps_sign) {
  const sourcemeta::core::Decimal value{"-0.1"};
  const auto result{value.to_integral()};
  EXPECT_TRUE(result.is_zero());
  EXPECT_TRUE(result.is_signed());
  EXPECT_EQ(result.to_string(), "-0");
}

TEST(to_integral_negative_fraction_rounds_away_from_zero) {
  const sourcemeta::core::Decimal value{"-0.7"};
  const auto result{value.to_integral()};
  EXPECT_EQ(result, sourcemeta::core::Decimal{-1});
  EXPECT_EQ(result.to_string(), "-1");
}

TEST(to_integral_tiny_fraction_keeps_sign) {
  const sourcemeta::core::Decimal value{"-0.07"};
  const auto result{value.to_integral()};
  EXPECT_TRUE(result.is_zero());
  EXPECT_TRUE(result.is_signed());
  EXPECT_EQ(result.to_string(), "-0");
}

TEST(to_integral_big_coefficient_rounds_up_with_carry) {
  const sourcemeta::core::Decimal value{"123456789012345678901234567899.9"};
  const auto result{value.to_integral()};
  EXPECT_EQ(result,
            sourcemeta::core::Decimal{"123456789012345678901234567900"});
  EXPECT_EQ(result.to_string(), "123456789012345678901234567900");
}

TEST(to_integral_big_coefficient_rounds_half_to_even) {
  const sourcemeta::core::Decimal value{"123456789012345678901234567890.5"};
  const auto result{value.to_integral()};
  EXPECT_EQ(result,
            sourcemeta::core::Decimal{"123456789012345678901234567890"});
  EXPECT_EQ(result.to_string(), "123456789012345678901234567890");
}

TEST(to_integral_big_coefficient_negative_rounds_up) {
  const sourcemeta::core::Decimal value{"-123456789012345678901234567890.7"};
  const auto result{value.to_integral()};
  EXPECT_EQ(result,
            sourcemeta::core::Decimal{"-123456789012345678901234567891"});
  EXPECT_EQ(result.to_string(), "-123456789012345678901234567891");
}

TEST(to_integral_big_fraction_below_one_rounds_up) {
  const sourcemeta::core::Decimal value{"0.99999999999999999999999999999"};
  const auto result{value.to_integral()};
  EXPECT_EQ(result, sourcemeta::core::Decimal{1});
  EXPECT_EQ(result.to_string(), "1");
}

TEST(unary_minus_of_an_integer_literal_negates_the_value) {
  const sourcemeta::core::Decimal value{3};
  const auto result{-value};
  EXPECT_EQ(result, sourcemeta::core::Decimal{-3});
  EXPECT_EQ(result.to_string(), "-3");
}

TEST(unary_plus_of_an_integer_literal_keeps_the_value) {
  const sourcemeta::core::Decimal value{3};
  const auto result{+value};
  EXPECT_EQ(result, sourcemeta::core::Decimal{3});
  EXPECT_EQ(result.to_string(), "3");
}

TEST(is_integer_unary_minus_of_real_stays_cleared) {
  const sourcemeta::core::Decimal value{"3.5"};
  const auto result{-value};
  EXPECT_FALSE(result.is_integer());
  EXPECT_EQ(result.to_string(), "-3.5");
}

TEST(add_two_zeros_takes_the_lower_exponent) {
  const sourcemeta::core::Decimal left{"0"};
  const sourcemeta::core::Decimal right{"0.00"};
  EXPECT_EQ((left + right).to_scientific_string(), "0e-2");
  EXPECT_EQ((right + left).to_scientific_string(), "0e-2");
}

TEST(add_a_zero_below_a_value_takes_the_lower_exponent) {
  const sourcemeta::core::Decimal left{"0.00"};
  const sourcemeta::core::Decimal right{"1"};
  EXPECT_EQ((left + right).to_scientific_string(), "1.00e+0");
  EXPECT_EQ((right + left).to_scientific_string(), "1.00e+0");
}

TEST(add_a_zero_above_a_value_keeps_the_exponent_of_the_value) {
  const sourcemeta::core::Decimal left{"0E+50"};
  const sourcemeta::core::Decimal right{"10000E+1"};
  EXPECT_EQ((left + right).to_scientific_string(), "1.0000e+5");
  EXPECT_EQ((right + left).to_scientific_string(), "1.0000e+5");
}

TEST(add_two_zeros_is_negative_only_when_both_are) {
  const sourcemeta::core::Decimal negative{"-0.00"};
  const sourcemeta::core::Decimal positive{"0"};
  EXPECT_TRUE((negative + negative).is_signed());
  EXPECT_FALSE((negative + positive).is_signed());
  EXPECT_FALSE((positive + negative).is_signed());
  EXPECT_FALSE((positive + positive).is_signed());
}

TEST(subtract_a_zero_below_a_value_takes_the_lower_exponent) {
  const sourcemeta::core::Decimal left{"1"};
  const sourcemeta::core::Decimal right{"0.0"};
  EXPECT_EQ((left - right).to_scientific_string(), "1.0e+0");
}

TEST(remainder_takes_the_lower_exponent_when_the_divisor_does_not_fit) {
  const sourcemeta::core::Decimal dividend{"0.5"};
  const sourcemeta::core::Decimal divisor{"2.01"};
  EXPECT_EQ((dividend % divisor).to_scientific_string(), "5.0e-1");
}

TEST(remainder_of_a_zero_above_the_divisor_takes_the_lower_exponent) {
  const sourcemeta::core::Decimal dividend{"0.00E+9"};
  const sourcemeta::core::Decimal divisor{"1"};
  EXPECT_EQ((dividend % divisor).to_scientific_string(), "0e+0");
}

TEST(divide_exactly_climbs_to_the_ideal_exponent) {
  const sourcemeta::core::Decimal one{"1"};
  const sourcemeta::core::Decimal two{"2"};
  EXPECT_EQ((one / one).to_scientific_string(), "1e+0");
  EXPECT_EQ((one / two).to_scientific_string(), "5e-1");
}

TEST(divide_exactly_carries_the_exponents_of_both_operands) {
  const sourcemeta::core::Decimal dividend{"1E+2"};
  const sourcemeta::core::Decimal divisor{"1E-2"};
  EXPECT_EQ((dividend / divisor).to_scientific_string(), "1e+4");
}

TEST(divide_a_zero_reaches_the_ideal_exponent_outright) {
  const sourcemeta::core::Decimal zero{"0"};
  const sourcemeta::core::Decimal one{"1"};
  EXPECT_EQ((zero / one).to_scientific_string(), "0e+0");
}

TEST(divide_inexactly_keeps_every_digit_it_worked_out) {
  const sourcemeta::core::Decimal one{"1"};
  const sourcemeta::core::Decimal three{"3"};
  EXPECT_EQ((one / three).to_scientific_string(), "3.333333333333333e-1");
}

TEST(exception_overflow_addition_across_a_vast_exponent_gap) {
  const sourcemeta::core::Decimal left{"1"};
  const sourcemeta::core::Decimal right{"1E-2147483647"};
  try {
    const auto result = left + right;
    FAIL();
  } catch (const sourcemeta::core::NumericOverflowError &error) {
    EXPECT_STREQ(error.what(), "Numeric overflow");
  }
}

TEST(exception_overflow_addition_of_a_zero_across_a_vast_exponent_gap) {
  const sourcemeta::core::Decimal left{"1"};
  const sourcemeta::core::Decimal right{"0E-2147483647"};
  try {
    const auto result = left + right;
    FAIL();
  } catch (const sourcemeta::core::NumericOverflowError &error) {
    EXPECT_STREQ(error.what(), "Numeric overflow");
  }
}

TEST(exception_overflow_addition_of_a_zero_the_other_way_around) {
  const sourcemeta::core::Decimal left{"0E-2147483647"};
  const sourcemeta::core::Decimal right{"1"};
  try {
    const auto result = left + right;
    FAIL();
  } catch (const sourcemeta::core::NumericOverflowError &error) {
    EXPECT_STREQ(error.what(), "Numeric overflow");
  }
}

TEST(exception_overflow_division_across_a_vast_exponent_gap) {
  const sourcemeta::core::Decimal dividend{"1E2147483646"};
  const sourcemeta::core::Decimal divisor{"1E-2147483647"};
  try {
    const auto result = dividend / divisor;
    FAIL();
  } catch (const sourcemeta::core::NumericOverflowError &error) {
    EXPECT_STREQ(error.what(), "Numeric overflow");
  }
}

TEST(divide_integer_by_a_far_larger_divisor_is_zero) {
  const sourcemeta::core::Decimal dividend{"1"};
  const sourcemeta::core::Decimal divisor{"1e999999999"};
  const auto quotient{dividend.divide_integer(divisor)};
  EXPECT_TRUE(quotient.is_zero());
  EXPECT_FALSE(quotient.is_signed());
}

TEST(divide_integer_of_a_tiny_dividend_by_a_negative_divisor_is_a_signed_zero) {
  const sourcemeta::core::Decimal dividend{"9E-999999999"};
  const sourcemeta::core::Decimal divisor{"-9.100"};
  const auto quotient{dividend.divide_integer(divisor)};
  EXPECT_TRUE(quotient.is_zero());
  EXPECT_TRUE(quotient.is_signed());
}

TEST(remainder_across_a_vast_exponent_gap_is_the_dividend) {
  const sourcemeta::core::Decimal dividend{"9E-999999999"};
  const sourcemeta::core::Decimal divisor{"9.100"};
  EXPECT_EQ(dividend % divisor, dividend);
}

TEST(comparison_of_a_wide_coefficient_at_the_top_of_the_exponent_range) {
  const sourcemeta::core::Decimal big{"999999999999999999E2147483646"};
  const sourcemeta::core::Decimal small{"1E2147483646"};
  EXPECT_FALSE(big < small);
  EXPECT_TRUE(small < big);
  EXPECT_TRUE(big > small);
  EXPECT_FALSE(small > big);
}

TEST(divide_integer_of_a_wide_coefficient_at_the_top_of_the_exponent_range) {
  const sourcemeta::core::Decimal big{"999999999999999999E2147483646"};
  const sourcemeta::core::Decimal small{"1E2147483646"};
  EXPECT_FALSE(big.divide_integer(small).is_zero());
  EXPECT_TRUE(small.divide_integer(big).is_zero());
}

TEST(to_scientific_string_of_an_adjusted_exponent_past_the_exponent_range) {
  const sourcemeta::core::Decimal value{"999E2147483646"};
  EXPECT_EQ(value.to_scientific_string(), "9.99e+2147483648");
  EXPECT_EQ(value.logb().to_string(), "2147483648");
}

TEST(comparison_of_adjusted_exponents_past_the_exponent_range) {
  const sourcemeta::core::Decimal big{"999E2147483646"};
  const sourcemeta::core::Decimal small{"1E2147483646"};
  EXPECT_FALSE(big < small);
  EXPECT_TRUE(small < big);
  EXPECT_TRUE(big > small);
  EXPECT_FALSE(small > big);
}

TEST(compare_total_of_adjusted_exponents_past_the_exponent_range) {
  const sourcemeta::core::Decimal big{"999E2147483646"};
  const sourcemeta::core::Decimal small{"1E2147483646"};
  EXPECT_EQ(big.compare_total(small).to_string(), "1");
  EXPECT_EQ(small.compare_total(big).to_string(), "-1");
}

// Lining two wide coefficients up over the distance between their exponents
// would take a coefficient as long as that distance, which is further than
// either exponent reaches. Two numbers that far apart are settled from the
// orders of magnitude they stand at, the same way the ordering settles them
TEST(equality_of_wide_coefficients_at_opposite_ends_of_the_exponent_range) {
  const sourcemeta::core::Decimal big{"1000000000000000000e2147483647"};
  const sourcemeta::core::Decimal small{"1e-2147483648"};
  EXPECT_FALSE(big == small);
  EXPECT_FALSE(small == big);
  EXPECT_NE(big, small);
  EXPECT_NE(small, big);
}

TEST(equality_of_a_wide_coefficient_with_itself_at_the_top_of_the_range) {
  const sourcemeta::core::Decimal value{"1000000000000000000e2147483647"};
  EXPECT_EQ(value, value);
  EXPECT_FALSE(value != value);
}

TEST(equality_of_a_wide_coefficient_with_itself_at_the_bottom_of_the_range) {
  const sourcemeta::core::Decimal value{"1000000000000000000e-2147483648"};
  EXPECT_EQ(value, value);
  EXPECT_FALSE(value != value);
}

// Two spellings of one number stand at the same order of magnitude, so the
// shortcut above lets them through to be lined up and compared
TEST(equality_of_wide_coefficients_spelling_one_number_two_ways) {
  const sourcemeta::core::Decimal left{"1000000000000000000e5"};
  const sourcemeta::core::Decimal right{"10000000000000000000000e1"};
  EXPECT_EQ(left, right);
  EXPECT_EQ(right, left);
  EXPECT_FALSE(left != right);
}

TEST(inequality_of_wide_coefficients_at_one_order_of_magnitude) {
  const sourcemeta::core::Decimal left{"1000000000000000001e5"};
  const sourcemeta::core::Decimal right{"10000000000000000000000e1"};
  EXPECT_FALSE(left == right);
  EXPECT_NE(left, right);
}

TEST(equality_of_a_wide_coefficient_with_a_zero_at_the_same_magnitude) {
  const sourcemeta::core::Decimal value{"1000000000000000000e-2147483648"};
  const sourcemeta::core::Decimal zero{"0e-2147483630"};
  EXPECT_FALSE(value == zero);
  EXPECT_FALSE(zero == value);
  EXPECT_NE(value, zero);
}

TEST(divide_integer_of_adjusted_exponents_past_the_exponent_range) {
  const sourcemeta::core::Decimal big{"999E2147483646"};
  const sourcemeta::core::Decimal small{"1E2147483646"};
  EXPECT_FALSE(big.divide_integer(small).is_zero());
  EXPECT_TRUE(small.divide_integer(big).is_zero());
}

TEST(trim_removes_the_zeros_past_the_decimal_point) {
  EXPECT_EQ(sourcemeta::core::Decimal{"10.0"}.trim().to_scientific_string(),
            "1.0e+1");
  EXPECT_EQ(sourcemeta::core::Decimal{"10.00"}.trim().to_scientific_string(),
            "1.0e+1");
  EXPECT_EQ(sourcemeta::core::Decimal{"1.00"}.trim().to_scientific_string(),
            "1e+0");
  EXPECT_EQ(sourcemeta::core::Decimal{"1.100"}.trim().to_scientific_string(),
            "1.1e+0");
  EXPECT_EQ(sourcemeta::core::Decimal{"120.00"}.trim().to_scientific_string(),
            "1.20e+2");
  EXPECT_EQ(
      sourcemeta::core::Decimal{"1.1000E+3"}.trim().to_scientific_string(),
      "1.100e+3");
}

TEST(trim_leaves_an_exponent_already_at_zero_alone) {
  EXPECT_EQ(sourcemeta::core::Decimal{"1.0E+1"}.trim().to_scientific_string(),
            "1.0e+1");
  EXPECT_EQ(sourcemeta::core::Decimal{"1.00E+2"}.trim().to_scientific_string(),
            "1.00e+2");
  EXPECT_EQ(sourcemeta::core::Decimal{"120"}.trim().to_scientific_string(),
            "1.20e+2");
}

TEST(trim_takes_every_zero_once_the_exponent_is_past_the_point) {
  EXPECT_EQ(sourcemeta::core::Decimal{"10E+1"}.trim().to_scientific_string(),
            "1e+2");
  EXPECT_EQ(sourcemeta::core::Decimal{"100E+1"}.trim().to_scientific_string(),
            "1e+3");
  EXPECT_EQ(sourcemeta::core::Decimal{"1.00E+3"}.trim().to_scientific_string(),
            "1e+3");
  EXPECT_EQ(sourcemeta::core::Decimal{"1.10E+3"}.trim().to_scientific_string(),
            "1.1e+3");
}

TEST(trim_sends_a_zero_back_to_the_point_and_keeps_its_sign) {
  EXPECT_EQ(sourcemeta::core::Decimal{"0.00"}.trim().to_scientific_string(),
            "0e+0");
  EXPECT_EQ(sourcemeta::core::Decimal{"0E+5"}.trim().to_scientific_string(),
            "0e+0");
  EXPECT_EQ(sourcemeta::core::Decimal{"-0.00"}.trim().to_scientific_string(),
            "-0e+0");
  EXPECT_EQ(sourcemeta::core::Decimal{"-0E+1"}.trim().to_scientific_string(),
            "-0e+0");
}

TEST(trim_keeps_the_sign_of_a_negative_value) {
  EXPECT_EQ(sourcemeta::core::Decimal{"-1.00"}.trim().to_scientific_string(),
            "-1e+0");
  EXPECT_EQ(sourcemeta::core::Decimal{"-10.0"}.trim().to_scientific_string(),
            "-1.0e+1");
  EXPECT_EQ(sourcemeta::core::Decimal{"-10E+1"}.trim().to_scientific_string(),
            "-1e+2");
}

TEST(trim_leaves_a_value_with_no_trailing_zero_alone) {
  EXPECT_EQ(sourcemeta::core::Decimal{"1.1"}.trim().to_scientific_string(),
            "1.1e+0");
  EXPECT_EQ(sourcemeta::core::Decimal{"11"}.trim().to_scientific_string(),
            "1.1e+1");
  EXPECT_EQ(sourcemeta::core::Decimal{"0.000001"}.trim().to_scientific_string(),
            "1e-6");
}

TEST(trim_leaves_what_is_not_finite_alone) {
  EXPECT_TRUE(sourcemeta::core::Decimal::infinity().trim().is_infinite());
  EXPECT_FALSE(sourcemeta::core::Decimal::infinity().trim().is_signed());
  EXPECT_TRUE(
      sourcemeta::core::Decimal::negative_infinity().trim().is_infinite());
  EXPECT_TRUE(
      sourcemeta::core::Decimal::negative_infinity().trim().is_signed());

  const auto quiet{sourcemeta::core::Decimal{"NaN999"}.trim()};
  EXPECT_TRUE(quiet.is_qnan());
  EXPECT_EQ(quiet.nan_payload(), 999);

  const auto signalling{sourcemeta::core::Decimal{"-sNaN777"}.trim()};
  EXPECT_TRUE(signalling.is_snan());
  EXPECT_TRUE(signalling.is_signed());
  EXPECT_EQ(signalling.nan_payload(), 777);
}

TEST(trim_stops_at_the_point_where_reduce_carries_on) {
  const sourcemeta::core::Decimal value{"120.00"};
  EXPECT_EQ(value.trim().to_scientific_string(), "1.20e+2");
  EXPECT_EQ(value.reduce().to_scientific_string(), "1.2e+2");
}

TEST(trim_of_a_big_coefficient_removes_the_zeros_past_the_point) {
  const sourcemeta::core::Decimal value{"12345678901234567890.12300"};
  EXPECT_EQ(value.trim().to_scientific_string(),
            "1.2345678901234567890123e+19");
}

TEST(stripping_keeps_a_value_whose_exponent_has_no_room_left) {
  const sourcemeta::core::Decimal big{"1000000000000000000E2147483647"};
  EXPECT_EQ(big.trim().to_scientific_string(),
            "1.000000000000000000e+2147483665");
  EXPECT_EQ(big.reduce().to_scientific_string(),
            "1.000000000000000000e+2147483665");

  const sourcemeta::core::Decimal compact{"100E2147483647"};
  EXPECT_EQ(compact.trim().to_scientific_string(), "1.00e+2147483649");
  EXPECT_EQ(compact.reduce().to_scientific_string(), "1.00e+2147483649");
}

TEST(stripping_lifts_an_exponent_only_as_far_as_it_will_go) {
  const sourcemeta::core::Decimal compact{"1000E2147483646"};
  EXPECT_EQ(compact.trim().to_scientific_string(), "1.00e+2147483649");
  EXPECT_EQ(compact.reduce().to_scientific_string(), "1.00e+2147483649");

  const sourcemeta::core::Decimal big{"1000000000000000000000E2147483645"};
  EXPECT_EQ(big.trim().to_scientific_string(),
            "1.0000000000000000000e+2147483666");
  EXPECT_EQ(big.reduce().to_scientific_string(),
            "1.0000000000000000000e+2147483666");
}

TEST(adding_at_the_top_of_the_exponent_range_keeps_the_exponent) {
  const sourcemeta::core::Decimal left{"9e2147483647"};
  const sourcemeta::core::Decimal right{"9e2147483647"};
  const sourcemeta::core::Decimal expected{"18e2147483647"};
  const auto result{left + right};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.same_quantum(expected));
  EXPECT_EQ(result.to_scientific_string(), "1.8e+2147483648");
}

TEST(adding_at_the_bottom_of_the_exponent_range_keeps_the_exponent) {
  const sourcemeta::core::Decimal left{"1e-2147483648"};
  const sourcemeta::core::Decimal right{"1e-2147483648"};
  const sourcemeta::core::Decimal expected{"2e-2147483648"};
  const auto result{left + right};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.same_quantum(expected));
}

TEST(multiplying_at_the_top_of_the_exponent_range_keeps_the_exponent) {
  const sourcemeta::core::Decimal value{"9e2147483647"};
  const sourcemeta::core::Decimal multiplier{10};
  const sourcemeta::core::Decimal expected{"90e2147483647"};
  const auto result{value * multiplier};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.same_quantum(expected));
}

TEST(a_value_at_the_bottom_of_the_exponent_range_is_not_integral) {
  const sourcemeta::core::Decimal value{"1e-2147483648"};
  EXPECT_FALSE(value.is_integral());
  EXPECT_TRUE(value.is_real());
}

TEST(a_big_value_at_the_bottom_of_the_exponent_range_is_not_integral) {
  const sourcemeta::core::Decimal value{
      "1234567890123456789012345e-2147483648"};
  EXPECT_FALSE(value.is_integral());
  EXPECT_TRUE(value.is_real());
}

TEST(a_zero_at_the_bottom_of_the_exponent_range_is_integral) {
  const sourcemeta::core::Decimal value{"0e-2147483648"};
  EXPECT_TRUE(value.is_integral());
  EXPECT_FALSE(value.is_real());
}

TEST(to_integral_at_the_bottom_of_the_exponent_range_is_zero) {
  const sourcemeta::core::Decimal value{"1e-2147483648"};
  const auto result{value.to_integral()};
  EXPECT_TRUE(result.is_zero());
  EXPECT_EQ(result.to_string(), "0");
}

TEST(to_integral_of_a_negative_at_the_bottom_of_the_exponent_range_is_zero) {
  const sourcemeta::core::Decimal value{"-1e-2147483648"};
  const auto result{value.to_integral()};
  EXPECT_TRUE(result.is_zero());
  EXPECT_TRUE(result.is_signed());
  EXPECT_EQ(result.to_string(), "-0");
}

TEST(to_integral_of_a_big_value_at_the_bottom_of_the_exponent_range_is_zero) {
  const sourcemeta::core::Decimal value{
      "1234567890123456789012345e-2147483648"};
  const auto result{value.to_integral()};
  EXPECT_TRUE(result.is_zero());
  EXPECT_EQ(result.to_string(), "0");
}

// A decimal point that sits past every digit the coefficient holds leaves no
// digit on the integer side to round towards, and the zero that comes out of
// it keeps the sign it went in with
TEST(to_integral_of_a_zero_scaled_below_the_integer_boundary_is_zero) {
  const sourcemeta::core::Decimal value{"0e-18"};
  const auto result{value.to_integral()};
  EXPECT_TRUE(result.is_zero());
  EXPECT_FALSE(result.is_signed());
  EXPECT_EQ(result.to_string(), "0");
}

TEST(to_integral_of_a_negative_zero_scaled_down_keeps_its_sign) {
  const sourcemeta::core::Decimal value{"-0e-36"};
  const auto result{value.to_integral()};
  EXPECT_TRUE(result.is_zero());
  EXPECT_TRUE(result.is_signed());
  EXPECT_EQ(result.to_string(), "-0");
}

TEST(to_integral_of_a_value_below_the_integer_boundary_is_zero) {
  const sourcemeta::core::Decimal value{"600000000000000000e-36"};
  const auto result{value.to_integral()};
  EXPECT_TRUE(result.is_zero());
  EXPECT_FALSE(result.is_signed());
  EXPECT_EQ(result.to_string(), "0");
}

TEST(to_integral_of_a_negative_below_the_integer_boundary_keeps_its_sign) {
  const sourcemeta::core::Decimal value{"-600000000000000000e-36"};
  const auto result{value.to_integral()};
  EXPECT_TRUE(result.is_zero());
  EXPECT_TRUE(result.is_signed());
  EXPECT_EQ(result.to_string(), "-0");
}

TEST(to_integral_below_the_integer_boundary_matches_the_exponent_form) {
  const sourcemeta::core::Decimal full{"600000000000000000e-36"};
  const sourcemeta::core::Decimal exponential{"6e-19"};
  const auto result{exponential.to_integral()};
  EXPECT_EQ(full.to_integral(), result);
  EXPECT_TRUE(result.is_zero());
  EXPECT_FALSE(result.is_signed());
  EXPECT_EQ(result.to_string(), "0");
}

TEST(dividing_minus_one_by_seven_rounds_half_even) {
  const sourcemeta::core::Decimal dividend{-1};
  const sourcemeta::core::Decimal divisor{7};
  EXPECT_EQ((dividend / divisor).to_string(), "-0.1428571428571429");
}

TEST(dividing_by_twice_a_power_of_ten_is_exact) {
  const sourcemeta::core::Decimal dividend{"100000000000000011"};
  const sourcemeta::core::Decimal divisor{"200000000000000000"};
  EXPECT_EQ((dividend / divisor).to_string(), "0.500000000000000055");
}

TEST(dividing_below_one_by_twice_a_power_of_ten_is_exact) {
  const sourcemeta::core::Decimal dividend{"99999999999999989"};
  const sourcemeta::core::Decimal divisor{"200000000000000000"};
  EXPECT_EQ((dividend / divisor).to_string(), "0.499999999999999945");
}

TEST(divisible_by_across_the_whole_exponent_range) {
  const sourcemeta::core::Decimal dividend{"9e2147483647"};
  const sourcemeta::core::Decimal divisor{"3e-2147483648"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

TEST(divisible_by_across_the_whole_exponent_range_is_false) {
  const sourcemeta::core::Decimal dividend{"1e2147483647"};
  const sourcemeta::core::Decimal divisor{"3e-2147483648"};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

TEST(to_integral_of_a_sum_that_fills_the_compact_range) {
  const sourcemeta::core::Decimal left{"920000000000000000e-19"};
  const sourcemeta::core::Decimal right{"920000000000000000e-19"};
  const auto sum{left + right};
  EXPECT_EQ(sum, sourcemeta::core::Decimal{"0.184"});
  const auto result{sum.to_integral()};
  EXPECT_TRUE(result.is_zero());
  EXPECT_EQ(result.to_string(), "0");
}

TEST(dividing_rounds_a_quotient_back_into_the_lowest_exponent) {
  const sourcemeta::core::Decimal dividend{"1e-2147483632"};
  const sourcemeta::core::Decimal divisor{3};
  const sourcemeta::core::Decimal expected{"3333333333333333e-2147483648"};
  const auto result{dividend / divisor};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.same_quantum(expected));
}

TEST(dividing_rounds_half_even_at_the_lowest_exponent) {
  const sourcemeta::core::Decimal dividend{"12345678901234567e-2147483648"};
  const sourcemeta::core::Decimal divisor{2};
  const sourcemeta::core::Decimal expected{"6172839450617284e-2147483648"};
  const auto result{dividend / divisor};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.same_quantum(expected));
}

// Rounding up here carries past the precision, which gives up one more digit
// and lifts the exponent once further than the coefficient width alone
// predicts. That last step is what brings the result back inside the range, so
// a quotient refused on the prediction would be one the storage holds
TEST(dividing_carries_a_rounded_quotient_back_into_the_lowest_exponent) {
  const sourcemeta::core::Decimal dividend{"99999999999999995e-2147483648"};
  const sourcemeta::core::Decimal divisor{100};
  const sourcemeta::core::Decimal expected{"1000000000000000e-2147483648"};
  const auto result{dividend / divisor};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.same_quantum(expected));
}

TEST(dividing_carries_a_negative_quotient_back_into_the_lowest_exponent) {
  const sourcemeta::core::Decimal dividend{"-99999999999999995e-2147483648"};
  const sourcemeta::core::Decimal divisor{100};
  const sourcemeta::core::Decimal expected{"-1000000000000000e-2147483648"};
  const auto result{dividend / divisor};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.is_signed());
  EXPECT_TRUE(result.same_quantum(expected));
}

TEST(compound_dividing_carries_a_quotient_back_into_the_lowest_exponent) {
  sourcemeta::core::Decimal dividend{"99999999999999995e-2147483648"};
  const sourcemeta::core::Decimal divisor{100};
  dividend /= divisor;
  const sourcemeta::core::Decimal expected{"1000000000000000e-2147483648"};
  EXPECT_EQ(dividend, expected);
  EXPECT_TRUE(dividend.same_quantum(expected));
}

// A quotient the carry cannot rescue is still refused, which is what keeps the
// allowance above from letting a result past the range through
TEST(dividing_past_the_lowest_exponent_beyond_the_carry_overflows) {
  const sourcemeta::core::Decimal dividend{"99999999999999995e-2147483648"};
  const sourcemeta::core::Decimal divisor{1000};
  try {
    [[maybe_unused]] const auto result{dividend / divisor};
    FAIL();
  } catch (const sourcemeta::core::NumericOverflowError &error) {
    EXPECT_STREQ(error.what(), "Numeric overflow");
  }
}

TEST(dividing_a_zero_at_the_lowest_exponent_keeps_its_quantum) {
  const sourcemeta::core::Decimal dividend{"0e-2147483648"};
  const sourcemeta::core::Decimal divisor{1};
  const sourcemeta::core::Decimal expected{"0e-2147483648"};
  const auto result{dividend / divisor};
  EXPECT_TRUE(result.is_zero());
  EXPECT_FALSE(result.is_signed());
  EXPECT_TRUE(result.same_quantum(expected));
}

TEST(dividing_a_negative_zero_at_the_lowest_exponent_keeps_its_sign) {
  const sourcemeta::core::Decimal dividend{"-0e-2147483648"};
  const sourcemeta::core::Decimal divisor{1};
  const sourcemeta::core::Decimal expected{"-0e-2147483648"};
  const auto result{dividend / divisor};
  EXPECT_TRUE(result.is_zero());
  EXPECT_TRUE(result.is_signed());
  EXPECT_TRUE(result.same_quantum(expected));
}

TEST(to_integral_of_a_long_negative_fraction_keeps_its_sign) {
  const sourcemeta::core::Decimal value{
      "-0.0000000000000000000000000000000000000001"};
  const auto result{value.to_integral()};
  EXPECT_TRUE(result.is_zero());
  EXPECT_TRUE(result.is_signed());
  EXPECT_EQ(result.to_string(), "-0");
}

TEST(a_zero_with_a_large_exponent_fits_every_integer_type) {
  const sourcemeta::core::Decimal value{"0e40"};
  EXPECT_TRUE(value.is_integral());
  EXPECT_TRUE(value.is_int32());
  EXPECT_TRUE(value.is_int64());
  EXPECT_EQ(value.to_int32(), 0);
  EXPECT_EQ(value.to_int64(), 0);
}

TEST(parsing_rejects_an_exponent_past_int64) {
  try {
    const sourcemeta::core::Decimal value{"1e10000000000000000000"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(parsing_rejects_repeated_exponent_signs) {
  try {
    const sourcemeta::core::Decimal value{"1e--0"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(divide_integer_of_a_scaled_zero_by_one_has_a_zero_exponent) {
  const sourcemeta::core::Decimal dividend{"0.00E+9"};
  const sourcemeta::core::Decimal divisor{1};
  const auto result{dividend.divide_integer(divisor)};
  EXPECT_TRUE(result.is_zero());
  EXPECT_TRUE(result.same_quantum(sourcemeta::core::Decimal{0}));
  EXPECT_EQ(result.to_string(), "0");
}

TEST(exception_invalid_operation_logb_signaling_nan) {
  const auto value{sourcemeta::core::Decimal::snan()};
  try {
    const auto result = value.logb();
    FAIL();
  } catch (const sourcemeta::core::NumericInvalidOperationError &error) {
    EXPECT_STREQ(error.what(), "Invalid numeric operation");
  }
}

TEST(logb_quiet_nan_is_returned_whole) {
  const auto value{sourcemeta::core::Decimal{"NaN123"}};
  const auto result{value.logb()};
  EXPECT_TRUE(result.is_qnan());
  EXPECT_EQ(result.nan_payload(), 123);
  EXPECT_FALSE(result.is_signed());
}

TEST(exception_invalid_operation_reduce_signaling_nan) {
  const auto value{sourcemeta::core::Decimal{"-sNaN010"}};
  try {
    const auto result = value.reduce();
    FAIL();
  } catch (const sourcemeta::core::NumericInvalidOperationError &error) {
    EXPECT_STREQ(error.what(), "Invalid numeric operation");
  }
}

TEST(trim_signaling_nan_is_returned_whole) {
  const auto value{sourcemeta::core::Decimal{"-sNaN777"}};
  const auto result{value.trim()};
  EXPECT_TRUE(result.is_snan());
  EXPECT_EQ(result.nan_payload(), 777);
  EXPECT_TRUE(result.is_signed());
}

TEST(exception_invalid_operation_to_integral_signaling_nan) {
  const auto value{sourcemeta::core::Decimal{"sNaN080"}};
  try {
    const auto result = value.to_integral();
    FAIL();
  } catch (const sourcemeta::core::NumericInvalidOperationError &error) {
    EXPECT_STREQ(error.what(), "Invalid numeric operation");
  }
}

TEST(to_integral_quiet_nan_is_returned_whole) {
  const auto value{sourcemeta::core::Decimal{"-NaN080"}};
  const auto result{value.to_integral()};
  EXPECT_TRUE(result.is_qnan());
  EXPECT_EQ(result.nan_payload(), 80);
  EXPECT_TRUE(result.is_signed());
}

TEST(to_integral_infinity_does_not_signal) {
  const auto value{sourcemeta::core::Decimal::negative_infinity()};
  const auto result{value.to_integral()};
  EXPECT_TRUE(result.is_infinite());
  EXPECT_TRUE(result.is_signed());
}

TEST(strict_from_double_negative_denormal_minimum) {
  const auto value{sourcemeta::core::Decimal::strict_from(
      -std::numeric_limits<double>::denorm_min())};
  EXPECT_TRUE(value.is_signed());
  EXPECT_EQ(value, sourcemeta::core::Decimal{"-5e-324"});
}

TEST(strict_from_double_negative_zero_keeps_its_sign) {
  const auto value{sourcemeta::core::Decimal::strict_from(-0.0)};
  EXPECT_TRUE(value.is_zero());
  EXPECT_TRUE(value.is_signed());
}

TEST(divide_by_a_power_of_ten_keeps_the_eighteenth_digit) {
  const sourcemeta::core::Decimal numerator{"100000000000000001"};
  const sourcemeta::core::Decimal denominator{"100000000000000000"};
  const sourcemeta::core::Decimal expected{"1.00000000000000001"};
  const auto result{numerator / denominator};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.same_quantum(expected));
}

TEST(divide_negative_by_a_power_of_ten_keeps_the_eighteenth_digit) {
  const sourcemeta::core::Decimal numerator{"-100000000000000001"};
  const sourcemeta::core::Decimal denominator{"100000000000000000"};
  const sourcemeta::core::Decimal expected{"-1.00000000000000001"};
  const auto result{numerator / denominator};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.same_quantum(expected));
}

TEST(divide_exact_integer_strips_to_the_preferred_quantum) {
  const sourcemeta::core::Decimal numerator{"100000000000000000"};
  const sourcemeta::core::Decimal denominator{"100000000000000000"};
  const sourcemeta::core::Decimal expected{1};
  const auto result{numerator / denominator};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.same_quantum(expected));
}

// A sum of two compact coefficients reaches one digit further than either of
// them, so it lands outside the range the compact paths may hold. Keeping it
// there anyway stays unnoticed until a later sum over it runs past what the
// narrow form can carry, which takes four doublings to reach from here.
TEST(compound_add_repeated_doubling_beyond_the_compact_range) {
  sourcemeta::core::Decimal value{"999999999999999999"};
  value += value;
  value += value;
  value += value;
  value += value;
  const sourcemeta::core::Decimal expected{"15999999999999999984"};
  EXPECT_EQ(value, expected);
  EXPECT_TRUE(value.same_quantum(expected));
}

TEST(compound_add_repeated_doubling_beyond_the_compact_range_keeps_the_sign) {
  sourcemeta::core::Decimal value{"-999999999999999999"};
  value += value;
  value += value;
  value += value;
  value += value;
  const sourcemeta::core::Decimal expected{"-15999999999999999984"};
  EXPECT_EQ(value, expected);
  EXPECT_TRUE(value.is_signed());
  EXPECT_TRUE(value.same_quantum(expected));
}

// Rounding only ever raises the exponent, so allowing for it when weighing the
// floor lets a quotient that lands below the narrowest exponent pass and wrap
// on being narrowed, coming back with the opposite sign of exponent. What is
// weighed against the floor has to be where the exponent actually lands.
TEST(divide_below_the_narrowest_exponent_overflows) {
  const sourcemeta::core::Decimal dividend{"1e-2147483633"};
  try {
    const auto result{dividend / sourcemeta::core::Decimal{3}};
    FAIL();
  } catch (const sourcemeta::core::NumericOverflowError &error) {
    EXPECT_STREQ(error.what(), "Numeric overflow");
  }
}

// A product whose two exponents sum to exactly the widest one is held, since
// rounding is no longer there to carry that sum any further
TEST(multiply_landing_exactly_on_the_widest_exponent_is_held) {
  const sourcemeta::core::Decimal left{"99999999999999999e2147483630"};
  const auto result{left * sourcemeta::core::Decimal{"1e17"}};
  const sourcemeta::core::Decimal expected{"99999999999999999e2147483647"};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.same_quantum(expected));
}

// A coefficient of seventeen digits keeps every one of them, where rounding to
// a working precision would have let the last go and raised the exponent to
// stand in for it
TEST(multiply_by_one_keeps_every_digit_of_the_coefficient) {
  const sourcemeta::core::Decimal left{"99999999999999999e2147483645"};
  const auto result{left * sourcemeta::core::Decimal{1}};
  const sourcemeta::core::Decimal expected{"99999999999999999e2147483645"};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.same_quantum(expected));
}

// A result too small to be written in full is reported as out of range by the
// C library on some platforms although the format holds it. Reading a value
// back goes through this module's own conversion for that reason, and for the
// separate reason that the C library reads the separator the running locale
// names rather than the one a written decimal carries. This pins the choice of
// conversion, so it also stands guard over that second reason, which cannot be
// shown directly without a locale the platform may not carry.
TEST(to_double_keeps_a_subnormal_result) {
  const sourcemeta::core::Decimal value{"0." + std::string(309, '0') + "5"};
  const auto result{value.to_double()};
  EXPECT_GT(result, 0.0);
  EXPECT_LT(result, 1e-300);
}

TEST(not_a_number_with_a_wrong_third_letter) {
  try {
    const sourcemeta::core::Decimal value{"Nax"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(signalling_not_a_number_with_a_wrong_second_letter) {
  try {
    const sourcemeta::core::Decimal value{"sxaN"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(signalling_not_a_number_with_a_wrong_third_letter) {
  try {
    const sourcemeta::core::Decimal value{"sNxN"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(signalling_not_a_number_with_a_wrong_fourth_letter) {
  try {
    const sourcemeta::core::Decimal value{"sNax"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(infinity_with_a_wrong_second_letter) {
  try {
    const sourcemeta::core::Decimal value{"Ixf"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(infinity_with_a_wrong_third_letter) {
  try {
    const sourcemeta::core::Decimal value{"Inx"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(infinity_with_a_wrong_fourth_letter) {
  try {
    const sourcemeta::core::Decimal value{"Infxnity"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(infinity_with_a_wrong_fifth_letter) {
  try {
    const sourcemeta::core::Decimal value{"Infixity"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(infinity_with_a_wrong_sixth_letter) {
  try {
    const sourcemeta::core::Decimal value{"Infinxty"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(infinity_with_a_wrong_seventh_letter) {
  try {
    const sourcemeta::core::Decimal value{"Infinixy"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(infinity_with_a_wrong_eighth_letter) {
  try {
    const sourcemeta::core::Decimal value{"Infinitx"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(not_a_number_in_lower_case) {
  const sourcemeta::core::Decimal value{"nan"};
  EXPECT_TRUE(value.is_nan());
  EXPECT_FALSE(value.is_snan());
}

TEST(signalling_not_a_number_in_upper_case) {
  const sourcemeta::core::Decimal value{"SNAN"};
  EXPECT_TRUE(value.is_snan());
}

TEST(infinity_in_lower_case) {
  const sourcemeta::core::Decimal value{"inf"};
  EXPECT_TRUE(value.is_infinite());
}

TEST(infinity_spelled_out_in_upper_case) {
  const sourcemeta::core::Decimal value{"INFINITY"};
  EXPECT_TRUE(value.is_infinite());
}

TEST(infinity_spelled_out_in_mixed_case) {
  const sourcemeta::core::Decimal value{"InFiNiTy"};
  EXPECT_TRUE(value.is_infinite());
}

// Each letter is accepted in either case, so which of the two spellings of it
// decides the reading is the one the rest of the word is written in
TEST(upper_case_infinity_with_a_wrong_fourth_letter) {
  try {
    const sourcemeta::core::Decimal value{"INFXNITY"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(upper_case_infinity_with_a_wrong_fifth_letter) {
  try {
    const sourcemeta::core::Decimal value{"INFIXITY"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(upper_case_infinity_with_a_wrong_sixth_letter) {
  try {
    const sourcemeta::core::Decimal value{"INFINXTY"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(upper_case_infinity_with_a_wrong_seventh_letter) {
  try {
    const sourcemeta::core::Decimal value{"INFINIXY"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(upper_case_infinity_with_a_wrong_eighth_letter) {
  try {
    const sourcemeta::core::Decimal value{"INFINITX"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

TEST(upper_case_signalling_not_a_number_with_a_wrong_third_letter) {
  try {
    const sourcemeta::core::Decimal value{"SNXN"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

// A coefficient carried in the wide storage still reads back as a single zero
// digit once the two sides of a subtraction cancel each other out
TEST(subtracting_equal_wide_coefficients_reads_back_as_zero) {
  const sourcemeta::core::Decimal left{
      std::string{"123456789012345678901234567890"}};
  const sourcemeta::core::Decimal right{
      std::string{"123456789012345678901234567890"}};
  const auto result{left - right};
  EXPECT_TRUE(result.is_zero());
  EXPECT_EQ(result.to_string(), "0");
}

// Summing two coefficients whose top words carry over needs one more word than
// either of them occupies on its own
TEST(adding_wide_coefficients_that_carry_into_a_new_word) {
  const sourcemeta::core::Decimal left{
      std::string{"999999999999999999999999999999999999"}};
  const sourcemeta::core::Decimal right{
      std::string{"999999999999999999999999999999999999"}};
  EXPECT_EQ((left + right).to_string(),
            "1999999999999999999999999999999999998");
}

// IEEE 754 roundTiesToEven keeps the tie only where nothing follows the five,
// so a digit after it settles the direction on its own
TEST(to_integral_rounds_up_past_a_tie_that_carries_more_digits) {
  const sourcemeta::core::Decimal value{
      std::string{"12345678901234567890123456789.50001"}};
  EXPECT_EQ(value.to_integral().to_string(), "12345678901234567890123456790");
}

TEST(to_integral_keeps_a_tie_on_the_even_side) {
  const sourcemeta::core::Decimal value{
      std::string{"12345678901234567890123456788.5"}};
  EXPECT_EQ(value.to_integral().to_string(), "12345678901234567890123456788");
}

// A coefficient of more digits than the inline storage holds moves to the heap,
// and what it holds reads back the same either way
TEST(coefficient_that_outgrows_the_inline_storage) {
  const std::string digits(100, '9');
  const sourcemeta::core::Decimal value{digits};
  EXPECT_EQ(value.to_string(), digits);
  const auto doubled{value + value};
  EXPECT_EQ(doubled.to_string(), "1" + std::string(99, '9') + "8");
}

// Lining two coefficients up means scaling one of them, and an exponent that
// runs more than eighteen digits ahead of the other cannot be scaled into the
// same storage, so the one carrying it is the larger in magnitude outright
TEST(compare_total_across_an_exponent_gap_too_wide_to_scale) {
  const sourcemeta::core::Decimal left{std::string{"1e30"}};
  const sourcemeta::core::Decimal right{std::string{"1"}};
  EXPECT_EQ(left.compare_total(right).to_string(), "1");
  EXPECT_EQ(right.compare_total(left).to_string(), "-1");
}

TEST(less_than_across_an_exponent_gap_too_wide_to_scale) {
  const sourcemeta::core::Decimal left{std::string{"1e30"}};
  const sourcemeta::core::Decimal right{std::string{"1"}};
  EXPECT_FALSE(left < right);
  EXPECT_TRUE(right < left);
}

// A coefficient wider than a hundred and twenty eight bits is held on the heap,
// so the paths below drive the wide representation rather than the inline one
TEST(big_move_assignment_over_another_big) {
  sourcemeta::core::Decimal left{
      "12345678901234567890123456789012345678901234567890"};
  sourcemeta::core::Decimal right{
      "98765432109876543210987654321098765432109876543210"};
  left = std::move(right);
  EXPECT_EQ(left.to_string(),
            "98765432109876543210987654321098765432109876543210");
}

TEST(big_subtraction_to_zero) {
  const sourcemeta::core::Decimal value{
      "12345678901234567890123456789012345678901234567890"};
  const auto result{value - value};
  EXPECT_TRUE(result.is_zero());
  EXPECT_EQ(result.to_string(), "0");
}

TEST(big_subtraction_to_zero_keeps_its_quantum) {
  const sourcemeta::core::Decimal value{
      "1234567890123456789012345678901234567890.1234567890"};
  const auto result{value - value};
  EXPECT_TRUE(result.is_zero());
  EXPECT_TRUE(result.same_quantum(sourcemeta::core::Decimal{"0.0000000000"}));
}

TEST(big_divided_by_big) {
  const sourcemeta::core::Decimal dividend{
      "98765432109876543210987654321098765432109876543210"};
  const sourcemeta::core::Decimal divisor{
      "12345678901234567890123456789012345678901234567890"};
  const auto result{dividend.divide_integer(divisor)};
  EXPECT_EQ(result.to_string(), "8");
}

TEST(big_divided_by_a_small_value) {
  const sourcemeta::core::Decimal dividend{
      "12345678901234567890123456789012345678901234567890"};
  const sourcemeta::core::Decimal divisor{7};
  const auto result{dividend.divide_integer(divisor)};
  EXPECT_EQ(result.to_string(),
            "1763668414462081127160493827001763668414462081127");
}

TEST(big_modulo_a_small_value) {
  const sourcemeta::core::Decimal dividend{
      "12345678901234567890123456789012345678901234567890"};
  const sourcemeta::core::Decimal divisor{7};
  EXPECT_EQ((dividend % divisor).to_string(), "1");
}

TEST(big_addition_carries_across_every_word) {
  const sourcemeta::core::Decimal left{
      "99999999999999999999999999999999999999999999999999"};
  const sourcemeta::core::Decimal right{1};
  EXPECT_EQ((left + right).to_string(),
            "100000000000000000000000000000000000000000000000000");
}

TEST(big_multiplication_of_two_wide_values) {
  const sourcemeta::core::Decimal left{
      "12345678901234567890123456789012345678901234567890"};
  // The product of two fifty digit values spans ninety nine digits, every one
  // of which it keeps
  EXPECT_EQ(left * left,
            sourcemeta::core::Decimal{
                "15241578753238836750495351562566681945008382873375704923"
                "6500533455762536198787501905199875019052100"});
}

TEST(big_negative_is_signed) {
  const sourcemeta::core::Decimal value{
      "-12345678901234567890123456789012345678901234567890"};
  EXPECT_TRUE(value.is_signed());
  EXPECT_EQ(value.to_string(),
            "-12345678901234567890123456789012345678901234567890");
}

TEST(big_compared_against_a_wider_one) {
  const sourcemeta::core::Decimal narrow{
      "12345678901234567890123456789012345678901234567890"};
  const sourcemeta::core::Decimal wide{
      "123456789012345678901234567890123456789012345678901234567890"};
  EXPECT_TRUE(narrow < wide);
  EXPECT_TRUE(wide > narrow);
}

TEST(big_value_with_a_negative_exponent_as_a_double) {
  const sourcemeta::core::Decimal value{
      "1234567890123456789012345678901234567890.5"};
  EXPECT_TRUE(value.to_double() > 1.2345e39);
  EXPECT_TRUE(value.to_double() < 1.2346e39);
}

TEST(big_value_strips_its_trailing_zeros) {
  const sourcemeta::core::Decimal value{
      "123456789012345678901234567890123456789000000000000"};
  const auto stripped{value.reduce()};
  EXPECT_EQ(stripped, value);
  EXPECT_TRUE(stripped.same_quantum(sourcemeta::core::Decimal{
      "1.23456789012345678901234567890123456789E+50"}));
}

TEST(heap_coefficient_addition_across_exponents) {
  const sourcemeta::core::Decimal wide{"1" + std::string(79, '0') + "7"};
  const sourcemeta::core::Decimal small{"1E-5"};
  EXPECT_EQ(wide + small, small + wide);
  EXPECT_TRUE(wide + small > wide);
}

TEST(heap_coefficient_subtraction_across_exponents) {
  const sourcemeta::core::Decimal wide{"1" + std::string(79, '0') + "7"};
  const sourcemeta::core::Decimal small{"1E-5"};
  EXPECT_TRUE(wide - small < wide);
  EXPECT_TRUE(small - wide < small);
}

// A square of a fifty digit value spans ninety nine digits, every one of
// which the product keeps
TEST(wide_product_keeps_every_digit) {
  const sourcemeta::core::Decimal value{
      "10000000000000000000000000000000000000000000000001"};
  EXPECT_EQ(value * value,
            sourcemeta::core::Decimal{
                "100000000000000000000000000000000000000000000000020000000000"
                "000000000000000000000000000000000000001"});
}

// A wide coefficient multiplied by a narrow one reads the narrow one as a
// single limb with nothing above it
TEST(heap_coefficient_times_a_narrow_value) {
  const sourcemeta::core::Decimal wide{"1" + std::string(79, '0') + "7"};
  EXPECT_EQ(wide * sourcemeta::core::Decimal{7},
            sourcemeta::core::Decimal{
                "700000000000000000000000000000000000000000000000000000000000"
                "000000000000000000049"});
}

TEST(heap_coefficient_times_a_negative_value) {
  const sourcemeta::core::Decimal wide{"1" + std::string(79, '0') + "7"};
  EXPECT_EQ(wide * sourcemeta::core::Decimal{-1},
            sourcemeta::core::Decimal{"-1" + std::string(79, '0') + "7"});
  EXPECT_TRUE((wide * sourcemeta::core::Decimal{-1}).is_signed());
}

// A division that does not come out even carries a residue past the digits it
// keeps, which is what the half-even tie rule is weighed against
TEST(heap_coefficient_divided_leaving_a_residue) {
  const sourcemeta::core::Decimal wide{"1" + std::string(79, '0') + "7"};
  const auto result{wide / sourcemeta::core::Decimal{3}};
  EXPECT_TRUE(result > sourcemeta::core::Decimal{"3.3E79"});
  EXPECT_TRUE(result < sourcemeta::core::Decimal{"3.4E79"});
}

// A product of two finite values is itself finite, spanning at most the digits
// of the two together, so there is nothing about one that needs rounding away.
// Only division keeps a bound, since its expansion need not terminate
TEST(multiplication_keeps_every_digit_like_the_additive_operations) {
  const sourcemeta::core::Decimal value{"12345678901234567890"};
  EXPECT_EQ(value + sourcemeta::core::Decimal{0}, value);
  EXPECT_EQ(value - sourcemeta::core::Decimal{0}, value);
  EXPECT_EQ(value.divide_integer(sourcemeta::core::Decimal{1}), value);
  EXPECT_EQ(value * sourcemeta::core::Decimal{1}, value);
  EXPECT_TRUE((value * sourcemeta::core::Decimal{1}).same_quantum(value));
}

// A divisor whose only factors are the ones it shares with the base divides
// out in a finite run of positions, however many of them that takes
TEST(dividing_by_a_power_of_two_is_exact_past_the_working_precision) {
  const sourcemeta::core::Decimal one{1};
  EXPECT_EQ((one / sourcemeta::core::Decimal{8}).to_string(), "0.125");
  EXPECT_EQ((one / sourcemeta::core::Decimal{1024}).to_string(),
            "0.0009765625");
  EXPECT_EQ((one / sourcemeta::core::Decimal{1048576}).to_string(),
            "953.67431640625e-9");
}

// Thirty two positions is twice what the working precision would have kept
TEST(dividing_by_a_wide_power_of_two_keeps_every_position) {
  const sourcemeta::core::Decimal one{1};
  const sourcemeta::core::Decimal divisor{"4294967296"};
  EXPECT_EQ((one / divisor).to_string(), "232.83064365386962890625e-12");
}

// A factor the base does not carry leaves an expansion that never closes, so
// it is the one case held to the working precision
TEST(dividing_by_three_is_held_to_the_working_precision) {
  EXPECT_EQ(
      (sourcemeta::core::Decimal{1} / sourcemeta::core::Decimal{3}).to_string(),
      "0.3333333333333333");
  EXPECT_EQ(
      (sourcemeta::core::Decimal{2} / sourcemeta::core::Decimal{3}).to_string(),
      "0.6666666666666667");
}

// That factor dividing the dividend closes the expansion after all
TEST(dividing_by_three_is_exact_when_three_divides_the_dividend) {
  EXPECT_EQ(
      (sourcemeta::core::Decimal{9} / sourcemeta::core::Decimal{3}).to_string(),
      "3");
  const sourcemeta::core::Decimal dividend{"123456789012345678901234567890"};
  EXPECT_EQ((dividend / sourcemeta::core::Decimal{3}).to_string(),
            "41152263004115226300411522630");
}

// Seven divides the base nowhere, and its expansion repeats without closing
TEST(dividing_by_seven_is_held_to_the_working_precision) {
  EXPECT_EQ(
      (sourcemeta::core::Decimal{1} / sourcemeta::core::Decimal{7}).to_string(),
      "0.1428571428571429");
}

// A quotient of two wide values is written out in full when it closes
TEST(dividing_wide_values_is_exact_when_the_expansion_closes) {
  const sourcemeta::core::Decimal dividend{"1" + std::string(79, '0') + "7"};
  EXPECT_EQ(dividend / sourcemeta::core::Decimal{1},
            sourcemeta::core::Decimal{"1" + std::string(79, '0') + "7"});
  const auto half{dividend / sourcemeta::core::Decimal{2}};
  EXPECT_EQ(half * sourcemeta::core::Decimal{2},
            sourcemeta::core::Decimal{"1" + std::string(79, '0') + "7"});
}

// An exponent ends at the first character that is not a digit, which a
// character below them is just as much as one above them
TEST(exponent_with_a_character_below_the_digits) {
  try {
    const sourcemeta::core::Decimal value{"1e+!"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

// A significand wider than the one a binary format carries is not a value of
// that format, whatever scale it stands at
TEST(an_odd_coefficient_wider_than_the_double_significand) {
  const sourcemeta::core::Decimal value{"9007199254740993"};
  EXPECT_FALSE(value.is_double());
}

TEST(an_odd_coefficient_wider_than_the_float_significand) {
  const sourcemeta::core::Decimal value{"16777217"};
  EXPECT_FALSE(value.is_float());
}

// Taking the power of ten out of the coefficient leaves a significand that is
// weighed on its own, so a coefficient only the scaling makes too wide is
// refused after it rather than before
TEST(an_odd_coefficient_scaled_past_the_double_significand) {
  const sourcemeta::core::Decimal value{"9007199254740993e1"};
  EXPECT_FALSE(value.is_double());
}

// A coefficient too short to pay out the power of five underneath it is
// refused before any division runs
TEST(a_wide_coefficient_too_short_for_the_power_of_five_beneath_it) {
  const sourcemeta::core::Decimal value{"12345678901234567890e-100"};
  EXPECT_FALSE(value.is_double());
}

// The positions between the two exponents are taken out of the dividend one
// chunk at a time, and a dividend that parts with every one of them is left
// standing against the divisor alone
TEST(divisible_by_a_divisor_whose_exponent_stands_just_above) {
  const sourcemeta::core::Decimal dividend{"1000000000000000000000"};
  const sourcemeta::core::Decimal divisor{"2e20"};
  EXPECT_TRUE(dividend.divisible_by(divisor));
}

// No coefficient the storage holds reaches that far, so a divisor standing
// more than two chunks above the dividend divides nothing
TEST(divisible_by_a_divisor_whose_exponent_stands_far_above) {
  const sourcemeta::core::Decimal dividend{"1"};
  const sourcemeta::core::Decimal divisor{"3e40"};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

// A wide divisor is taken apart by long division instead, which only a
// dividend that reaches it can answer
TEST(divisible_by_a_wide_divisor_standing_above_the_dividend) {
  const sourcemeta::core::Decimal dividend{"5"};
  const sourcemeta::core::Decimal divisor{"10000000000000000000"};
  EXPECT_FALSE(dividend.divisible_by(divisor));
}

// A value without bound stands at no magnitude a finite one reaches, from
// either side of the comparison
TEST(an_infinity_is_not_equal_to_a_finite_value) {
  EXPECT_FALSE(sourcemeta::core::Decimal::infinity() ==
               sourcemeta::core::Decimal{1});
  EXPECT_FALSE(sourcemeta::core::Decimal{1} ==
               sourcemeta::core::Decimal::infinity());
  EXPECT_FALSE(sourcemeta::core::Decimal::negative_infinity() ==
               sourcemeta::core::Decimal{1});
  EXPECT_FALSE(sourcemeta::core::Decimal{1} ==
               sourcemeta::core::Decimal::negative_infinity());
}

TEST(two_values_of_opposite_sign_are_not_equal) {
  EXPECT_FALSE(sourcemeta::core::Decimal{1} == sourcemeta::core::Decimal{-1});
  EXPECT_FALSE(sourcemeta::core::Decimal{-1} == sourcemeta::core::Decimal{1});
}

// Two values are the same number when they stand at the same quantum as well
// as carry the same coefficient, which a trailing zero neither of them spells
// is what separates
TEST(the_same_coefficient_at_a_different_exponent_is_a_different_value) {
  EXPECT_FALSE(sourcemeta::core::Decimal{"1"} ==
               sourcemeta::core::Decimal{"1e1"});
  EXPECT_FALSE(sourcemeta::core::Decimal{"1e1"} ==
               sourcemeta::core::Decimal{"1"});
}

// A magnitude of eighteen digits is the widest the compact storage holds, so
// the lowest integer past it is carried in the wide one with its sign
TEST(a_negative_integer_just_past_the_compact_storage) {
  const sourcemeta::core::Decimal value{std::int64_t{-1000000000000000000}};
  EXPECT_EQ(value.to_string(), "-1000000000000000000");
  EXPECT_EQ(value.to_int64(), std::int64_t{-1000000000000000000});
}

// A wide coefficient whose lowest limb is empty is still a coefficient, which
// is what separates it from the zero the same reading would otherwise take it
// for
TEST(to_string_of_a_wide_coefficient_whose_lowest_limb_is_empty) {
  const sourcemeta::core::Decimal value{"1000000000000000000e5"};
  EXPECT_EQ(value.to_string(), "100.0000000000000000e+21");
}

TEST(to_int64_of_a_value_whose_exponent_stands_above_zero) {
  const sourcemeta::core::Decimal value{"5e3"};
  EXPECT_EQ(value.to_int64(), 5000);
}

TEST(neither_a_not_a_number_nor_an_infinity_is_integral) {
  EXPECT_FALSE(sourcemeta::core::Decimal::nan().is_integral());
  EXPECT_FALSE(sourcemeta::core::Decimal{"sNaN"}.is_integral());
  EXPECT_FALSE(sourcemeta::core::Decimal::infinity().is_integral());
  EXPECT_FALSE(sourcemeta::core::Decimal::negative_infinity().is_integral());
}

// Every position of a wide coefficient sits below the point, so there is
// nothing left of it to carry, and the sign it came with is all that remains
TEST(to_integral_of_a_wide_value_standing_entirely_below_the_point) {
  const sourcemeta::core::Decimal value{"-1000000000000000000e-25"};
  const auto result{value.to_integral()};
  EXPECT_TRUE(result.is_zero());
  EXPECT_EQ(result.to_string(), "-0");
}

// A half with nothing behind it is settled by the parity of what is kept, and
// nothing kept is as even as a zero
TEST(to_integral_of_a_wide_half_rounds_to_an_even_nothing) {
  const sourcemeta::core::Decimal value{"5000000000000000000e-19"};
  EXPECT_EQ(value.to_integral().to_string(), "0");
}

TEST(to_integral_of_a_wide_half_with_a_digit_behind_it_rounds_away) {
  const sourcemeta::core::Decimal value{"5000000000000000001e-19"};
  EXPECT_EQ(value.to_integral().to_string(), "1");
}

// A value without bound underneath a finite one leaves nothing of it, and the
// sign of that nothing is the one a product or a quotient carries
TEST(dividing_by_a_negative_infinity_leaves_a_signed_nothing) {
  const auto result{sourcemeta::core::Decimal{1} /
                    sourcemeta::core::Decimal::negative_infinity()};
  EXPECT_TRUE(result.is_zero());
  EXPECT_EQ(result.to_string(), "-0");
}

TEST(scale_by_an_infinity_is_an_invalid_operation) {
  try {
    const auto result{sourcemeta::core::Decimal{1}.scale_by(
        sourcemeta::core::Decimal::infinity())};
    FAIL();
  } catch (const sourcemeta::core::NumericInvalidOperationError &error) {
    EXPECT_STREQ(error.what(), "Invalid numeric operation");
  }
}

// The total ordering of the specification stands two wide values against each
// other by the magnitude each of them reaches before it looks at any digit
TEST(compare_total_of_wide_values_at_different_magnitudes) {
  const sourcemeta::core::Decimal left{"10000000000000000000"};
  const sourcemeta::core::Decimal right{"1000000000000000000000000"};
  EXPECT_EQ(left.compare_total(right), sourcemeta::core::Decimal{-1});
  EXPECT_EQ(right.compare_total(left), sourcemeta::core::Decimal{1});
}

// A quotient of nothing keeps the sign the two operands give it, which the
// specification asks of a division however little is left of the result
TEST(divide_integer_of_wide_values_whose_quotient_is_nothing) {
  const sourcemeta::core::Decimal dividend{"10000000000000000000"};
  const sourcemeta::core::Decimal divisor{"100000000000000000000"};
  EXPECT_EQ(dividend.divide_integer(divisor).to_string(), "0");
  EXPECT_EQ(dividend.divide_integer(-divisor).to_string(), "-0");
}

// A product sits at the sum of the two exponents, and a sum below the lowest
// the storage spells is refused before any coefficient is multiplied out
TEST(multiply_past_the_lowest_exponent_overflows_cleanly) {
  sourcemeta::core::Decimal left{"1e-2147483640"};
  const sourcemeta::core::Decimal right{"1e-100"};
  try {
    left *= right;
    FAIL();
  } catch (const sourcemeta::core::NumericOverflowError &error) {
    EXPECT_STREQ(error.what(), "Numeric overflow");
  }
}

// A quotient sits at the difference of the two exponents, which rounding then
// raises further, so what the working precision drops is what carries the
// result past the widest exponent the storage spells
TEST(dividing_past_the_widest_exponent_overflows_cleanly) {
  sourcemeta::core::Decimal left{"1e2147483647"};
  const sourcemeta::core::Decimal right{"3e-2147483640"};
  try {
    left /= right;
    FAIL();
  } catch (const sourcemeta::core::NumericOverflowError &error) {
    EXPECT_STREQ(error.what(), "Numeric overflow");
  }
}

// An expansion that never closes is held to the working precision wherever the
// quotient is carried, and a quotient of a couple of limbs is dropped to one
// without ever reaching the heap
TEST(dividing_by_three_holds_a_quotient_of_two_limbs_to_the_precision) {
  EXPECT_EQ(
      (sourcemeta::core::Decimal{"100000000"} / sourcemeta::core::Decimal{3})
          .to_string(),
      "33333333.33333333");
}

// Rounding a coefficient of every nine carries into a further position, which
// shortens the result by one digit and raises its exponent to match
TEST(dividing_to_a_coefficient_of_every_nine_carries_past_the_precision) {
  EXPECT_EQ((sourcemeta::core::Decimal{"299999999999999986"} /
             sourcemeta::core::Decimal{3})
                .to_string(),
            "100.0000000000000e+15");
}

// An exponent past the range is read to its end rather than kept, and what
// ends that reading is any character outside the digits, from either side of
// them
TEST(exponent_past_the_range_followed_by_a_character_below_the_digits) {
  try {
    const sourcemeta::core::Decimal value{"1e4000000001!"};
    FAIL();
  } catch (const sourcemeta::core::DecimalParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid decimal string format");
  }
}

// A negative exponent pays out the power of five underneath the value, and
// what is left can still be wider than the significand the format carries,
// which the scaling of a positive exponent would have refused on its own
TEST(a_half_past_the_double_significand_is_not_a_double) {
  const sourcemeta::core::Decimal value{"45035996273704965e-1"};
  EXPECT_FALSE(value.is_double());
}

TEST(a_half_past_the_float_significand_is_not_a_float) {
  const sourcemeta::core::Decimal value{"83886085e-1"};
  EXPECT_FALSE(value.is_float());
}

// The coefficient width predicts the lower of the two places rounding leaves
// the exponent at, so a quotient the carry lifts one further is one the
// prediction lets through and only the rounded result itself can refuse
TEST(dividing_carries_a_rounded_quotient_past_the_widest_exponent) {
  const sourcemeta::core::Decimal dividend{"299999999999999986e2147483646"};
  const sourcemeta::core::Decimal divisor{3};
  try {
    [[maybe_unused]] const auto result{dividend / divisor};
    FAIL();
  } catch (const sourcemeta::core::NumericOverflowError &error) {
    EXPECT_STREQ(error.what(), "Numeric overflow");
  }
}

// Whole limbs of the scale come off by being skipped rather than divided away,
// so a scale that measures out in limbs exactly leaves no division to do
TEST(to_int64_of_a_wide_value_whose_scale_measures_out_in_limbs) {
  const sourcemeta::core::Decimal value{"1000000000000000000000000e-18"};
  EXPECT_EQ(value.to_int64(), 1000000);
}

// A coefficient the wide storage holds reaches past the signed range once an
// exponent lifts it, while the unsigned range still has room for it
TEST(to_uint64_of_a_wide_value_whose_exponent_stands_above_zero) {
  const sourcemeta::core::Decimal value{"1000000000000000000e1"};
  EXPECT_EQ(value.to_uint64(), std::uint64_t{10000000000000000000ULL});
}

// A tie is settled by the parity of what is kept only where the division left
// nothing behind, and an expansion that closes with no room to be written out
// is the one place a quotient reaches that
TEST(dividing_rounds_half_even_down_at_the_lowest_exponent) {
  const sourcemeta::core::Decimal dividend{"65537e-2147483633"};
  const sourcemeta::core::Decimal divisor{65536};
  const sourcemeta::core::Decimal expected{"1000015258789062e-2147483648"};
  const auto result{dividend / divisor};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.same_quantum(expected));
}

// What the long division holds back is not spelled by any of the dropped
// positions, so a half that looks exact among them is settled by the remainder
// rather than by parity
TEST(dividing_rounds_on_the_remainder_the_long_division_held_back) {
  EXPECT_EQ((sourcemeta::core::Decimal{5276} / sourcemeta::core::Decimal{501})
                .to_string(),
            "10.53093812375250");
}

// Lining a wide coefficient up against a zero asks the zero for its width the
// same way, and a zero stands one digit wide
TEST(a_wide_value_stands_against_a_zero) {
  const sourcemeta::core::Decimal wide{"10000000000000000000"};
  const sourcemeta::core::Decimal zero{0};
  EXPECT_FALSE(wide == zero);
  EXPECT_FALSE(zero == wide);
  EXPECT_TRUE(zero < wide);
  EXPECT_FALSE(wide < zero);
}

// A coefficient the wide storage holds is brought down to a significand by
// parting with its powers of two, and the exponent above it then hands it a
// power of five that the significand has room for
TEST(a_wide_power_of_two_scaled_by_a_positive_exponent_is_a_float) {
  const sourcemeta::core::Decimal value{"1152921504606846976e1"};
  EXPECT_TRUE(value.is_float());
}

// A power of five the significand has no room for is refused before the
// significand is weighed at all
TEST(a_wide_power_of_two_scaled_past_the_float_significand) {
  const sourcemeta::core::Decimal value{"1152921504606846976e11"};
  EXPECT_FALSE(value.is_float());
}

// The leading bit of the significand is what the top of the range is measured
// against, and a power of two one step above that top clears every other test
TEST(a_power_of_two_just_past_the_float_range_is_not_a_float) {
  const sourcemeta::core::Decimal value{
      "340282366920938463463374607431768211456"};
  EXPECT_FALSE(value.is_float());
}

// Paying out a power of five puts the scale underneath the value, and a scale
// below the least significant bit of the smallest subnormal names a value no
// double reaches. Five to the one thousand and seventy fifth power is the
// shortest coefficient able to pay out a scale that far down
TEST(a_scale_below_the_smallest_double_subnormal) {
  const sourcemeta::core::Decimal value{
      "247032822920623272088284396434110686182529901307162382212792841250"
      "337753635104375932649918180817996189898282347722858865463328355177"
      "969898199387398005390939063150356595155702263922908583924491051844"
      "359318028499365361525003193704576782492193656236698636584807570015"
      "857692699037063119282795585513329278343384093519780155312465972635"
      "795746227664652728272200563740064854999770965994704540208281662262"
      "378573934507363390079677619305775067401763246736009689513405355374"
      "585166611342237666786041621596804619144672918403005300575308490487"
      "653917113865916462395249126236538818796362393732804238910186723484"
      "976682350898633885879256283027559956575244555072551893136908362547"
      "791869486679949683240497058210285131854513962138377228261454376934"
      "12532098591327667236328125e-1075"};
  EXPECT_FALSE(value.is_double());
}

// A factor the divisor asks for is paid by the dividend wherever the dividend
// carries it, and a position of the expansion only where it does not, so a
// dividend that pays in full leaves an expansion of no length at all
TEST(
    dividing_an_even_dividend_by_two_takes_no_position_at_the_lowest_exponent) {
  const sourcemeta::core::Decimal dividend{"24691357802469135782e-2147483648"};
  const sourcemeta::core::Decimal expected{"12345678901234567891e-2147483648"};
  const auto result{dividend / sourcemeta::core::Decimal{2}};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.same_quantum(expected));
}

// Two of the three factors of eight are paid by the dividend, so one position
// is taken and the one the exponent has room for is enough
TEST(dividing_by_eight_takes_only_the_position_the_dividend_cannot_pay) {
  const sourcemeta::core::Decimal dividend{"20e-2147483647"};
  const sourcemeta::core::Decimal expected{"25e-2147483648"};
  const auto result{dividend / sourcemeta::core::Decimal{8}};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.same_quantum(expected));
}

// A dividend that cannot pay the factor needs a position the exponent has no
// room for, and rounding cannot bring that one back
TEST(dividing_an_odd_dividend_by_two_past_the_lowest_exponent_overflows) {
  const sourcemeta::core::Decimal dividend{"1e-2147483648"};
  try {
    [[maybe_unused]] const auto result{dividend / sourcemeta::core::Decimal{2}};
    FAIL();
  } catch (const sourcemeta::core::NumericOverflowError &error) {
    EXPECT_STREQ(error.what(), "Numeric overflow");
  }
}

// A zero pays every factor asked of it, so it keeps the quantum it stands at
// whatever it is divided by
TEST(dividing_a_zero_at_the_lowest_exponent_by_two_keeps_its_quantum) {
  const sourcemeta::core::Decimal dividend{"0e-2147483648"};
  const sourcemeta::core::Decimal expected{"0e-2147483648"};
  const auto result{dividend / sourcemeta::core::Decimal{2}};
  EXPECT_TRUE(result.is_zero());
  EXPECT_TRUE(result.same_quantum(expected));
}
