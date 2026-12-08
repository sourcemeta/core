#include <sourcemeta/core/test.h>
#include <sourcemeta/core/time.h>

#include <algorithm> // std::max, std::min
#include <chrono>    // std::chrono

namespace {

// A day count cannot overflow on the way to the comparison the way a count of
// seconds can, which is the failure the subject is written against, so reaching
// the same verdict through days alone is a check its own arithmetic cannot
// launder. The two can disagree only on a boundary day itself, which no case
// below sits on
auto clock_reaches_the_day(const std::chrono::year_month_day date) -> bool {
  const std::chrono::sys_days day{date};
  return day > std::chrono::floor<std::chrono::days>(
                   std::chrono::system_clock::time_point::min()) &&
         day < std::chrono::floor<std::chrono::days>(
                   std::chrono::system_clock::time_point::max());
}

} // namespace

TEST(holds_the_epoch) {
  EXPECT_TRUE(sourcemeta::core::clock_holds(std::chrono::year{1970} /
                                                std::chrono::January / 1,
                                            std::chrono::seconds{0}));
}

// A date reaches the subject only where the calendar names its year, so the
// furthest instant in either direction is wherever the narrower of the clock
// and the calendar stops. Which of the two that is differs between standard
// libraries, and neither answer stops being an instant the clock counts, so
// both ends are stated without a condition
TEST(holds_the_oldest_instant_it_can_be_asked_about) {
  const auto oldest{std::max(
      std::chrono::sys_seconds{std::chrono::ceil<std::chrono::seconds>(
          std::chrono::system_clock::time_point::min().time_since_epoch())},
      std::chrono::sys_seconds{std::chrono::sys_days{std::chrono::year::min() /
                                                     std::chrono::January / 1}
                                   .time_since_epoch()})};
  const auto days{std::chrono::floor<std::chrono::days>(oldest)};
  EXPECT_TRUE(sourcemeta::core::clock_holds(
      std::chrono::year_month_day{std::chrono::sys_days{days}}, oldest - days));
}

TEST(holds_the_newest_instant_it_can_be_asked_about) {
  const auto newest{std::min(
      std::chrono::sys_seconds{std::chrono::floor<std::chrono::seconds>(
          std::chrono::system_clock::time_point::max().time_since_epoch())},
      std::chrono::sys_seconds{std::chrono::sys_days{std::chrono::year::max() /
                                                     std::chrono::December / 31}
                                   .time_since_epoch()})};
  const auto days{std::chrono::floor<std::chrono::days>(newest)};
  EXPECT_TRUE(sourcemeta::core::clock_holds(
      std::chrono::year_month_day{std::chrono::sys_days{days}}, newest - days));
}

TEST(agrees_with_the_day_count_at_the_oldest_four_digit_year) {
  const auto date{std::chrono::year{1000} / std::chrono::January / 1};
  EXPECT_EQ(sourcemeta::core::clock_holds(date, std::chrono::seconds{0}),
            clock_reaches_the_day(date));
}

TEST(agrees_with_the_day_count_at_the_newest_four_digit_year) {
  const auto date{std::chrono::year{9999} / std::chrono::December / 31};
  EXPECT_EQ(sourcemeta::core::clock_holds(date, std::chrono::hours{23} +
                                                    std::chrono::minutes{59} +
                                                    std::chrono::seconds{59}),
            clock_reaches_the_day(date));
}

TEST(agrees_with_the_day_count_at_the_oldest_year_the_calendar_names) {
  const auto date{std::chrono::year::min() / std::chrono::January / 1};
  EXPECT_EQ(sourcemeta::core::clock_holds(date, std::chrono::seconds{0}),
            clock_reaches_the_day(date));
}

TEST(agrees_with_the_day_count_at_the_newest_year_the_calendar_names) {
  const auto date{std::chrono::year::max() / std::chrono::December / 31};
  EXPECT_EQ(sourcemeta::core::clock_holds(date, std::chrono::hours{23} +
                                                    std::chrono::minutes{59} +
                                                    std::chrono::seconds{59}),
            clock_reaches_the_day(date));
}

// A leap second is written as a sixtieth second (RFC 3339 §5.6), which carries
// the time of day a full day past the date it is counted from, so the furthest
// instant the calendar names is reached from the day before it
TEST(agrees_with_the_day_count_for_a_leap_second_at_the_end_of_the_calendar) {
  const auto date{std::chrono::year::max() / std::chrono::December / 30};
  EXPECT_EQ(sourcemeta::core::clock_holds(date, std::chrono::hours{23} +
                                                    std::chrono::minutes{59} +
                                                    std::chrono::seconds{60}),
            clock_reaches_the_day(date));
}
