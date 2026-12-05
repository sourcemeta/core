#include <sourcemeta/core/crypto.h>
#include <sourcemeta/core/test.h>

#include <algorithm>   // std::ranges::fill, std::max
#include <array>       // std::array
#include <cstddef>     // std::size_t
#include <cstdint>     // std::uint8_t
#include <limits>      // std::numeric_limits
#include <span>        // std::span
#include <string>      // std::string
#include <type_traits> // std::is_constructible_v

namespace {
auto counting_source(const std::span<std::uint8_t> buffer) -> bool {
  std::uint8_t next{0};
  for (auto &byte : buffer) {
    byte = next;
    next += 1;
  }
  return true;
}

auto saturated_source(const std::span<std::uint8_t> buffer) -> bool {
  std::ranges::fill(buffer, std::uint8_t{0xff});
  return true;
}

auto refusing_source(const std::span<std::uint8_t>) -> bool {
  throw sourcemeta::core::CryptoError{"Refusing to draw random bytes"};
}
} // namespace

// The bytes come from the given source and from nowhere else, so a
// source that answers the same way every time fixes the whole result
TEST(random_bytes_takes_the_bytes_from_the_source) {
  const auto bytes{sourcemeta::core::random_bytes(4, counting_source)};
  EXPECT_EQ(bytes.size(), 4);
  EXPECT_EQ(static_cast<std::uint8_t>(bytes[0]), 0x00);
  EXPECT_EQ(static_cast<std::uint8_t>(bytes[1]), 0x01);
  EXPECT_EQ(static_cast<std::uint8_t>(bytes[2]), 0x02);
  EXPECT_EQ(static_cast<std::uint8_t>(bytes[3]), 0x03);
}

TEST(random_bytes_fills_a_buffer_from_the_source) {
  std::array<std::uint8_t, 3> buffer{};
  sourcemeta::core::random_bytes(buffer, saturated_source);
  EXPECT_EQ(buffer[0], 0xff);
  EXPECT_EQ(buffer[1], 0xff);
  EXPECT_EQ(buffer[2], 0xff);
}

// A refusal has no shorter answer than throwing, so it leaves the call the
// same way the system provider's own refusal does
TEST(random_bytes_raises_a_refusal_from_the_source) {
  bool raised{false};
  try {
    [[maybe_unused]] const auto bytes{
        sourcemeta::core::random_bytes(4, refusing_source)};
  } catch (const sourcemeta::core::CryptoError &error) {
    raised = true;
    EXPECT_STREQ(error.what(), "Refusing to draw random bytes");
  }

  EXPECT_TRUE(raised);
}

// An empty request never reaches the source, so one that would refuse is
// never asked
TEST(random_bytes_does_not_draw_for_an_empty_request) {
  EXPECT_TRUE(sourcemeta::core::random_bytes(0, refusing_source).empty());
}

TEST(random_bytes_returns_requested_length) {
  EXPECT_EQ(sourcemeta::core::random_bytes(
                32, sourcemeta::core::system_random_source())
                .size(),
            32);
}

TEST(random_bytes_returns_empty_for_zero_length) {
  EXPECT_TRUE(sourcemeta::core::random_bytes(
                  0, sourcemeta::core::system_random_source())
                  .empty());
}

TEST(random_bytes_returns_large_length) {
  EXPECT_EQ(sourcemeta::core::random_bytes(
                4096, sourcemeta::core::system_random_source())
                .size(),
            4096);
}

TEST(random_bytes_single_byte) {
  EXPECT_EQ(sourcemeta::core::random_bytes(
                1, sourcemeta::core::system_random_source())
                .size(),
            1);
}

TEST(random_bytes_two_calls_differ) {
  const auto first{sourcemeta::core::random_bytes(
      32, sourcemeta::core::system_random_source())};
  const auto second{sourcemeta::core::random_bytes(
      32, sourcemeta::core::system_random_source())};
  EXPECT_NE(first, second);
}

TEST(random_bytes_not_all_zero) {
  const auto bytes{sourcemeta::core::random_bytes(
      32, sourcemeta::core::system_random_source())};
  const std::string zeroes(32, '\0');
  EXPECT_NE(bytes, zeroes);
}

TEST(fill_populates_buffer) {
  std::array<std::uint8_t, 32> buffer{};
  sourcemeta::core::random_bytes(buffer,
                                 sourcemeta::core::system_random_source());
  std::array<std::uint8_t, 32> zeroes{};
  EXPECT_NE(buffer, zeroes);
}

TEST(fill_two_calls_differ) {
  std::array<std::uint8_t, 32> first{};
  std::array<std::uint8_t, 32> second{};
  sourcemeta::core::random_bytes(first,
                                 sourcemeta::core::system_random_source());
  sourcemeta::core::random_bytes(second,
                                 sourcemeta::core::system_random_source());
  EXPECT_NE(first, second);
}

TEST(fill_empty_span_is_noop) {
  sourcemeta::core::random_bytes(std::span<std::uint8_t>{},
                                 sourcemeta::core::system_random_source());
  EXPECT_TRUE(true);
}

