#include <sourcemeta/core/numeric.h>
#include <sourcemeta/core/test.h>

#include <cmath> // std::nextafter
#include <cstdint> // std::int64_t, std::uint64_t, std::uint8_t, std::uint16_t, std::uint32_t
#include <limits> // std::numeric_limits

TEST(is_digit_zero) {
  EXPECT_TRUE(sourcemeta::core::is_digit('0'));
}

TEST(is_digit_nine) {
  EXPECT_TRUE(sourcemeta::core::is_digit('9'));
}

TEST(is_digit_five) {
  EXPECT_TRUE(sourcemeta::core::is_digit('5'));
}

TEST(is_digit_lowercase_letter) {
  EXPECT_FALSE(sourcemeta::core::is_digit('a'));
}

TEST(is_digit_uppercase_letter) {
  EXPECT_FALSE(sourcemeta::core::is_digit('Z'));
}

TEST(is_digit_space) {
  EXPECT_FALSE(sourcemeta::core::is_digit(' '));
}

TEST(is_digit_slash) {
  EXPECT_FALSE(sourcemeta::core::is_digit('/'));
}

TEST(is_digit_colon) {
  EXPECT_FALSE(sourcemeta::core::is_digit(':'));
}

TEST(is_digit_null) {
  EXPECT_FALSE(sourcemeta::core::is_digit('\0'));
}

TEST(is_digit_minus) {
  EXPECT_FALSE(sourcemeta::core::is_digit('-'));
}

TEST(is_positive_digit_zero) {
  EXPECT_FALSE(sourcemeta::core::is_positive_digit('0'));
}

TEST(is_positive_digit_one) {
  EXPECT_TRUE(sourcemeta::core::is_positive_digit('1'));
}

TEST(is_positive_digit_five) {
  EXPECT_TRUE(sourcemeta::core::is_positive_digit('5'));
}

TEST(is_positive_digit_nine) {
  EXPECT_TRUE(sourcemeta::core::is_positive_digit('9'));
}

TEST(is_positive_digit_lowercase_letter) {
  EXPECT_FALSE(sourcemeta::core::is_positive_digit('a'));
}

TEST(is_positive_digit_slash) {
  EXPECT_FALSE(sourcemeta::core::is_positive_digit('/'));
}

TEST(is_positive_digit_colon) {
  EXPECT_FALSE(sourcemeta::core::is_positive_digit(':'));
}

TEST(is_positive_digit_space) {
  EXPECT_FALSE(sourcemeta::core::is_positive_digit(' '));
}

TEST(is_positive_digit_minus) {
  EXPECT_FALSE(sourcemeta::core::is_positive_digit('-'));
}

TEST(is_positive_digit_null) {
  EXPECT_FALSE(sourcemeta::core::is_positive_digit('\0'));
}

TEST(is_byte_zero) {
  EXPECT_TRUE(sourcemeta::core::is_byte(0));
}

TEST(is_byte_255) {
  EXPECT_TRUE(sourcemeta::core::is_byte(255));
}

TEST(is_byte_256) {
  EXPECT_FALSE(sourcemeta::core::is_byte(256));
}

TEST(is_byte_negative) {
  EXPECT_FALSE(sourcemeta::core::is_byte(-1));
}

TEST(is_byte_decimal_zero) {
  EXPECT_TRUE(sourcemeta::core::is_byte(sourcemeta::core::Decimal{0}));
}

TEST(is_byte_decimal_255) {
  EXPECT_TRUE(sourcemeta::core::is_byte(sourcemeta::core::Decimal{255}));
}

TEST(is_byte_decimal_256) {
  EXPECT_FALSE(sourcemeta::core::is_byte(sourcemeta::core::Decimal{256}));
}

TEST(is_byte_decimal_non_integral) {
  EXPECT_FALSE(
      sourcemeta::core::is_byte(sourcemeta::core::Decimal{std::string{"1.5"}}));
}

TEST(uint_max_2) {
  EXPECT_EQ(sourcemeta::core::uint_max<2>, 3);
}

