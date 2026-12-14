#include <sourcemeta/core/crypto.h>
#include <sourcemeta/core/http_error.h>
#include <sourcemeta/core/http_tracecontext.h>
#include <sourcemeta/core/test.h>

#include <algorithm>   // std::ranges::fill
#include <cstddef>     // std::size_t
#include <cstdint>     // std::uint8_t
#include <span>        // std::span
#include <string_view> // std::string_view

namespace {

auto zero_source(const std::span<std::uint8_t> buffer) -> bool {
  std::ranges::fill(buffer, std::uint8_t{0});
  return true;
}

auto fixed_source(const std::span<std::uint8_t> buffer) -> bool {
  std::ranges::fill(buffer, std::uint8_t{0x2a});
  return true;
}

} // namespace

TEST(the_value_is_well_formed) {
  const auto value{sourcemeta::core::http_make_traceparent(true)};
  EXPECT_EQ(value.size(), 55);
  EXPECT_TRUE(sourcemeta::core::http_is_traceparent(
      std::string_view{value.data(), value.size()}));
}

// A value is written at the revision this library implements rather than at
// any later one
// https://www.w3.org/TR/trace-context/#versioning-of-traceparent
TEST(the_revision_is_the_lowest) {
  const auto value{sourcemeta::core::http_make_traceparent(false)};
  const std::string_view view{value.data(), value.size()};
  EXPECT_TRUE(view.starts_with("00-"));
}

TEST(the_sampled_flag_is_set_when_asked) {
  const auto value{sourcemeta::core::http_make_traceparent(true)};
  const std::string_view view{value.data(), value.size()};
  EXPECT_EQ(view.substr(53), "01");
}

// Only the lowest bit carries a meaning, and "Vendors MUST set those to zero"
// covers the rest, so no other bit is ever written
// https://www.w3.org/TR/trace-context/#other-flags
TEST(no_reserved_flag_bit_is_written) {
  const auto value{sourcemeta::core::http_make_traceparent(false)};
  const std::string_view view{value.data(), value.size()};
  EXPECT_EQ(view.substr(53), "00");
}

// "All bytes as zero (00000000000000000000000000000000) is considered an
// invalid value", which is what the validator above would refuse
// https://www.w3.org/TR/trace-context/#trace-id
TEST(neither_identifier_is_all_zeroes) {
  const auto value{sourcemeta::core::http_make_traceparent(true)};
  const std::string_view view{value.data(), value.size()};
  EXPECT_NE(view.substr(3, 32), "00000000000000000000000000000000");
  EXPECT_NE(view.substr(36, 16), "0000000000000000");
}

// Every property is regenerated, so two traces do not share an identifier
// https://www.w3.org/TR/trace-context/#mutating-the-traceparent-field
TEST(two_traces_differ) {
  const auto first{sourcemeta::core::http_make_traceparent(true)};
  const auto second{sourcemeta::core::http_make_traceparent(true)};
  const std::string_view one{first.data(), first.size()};
  const std::string_view two{second.data(), second.size()};
  EXPECT_NE(one.substr(3, 32), two.substr(3, 32));
  EXPECT_NE(one.substr(36, 16), two.substr(36, 16));
}

// A caller may hand the generator its own provider, which is what the
// requirement that a generator rely on nothing user-identifiable asks of one
// the library cannot see, and what makes the value it writes reproducible
// https://www.w3.org/TR/trace-context/#randomness-of-trace-id
TEST(a_fixed_source_writes_a_reproducible_value) {
  const auto value{sourcemeta::core::http_make_traceparent(
      true, sourcemeta::core::RandomSource{fixed_source})};
  EXPECT_EQ(std::string_view(value.data(), value.size()),
            "00-2a2a2a2a2a2a2a2a2a2a2a2a2a2a2a2a-2a2a2a2a2a2a2a2a-01");
}

// An identifier of all zeroes is invalid, so a draw that lands on one is taken
// again rather than written out
// https://www.w3.org/TR/trace-context/#trace-id
TEST(a_draw_that_lands_on_zeroes_is_taken_again) {
  std::size_t calls{0};
  const auto value{sourcemeta::core::http_make_traceparent(
      true, sourcemeta::core::RandomSource{
                [&calls](const std::span<std::uint8_t> buffer) {
                  calls += 1;
                  std::ranges::fill(
                      buffer, static_cast<std::uint8_t>(calls == 1 ? 0 : 0x2a));
                  return true;
                }})};
  EXPECT_EQ(calls, std::size_t{3});
  EXPECT_EQ(std::string_view(value.data(), value.size()),
            "00-2a2a2a2a2a2a2a2a2a2a2a2a2a2a2a2a-2a2a2a2a2a2a2a2a-01");
}

// Giving up after a few attempts reports a provider that only ever returns
// nothing rather than trusting it or spinning on it
// https://www.w3.org/TR/trace-context/#trace-id
TEST(a_source_that_only_draws_zeroes_is_refused) {
  EXPECT_THROW(sourcemeta::core::http_make_traceparent(
                   true, sourcemeta::core::RandomSource{zero_source}),
               sourcemeta::core::HTTPEntropyError,
               "Could not draw a non-zero trace context identifier");
}