TEST(fill_respects_span_bounds) {
  std::array<std::uint8_t, 8> buffer{};
  sourcemeta::core::random_bytes(std::span<std::uint8_t>{buffer.data(), 4},
                                 sourcemeta::core::system_random_source());
  // The bytes past the requested span must remain untouched
  EXPECT_EQ(buffer[4], 0);
  EXPECT_EQ(buffer[5], 0);
  EXPECT_EQ(buffer[6], 0);
  EXPECT_EQ(buffer[7], 0);
}

// A source that will only take so many octets per call is handed the buffer a
// chunk at a time until it is full, which is what every provider behind the
// system source needs and what each of them used to write out for itself
TEST(random_bytes_fills_a_buffer_in_the_chunks_the_source_takes) {
  std::array<std::uint8_t, 10> buffer{};
  std::size_t calls{0};
  std::size_t widest{0};
  sourcemeta::core::random_bytes(
      buffer, sourcemeta::core::RandomSource{
                  [&calls, &widest](const std::span<std::uint8_t> chunk) {
                    calls += 1;
                    widest = std::max(widest, chunk.size());
                    std::ranges::fill(chunk, std::uint8_t{0x2a});
                    return true;
                  },
                  4});
  EXPECT_EQ(calls, std::size_t{3});
  EXPECT_EQ(widest, std::size_t{4});
  EXPECT_EQ(buffer[0], 0x2a);
  EXPECT_EQ(buffer[4], 0x2a);
  EXPECT_EQ(buffer[8], 0x2a);
  EXPECT_EQ(buffer[9], 0x2a);
}

// A draw that answers with a refusal is what the source turns into the raise,
// so the message belongs to the source rather than to the draw
TEST(random_bytes_raises_the_sources_message_where_a_draw_refuses) {
  std::array<std::uint8_t, 4> buffer{};
  bool raised{false};
  try {
    sourcemeta::core::random_bytes(
        buffer, sourcemeta::core::RandomSource{
                    [](const std::span<std::uint8_t>) { return false; },
                    std::numeric_limits<std::size_t>::max(),
                    "Could not draw from the source under test"});
  } catch (const sourcemeta::core::CryptoError &error) {
    raised = true;
    EXPECT_STREQ(error.what(), "Could not draw from the source under test");
  }

  EXPECT_TRUE(raised);
}

// The refusal is answered wherever in the filling it lands, so a source that
// takes the first chunk and then refuses leaves the buffer unfinished
TEST(random_bytes_raises_where_a_later_chunk_refuses) {
  std::array<std::uint8_t, 8> buffer{};
  std::size_t calls{0};
  bool raised{false};
  try {
    sourcemeta::core::random_bytes(
        buffer, sourcemeta::core::RandomSource{
                    [&calls](const std::span<std::uint8_t> chunk) {
                      calls += 1;
                      std::ranges::fill(chunk, std::uint8_t{0x2a});
                      return calls == 1;
                    },
                    4});
  } catch (const sourcemeta::core::CryptoError &) {
    raised = true;
  }

  EXPECT_TRUE(raised);
  EXPECT_EQ(calls, std::size_t{2});
  EXPECT_EQ(buffer[0], 0x2a);
}

// A draw that declares its buffer read-only could only answer that it filled
// bytes it had no way to touch, so it never reaches a source at all
static_assert(
    !std::is_constructible_v<sourcemeta::core::RandomSource,
                             bool (*)(std::span<const std::uint8_t>)>);

// A draw that deduces its buffer does fill it, so it is still accepted
static_assert(std::is_constructible_v<sourcemeta::core::RandomSource,
                                      decltype([](auto chunk) {
                                        std::ranges::fill(chunk,
                                                          std::uint8_t{0});
                                        return true;
                                      })>);

// A source that takes nothing per call would leave the filling loop sitting on
// a chunk that never advances, so it is refused where it is built
TEST(random_source_refuses_a_limit_of_no_octets) {
  bool raised{false};
  try {
    [[maybe_unused]] const sourcemeta::core::RandomSource source{
        [](const std::span<std::uint8_t>) { return true; }, 0};
  } catch (const sourcemeta::core::CryptoError &error) {
    raised = true;
    EXPECT_STREQ(error.what(),
                 "A random source must take at least one octet per call");
  }

  EXPECT_TRUE(raised);
}

// A limit of a single octet still fills, one octet per draw, which is the
// smallest limit a source can carry
TEST(random_bytes_fills_a_buffer_one_octet_at_a_time) {
  std::array<std::uint8_t, 3> buffer{};
  std::size_t calls{0};
  sourcemeta::core::random_bytes(
      buffer, sourcemeta::core::RandomSource{
                  [&calls](const std::span<std::uint8_t> chunk) {
                    calls += 1;
                    std::ranges::fill(chunk, std::uint8_t{0x2a});
                    return chunk.size() == 1;
                  },
                  1});
  EXPECT_EQ(calls, std::size_t{3});
  EXPECT_EQ(buffer[0], 0x2a);
  EXPECT_EQ(buffer[1], 0x2a);
  EXPECT_EQ(buffer[2], 0x2a);
}
