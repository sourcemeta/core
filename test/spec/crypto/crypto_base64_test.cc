#include <sourcemeta/core/crypto.h>
#include <sourcemeta/core/test.h>

#include <sstream> // std::ostringstream
#include <string>  // std::string

TEST(encode_rfc4648_empty) {
  EXPECT_EQ(sourcemeta::core::base64_encode(""), "");
}

TEST(encode_rfc4648_f) {
  EXPECT_EQ(sourcemeta::core::base64_encode("f"), "Zg==");
}

TEST(encode_rfc4648_fo) {
  EXPECT_EQ(sourcemeta::core::base64_encode("fo"), "Zm8=");
}

TEST(encode_rfc4648_foo) {
  EXPECT_EQ(sourcemeta::core::base64_encode("foo"), "Zm9v");
}

TEST(encode_rfc4648_foob) {
  EXPECT_EQ(sourcemeta::core::base64_encode("foob"), "Zm9vYg==");
}

TEST(encode_rfc4648_fooba) {
  EXPECT_EQ(sourcemeta::core::base64_encode("fooba"), "Zm9vYmE=");
}

TEST(encode_rfc4648_foobar) {
  EXPECT_EQ(sourcemeta::core::base64_encode("foobar"), "Zm9vYmFy");
}

TEST(encode_all_high_bytes) {
  EXPECT_EQ(sourcemeta::core::base64_encode("\xFF\xFF\xFF"), "////");
}

TEST(encode_single_high_byte) {
  EXPECT_EQ(sourcemeta::core::base64_encode("\xF8"), "+A==");
}

TEST(encode_embedded_nul_byte) {
  const std::string input("a\x00"
                          "b",
                          3);
  EXPECT_EQ(sourcemeta::core::base64_encode(input), "YQBi");
}

TEST(encode_stream_overload) {
  std::ostringstream output;
  sourcemeta::core::base64_encode("foobar", output);
  EXPECT_EQ(output.str(), "Zm9vYmFy");
}

TEST(encode_stream_overload_empty) {
  std::ostringstream output;
  sourcemeta::core::base64_encode("", output);
  EXPECT_EQ(output.str(), "");
}

TEST(decode_rfc4648_empty) {
  const auto result{sourcemeta::core::base64_decode("")};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), "");
}

TEST(decode_rfc4648_f) {
  const auto result{sourcemeta::core::base64_decode("Zg==")};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), "f");
}

TEST(decode_rfc4648_fo) {
  const auto result{sourcemeta::core::base64_decode("Zm8=")};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), "fo");
}

TEST(decode_rfc4648_foo) {
  const auto result{sourcemeta::core::base64_decode("Zm9v")};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), "foo");
}

TEST(decode_rfc4648_foob) {
  const auto result{sourcemeta::core::base64_decode("Zm9vYg==")};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), "foob");
}

TEST(decode_rfc4648_fooba) {
  const auto result{sourcemeta::core::base64_decode("Zm9vYmE=")};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), "fooba");
}

TEST(decode_rfc4648_foobar) {
  const auto result{sourcemeta::core::base64_decode("Zm9vYmFy")};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), "foobar");
}

TEST(decode_all_high_bytes) {
  const auto result{sourcemeta::core::base64_decode("////")};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), "\xFF\xFF\xFF");
}

TEST(decode_single_high_byte) {
  const auto result{sourcemeta::core::base64_decode("+A==")};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), "\xF8");
}

TEST(decode_nul_byte) {
  const auto result{sourcemeta::core::base64_decode("AA==")};
  EXPECT_TRUE(result.has_value());
  const std::string expected("\x00", 1);
  EXPECT_EQ(result.value(), expected);
}

TEST(decode_rejects_length_one) {
  EXPECT_FALSE(sourcemeta::core::base64_decode("Z").has_value());
}

TEST(decode_rejects_missing_padding) {
  EXPECT_FALSE(sourcemeta::core::base64_decode("Zg").has_value());
}

TEST(decode_rejects_partial_padding) {
  EXPECT_FALSE(sourcemeta::core::base64_decode("Zm8").has_value());
}

TEST(decode_rejects_invalid_character) {
  EXPECT_FALSE(sourcemeta::core::base64_decode("Zm!v").has_value());
}

TEST(decode_rejects_interior_space) {
  EXPECT_FALSE(sourcemeta::core::base64_decode("Zm 9").has_value());
}

