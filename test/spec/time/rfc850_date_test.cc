#include <sourcemeta/core/test.h>
#include <sourcemeta/core/time.h>

#include <chrono> // std::chrono::system_clock, std::chrono::seconds
#include <ctime>  // std::tm

TEST(parse_rfc_example) {
  const auto point{
      sourcemeta::core::from_rfc850_date("Sunday, 06-Nov-94 08:49:37 GMT")};
  EXPECT_TRUE(point.has_value());

  std::tm parts = {};
  parts.tm_year = 94;
  parts.tm_mon = 10;
  parts.tm_mday = 6;
  parts.tm_hour = 8;
  parts.tm_min = 49;
  parts.tm_sec = 37;
  parts.tm_isdst = 0;
#if defined(_WIN32)
  const auto expected{
      std::chrono::system_clock::from_time_t(_mkgmtime(&parts))};
#else
  const auto expected{std::chrono::system_clock::from_time_t(timegm(&parts))};
#endif
  EXPECT_EQ(point.value(), expected);
}

TEST(parse_full_weekday_name) {
  EXPECT_TRUE(
      sourcemeta::core::from_rfc850_date("Wednesday, 21-Oct-15 11:28:00 GMT")
          .has_value());
}

TEST(parse_y2k_current_century) {
  const auto point{
      sourcemeta::core::from_rfc850_date("Friday, 01-Jan-21 00:00:00 GMT")};
  EXPECT_TRUE(point.has_value());

  std::tm parts = {};
  parts.tm_year = 121;
  parts.tm_mon = 0;
  parts.tm_mday = 1;
  parts.tm_hour = 0;
  parts.tm_min = 0;
  parts.tm_sec = 0;
  parts.tm_isdst = 0;
#if defined(_WIN32)
  const auto expected{
      std::chrono::system_clock::from_time_t(_mkgmtime(&parts))};
#else
  const auto expected{std::chrono::system_clock::from_time_t(timegm(&parts))};
#endif
  EXPECT_EQ(point.value(), expected);
}

TEST(parse_y2k_previous_century) {
  const auto point{
      sourcemeta::core::from_rfc850_date("Sunday, 06-Nov-94 08:49:37 GMT")};
  EXPECT_TRUE(point.has_value());

  std::tm parts = {};
  parts.tm_year = 94;
  parts.tm_mon = 10;
  parts.tm_mday = 6;
  parts.tm_hour = 8;
  parts.tm_min = 49;
  parts.tm_sec = 37;
  parts.tm_isdst = 0;
#if defined(_WIN32)
  const auto expected{
      std::chrono::system_clock::from_time_t(_mkgmtime(&parts))};
#else
  const auto expected{std::chrono::system_clock::from_time_t(timegm(&parts))};
#endif
  EXPECT_EQ(point.value(), expected);
}

TEST(parse_empty_returns_nullopt) {
  EXPECT_FALSE(sourcemeta::core::from_rfc850_date("").has_value());
}

TEST(parse_missing_comma_returns_nullopt) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday 06-Nov-94 08:49:37 GMT")
          .has_value());
}

TEST(parse_wrong_separator_returns_nullopt) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday, 06 Nov 94 08:49:37 GMT")
          .has_value());
}

TEST(parse_imf_fixdate_form_returns_nullopt) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sun, 06 Nov 1994 08:49:37 GMT")
          .has_value());
}

TEST(parse_garbage_returns_nullopt) {
  EXPECT_FALSE(sourcemeta::core::from_rfc850_date("FOO").has_value());
}

TEST(parse_rejects_abbreviated_weekday) {
  EXPECT_FALSE(sourcemeta::core::from_rfc850_date("Sun, 06-Nov-94 08:49:37 GMT")
                   .has_value());
}

TEST(parse_rejects_unknown_weekday) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Xyzzy, 06-Nov-94 08:49:37 GMT")
          .has_value());
}

TEST(parse_rejects_empty_weekday) {
  EXPECT_FALSE(sourcemeta::core::from_rfc850_date(", 06-Nov-94 08:49:37 GMT")
                   .has_value());
}

TEST(parse_rejects_leading_prefix) {
  EXPECT_FALSE(sourcemeta::core::from_rfc850_date(
                   "prefix Sunday, 06-Nov-94 08:49:37 GMT")
                   .has_value());
}

TEST(parse_rejects_four_digit_year) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday, 06-Nov-1994 08:49:37 GMT")
          .has_value());
}

TEST(parse_rejects_lowercase_gmt) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday, 06-Nov-94 08:49:37 gmt")
          .has_value());
}

// RFC 9110 §5.6.7: the day-of-month must be valid for the given month and year
TEST(parse_rejects_february_thirtieth) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Monday, 30-Feb-15 11:28:00 GMT")
          .has_value());
}

// RFC 9110 §5.6.7: 2015 is not a leap year so February has only 28 days
TEST(parse_rejects_february_twenty_ninth_non_leap) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday, 29-Feb-15 11:28:00 GMT")
          .has_value());
}