TEST(uint_max_3) {
  EXPECT_EQ(sourcemeta::core::uint_max<3>, 7);
}

TEST(uint_max_5) {
  EXPECT_EQ(sourcemeta::core::uint_max<5>, 31);
}

TEST(uint_max_8) {
  EXPECT_EQ(sourcemeta::core::uint_max<8>,
            std::numeric_limits<std::uint8_t>::max());
}

TEST(uint_max_16) {
  EXPECT_EQ(sourcemeta::core::uint_max<16>,
            std::numeric_limits<std::uint16_t>::max());
}

TEST(uint_max_32) {
  EXPECT_EQ(sourcemeta::core::uint_max<32>,
            std::numeric_limits<std::uint32_t>::max());
}

TEST(is_within_in_range) {
  EXPECT_TRUE(
      sourcemeta::core::is_within(5, std::int64_t{1}, std::int64_t{10}));
}

TEST(is_within_at_lower_bound) {
  EXPECT_TRUE(
      sourcemeta::core::is_within(1, std::int64_t{1}, std::int64_t{10}));
}

TEST(is_within_at_upper_bound) {
  EXPECT_TRUE(
      sourcemeta::core::is_within(10, std::int64_t{1}, std::int64_t{10}));
}

TEST(is_within_below_range) {
  EXPECT_FALSE(
      sourcemeta::core::is_within(0, std::int64_t{1}, std::int64_t{10}));
}

TEST(is_within_above_range) {
  EXPECT_FALSE(
      sourcemeta::core::is_within(11, std::int64_t{1}, std::int64_t{10}));
}

TEST(is_within_unsigned_in_range) {
  EXPECT_TRUE(
      sourcemeta::core::is_within(5, std::uint64_t{1}, std::uint64_t{10}));
}

TEST(is_within_unsigned_negative_value) {
  EXPECT_FALSE(
      sourcemeta::core::is_within(-1, std::uint64_t{0}, std::uint64_t{10}));
}

TEST(is_within_decimal_in_range) {
  EXPECT_TRUE(sourcemeta::core::is_within(sourcemeta::core::Decimal{5},
                                          sourcemeta::core::Decimal{1},
                                          sourcemeta::core::Decimal{10}));
}

TEST(is_within_decimal_below) {
  EXPECT_FALSE(sourcemeta::core::is_within(sourcemeta::core::Decimal{0},
                                           sourcemeta::core::Decimal{1},
                                           sourcemeta::core::Decimal{10}));
}

TEST(is_within_decimal_above) {
  EXPECT_FALSE(sourcemeta::core::is_within(sourcemeta::core::Decimal{11},
                                           sourcemeta::core::Decimal{1},
                                           sourcemeta::core::Decimal{10}));
}

TEST(abs_positive) {
  EXPECT_EQ(sourcemeta::core::abs(std::int64_t{42}), std::uint64_t{42});
}

TEST(abs_zero) {
  EXPECT_EQ(sourcemeta::core::abs(std::int64_t{0}), std::uint64_t{0});
}

TEST(abs_negative) {
  EXPECT_EQ(sourcemeta::core::abs(std::int64_t{-42}), std::uint64_t{42});
}

TEST(abs_int64_min_plus_one) {
  EXPECT_EQ(
      sourcemeta::core::abs(std::numeric_limits<std::int64_t>::min() + 1),
      static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()));
}

TEST(abs_int64_min) {
  EXPECT_EQ(
      sourcemeta::core::abs(std::numeric_limits<std::int64_t>::min()),
      static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) + 1);
}

TEST(abs_decimal_positive) {
  EXPECT_EQ(sourcemeta::core::abs(sourcemeta::core::Decimal{42}),
            sourcemeta::core::Decimal{42});
}

TEST(abs_decimal_zero) {
  EXPECT_EQ(sourcemeta::core::abs(sourcemeta::core::Decimal{0}),
            sourcemeta::core::Decimal{0});
}

