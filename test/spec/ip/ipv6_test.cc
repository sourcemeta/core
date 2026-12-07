#include <sourcemeta/core/ip.h>
#include <sourcemeta/core/test.h>

TEST(valid_unspecified) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::"));
}

TEST(valid_loopback) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::1"));
}

TEST(valid_documentation_prefix) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("2001:db8::1"));
}

TEST(valid_full_form_leading_zeros) {
  EXPECT_TRUE(
      sourcemeta::core::is_ipv6("2001:0db8:0000:0000:0000:0000:0000:0001"));
}

TEST(valid_mixed_elision) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("2001:db8:85a3::8a2e:370:7334"));
}

TEST(valid_link_local) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("fe80::1"));
}

TEST(valid_multicast) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("ff02::1"));
}

TEST(valid_ipv4_mapped) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::ffff:192.168.1.1"));
}

TEST(valid_ipv4_mapped_with_group) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::ffff:0:192.168.1.1"));
}

TEST(valid_ipv4_mixed_with_compression) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("2001:db8::192.168.1.1"));
}

TEST(valid_all_zeros_explicit) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("0:0:0:0:0:0:0:0"));
}

TEST(valid_loopback_explicit) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("0:0:0:0:0:0:0:1"));
}

TEST(valid_uppercase) {
  EXPECT_TRUE(
      sourcemeta::core::is_ipv6("ABCD:EF01:2345:6789:ABCD:EF01:2345:6789"));
}

TEST(valid_lowercase) {
  EXPECT_TRUE(
      sourcemeta::core::is_ipv6("abcd:ef01:2345:6789:abcd:ef01:2345:6789"));
}

TEST(valid_mixed_case) {
  EXPECT_TRUE(
      sourcemeta::core::is_ipv6("AbCd:eF01:2345:6789:aBcD:Ef01:2345:6789"));
}

TEST(valid_all_single_digit_groups) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2:3:4:5:6:7:8"));
}

TEST(valid_elide_first_group) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::2:3:4:5:6:7:8"));
}

TEST(valid_elide_second_group) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1::3:4:5:6:7:8"));
}

TEST(valid_elide_third_group) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2::4:5:6:7:8"));
}

TEST(valid_elide_fourth_group) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2:3::5:6:7:8"));
}

TEST(valid_elide_fifth_group) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2:3:4::6:7:8"));
}

TEST(valid_elide_sixth_group) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2:3:4:5::7:8"));
}

TEST(valid_elide_seventh_group) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2:3:4:5:6::8"));
}

TEST(valid_elide_last_group) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2:3:4:5:6:7::"));
}

TEST(valid_elide_last_seven) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1::"));
}

TEST(valid_elide_first_seven) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::8"));
}

TEST(valid_ipv4_suffix_no_compression) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2:3:4:5:6:1.2.3.4"));
}

TEST(valid_ipv4_suffix_all_elided) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::1.2.3.4"));
}

TEST(valid_ipv4_suffix_ffff) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::ffff:1.2.3.4"));
}

TEST(valid_ipv4_suffix_with_one_group_and_compression) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1::1.2.3.4"));
}

TEST(valid_ipv4_suffix_with_four_groups_and_compression) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2:3:4::1.2.3.4"));
}

TEST(valid_all_max) {
  EXPECT_TRUE(
      sourcemeta::core::is_ipv6("FFFF:FFFF:FFFF:FFFF:FFFF:FFFF:FFFF:FFFF"));
}

TEST(valid_all_zeros_leading_zeros) {
  EXPECT_TRUE(
      sourcemeta::core::is_ipv6("0000:0000:0000:0000:0000:0000:0000:0000"));
}

TEST(valid_ipv4_suffix_max) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2:3:4:5:6:255.255.255.255"));
}

TEST(valid_ipv4_suffix_zeros) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2:3:4:5:6:0.0.0.0"));
}

TEST(valid_elide_multiple_middle) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2::7:8"));
}

TEST(valid_elide_six_groups) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1::8"));
}

TEST(valid_rfc2732_full) {
  EXPECT_TRUE(
      sourcemeta::core::is_ipv6("FEDC:BA98:7654:3210:FEDC:BA98:7654:3210"));
}

TEST(valid_rfc2732_with_zeros) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1080:0:0:0:8:800:200C:417A"));
}

TEST(valid_rfc2732_compressed) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("3ffe:2a00:100:7031::1"));
}