// RFC 9110 §5.6.7: the hour must be in the range 00-23
TEST(parse_rejects_hour_twenty_four) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday, 06-Nov-94 24:49:37 GMT")
          .has_value());
}

// RFC 9110 §5.6.7: the minute must be in the range 00-59
TEST(parse_rejects_minute_sixty) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday, 06-Nov-94 08:60:37 GMT")
          .has_value());
}

// RFC 9110 §5.6.7: the second must not exceed a leap second
TEST(parse_rejects_second_sixty_one) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday, 06-Nov-94 08:49:61 GMT")
          .has_value());
}

TEST(parse_y2k_boundary_at_threshold) {
  const std::chrono::sys_days now{std::chrono::year{2026} / 1 / 1};
  const auto point{sourcemeta::core::from_rfc850_date(
      "Friday, 01-Jan-76 00:00:00 GMT", now)};
  EXPECT_TRUE(point.has_value());

  std::tm parts = {};
  parts.tm_year = 176;
  parts.tm_mon = 0;
  parts.tm_mday = 1;
  parts.tm_hour = 0;
  parts.tm_min = 0;
  parts.tm_sec = 0;
  parts.tm_isdst = 0;
#if defined(_WIN32)
  const auto expected{
      std::chrono::system_clock::from_time_t(_mkgmtime(&parts))};
#else
  const auto expected{std::chrono::system_clock::from_time_t(timegm(&parts))};
#endif
  EXPECT_EQ(point.value(), expected);
}

TEST(parse_y2k_boundary_just_over) {
  const std::chrono::sys_days now{std::chrono::year{2026} / 1 / 1};
  const auto point{sourcemeta::core::from_rfc850_date(
      "Tuesday, 01-Jan-77 00:00:00 GMT", now)};
  EXPECT_TRUE(point.has_value());

  std::tm parts = {};
  parts.tm_year = 77;
  parts.tm_mon = 0;
  parts.tm_mday = 1;
  parts.tm_hour = 0;
  parts.tm_min = 0;
  parts.tm_sec = 0;
  parts.tm_isdst = 0;
#if defined(_WIN32)
  const auto expected{
      std::chrono::system_clock::from_time_t(_mkgmtime(&parts))};
#else
  const auto expected{std::chrono::system_clock::from_time_t(timegm(&parts))};
#endif
  EXPECT_EQ(point.value(), expected);
}

TEST(parse_y2k_boundary_one_second_over) {
  const std::chrono::sys_days now{std::chrono::year{2026} / 1 / 1};
  const auto point{sourcemeta::core::from_rfc850_date(
      "Thursday, 01-Jan-76 00:00:01 GMT", now)};
  EXPECT_TRUE(point.has_value());

  std::tm parts = {};
  parts.tm_year = 76;
  parts.tm_mon = 0;
  parts.tm_mday = 1;
  parts.tm_hour = 0;
  parts.tm_min = 0;
  parts.tm_sec = 1;
  parts.tm_isdst = 0;
#if defined(_WIN32)
  const auto expected{
      std::chrono::system_clock::from_time_t(_mkgmtime(&parts))};
#else
  const auto expected{std::chrono::system_clock::from_time_t(timegm(&parts))};
#endif
  EXPECT_EQ(point.value(), expected);
}

TEST(parse_y2k_boundary_later_in_the_threshold_year) {
  const std::chrono::sys_days now{std::chrono::year{2026} / 1 / 1};
  const auto point{sourcemeta::core::from_rfc850_date(
      "Friday, 31-Dec-76 00:00:00 GMT", now)};
  EXPECT_TRUE(point.has_value());

  std::tm parts = {};
  parts.tm_year = 76;
  parts.tm_mon = 11;
  parts.tm_mday = 31;
  parts.tm_hour = 0;
  parts.tm_min = 0;
  parts.tm_sec = 0;
  parts.tm_isdst = 0;
#if defined(_WIN32)
  const auto expected{
      std::chrono::system_clock::from_time_t(_mkgmtime(&parts))};
#else
  const auto expected{std::chrono::system_clock::from_time_t(timegm(&parts))};
#endif
  EXPECT_EQ(point.value(), expected);
}

// A current time this far from the present exists only where the clock in use
// reaches it, which one counting nanoseconds does not, so which of the two
// clocks is in use settles whether there is anything to parse against here
TEST(parse_rejects_year_before_year_zero) {
  const auto now{
      sourcemeta::core::from_imf_fixdate("Tue, 01 Jan 0030 00:00:00 GMT")};
  EXPECT_EQ(now.has_value(),
            sourcemeta::core::clock_holds(std::chrono::year{30} /
                                              std::chrono::January / 1,
                                          std::chrono::seconds{0}));
  if (now.has_value()) {
    EXPECT_FALSE(sourcemeta::core::from_rfc850_date(
                     "Saturday, 01-Jan-94 00:00:00 GMT", now.value())
                     .has_value());
  }
}