TEST(abs_decimal_negative) {
  EXPECT_EQ(sourcemeta::core::abs(sourcemeta::core::Decimal{-42}),
            sourcemeta::core::Decimal{42});
}

TEST(divide_ceil_simple_positive) {
  EXPECT_EQ(sourcemeta::core::divide_ceil(std::int64_t{10}, std::uint64_t{5}),
            std::int64_t{2});
}

TEST(divide_ceil_simple_negative) {
  EXPECT_EQ(sourcemeta::core::divide_ceil(std::int64_t{-10}, std::uint64_t{5}),
            std::int64_t{-2});
}

TEST(divide_ceil_small_positive) {
  EXPECT_EQ(sourcemeta::core::divide_ceil(std::int64_t{11}, std::uint64_t{5}),
            std::int64_t{3});
}

TEST(divide_ceil_small_negative) {
  EXPECT_EQ(sourcemeta::core::divide_ceil(std::int64_t{-11}, std::uint64_t{5}),
            std::int64_t{-2});
}

TEST(divide_ceil_positive_large_divisor) {
  EXPECT_EQ(sourcemeta::core::divide_ceil(std::int64_t{11}, std::uint64_t{20}),
            std::int64_t{1});
}

TEST(divide_ceil_negative_large_divisor) {
  EXPECT_EQ(sourcemeta::core::divide_ceil(std::int64_t{-11}, std::uint64_t{20}),
            std::int64_t{0});
}

TEST(divide_ceil_max_dividend_min_divisor) {
  EXPECT_EQ(sourcemeta::core::divide_ceil(
                std::numeric_limits<std::int64_t>::max(), std::uint64_t{1}),
            std::numeric_limits<std::int64_t>::max());
}

TEST(divide_ceil_min_dividend_min_divisor) {
  EXPECT_EQ(sourcemeta::core::divide_ceil(
                std::numeric_limits<std::int64_t>::min(), std::uint64_t{1}),
            std::numeric_limits<std::int64_t>::min());
}

TEST(divide_ceil_int64_min_by_2) {
  EXPECT_EQ(sourcemeta::core::divide_ceil(
                std::numeric_limits<std::int64_t>::min(), std::uint64_t{2}),
            std::int64_t{-4611686018427387904});
}

TEST(divide_ceil_max_dividend_max_divisor) {
  EXPECT_EQ(
      sourcemeta::core::divide_ceil(std::numeric_limits<std::int64_t>::max(),
                                    std::numeric_limits<std::uint64_t>::max()),
      std::int64_t{1});
}

TEST(divide_ceil_min_dividend_max_divisor) {
  EXPECT_EQ(
      sourcemeta::core::divide_ceil(std::numeric_limits<std::int64_t>::min(),
                                    std::numeric_limits<std::uint64_t>::max()),
      std::int64_t{0});
}

TEST(divide_ceil_decimal_simple_positive) {
  EXPECT_EQ(sourcemeta::core::divide_ceil(sourcemeta::core::Decimal{10},
                                          sourcemeta::core::Decimal{5}),
            sourcemeta::core::Decimal{2});
}

TEST(divide_ceil_decimal_simple_negative) {
  EXPECT_EQ(sourcemeta::core::divide_ceil(sourcemeta::core::Decimal{-10},
                                          sourcemeta::core::Decimal{5}),
            sourcemeta::core::Decimal{-2});
}

TEST(divide_ceil_decimal_inexact_positive) {
  EXPECT_EQ(sourcemeta::core::divide_ceil(sourcemeta::core::Decimal{11},
                                          sourcemeta::core::Decimal{5}),
            sourcemeta::core::Decimal{3});
}

TEST(divide_ceil_decimal_inexact_negative) {
  EXPECT_EQ(sourcemeta::core::divide_ceil(sourcemeta::core::Decimal{-11},
                                          sourcemeta::core::Decimal{5}),
            sourcemeta::core::Decimal{-2});
}