TEST(decode_rejects_interior_newline) {
  EXPECT_FALSE(sourcemeta::core::base64_decode("Zm\n9").has_value());
}

TEST(decode_rejects_url_safe_minus) {
  EXPECT_FALSE(sourcemeta::core::base64_decode("-A==").has_value());
}

TEST(decode_rejects_url_safe_underscore) {
  EXPECT_FALSE(sourcemeta::core::base64_decode("_A==").has_value());
}

TEST(decode_rejects_padding_only) {
  EXPECT_FALSE(sourcemeta::core::base64_decode("====").has_value());
}

TEST(decode_rejects_interior_padding) {
  EXPECT_FALSE(sourcemeta::core::base64_decode("Z=g=").has_value());
}

TEST(decode_rejects_triple_padding) {
  EXPECT_FALSE(sourcemeta::core::base64_decode("Z===").has_value());
}

TEST(decode_rejects_padding_across_groups) {
  EXPECT_FALSE(sourcemeta::core::base64_decode("Zg==Zg==").has_value());
}

// RFC 4648 Section 3.5: "Implementations MAY chose to reject the encoding if
// the pad bits have not been set to zero". We reject so that every value has
// exactly one accepted encoding
// The characters a group is short of the four are looked up the same as the
// others, so one outside the alphabet is turned away wherever it falls
TEST(decode_rejects_invalid_character_in_a_two_character_group) {
  EXPECT_FALSE(sourcemeta::core::base64_decode("Z!==").has_value());
}

TEST(decode_rejects_invalid_character_in_a_three_character_group) {
  EXPECT_FALSE(sourcemeta::core::base64_decode("Zm!=").has_value());
}

TEST(decode_rejects_nonzero_pad_bits_two_characters) {
  EXPECT_FALSE(sourcemeta::core::base64_decode("Zh==").has_value());
}

TEST(decode_rejects_nonzero_pad_bits_three_characters) {
  EXPECT_FALSE(sourcemeta::core::base64_decode("Zm9=").has_value());
}

TEST(encode_secure_string_overload_appends) {
  sourcemeta::core::SecureString output{"prefix:"};
  sourcemeta::core::base64_encode("foobar", output);
  EXPECT_EQ(output, "prefix:Zm9vYmFy");
}

TEST(encode_secure_string_overload_pads) {
  sourcemeta::core::SecureString output;
  sourcemeta::core::base64_encode("foo", output);
  EXPECT_EQ(output, "Zm9v");
}

TEST(encode_secure_string_overload_single_padding) {
  sourcemeta::core::SecureString output;
  sourcemeta::core::base64_encode("fooba", output);
  EXPECT_EQ(output, "Zm9vYmE=");
}

TEST(encode_secure_string_overload_double_padding) {
  sourcemeta::core::SecureString output;
  sourcemeta::core::base64_encode("foob", output);
  EXPECT_EQ(output, "Zm9vYg==");
}

TEST(encode_secure_string_overload_empty) {
  sourcemeta::core::SecureString output;
  sourcemeta::core::base64_encode("", output);
  EXPECT_TRUE(output.empty());
}

TEST(decode_secure_string_overload_foobar) {
  sourcemeta::core::SecureString output;
  EXPECT_TRUE(sourcemeta::core::base64_decode("Zm9vYmFy", output));
  EXPECT_EQ(output, "foobar");
}

TEST(decode_secure_string_overload_appends) {
  sourcemeta::core::SecureString output{"x:"};
  EXPECT_TRUE(sourcemeta::core::base64_decode("Zm9v", output));
  EXPECT_EQ(output, "x:foo");
}

TEST(decode_secure_string_overload_rejects_invalid) {
  sourcemeta::core::SecureString output;
  EXPECT_FALSE(sourcemeta::core::base64_decode("Zm9vYmFy=", output));
}

// The group a decode ends on is read by the same code whichever output it
// writes into, so the refusals of a short group are named for this one too
TEST(decode_secure_string_overload_rejects_nonzero_pad_bits_two_characters) {
  sourcemeta::core::SecureString output;
  EXPECT_FALSE(sourcemeta::core::base64_decode("Zh==", output));
}

TEST(decode_secure_string_overload_rejects_nonzero_pad_bits_three_characters) {
  sourcemeta::core::SecureString output;
  EXPECT_FALSE(sourcemeta::core::base64_decode("Zm9=", output));
}