TEST(parse_rejects_year_past_four_digits) {
  const auto last{
      sourcemeta::core::from_imf_fixdate("Fri, 31 Dec 9999 23:59:59 GMT")};
  EXPECT_EQ(last.has_value(),
            sourcemeta::core::clock_holds(
                std::chrono::year{9999} / std::chrono::December / 31,
                std::chrono::hours{23} + std::chrono::minutes{59} +
                    std::chrono::seconds{59}));
  if (last.has_value()) {
    EXPECT_FALSE(sourcemeta::core::from_rfc850_date(
                     "Saturday, 01-Jan-00 00:00:00 GMT",
                     last.value() + std::chrono::seconds{1})
                     .has_value());
  }
}

TEST(parse_y2k_yy_zero) {
  const auto point{
      sourcemeta::core::from_rfc850_date("Saturday, 01-Jan-00 00:00:00 GMT")};
  EXPECT_TRUE(point.has_value());

  std::tm parts = {};
  parts.tm_year = 100;
  parts.tm_mon = 0;
  parts.tm_mday = 1;
  parts.tm_hour = 0;
  parts.tm_min = 0;
  parts.tm_sec = 0;
  parts.tm_isdst = 0;
#if defined(_WIN32)
  const auto expected{
      std::chrono::system_clock::from_time_t(_mkgmtime(&parts))};
#else
  const auto expected{std::chrono::system_clock::from_time_t(timegm(&parts))};
#endif
  EXPECT_EQ(point.value(), expected);
}

TEST(format_round_trip) {
  std::tm parts = {};
  parts.tm_year = 70;
  parts.tm_mon = 0;
  parts.tm_mday = 1;
  parts.tm_hour = 0;
  parts.tm_min = 0;
  parts.tm_sec = 0;
  parts.tm_isdst = 0;
#if defined(_WIN32)
  const auto point{std::chrono::system_clock::from_time_t(_mkgmtime(&parts))};
#else
  const auto point{std::chrono::system_clock::from_time_t(timegm(&parts))};
#endif
  EXPECT_EQ(sourcemeta::core::to_rfc850_date(point),
            "Thursday, 01-Jan-70 00:00:00 GMT");
}

// RFC 9110 s5.6.7: HTTP-date is case sensitive.
TEST(parse_wrong_case_month_name) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday, 06-nOV-94 08:49:37 GMT")
          .has_value());
}

TEST(reject_missing_space_after_comma) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday,x06-Nov-94 08:49:37 GMT")
          .has_value());
}

TEST(reject_corrupted_day_month_separator) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday, 06xNov-94 08:49:37 GMT")
          .has_value());
}

TEST(reject_corrupted_month_year_separator) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday, 06-Novx94 08:49:37 GMT")
          .has_value());
}

TEST(reject_missing_space_before_time) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday, 06-Nov-94x08:49:37 GMT")
          .has_value());
}

TEST(reject_corrupted_hour_minute_separator) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday, 06-Nov-94 08x49:37 GMT")
          .has_value());
}

TEST(reject_corrupted_minute_second_separator) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday, 06-Nov-94 08:49x37 GMT")
          .has_value());
}

TEST(reject_missing_space_before_zone) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday, 06-Nov-94 08:49:37xGMT")
          .has_value());
}

TEST(reject_corrupted_zone_first_letter) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday, 06-Nov-94 08:49:37 xMT")
          .has_value());
}

TEST(reject_corrupted_zone_second_letter) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday, 06-Nov-94 08:49:37 GxT")
          .has_value());
}

TEST(reject_corrupted_zone_third_letter) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday, 06-Nov-94 08:49:37 GMx")
          .has_value());
}

TEST(reject_non_digit_day_tens) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday, x6-Nov-94 08:49:37 GMT")
          .has_value());
}

TEST(reject_non_digit_day_units) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday, 0x-Nov-94 08:49:37 GMT")
          .has_value());
}

TEST(reject_non_digit_year_tens) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday, 06-Nov-x4 08:49:37 GMT")
          .has_value());
}

TEST(reject_non_digit_year_units) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday, 06-Nov-9x 08:49:37 GMT")
          .has_value());
}

TEST(reject_non_digit_hour_tens) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday, 06-Nov-94 x8:49:37 GMT")
          .has_value());
}

TEST(reject_non_digit_hour_units) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday, 06-Nov-94 0x:49:37 GMT")
          .has_value());
}

TEST(reject_non_digit_minute_tens) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday, 06-Nov-94 08:x9:37 GMT")
          .has_value());
}

TEST(reject_non_digit_minute_units) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday, 06-Nov-94 08:4x:37 GMT")
          .has_value());
}

TEST(reject_non_digit_second_tens) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday, 06-Nov-94 08:49:x7 GMT")
          .has_value());
}

TEST(reject_non_digit_second_units) {
  EXPECT_FALSE(
      sourcemeta::core::from_rfc850_date("Sunday, 06-Nov-94 08:49:3x GMT")
          .has_value());
}

TEST(accept_leap_second) {
  // RFC 3339 section 5.6 represents a leap second as a "60" second value
  EXPECT_TRUE(
      sourcemeta::core::from_rfc850_date("Sunday, 06-Nov-94 08:49:60 GMT")
          .has_value());
}