TEST(divide_ceil_mixed_decimal_and_int) {
  EXPECT_EQ(sourcemeta::core::divide_ceil(sourcemeta::core::Decimal{11},
                                          std::uint64_t{5}),
            sourcemeta::core::Decimal{3});
}

TEST(divide_ceil_mixed_int_and_decimal) {
  EXPECT_EQ(sourcemeta::core::divide_ceil(std::int64_t{11},
                                          sourcemeta::core::Decimal{5}),
            sourcemeta::core::Decimal{3});
}

TEST(divide_floor_simple_positive) {
  EXPECT_EQ(sourcemeta::core::divide_floor(std::int64_t{10}, std::uint64_t{5}),
            std::int64_t{2});
}

TEST(divide_floor_simple_negative) {
  EXPECT_EQ(sourcemeta::core::divide_floor(std::int64_t{-10}, std::uint64_t{5}),
            std::int64_t{-2});
}

TEST(divide_floor_small_positive) {
  EXPECT_EQ(sourcemeta::core::divide_floor(std::int64_t{11}, std::uint64_t{5}),
            std::int64_t{2});
}

TEST(divide_floor_small_negative) {
  EXPECT_EQ(sourcemeta::core::divide_floor(std::int64_t{-11}, std::uint64_t{5}),
            std::int64_t{-3});
}

TEST(divide_floor_positive_large_divisor) {
  EXPECT_EQ(sourcemeta::core::divide_floor(std::int64_t{11}, std::uint64_t{20}),
            std::int64_t{0});
}

TEST(divide_floor_negative_large_divisor) {
  EXPECT_EQ(
      sourcemeta::core::divide_floor(std::int64_t{-11}, std::uint64_t{20}),
      std::int64_t{-1});
}

TEST(divide_floor_max_dividend_min_divisor) {
  EXPECT_EQ(sourcemeta::core::divide_floor(
                std::numeric_limits<std::int64_t>::max(), std::uint64_t{1}),
            std::numeric_limits<std::int64_t>::max());
}

TEST(divide_floor_min_dividend_min_divisor) {
  EXPECT_EQ(sourcemeta::core::divide_floor(
                std::numeric_limits<std::int64_t>::min(), std::uint64_t{1}),
            std::numeric_limits<std::int64_t>::min());
}

TEST(divide_floor_int64_min_by_2) {
  EXPECT_EQ(sourcemeta::core::divide_floor(
                std::numeric_limits<std::int64_t>::min(), std::uint64_t{2}),
            std::int64_t{-4611686018427387904});
}

TEST(divide_floor_max_dividend_max_divisor) {
  EXPECT_EQ(
      sourcemeta::core::divide_floor(std::numeric_limits<std::int64_t>::max(),
                                     std::numeric_limits<std::uint64_t>::max()),
      std::int64_t{0});
}

TEST(divide_floor_min_dividend_max_divisor) {
  EXPECT_EQ(
      sourcemeta::core::divide_floor(std::numeric_limits<std::int64_t>::min(),
                                     std::numeric_limits<std::uint64_t>::max()),
      std::int64_t{-1});
}

TEST(divide_floor_decimal_simple_positive) {
  EXPECT_EQ(sourcemeta::core::divide_floor(sourcemeta::core::Decimal{10},
                                           sourcemeta::core::Decimal{5}),
            sourcemeta::core::Decimal{2});
}

TEST(divide_floor_decimal_simple_negative) {
  EXPECT_EQ(sourcemeta::core::divide_floor(sourcemeta::core::Decimal{-10},
                                           sourcemeta::core::Decimal{5}),
            sourcemeta::core::Decimal{-2});
}

TEST(divide_floor_decimal_inexact_positive) {
  EXPECT_EQ(sourcemeta::core::divide_floor(sourcemeta::core::Decimal{11},
                                           sourcemeta::core::Decimal{5}),
            sourcemeta::core::Decimal{2});
}

TEST(divide_floor_decimal_inexact_negative) {
  EXPECT_EQ(sourcemeta::core::divide_floor(sourcemeta::core::Decimal{-11},
                                           sourcemeta::core::Decimal{5}),
            sourcemeta::core::Decimal{-3});
}

