#include <sourcemeta/core/crypto.h>
#include <sourcemeta/core/test.h>
#include <sourcemeta/core/text.h>

#include <cstdint>     // std::uint32_t, std::uint8_t
#include <span>        // std::span
#include <string>      // std::string
#include <string_view> // std::string_view

// The key material is binary, so it can only come from decoding at runtime
// NOLINTBEGIN(cert-err58-cpp,bugprone-throwing-static-initialization)
static const std::string KEY{
    sourcemeta::core::hex_to_bytes(
        "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f")
        .value()};

static const std::string KEY_128{
    sourcemeta::core::hex_to_bytes("000102030405060708090a0b0c0d0e0f").value()};

static const std::string KEY_192{
    sourcemeta::core::hex_to_bytes(
        "000102030405060708090a0b0c0d0e0f1011121314151617")
        .value()};

static const std::string INITIALIZATION_VECTOR{
    sourcemeta::core::hex_to_bytes("101112131415161718191a1b").value()};
// NOLINTEND(cert-err58-cpp,bugprone-throwing-static-initialization)

static constexpr std::string_view ASSOCIATED_DATA{"protected-header"};

static constexpr std::string::size_type TAG_SIZE{16};

TEST(aes_256_gcm_round_trips) {
  const std::string_view plaintext{"a secret session cookie payload"};
  const auto sealed{sourcemeta::core::aes_256_gcm_seal(
      KEY, plaintext, sourcemeta::core::system_random_source())};
  EXPECT_TRUE(sealed.has_value());
  const auto opened{sourcemeta::core::aes_256_gcm_unseal(KEY, sealed.value())};
  EXPECT_TRUE(opened.has_value());
  EXPECT_EQ(opened.value(), plaintext);
}

TEST(aes_256_gcm_round_trips_empty_plaintext) {
  const auto sealed{sourcemeta::core::aes_256_gcm_seal(
      KEY, "", sourcemeta::core::system_random_source())};
  EXPECT_TRUE(sealed.has_value());
  const auto opened{sourcemeta::core::aes_256_gcm_unseal(KEY, sealed.value())};
  EXPECT_TRUE(opened.has_value());
  EXPECT_EQ(opened.value(), "");
}

TEST(aes_256_gcm_round_trips_across_block_boundaries) {
  const std::string plaintext(100, 'z');
  const auto sealed{sourcemeta::core::aes_256_gcm_seal(
      KEY, plaintext, sourcemeta::core::system_random_source())};
  EXPECT_TRUE(sealed.has_value());
  const auto opened{sourcemeta::core::aes_256_gcm_unseal(KEY, sealed.value())};
  EXPECT_TRUE(opened.has_value());
  EXPECT_EQ(opened.value(), plaintext);
}

TEST(aes_256_gcm_uses_a_fresh_nonce_per_seal) {
  // The random nonce makes two seals of the same plaintext differ
  const auto first{sourcemeta::core::aes_256_gcm_seal(
      KEY, "identical", sourcemeta::core::system_random_source())};
  const auto second{sourcemeta::core::aes_256_gcm_seal(
      KEY, "identical", sourcemeta::core::system_random_source())};
  EXPECT_TRUE(first.has_value());
  EXPECT_TRUE(second.has_value());
  EXPECT_NE(first.value(), second.value());
}

TEST(aes_256_gcm_unseal_rejects_a_tampered_tag) {
  auto sealed{sourcemeta::core::aes_256_gcm_seal(
                  KEY, "hello", sourcemeta::core::system_random_source())
                  .value()};
  sealed.back() = static_cast<char>(sealed.back() ^ 0x01);
  EXPECT_FALSE(sourcemeta::core::aes_256_gcm_unseal(KEY, sealed).has_value());
}