TEST(valid_ipv4_compatible_deprecated) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::192.9.5.5"));
}

TEST(valid_ipv4_mapped_uppercase_ffff) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::FFFF:129.144.52.38"));
}

TEST(valid_two_groups_with_compression) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("2010:836B:4179::836B:4179"));
}

TEST(valid_ipv4_suffix_two_groups_compressed) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2::5:6:1.2.3.4"));
}

TEST(valid_ipv4_suffix_three_groups_compressed) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1::4:5:6:1.2.3.4"));
}

TEST(invalid_empty) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6(""));
}

TEST(invalid_nine_groups) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1:2:3:4:5:6:7:8:9"));
}

TEST(invalid_double_compression) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1::2::3"));
}

TEST(invalid_seven_groups_no_compression) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1:2:3:4:5:6:7"));
}

TEST(invalid_non_hex_character) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("::gggg"));
}

TEST(invalid_five_hex_digits) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1:2:3:4:5:6:7:00001"));
}

TEST(invalid_leading_single_colon) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6(":1:2:3:4:5:6:7:8"));
}

TEST(invalid_trailing_single_colon) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1:2:3:4:5:6:7:8:"));
}

TEST(invalid_triple_colon_start) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6(":::1"));
}

TEST(invalid_triple_colon_middle) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1:::2"));
}

TEST(invalid_plain_ipv4) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("192.168.1.1"));
}

TEST(invalid_brackets_included) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("[2001:db8::1]"));
}

TEST(invalid_zone_id) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("2001:db8::1%eth0"));
}

TEST(invalid_too_many_groups_with_ipv4) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1:2:3:4:5:6:7:8:1.2.3.4"));
}

TEST(invalid_eight_groups_with_ipv4) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1:2:3:4:5:6:7:1.2.3.4"));
}

TEST(invalid_ipv4_octet_overflow_in_mixed) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("::1.2.3.256"));
}

TEST(invalid_incomplete_ipv4_in_mixed) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("::1.2.3"));
}

TEST(invalid_five_groups_before_ipv4) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1:2:3:4:5:1.2.3.4"));
}

TEST(invalid_words) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("hello"));
}

TEST(invalid_single_colon) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6(":"));
}

TEST(invalid_trailing_colon_not_double) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1:2:3:4:5:6:7:"));
}

TEST(invalid_leading_colon_not_double) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6(":1:2:3:4:5:6:7"));
}

TEST(invalid_ipv4_leading_zero_in_mixed) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1:2:3:4:5:6:1.2.3.04"));
}

TEST(invalid_space_in_address) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("2001:db8:: 1"));
}

TEST(invalid_empty_group) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1:2:3::5:6:7:8:9"));
}

TEST(invalid_too_many_with_compression) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1:2:3:4:5:6:7::8:9"));
}

TEST(invalid_ipv4_five_octets_in_mixed) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("::1.2.3.4.5"));
}

TEST(invalid_hex_in_ipv4_suffix) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("::ffff:0x1.0x2.0x3.0x4"));
}

TEST(invalid_ipv4_negative_in_mixed) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("::ffff:-1.2.3.4"));
}

TEST(invalid_slash_notation) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("2001:db8::1/64"));
}

TEST(invalid_six_groups_no_compression) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1:2:3:4:5:6"));
}

TEST(invalid_five_groups_no_compression) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1:2:3:4:5"));
}

TEST(invalid_eight_groups_after_compression) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("::1:2:3:4:5:6:7:8"));
}

TEST(invalid_seven_before_one_after_compression) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1:2:3:4:5:6:7::8"));
}

TEST(invalid_one_before_seven_after_compression) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1::2:3:4:5:6:7:8"));
}

TEST(invalid_six_hex_plus_ipv4_after_compression) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("::1:2:3:4:5:6:1.2.3.4"));
}

TEST(invalid_six_hex_before_compression_plus_ipv4) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1:2:3:4:5:6::1.2.3.4"));
}

TEST(invalid_five_before_one_after_compression_plus_ipv4) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1:2:3:4:5::6:1.2.3.4"));
}

TEST(invalid_trailing_content_after_ipv4_suffix) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("::1.2.3.4:0"));
}

TEST(valid_five_hex_after_compression_plus_ipv4) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::2:3:4:5:6:1.2.3.4"));
}

TEST(valid_five_hex_before_compression_plus_ipv4) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2:3:4:5::1.2.3.4"));
}