TEST(divide_floor_mixed_decimal_and_int) {
  EXPECT_EQ(sourcemeta::core::divide_floor(sourcemeta::core::Decimal{11},
                                           std::uint64_t{5}),
            sourcemeta::core::Decimal{2});
}

TEST(count_multiples_positive_range) {
  EXPECT_EQ(sourcemeta::core::count_multiples(std::int64_t{1}, std::int64_t{10},
                                              std::int64_t{3}),
            std::uint64_t{3});
}

TEST(count_multiples_single_element) {
  EXPECT_EQ(sourcemeta::core::count_multiples(std::int64_t{3}, std::int64_t{3},
                                              std::int64_t{3}),
            std::uint64_t{1});
}

TEST(count_multiples_negative_range) {
  // Multiples of 3 in [-9, -1]: -9, -6, -3 = 3
  EXPECT_EQ(sourcemeta::core::count_multiples(
                std::int64_t{-9}, std::int64_t{-1}, std::int64_t{3}),
            std::uint64_t{3});
}

TEST(count_multiples_minimum_is_int64_min) {
  EXPECT_EQ(sourcemeta::core::count_multiples(
                std::numeric_limits<std::int64_t>::min(),
                std::numeric_limits<std::int64_t>::min(), std::int64_t{1}),
            std::uint64_t{1});
}

TEST(count_multiples_range_from_int64_min) {
  // Multiples of 2 in [INT64_MIN, INT64_MIN + 5]: INT64_MIN, +2, +4 = 3
  EXPECT_EQ(sourcemeta::core::count_multiples(
                std::numeric_limits<std::int64_t>::min(),
                std::numeric_limits<std::int64_t>::min() + 5, std::int64_t{2}),
            std::uint64_t{3});
}

TEST(count_multiples_mixed_range) {
  // Multiples of 3 in [-7, 5]: -6, -3, 0, 3 = 4
  EXPECT_EQ(sourcemeta::core::count_multiples(std::int64_t{-7}, std::int64_t{5},
                                              std::int64_t{3}),
            std::uint64_t{4});
}

TEST(count_multiples_decimal_positive_range) {
  EXPECT_EQ(sourcemeta::core::count_multiples(sourcemeta::core::Decimal{1},
                                              sourcemeta::core::Decimal{10},
                                              sourcemeta::core::Decimal{3}),
            sourcemeta::core::Decimal{3});
}

TEST(count_multiples_decimal_negative_range) {
  EXPECT_EQ(sourcemeta::core::count_multiples(sourcemeta::core::Decimal{-9},
                                              sourcemeta::core::Decimal{-1},
                                              sourcemeta::core::Decimal{3}),
            sourcemeta::core::Decimal{3});
}

TEST(count_multiples_decimal_mixed_range) {
  EXPECT_EQ(sourcemeta::core::count_multiples(sourcemeta::core::Decimal{-7},
                                              sourcemeta::core::Decimal{5},
                                              sourcemeta::core::Decimal{3}),
            sourcemeta::core::Decimal{4});
}

TEST(closest_smallest_exponent_2_2_1_2) {
  EXPECT_EQ(sourcemeta::core::closest_smallest_exponent(2, 2, 1, 2), 1);
}

TEST(closest_smallest_exponent_20_2_1_6) {
  EXPECT_EQ(sourcemeta::core::closest_smallest_exponent(20, 2, 1, 6), 4);
}

TEST(closest_smallest_exponent_20_3_1_6) {
  EXPECT_EQ(sourcemeta::core::closest_smallest_exponent(20, 3, 1, 6), 2);
}

TEST(correct_ieee754_snap_up_double) {
  EXPECT_DOUBLE_EQ(sourcemeta::core::correct_ieee754(2.9999999999), 3.0);
}

TEST(correct_ieee754_snap_down_double) {
  EXPECT_DOUBLE_EQ(sourcemeta::core::correct_ieee754(3.0000000001), 3.0);
}