TEST(aes_256_gcm_unseal_rejects_a_tampered_ciphertext) {
  auto sealed{sourcemeta::core::aes_256_gcm_seal(
                  KEY, "a longer payload here",
                  sourcemeta::core::system_random_source())
                  .value()};
  // The first ciphertext byte follows the twelve byte nonce
  sealed[12] = static_cast<char>(sealed[12] ^ 0x01);
  EXPECT_FALSE(sourcemeta::core::aes_256_gcm_unseal(KEY, sealed).has_value());
}

TEST(aes_256_gcm_unseal_rejects_a_different_key) {
  const auto sealed{sourcemeta::core::aes_256_gcm_seal(
                        KEY, "hello", sourcemeta::core::system_random_source())
                        .value()};
  const auto other{sourcemeta::core::hex_to_bytes(
      "ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff")};
  EXPECT_FALSE(
      sourcemeta::core::aes_256_gcm_unseal(other.value(), sealed).has_value());
}

TEST(aes_256_gcm_unseal_rejects_a_wrong_size_key) {
  const auto sealed{sourcemeta::core::aes_256_gcm_seal(
                        KEY, "hello", sourcemeta::core::system_random_source())
                        .value()};
  EXPECT_FALSE(
      sourcemeta::core::aes_256_gcm_unseal(std::string(31, '\x00'), sealed)
          .has_value());
}

TEST(aes_256_gcm_seal_rejects_a_wrong_size_key) {
  EXPECT_FALSE(sourcemeta::core::aes_256_gcm_seal(
                   std::string(31, '\x00'), "x",
                   sourcemeta::core::system_random_source())
                   .has_value());
}

TEST(aes_256_gcm_unseal_rejects_a_short_input) {
  EXPECT_FALSE(
      sourcemeta::core::aes_256_gcm_unseal(KEY, "too short").has_value());
}

TEST(aes_gcm_round_trips_with_a_128_bit_key) {
  const std::string_view plaintext{"a secret session cookie payload"};
  const auto result{sourcemeta::core::aes_gcm_encrypt(
      KEY_128, INITIALIZATION_VECTOR, ASSOCIATED_DATA, plaintext)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value().ciphertext().size(), plaintext.size());
  EXPECT_EQ(result.value().tag().size(), TAG_SIZE);
  const auto opened{sourcemeta::core::aes_gcm_decrypt(
      KEY_128, INITIALIZATION_VECTOR, ASSOCIATED_DATA,
      result.value().ciphertext(), result.value().tag())};
  EXPECT_TRUE(opened.has_value());
  EXPECT_EQ(opened.value(), plaintext);
}

TEST(aes_gcm_round_trips_with_a_192_bit_key) {
  const std::string_view plaintext{"a secret session cookie payload"};
  const auto result{sourcemeta::core::aes_gcm_encrypt(
      KEY_192, INITIALIZATION_VECTOR, ASSOCIATED_DATA, plaintext)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value().ciphertext().size(), plaintext.size());
  EXPECT_EQ(result.value().tag().size(), TAG_SIZE);
  const auto opened{sourcemeta::core::aes_gcm_decrypt(
      KEY_192, INITIALIZATION_VECTOR, ASSOCIATED_DATA,
      result.value().ciphertext(), result.value().tag())};
  EXPECT_TRUE(opened.has_value());
  EXPECT_EQ(opened.value(), plaintext);
}

TEST(aes_gcm_round_trips_with_a_256_bit_key) {
  const std::string_view plaintext{"a secret session cookie payload"};
  const auto result{sourcemeta::core::aes_gcm_encrypt(
      KEY, INITIALIZATION_VECTOR, ASSOCIATED_DATA, plaintext)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value().ciphertext().size(), plaintext.size());
  EXPECT_EQ(result.value().tag().size(), TAG_SIZE);
  const auto opened{sourcemeta::core::aes_gcm_decrypt(
      KEY, INITIALIZATION_VECTOR, ASSOCIATED_DATA, result.value().ciphertext(),
      result.value().tag())};
  EXPECT_TRUE(opened.has_value());
  EXPECT_EQ(opened.value(), plaintext);
}

