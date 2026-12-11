#include <sourcemeta/core/crypto.h>
#include <sourcemeta/core/test.h>
#include <sourcemeta/core/text.h>

#include <cstdint>     // std::uint32_t
#include <string>      // std::string
#include <string_view> // std::string_view

// The key material is binary, so it can only come from decoding at runtime
// NOLINTBEGIN(cert-err58-cpp,bugprone-throwing-static-initialization)
static const std::string KEK_128{
    sourcemeta::core::hex_to_bytes("000102030405060708090a0b0c0d0e0f").value()};

static const std::string KEK_192{
    sourcemeta::core::hex_to_bytes(
        "000102030405060708090a0b0c0d0e0f1011121314151617")
        .value()};

static const std::string KEK_256{
    sourcemeta::core::hex_to_bytes(
        "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f")
        .value()};

// A distinct 128-bit key-encryption key, to isolate key-material validation
// from the cipher selection that the key length drives
static const std::string OTHER_KEK_128{
    sourcemeta::core::hex_to_bytes("ffeeddccbbaa99887766554433221100").value()};

// The key being wrapped, a 128-bit content encryption key
static const std::string KEY{
    sourcemeta::core::hex_to_bytes("00112233445566778899aabbccddeeff").value()};

// NOLINTEND(cert-err58-cpp,bugprone-throwing-static-initialization)

TEST(aes_key_wrap_round_trips_with_a_128_bit_kek) {
  const auto wrapped{sourcemeta::core::aes_key_wrap(KEK_128, KEY)};
  EXPECT_TRUE(wrapped.has_value());
  const auto unwrapped{
      sourcemeta::core::aes_key_unwrap(KEK_128, wrapped.value())};
  EXPECT_TRUE(unwrapped.has_value());
  EXPECT_EQ(unwrapped.value(), KEY);
}

TEST(aes_key_wrap_round_trips_with_a_192_bit_kek) {
  const auto wrapped{sourcemeta::core::aes_key_wrap(KEK_192, KEY)};
  EXPECT_TRUE(wrapped.has_value());
  const auto unwrapped{
      sourcemeta::core::aes_key_unwrap(KEK_192, wrapped.value())};
  EXPECT_TRUE(unwrapped.has_value());
  EXPECT_EQ(unwrapped.value(), KEY);
}

TEST(aes_key_wrap_round_trips_with_a_256_bit_kek) {
  const auto wrapped{sourcemeta::core::aes_key_wrap(KEK_256, KEY)};
  EXPECT_TRUE(wrapped.has_value());
  const auto unwrapped{
      sourcemeta::core::aes_key_unwrap(KEK_256, wrapped.value())};
  EXPECT_TRUE(unwrapped.has_value());
  EXPECT_EQ(unwrapped.value(), KEY);
}

TEST(aes_key_wrap_output_is_eight_bytes_longer) {
  const auto wrapped{sourcemeta::core::aes_key_wrap(KEK_128, KEY)};
  EXPECT_TRUE(wrapped.has_value());
  EXPECT_EQ(wrapped.value().size(), KEY.size() + 8);
}

TEST(aes_key_wrap_round_trips_a_longer_key) {
  const std::string key(32, 'k');
  const auto wrapped{sourcemeta::core::aes_key_wrap(KEK_256, key)};
  EXPECT_TRUE(wrapped.has_value());
  const auto unwrapped{
      sourcemeta::core::aes_key_unwrap(KEK_256, wrapped.value())};
  EXPECT_TRUE(unwrapped.has_value());
  EXPECT_EQ(unwrapped.value(), key);
}

TEST(aes_key_wrap_is_deterministic) {
  const auto first{sourcemeta::core::aes_key_wrap(KEK_128, KEY)};
  const auto second{sourcemeta::core::aes_key_wrap(KEK_128, KEY)};
  EXPECT_TRUE(first.has_value());
  EXPECT_TRUE(second.has_value());
  EXPECT_EQ(first.value(), second.value());
}

TEST(aes_key_unwrap_rejects_a_tampered_wrapping) {
  auto wrapped{sourcemeta::core::aes_key_wrap(KEK_128, KEY).value()};
  wrapped.front() = static_cast<char>(wrapped.front() ^ 0x01);
  EXPECT_FALSE(sourcemeta::core::aes_key_unwrap(KEK_128, wrapped).has_value());
}