TEST(correct_ieee754_no_correction_double) {
  EXPECT_DOUBLE_EQ(sourcemeta::core::correct_ieee754(2.5), 2.5);
}

TEST(correct_ieee754_snap_up_float) {
  EXPECT_FLOAT_EQ(sourcemeta::core::correct_ieee754(2.9999999999f), 3.0f);
}

TEST(correct_ieee754_snap_down_float) {
  EXPECT_FLOAT_EQ(sourcemeta::core::correct_ieee754(3.0000000001f), 3.0f);
}

TEST(correct_ieee754_no_correction_float) {
  EXPECT_FLOAT_EQ(sourcemeta::core::correct_ieee754(2.5f), 2.5f);
}

TEST(real_digits_whole_number) {
  std::uint64_t position{0};
  const auto digits{sourcemeta::core::real_digits<std::int64_t>(5.0, position)};
  EXPECT_EQ(digits, 5);
  EXPECT_EQ(position, 0);
}

TEST(real_digits_simple_decimal) {
  std::uint64_t position{0};
  const auto digits{
      sourcemeta::core::real_digits<std::int64_t>(3.14, position)};
  EXPECT_EQ(digits, 314);
  EXPECT_EQ(position, 2);
}

TEST(real_digits_small_fractional_part) {
  std::uint64_t position{0};
  const auto digits{sourcemeta::core::real_digits<std::int64_t>(1.5, position)};
  EXPECT_EQ(digits, 15);
  EXPECT_EQ(position, 1);
}

TEST(real_equal_double_identical) {
  EXPECT_TRUE(sourcemeta::core::real_equal(1.5, 1.5));
}

TEST(real_equal_double_within_rounding) {
  EXPECT_TRUE(sourcemeta::core::real_equal(0.1 + 0.2, 0.3));
}

TEST(real_equal_double_clearly_unequal) {
  EXPECT_FALSE(sourcemeta::core::real_equal(1.0, 2.0));
}

TEST(real_equal_double_negative_identical) {
  EXPECT_TRUE(sourcemeta::core::real_equal(-1.5, -1.5));
}

TEST(real_equal_double_opposite_signs) {
  EXPECT_FALSE(sourcemeta::core::real_equal(1.0, -1.0));
}

TEST(real_equal_double_zero) {
  EXPECT_TRUE(sourcemeta::core::real_equal(0.0, 0.0));
}

TEST(real_equal_double_positive_and_negative_zero) {
  EXPECT_TRUE(sourcemeta::core::real_equal(0.0, -0.0));
}

TEST(real_equal_double_adjacent_values) {
  EXPECT_TRUE(sourcemeta::core::real_equal(1.0, std::nextafter(1.0, 2.0)));
}

TEST(real_equal_double_nan_not_equal_to_itself) {
  const double nan{std::numeric_limits<double>::quiet_NaN()};
  EXPECT_FALSE(sourcemeta::core::real_equal(nan, nan));
}

TEST(real_equal_double_nan_not_equal_to_value) {
  const double nan{std::numeric_limits<double>::quiet_NaN()};
  EXPECT_FALSE(sourcemeta::core::real_equal(nan, 1.0));
}

TEST(real_equal_double_infinities_equal) {
  const double infinity{std::numeric_limits<double>::infinity()};
  EXPECT_TRUE(sourcemeta::core::real_equal(infinity, infinity));
}

TEST(real_equal_double_infinity_not_equal_to_value) {
  const double infinity{std::numeric_limits<double>::infinity()};
  EXPECT_FALSE(sourcemeta::core::real_equal(infinity, 1.0));
}

TEST(real_equal_double_infinity_not_equal_to_maximum) {
  const double infinity{std::numeric_limits<double>::infinity()};
  const double maximum{std::numeric_limits<double>::max()};
  EXPECT_FALSE(sourcemeta::core::real_equal(infinity, maximum));
}

TEST(real_equal_float_identical) {
  EXPECT_TRUE(sourcemeta::core::real_equal(1.5F, 1.5F));
}