TEST(aes_gcm_round_trips_across_block_boundaries) {
  const std::string plaintext(100, 'z');
  const auto result{sourcemeta::core::aes_gcm_encrypt(
      KEY, INITIALIZATION_VECTOR, ASSOCIATED_DATA, plaintext)};
  EXPECT_TRUE(result.has_value());
  const auto opened{sourcemeta::core::aes_gcm_decrypt(
      KEY, INITIALIZATION_VECTOR, ASSOCIATED_DATA, result.value().ciphertext(),
      result.value().tag())};
  EXPECT_TRUE(opened.has_value());
  EXPECT_EQ(opened.value(), plaintext);
}

TEST(aes_gcm_round_trips_an_empty_plaintext) {
  const auto result{sourcemeta::core::aes_gcm_encrypt(
      KEY, INITIALIZATION_VECTOR, ASSOCIATED_DATA, "")};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value().ciphertext().size(), std::string::size_type{0});
  EXPECT_EQ(result.value().tag().size(), TAG_SIZE);
  const auto opened{sourcemeta::core::aes_gcm_decrypt(
      KEY, INITIALIZATION_VECTOR, ASSOCIATED_DATA, result.value().ciphertext(),
      result.value().tag())};
  EXPECT_TRUE(opened.has_value());
  EXPECT_EQ(opened.value(), "");
}

TEST(aes_gcm_round_trips_empty_associated_data) {
  const std::string_view plaintext{"payload without associated data"};
  const auto result{sourcemeta::core::aes_gcm_encrypt(
      KEY, INITIALIZATION_VECTOR, "", plaintext)};
  EXPECT_TRUE(result.has_value());
  const auto opened{sourcemeta::core::aes_gcm_decrypt(
      KEY, INITIALIZATION_VECTOR, "", result.value().ciphertext(),
      result.value().tag())};
  EXPECT_TRUE(opened.has_value());
  EXPECT_EQ(opened.value(), plaintext);
}

TEST(aes_gcm_encrypt_is_deterministic_for_the_same_inputs) {
  // Unlike the self-sealing helper, this primitive takes the initialization
  // vector from the caller, so the same inputs produce the same output
  const auto first{sourcemeta::core::aes_gcm_encrypt(
      KEY, INITIALIZATION_VECTOR, ASSOCIATED_DATA, "identical")};
  const auto second{sourcemeta::core::aes_gcm_encrypt(
      KEY, INITIALIZATION_VECTOR, ASSOCIATED_DATA, "identical")};
  EXPECT_TRUE(first.has_value());
  EXPECT_TRUE(second.has_value());
  EXPECT_EQ(first.value().ciphertext(), second.value().ciphertext());
  EXPECT_EQ(first.value().tag(), second.value().tag());
}

TEST(aes_gcm_decrypt_rejects_different_associated_data) {
  const auto result{sourcemeta::core::aes_gcm_encrypt(
      KEY, INITIALIZATION_VECTOR, ASSOCIATED_DATA, "hello")};
  const auto opened{sourcemeta::core::aes_gcm_decrypt(
      KEY, INITIALIZATION_VECTOR, "different-header",
      result.value().ciphertext(), result.value().tag())};
  EXPECT_FALSE(opened.has_value());
}

TEST(aes_gcm_decrypt_rejects_a_tampered_tag) {
  auto result{sourcemeta::core::aes_gcm_encrypt(KEY, INITIALIZATION_VECTOR,
                                                ASSOCIATED_DATA, "hello")
                  .value()};
  // The tag is the final sixteen bytes of the buffer
  result.data.back() = static_cast<char>(result.data.back() ^ 0x01);
  EXPECT_FALSE(sourcemeta::core::aes_gcm_decrypt(
                   KEY, INITIALIZATION_VECTOR, ASSOCIATED_DATA,
                   result.ciphertext(), result.tag())
                   .has_value());
}