TEST(aes_key_unwrap_rejects_a_different_key) {
  const auto wrapped{sourcemeta::core::aes_key_wrap(KEK_128, KEY)};
  EXPECT_FALSE(sourcemeta::core::aes_key_unwrap(OTHER_KEK_128, wrapped.value())
                   .has_value());
}

TEST(aes_key_wrap_rejects_a_wrong_size_key_encryption_key) {
  EXPECT_FALSE(
      sourcemeta::core::aes_key_wrap(std::string(20, '\x00'), KEY).has_value());
}

TEST(aes_key_wrap_rejects_a_key_below_the_minimum) {
  EXPECT_FALSE(sourcemeta::core::aes_key_wrap(KEK_128, std::string(8, '\x00'))
                   .has_value());
}

TEST(aes_key_wrap_rejects_a_non_block_key) {
  EXPECT_FALSE(sourcemeta::core::aes_key_wrap(KEK_128, std::string(20, '\x00'))
                   .has_value());
}

TEST(aes_key_unwrap_rejects_a_short_input) {
  EXPECT_FALSE(
      sourcemeta::core::aes_key_unwrap(KEK_128, std::string(16, '\x00'))
          .has_value());
}

TEST(aes_key_unwrap_rejects_a_non_block_input) {
  EXPECT_FALSE(
      sourcemeta::core::aes_key_unwrap(KEK_128, std::string(28, '\x00'))
          .has_value());
}

// RFC 3394 Section 2 admits a key encryption key of sixteen, twenty four or
// thirty two bytes, so unwrapping with any other size is refused
TEST(unwrap_with_a_key_encryption_key_of_the_wrong_size) {
  const auto wrapped{
      sourcemeta::core::aes_key_wrap(KEK_128, std::string(16, '\x00'))};
  EXPECT_TRUE(wrapped.has_value());
  EXPECT_FALSE(
      sourcemeta::core::aes_key_unwrap(std::string(7, '\x00'), wrapped.value())
          .has_value());
}

// The ceiling the providers impose is published, and the bound beside it can
// only be tightened. The wrap counts the semiblock it prepends against it,
// since that is the length a provider is handed
TEST(aes_key_wrap_refuses_a_key_past_a_tightened_bound) {
  EXPECT_FALSE(sourcemeta::core::aes_key_wrap(KEK_128, KEY, std::uint32_t{16})
                   .has_value());
}

TEST(aes_key_wrap_accepts_a_key_within_a_tightened_bound) {
  EXPECT_TRUE(sourcemeta::core::aes_key_wrap(KEK_128, KEY, std::uint32_t{32})
                  .has_value());
}

TEST(aes_key_unwrap_refuses_a_wrapped_key_past_a_tightened_bound) {
  const auto wrapped{sourcemeta::core::aes_key_wrap(KEK_128, KEY)};
  EXPECT_TRUE(wrapped.has_value());
  EXPECT_FALSE(sourcemeta::core::aes_key_unwrap(KEK_128, wrapped.value(),
                                                std::uint32_t{16})
                   .has_value());
}

// The smallest wrap hands a provider three semiblocks, so a bound below that
// admits no key at all
TEST(aes_key_wrap_refuses_every_key_under_a_bound_below_three_semiblocks) {
  EXPECT_FALSE(sourcemeta::core::aes_key_wrap(KEK_128, KEY, std::uint32_t{23})
                   .has_value());
}

TEST(aes_key_wrap_accepts_the_smallest_key_at_three_semiblocks) {
  EXPECT_TRUE(sourcemeta::core::aes_key_wrap(KEK_128, std::string(16, '\x2a'),
                                             std::uint32_t{24})
                  .has_value());
}

// The wrap hands a provider a semiblock more than the key, so a key that fits
// the bound on its own is still refused when its wrapped form would not
TEST(aes_key_wrap_refuses_a_key_whose_wrapped_form_passes_the_bound) {
  EXPECT_FALSE(sourcemeta::core::aes_key_wrap(KEK_128, std::string(24, '\x2a'),
                                              std::uint32_t{24})
                   .has_value());
}