TEST(real_equal_float_within_rounding) {
  EXPECT_TRUE(sourcemeta::core::real_equal(0.1F + 0.2F, 0.3F));
}

TEST(real_equal_float_clearly_unequal) {
  EXPECT_FALSE(sourcemeta::core::real_equal(1.0F, 2.0F));
}

TEST(real_equal_float_nan_not_equal_to_itself) {
  const float nan{std::numeric_limits<float>::quiet_NaN()};
  EXPECT_FALSE(sourcemeta::core::real_equal(nan, nan));
}

TEST(out_of_range_message) {
  const sourcemeta::core::NumericOutOfRangeError error;
  EXPECT_STREQ(error.what(), "Numeric value is out of range");
}

TEST(is_within_at_runtime) {
  int lower{0};
  int upper{10};
  int below{-1};
  int above{11};

  EXPECT_TRUE(
      sourcemeta::core::is_within(lower, std::int64_t{0}, std::int64_t{10}));
  EXPECT_TRUE(
      sourcemeta::core::is_within(upper, std::int64_t{0}, std::int64_t{10}));
  EXPECT_FALSE(
      sourcemeta::core::is_within(below, std::int64_t{0}, std::int64_t{10}));
  EXPECT_FALSE(
      sourcemeta::core::is_within(above, std::int64_t{0}, std::int64_t{10}));

  EXPECT_TRUE(
      sourcemeta::core::is_within(lower, std::uint64_t{0}, std::uint64_t{10}));
  EXPECT_TRUE(
      sourcemeta::core::is_within(upper, std::uint64_t{0}, std::uint64_t{10}));
  EXPECT_FALSE(
      sourcemeta::core::is_within(below, std::uint64_t{0}, std::uint64_t{10}));
  EXPECT_FALSE(
      sourcemeta::core::is_within(above, std::uint64_t{0}, std::uint64_t{10}));
}

TEST(is_representable_as_integer_zero) {
  EXPECT_TRUE(sourcemeta::core::is_representable_as<float>(0));
}

TEST(is_representable_as_float_widest_integer) {
  EXPECT_TRUE(sourcemeta::core::is_representable_as<float>(16777215));
}

TEST(is_representable_as_float_integer_past_the_significand) {
  EXPECT_FALSE(sourcemeta::core::is_representable_as<float>(16777217));
}

TEST(is_representable_as_double_widest_integer) {
  EXPECT_TRUE(sourcemeta::core::is_representable_as<double>(
      std::int64_t{9007199254740991}));
}

TEST(is_representable_as_double_integer_past_the_significand) {
  EXPECT_FALSE(sourcemeta::core::is_representable_as<double>(
      std::int64_t{9007199254740993}));
}

TEST(is_representable_as_float_power_of_two_past_the_significand) {
  EXPECT_TRUE(sourcemeta::core::is_representable_as<float>(
      std::int64_t{1152921504606846976}));
}

TEST(is_representable_as_double_integer_minimum) {
  EXPECT_TRUE(sourcemeta::core::is_representable_as<double>(
      std::numeric_limits<std::int64_t>::min()));
}

TEST(is_representable_as_float_integer_minimum) {
  EXPECT_TRUE(sourcemeta::core::is_representable_as<float>(
      std::numeric_limits<std::int64_t>::min()));
}

TEST(is_representable_as_double_integer_maximum) {
  EXPECT_FALSE(sourcemeta::core::is_representable_as<double>(
      std::numeric_limits<std::int64_t>::max()));
}

TEST(is_representable_as_float_exact_real) {
  EXPECT_TRUE(sourcemeta::core::is_representable_as<float>(0.5));
}

TEST(is_representable_as_float_inexact_real) {
  EXPECT_FALSE(sourcemeta::core::is_representable_as<float>(3.14));
}

TEST(is_representable_as_double_any_double) {
  EXPECT_TRUE(sourcemeta::core::is_representable_as<double>(3.14));
}