TEST(valid_all_zero_hex_plus_ipv4_no_compression) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("0:0:0:0:0:0:1.2.3.4"));
}

TEST(valid_all_zero_ipv4_with_compression) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::0.0.0.0"));
}

TEST(valid_all_max_ipv4_with_compression) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::255.255.255.255"));
}

TEST(valid_single_alpha_hex_groups) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("a:b:c:d:e:f:0:1"));
}

TEST(valid_two_digit_hex_groups_with_leading_zeros) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("01:02:03:04:05:06:07:08"));
}

TEST(valid_three_digit_hex_groups_with_leading_zeros) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("001:002:003:004:005:006:007:008"));
}

TEST(rejects_trailing_bracket) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1::]"));
}

TEST(rejects_leading_single_colon_with_double) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6(":1::2"));
}

TEST(rejects_trailing_single_colon_with_double) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1::2:"));
}

TEST(valid_no_groups_before_elision_six_groups_after) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::1:2:3:4:5:6"));
}

TEST(valid_no_groups_before_elision_five_groups_after_with_ipv4) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::1:2:3:4:1.2.3.4"));
}

TEST(valid_one_group_before_elision_five_groups_after_with_ipv4) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1::2:3:4:5:1.2.3.4"));
}

TEST(valid_no_groups_before_elision_five_groups_after) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::1:2:3:4:5"));
}

TEST(valid_no_groups_before_elision_four_groups_after_with_ipv4) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::1:2:3:1.2.3.4"));
}

TEST(valid_one_group_before_elision_five_groups_after) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1::2:3:4:5:6"));
}

TEST(valid_two_groups_before_elision_four_groups_after_with_ipv4) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2::3:4:5:1.2.3.4"));
}

TEST(valid_no_groups_before_elision_four_groups_after) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::1:2:3:4"));
}

TEST(valid_one_group_before_elision_four_groups_after) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1::2:3:4:5"));
}

TEST(valid_one_group_before_elision_three_groups_after_with_ipv4) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1::2:3:1.2.3.4"));
}

TEST(valid_two_groups_before_elision_four_groups_after) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2::3:4:5:6"));
}

TEST(valid_three_groups_before_elision_three_groups_after_with_ipv4) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2:3::4:5:1.2.3.4"));
}

TEST(valid_no_groups_before_elision_three_groups_after) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::1:2:3"));
}

TEST(valid_one_group_before_elision_three_groups_after) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1::2:3:4"));
}

TEST(valid_one_group_before_elision_two_groups_after_with_ipv4) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1::2:1.2.3.4"));
}

TEST(valid_two_groups_before_elision_three_groups_after) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2::3:4:5"));
}

TEST(valid_two_groups_before_elision_two_groups_after_with_ipv4) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2::3:1.2.3.4"));
}

TEST(valid_three_groups_before_elision_two_groups_after_with_ipv4) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2:3::4:1.2.3.4"));
}

TEST(valid_four_groups_before_elision_two_groups_after_with_ipv4) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2:3:4::5:1.2.3.4"));
}

TEST(valid_no_groups_before_elision_two_groups_after) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::1:2"));
}

TEST(valid_one_group_before_elision_two_groups_after) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1::2:3"));
}

TEST(valid_three_groups_before_elision_one_group_after_with_ipv4) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2:3::1.2.3.4"));
}

TEST(valid_four_groups_before_elision_two_groups_after) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2:3:4::5:6"));
}

TEST(valid_three_groups_before_elision_one_group_after) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2:3::4"));
}

TEST(valid_five_groups_before_elision_one_group_after) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2:3:4:5::6"));
}

TEST(valid_two_groups_before_elision_nothing_after) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2::"));
}

TEST(valid_three_groups_before_elision_nothing_after) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2:3::"));
}

TEST(valid_four_groups_before_elision_nothing_after) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2:3:4::"));
}

TEST(valid_five_groups_before_elision_nothing_after) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2:3:4:5::"));
}

TEST(valid_six_groups_before_elision_nothing_after) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2:3:4:5:6::"));
}

TEST(valid_embedded_ipv4_dec_octet_one_digit) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::ffff:0.0.0.0"));
}

TEST(valid_embedded_ipv4_dec_octet_two_digit) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::ffff:42.42.42.42"));
}

TEST(valid_embedded_ipv4_dec_octet_one_hundreds) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::ffff:199.199.199.199"));
}