TEST(aes_gcm_decrypt_rejects_a_tampered_ciphertext) {
  auto result{sourcemeta::core::aes_gcm_encrypt(KEY, INITIALIZATION_VECTOR,
                                                ASSOCIATED_DATA,
                                                "a longer payload here")
                  .value()};
  // The first byte of the buffer is the first ciphertext byte
  result.data[0] = static_cast<char>(result.data[0] ^ 0x01);
  EXPECT_FALSE(sourcemeta::core::aes_gcm_decrypt(
                   KEY, INITIALIZATION_VECTOR, ASSOCIATED_DATA,
                   result.ciphertext(), result.tag())
                   .has_value());
}

TEST(aes_gcm_decrypt_rejects_a_different_key) {
  const auto result{sourcemeta::core::aes_gcm_encrypt(
      KEY, INITIALIZATION_VECTOR, ASSOCIATED_DATA, "hello")};
  EXPECT_FALSE(sourcemeta::core::aes_gcm_decrypt(
                   KEY_128, INITIALIZATION_VECTOR, ASSOCIATED_DATA,
                   result.value().ciphertext(), result.value().tag())
                   .has_value());
}

TEST(aes_gcm_encrypt_rejects_a_wrong_size_key) {
  EXPECT_FALSE(sourcemeta::core::aes_gcm_encrypt(std::string(20, '\x00'),
                                                 INITIALIZATION_VECTOR, "", "x")
                   .has_value());
}

TEST(aes_gcm_encrypt_rejects_a_wrong_size_iv) {
  EXPECT_FALSE(
      sourcemeta::core::aes_gcm_encrypt(KEY, std::string(16, '\x00'), "", "x")
          .has_value());
}

TEST(aes_gcm_decrypt_rejects_a_wrong_size_tag) {
  const auto result{sourcemeta::core::aes_gcm_encrypt(
      KEY, INITIALIZATION_VECTOR, "", "hello")};
  EXPECT_FALSE(sourcemeta::core::aes_gcm_decrypt(KEY, INITIALIZATION_VECTOR, "",
                                                 result.value().ciphertext(),
                                                 std::string(15, '\x00'))
                   .has_value());
}

TEST(aes_gcm_decrypt_rejects_a_wrong_size_key) {
  const auto result{sourcemeta::core::aes_gcm_encrypt(
      KEY, INITIALIZATION_VECTOR, "", "hello")};
  EXPECT_FALSE(sourcemeta::core::aes_gcm_decrypt(
                   std::string(20, '\x00'), INITIALIZATION_VECTOR, "",
                   result.value().ciphertext(), result.value().tag())
                   .has_value());
}

TEST(aes_gcm_decrypt_rejects_a_wrong_size_iv) {
  const auto result{sourcemeta::core::aes_gcm_encrypt(
      KEY, INITIALIZATION_VECTOR, "", "hello")};
  EXPECT_FALSE(sourcemeta::core::aes_gcm_decrypt(
                   KEY, std::string(16, '\x00'), "",
                   result.value().ciphertext(), result.value().tag())
                   .has_value());
}

// NIST SP 800-38D Section 6.2 advances the counter block once per sixteen byte
// block, so a payload past two hundred and fifty six blocks carries its least
// significant byte. Both directions share the counter, so this holds that a
// payload that long survives rather than that the carry is right, which would
// need a known answer vector at a length no published set reaches
TEST(aes_256_gcm_round_trips_past_a_counter_byte_carry) {
  const std::string plaintext(4160, 'x');
  const auto sealed{sourcemeta::core::aes_256_gcm_seal(
      KEY, plaintext, sourcemeta::core::system_random_source())};
  EXPECT_TRUE(sealed.has_value());
  const auto opened{sourcemeta::core::aes_256_gcm_unseal(KEY, sealed.value())};
  EXPECT_TRUE(opened.has_value());
  EXPECT_EQ(opened.value(), plaintext);
}

// The ceiling the providers impose is published, and the bound beside it can
// only be tightened, so a caller working on input it does not trust can turn
// away a plaintext or an associated data longer than it is willing to process
TEST(aes_gcm_encrypt_refuses_a_plaintext_past_a_tightened_bound) {
  EXPECT_FALSE(sourcemeta::core::aes_gcm_encrypt(KEY, INITIALIZATION_VECTOR, "",
                                                 "hello", std::uint32_t{4})
                   .has_value());
}