TEST(is_representable_as_float_past_the_float_maximum) {
  EXPECT_FALSE(sourcemeta::core::is_representable_as<float>(1e100));
}

TEST(is_representable_as_float_below_the_float_minimum) {
  EXPECT_FALSE(sourcemeta::core::is_representable_as<float>(1e-50));
}

TEST(is_representable_as_float_at_the_float_maximum) {
  EXPECT_TRUE(sourcemeta::core::is_representable_as<float>(
      static_cast<double>(std::numeric_limits<float>::max())));
}

TEST(is_representable_as_float_negative_zero) {
  EXPECT_TRUE(sourcemeta::core::is_representable_as<float>(-0.0));
}

TEST(is_representable_as_float_infinity) {
  EXPECT_TRUE(sourcemeta::core::is_representable_as<float>(
      std::numeric_limits<double>::infinity()));
}

TEST(is_representable_as_float_highest_scale_does_not_overflow) {
  EXPECT_FALSE(sourcemeta::core::is_representable_as<float>(
      std::numeric_limits<double>::max()));
}

TEST(is_representable_as_double_from_a_float) {
  EXPECT_TRUE(sourcemeta::core::is_representable_as<double>(3.14F));
}

TEST(is_representable_as_float_from_a_float) {
  EXPECT_TRUE(sourcemeta::core::is_representable_as<float>(3.14F));
}

// Dividing by one leaves the dividend as it stands, which is worth settling
// before the division runs rather than through it
TEST(divide_floor_decimal_by_one) {
  const sourcemeta::core::Decimal dividend{
      std::string{"123456789012345678901234567890"}};
  const sourcemeta::core::Decimal divisor{1};
  EXPECT_EQ(sourcemeta::core::divide_floor(dividend, divisor).to_string(),
            "123456789012345678901234567890");
}

TEST(divide_ceil_decimal_by_one) {
  const sourcemeta::core::Decimal dividend{
      std::string{"123456789012345678901234567890"}};
  const sourcemeta::core::Decimal divisor{1};
  EXPECT_EQ(sourcemeta::core::divide_ceil(dividend, divisor).to_string(),
            "123456789012345678901234567890");
}

// A value that is not a number is no byte, and neither is a negative one
TEST(is_byte_decimal_not_a_number) {
  EXPECT_FALSE(sourcemeta::core::is_byte(sourcemeta::core::Decimal::nan()));
}

TEST(is_byte_decimal_infinite) {
  EXPECT_FALSE(
      sourcemeta::core::is_byte(sourcemeta::core::Decimal{"Infinity"}));
}

TEST(is_byte_decimal_negative) {
  EXPECT_FALSE(sourcemeta::core::is_byte(sourcemeta::core::Decimal{-1}));
}

// The closed range excludes a value on either side of it
TEST(is_within_unsigned_below_the_lower_bound) {
  EXPECT_FALSE(
      sourcemeta::core::is_within(2, std::uint64_t{5}, std::uint64_t{10}));
}

// Where no power in the range exceeds the value, the search answers with the
// end of the range it was given
TEST(closest_smallest_exponent_exhausts_the_range) {
  EXPECT_EQ(sourcemeta::core::closest_smallest_exponent(1000000, 10, 1, 3), 3);
}

// A power that exceeds the value before the range opens is passed over, so the
// answer is never below the start
TEST(closest_smallest_exponent_passes_over_an_early_exceeding_power) {
  EXPECT_EQ(sourcemeta::core::closest_smallest_exponent(5, 10, 3, 5), 3);
}

// An infinity equals only the same infinity, whichever side it falls on
TEST(real_equal_double_value_not_equal_to_infinity) {
  const double infinity{std::numeric_limits<double>::infinity()};
  EXPECT_FALSE(sourcemeta::core::real_equal(1.0, infinity));
}

// A value whose magnitude outruns the narrower format is not one of its values
TEST(is_representable_as_float_rejects_a_large_negative_double) {
  EXPECT_FALSE(sourcemeta::core::is_representable_as<float>(-1e300));
}