TEST(valid_embedded_ipv4_dec_octet_two_hundreds) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::ffff:249.249.249.249"));
}

TEST(valid_embedded_ipv4_dec_octet_two_five_zero) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::ffff:250.250.250.250"));
}

TEST(valid_embedded_ipv4_dec_octet_two_five_five) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::ffff:255.255.255.255"));
}

TEST(invalid_embedded_ipv4_octet_over_255_position_1) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("::ffff:256.1.1.1"));
}

TEST(invalid_embedded_ipv4_leading_zero_position_1) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("::ffff:01.1.1.1"));
}

TEST(invalid_embedded_ipv4_octet_over_255_position_2) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("::ffff:1.256.1.1"));
}

TEST(invalid_embedded_ipv4_leading_zero_position_2) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("::ffff:1.01.1.1"));
}

TEST(invalid_embedded_ipv4_octet_over_255_position_3) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("::ffff:1.1.256.1"));
}

TEST(invalid_embedded_ipv4_leading_zero_position_3) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("::ffff:1.1.01.1"));
}

TEST(invalid_embedded_ipv4_octet_over_255_position_4) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("::ffff:1.1.1.256"));
}

TEST(invalid_embedded_ipv4_leading_zero_position_4) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("::ffff:1.1.1.01"));
}

TEST(valid_compressed_group_one_digit) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::a"));
}

TEST(valid_compressed_group_two_digits) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::ab"));
}

TEST(valid_compressed_group_three_digits) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::abc"));
}

TEST(valid_compressed_group_four_digits) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::abcd"));
}

TEST(valid_compressed_group_leading_zero_two) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::0a"));
}

TEST(valid_compressed_group_leading_zero_three) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::00a"));
}

TEST(valid_compressed_group_leading_zero_four) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::000a"));
}

TEST(valid_compressed_group_all_zero_four) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("::0000"));
}

TEST(valid_compressed_uppercase) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("2001:DB8::AB"));
}

TEST(valid_compressed_mixed_case) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("2001:dB8::aB"));
}

TEST(valid_uppercase_ls32_hex) {
  EXPECT_TRUE(sourcemeta::core::is_ipv6("1:2:3:4:5:6:AB:CD"));
}

TEST(invalid_eight_groups_with_trailing_elision) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1:2:3:4:5:6:7:8::"));
}

TEST(invalid_ipv4_before_elision) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1.2.3.4::"));
}

TEST(invalid_ipv4_before_final_group) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("::1.2.3.4:5"));
}

TEST(invalid_ipv4_in_first_position) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1.2.3.4:5:6:7:8:9:10"));
}

TEST(invalid_five_hex_digits_after_elision) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("2001:db8::00001"));
}

TEST(invalid_five_hex_digits_first_group) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("12345::1"));
}

TEST(invalid_empty_group_in_middle) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1:2::3::4"));
}

TEST(invalid_quadruple_colon) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1::::8"));
}

TEST(invalid_only_double_colon_pair) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("::::"));
}

TEST(invalid_trailing_dot_after_ipv4) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("::1.2.3.4."));
}

TEST(invalid_open_bracket_only) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("[::1"));
}

TEST(invalid_close_bracket_only) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("::1]"));
}

TEST(invalid_zone_identifier_percent_encoded) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("fe80::1%25eth0"));
}

TEST(invalid_zone_identifier_empty) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("fe80::1%"));
}

TEST(invalid_prefix_length_zero) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("::/0"));
}

TEST(invalid_prefix_length_empty) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("::1/"));
}

TEST(invalid_trailing_newline) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("::1\n"));
}

TEST(invalid_leading_newline) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("\n::1"));
}

TEST(invalid_trailing_tab) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("::1\t"));
}

TEST(invalid_trailing_carriage_return) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("::1\r"));
}

TEST(invalid_embedded_space) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("::1 2"));
}

TEST(invalid_leading_space) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6(" ::1"));
}

TEST(invalid_fullwidth_hex_digit) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1:2:3:4:5:6:7:Ａ"));
}

TEST(invalid_fullwidth_digit) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("１２３４::1"));
}

TEST(invalid_arabic_indic_digit) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1:2:3:4:5:6:7:٤"));
}

TEST(invalid_bengali_digit_in_embedded_ipv4) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1:2::192.16৪.0.1"));
}

TEST(invalid_fullwidth_colon) {
  EXPECT_FALSE(sourcemeta::core::is_ipv6("1：2:3:4:5:6:7:8"));
}
