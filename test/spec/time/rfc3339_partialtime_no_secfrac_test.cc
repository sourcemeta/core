#include <sourcemeta/core/test.h>
#include <sourcemeta/core/time.h>

#include <string_view> // std::string_view

struct RFC3339PartialtimeNoSecfrac {
  std::string_view name;
  std::string_view value;
  bool expected;
};

TEST_TABLE(
    RFC3339PartialtimeNoSecfrac,
    {.name = "valid_basic", .value = "08:30:06", .expected = true},
    {.name = "valid_min_time", .value = "00:00:00", .expected = true},
    {.name = "valid_max_normal_time", .value = "23:59:59", .expected = true},
    {.name = "valid_leap_second", .value = "23:59:60", .expected = true},
    {.name = "invalid_empty", .value = "", .expected = false},
    {.name = "invalid_with_secfrac", .value = "08:30:06.5", .expected = false},
    {.name = "invalid_with_long_secfrac",
     .value = "08:30:06.283185",
     .expected = false},
    {.name = "invalid_with_zulu", .value = "08:30:06Z", .expected = false},
    {.name = "invalid_with_lowercase_z",
     .value = "08:30:06z",
     .expected = false},
    {.name = "invalid_with_positive_offset",
     .value = "14:30:00+05:30",
     .expected = false},
    {.name = "invalid_with_negative_offset",
     .value = "14:30:00-08:00",
     .expected = false},
    {.name = "invalid_one_digit_hour", .value = "4:30:00", .expected = false},
    {.name = "invalid_one_digit_minute", .value = "14:3:00", .expected = false},
    {.name = "invalid_one_digit_second", .value = "14:30:0", .expected = false},
    {.name = "invalid_dot_separator", .value = "14.30.00", .expected = false},
    {.name = "invalid_hour_24", .value = "24:00:00", .expected = false},
    {.name = "invalid_minute_60", .value = "00:60:00", .expected = false},
    {.name = "invalid_second_61", .value = "00:00:61", .expected = false},
    {.name = "invalid_leap_second_wrong_hour",
     .value = "22:59:60",
     .expected = false},
    {.name = "invalid_leap_second_wrong_minute",
     .value = "23:58:60",
     .expected = false},
    {.name = "invalid_trailing_space", .value = "08:30:06 ", .expected = false},
    {.name = "invalid_leading_space", .value = " 08:30:06", .expected = false},
    {.name = "invalid_letters", .value = "ab:cd:ef", .expected = false},
    {.name = "invalid_extra_leading_zeros",
     .value = "008:030:06",
     .expected = false},
    {.name = "invalid_no_leading_zero", .value = "8:3:6", .expected = false},
    {.name = "invalid_bengali_digit",
     .value = "1\xe0\xa7\xa8"
              ":00:00",
     .expected = false},
    {.name = "suite_valid_basic", .value = "08:30:06", .expected = true},
    {.name = "suite_invalid_am_pm", .value = "8:30 AM", .expected = false},
    {.name = "suite_invalid_datetime_passed_in",
     .value = "2020-11-28T23:55:45Z",
     .expected = false},
    {.name = "invalid_second_hour_digit",
     .value = "0x:30:06",
     .expected = false},
    {.name = "invalid_first_minute_digit",
     .value = "08:x0:06",
     .expected = false},
    {.name = "invalid_second_minute_digit",
     .value = "08:3x:06",
     .expected = false},
    {.name = "invalid_second_separator",
     .value = "08:30-06",
     .expected = false},
    {.name = "invalid_first_second_digit",
     .value = "08:30:x6",
     .expected = false},
    {.name = "invalid_second_second_digit",
     .value = "08:30:0x",
     .expected = false}) {
  EXPECT_EQ(
      sourcemeta::core::is_rfc3339_partialtime_no_secfrac(test_case.value),
      test_case.expected);
}