TEST(aes_gcm_encrypt_refuses_associated_data_past_a_tightened_bound) {
  EXPECT_FALSE(sourcemeta::core::aes_gcm_encrypt(KEY, INITIALIZATION_VECTOR,
                                                 "hello", "", std::uint32_t{4})
                   .has_value());
}

TEST(aes_gcm_encrypt_accepts_an_input_within_a_tightened_bound) {
  EXPECT_TRUE(sourcemeta::core::aes_gcm_encrypt(KEY, INITIALIZATION_VECTOR, "",
                                                "hello", std::uint32_t{5})
                  .has_value());
}

TEST(aes_gcm_decrypt_refuses_a_ciphertext_past_a_tightened_bound) {
  const auto result{sourcemeta::core::aes_gcm_encrypt(
      KEY, INITIALIZATION_VECTOR, "", "hello")};
  EXPECT_TRUE(result.has_value());
  EXPECT_FALSE(sourcemeta::core::aes_gcm_decrypt(
                   KEY, INITIALIZATION_VECTOR, "", result.value().ciphertext(),
                   result.value().tag(), std::uint32_t{4})
                   .has_value());
}

// A two octet plaintext leaves a ciphertext within the bound, so the associated
// data is the only thing past it
TEST(aes_gcm_decrypt_refuses_associated_data_past_a_tightened_bound) {
  const auto result{sourcemeta::core::aes_gcm_encrypt(
      KEY, INITIALIZATION_VECTOR, "hello", "hi")};
  EXPECT_TRUE(result.has_value());
  EXPECT_FALSE(
      sourcemeta::core::aes_gcm_decrypt(KEY, INITIALIZATION_VECTOR, "hello",
                                        result.value().ciphertext(),
                                        result.value().tag(), std::uint32_t{4})
          .has_value());
}

// The self-contained pair answers to the same ceiling as the primitives it is
// built on, and a caller sealing input it does not trust can tighten it there
// rather than reaching for the primitive
TEST(aes_256_gcm_seal_refuses_a_plaintext_past_a_tightened_bound) {
  EXPECT_FALSE(sourcemeta::core::aes_256_gcm_seal(
                   KEY, "hello", sourcemeta::core::system_random_source(),
                   std::uint32_t{4})
                   .has_value());
}

TEST(aes_256_gcm_unseal_refuses_a_message_past_a_tightened_bound) {
  const auto sealed{sourcemeta::core::aes_256_gcm_seal(
      KEY, "hello", sourcemeta::core::system_random_source())};
  EXPECT_TRUE(sealed.has_value());
  EXPECT_FALSE(sourcemeta::core::aes_256_gcm_unseal(KEY, sealed.value(),
                                                    std::uint32_t{4})
                   .has_value());
}

TEST(aes_256_gcm_seal_round_trips_within_a_tightened_bound) {
  const auto sealed{sourcemeta::core::aes_256_gcm_seal(
      KEY, "hello", sourcemeta::core::system_random_source(),
      std::uint32_t{32})};
  EXPECT_TRUE(sealed.has_value());
  const auto opened{sourcemeta::core::aes_256_gcm_unseal(KEY, sealed.value(),
                                                         std::uint32_t{32})};
  EXPECT_TRUE(opened.has_value());
  EXPECT_EQ(opened.value(), "hello");
}

// The nonce is drawn before any backend is reached, so a source that refuses
// leaves no value on every build rather than a message sealed under a nonce
// the caller never vouched for
TEST(aes_256_gcm_seal_reports_a_source_that_refuses_the_nonce) {
  EXPECT_FALSE(sourcemeta::core::aes_256_gcm_seal(
                   KEY, "hello",
                   sourcemeta::core::RandomSource{
                       [](const std::span<std::uint8_t>) { return false; }})
                   .has_value());
}