TEST(decode_secure_string_overload_rejects_an_invalid_two_character_group) {
  sourcemeta::core::SecureString output;
  EXPECT_FALSE(sourcemeta::core::base64_decode("Z!==", output));
}

TEST(decode_secure_string_overload_rejects_an_invalid_three_character_group) {
  sourcemeta::core::SecureString output;
  EXPECT_FALSE(sourcemeta::core::base64_decode("Zm!=", output));
}

TEST(decode_secure_string_overload_leaves_output_unchanged_on_failure) {
  // "Zm9v" decodes to "foo", then the invalid group fails, so the partial
  // decode is rolled back and the prior buffer contents survive
  sourcemeta::core::SecureString output{"prefix"};
  EXPECT_FALSE(sourcemeta::core::base64_decode("Zm9v!!!!", output));
  EXPECT_EQ(output, "prefix");
}

TEST(is_base64_accepts_rfc4648_empty) {
  EXPECT_TRUE(sourcemeta::core::is_base64(""));
}

TEST(is_base64_accepts_rfc4648_f) {
  EXPECT_TRUE(sourcemeta::core::is_base64("Zg=="));
}

TEST(is_base64_accepts_rfc4648_fo) {
  EXPECT_TRUE(sourcemeta::core::is_base64("Zm8="));
}

TEST(is_base64_accepts_rfc4648_foo) {
  EXPECT_TRUE(sourcemeta::core::is_base64("Zm9v"));
}

TEST(is_base64_accepts_rfc4648_foob) {
  EXPECT_TRUE(sourcemeta::core::is_base64("Zm9vYg=="));
}

TEST(is_base64_accepts_rfc4648_fooba) {
  EXPECT_TRUE(sourcemeta::core::is_base64("Zm9vYmE="));
}

TEST(is_base64_accepts_rfc4648_foobar) {
  EXPECT_TRUE(sourcemeta::core::is_base64("Zm9vYmFy"));
}

TEST(is_base64_accepts_all_high_bytes) {
  EXPECT_TRUE(sourcemeta::core::is_base64("////"));
}

TEST(is_base64_accepts_single_high_byte) {
  EXPECT_TRUE(sourcemeta::core::is_base64("+A=="));
}

TEST(is_base64_rejects_length_one) {
  EXPECT_FALSE(sourcemeta::core::is_base64("Z"));
}

TEST(is_base64_rejects_missing_padding) {
  EXPECT_FALSE(sourcemeta::core::is_base64("Zg"));
}

TEST(is_base64_rejects_partial_padding) {
  EXPECT_FALSE(sourcemeta::core::is_base64("Zm8"));
}

TEST(is_base64_rejects_invalid_character) {
  EXPECT_FALSE(sourcemeta::core::is_base64("Zm!v"));
}

TEST(is_base64_rejects_interior_space) {
  EXPECT_FALSE(sourcemeta::core::is_base64("Zm 9"));
}

TEST(is_base64_rejects_interior_newline) {
  EXPECT_FALSE(sourcemeta::core::is_base64("Zm\n9"));
}

TEST(is_base64_rejects_url_safe_minus) {
  EXPECT_FALSE(sourcemeta::core::is_base64("-A=="));
}

TEST(is_base64_rejects_url_safe_underscore) {
  EXPECT_FALSE(sourcemeta::core::is_base64("_A=="));
}

TEST(is_base64_rejects_padding_only) {
  EXPECT_FALSE(sourcemeta::core::is_base64("===="));
}

TEST(is_base64_rejects_interior_padding) {
  EXPECT_FALSE(sourcemeta::core::is_base64("Z=g="));
}

TEST(is_base64_rejects_triple_padding) {
  EXPECT_FALSE(sourcemeta::core::is_base64("Z==="));
}

TEST(is_base64_rejects_padding_across_groups) {
  EXPECT_FALSE(sourcemeta::core::is_base64("Zg==Zg=="));
}

TEST(is_base64_rejects_nonzero_pad_bits_two_characters) {
  EXPECT_FALSE(sourcemeta::core::is_base64("Zh=="));
}

TEST(is_base64_rejects_nonzero_pad_bits_three_characters) {
  EXPECT_FALSE(sourcemeta::core::is_base64("Zm9="));
}
