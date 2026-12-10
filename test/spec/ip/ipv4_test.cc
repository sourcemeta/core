#include <sourcemeta/core/ip.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

using namespace std::literals::string_view_literals;

struct IPv4 {
  std::string_view name;
  std::string_view value;
  bool expected;
};

TEST_TABLE(
    IPv4, {.name = "valid_all_zeros", .value = "0.0.0.0", .expected = true},
    {.name = "valid_all_max", .value = "255.255.255.255", .expected = true},
    {.name = "valid_private_class_c", .value = "192.168.1.1", .expected = true},
    {.name = "valid_private_class_a", .value = "10.0.0.1", .expected = true},
    {.name = "valid_loopback", .value = "127.0.0.1", .expected = true},
    {.name = "valid_simple", .value = "1.2.3.4", .expected = true},
    {.name = "valid_three_digit_octets",
     .value = "100.200.30.40",
     .expected = true},
    {.name = "valid_high_octets", .value = "249.249.249.249", .expected = true},
    {.name = "valid_boundary_250s",
     .value = "250.251.252.253",
     .expected = true},
    {.name = "valid_first_octet_zero", .value = "0.0.0.1", .expected = true},
    {.name = "valid_last_octets_zero", .value = "1.0.0.0", .expected = true},
    {.name = "valid_single_digits", .value = "1.1.1.1", .expected = true},
    {.name = "valid_two_digit_octets",
     .value = "99.88.77.66",
     .expected = true},
    {.name = "valid_mixed_lengths", .value = "1.22.123.4", .expected = true},
    {.name = "valid_254_boundary",
     .value = "254.254.254.254",
     .expected = true},
    {.name = "valid_broadcast", .value = "255.255.255.0", .expected = true},
    {.name = "invalid_empty", .value = "", .expected = false},
    {.name = "invalid_first_octet_overflow",
     .value = "256.0.0.0",
     .expected = false},
    {.name = "invalid_last_octet_overflow",
     .value = "0.0.0.256",
     .expected = false},
    {.name = "invalid_five_octets", .value = "1.2.3.4.5", .expected = false},
    {.name = "invalid_three_octets", .value = "1.2.3", .expected = false},
    {.name = "invalid_two_octets", .value = "1.2", .expected = false},
    {.name = "invalid_one_octet", .value = "1", .expected = false},
    {.name = "invalid_leading_zeros_all",
     .value = "01.02.03.04",
     .expected = false},
    {.name = "invalid_leading_zero_second_octet",
     .value = "1.02.3.4",
     .expected = false},
    {.name = "invalid_double_leading_zero",
     .value = "00.0.0.0",
     .expected = false},
    {.name = "invalid_leading_dot", .value = ".1.2.3.4", .expected = false},
    {.name = "invalid_trailing_dot", .value = "1.2.3.4.", .expected = false},
    {.name = "invalid_empty_octet", .value = "1..2.3.4", .expected = false},
    {.name = "invalid_trailing_space", .value = "1.2.3.4 ", .expected = false},
    {.name = "invalid_leading_space", .value = " 1.2.3.4", .expected = false},
    {.name = "invalid_alpha_in_octet", .value = "1.2.3.a", .expected = false},
    {.name = "invalid_hex_prefix",
     .value = "0x1.0x2.0x3.0x4",
     .expected = false},
    {.name = "invalid_all_overflow",
     .value = "999.999.999.999",
     .expected = false},
    {.name = "invalid_negative", .value = "-1.0.0.0", .expected = false},
    {.name = "invalid_cidr_suffix", .value = "1.2.3.4/24", .expected = false},
    {.name = "invalid_leading_zero_last_octet",
     .value = "1.2.3.04",
     .expected = false},
    {.name = "invalid_three_digit_leading_zeros",
     .value = "192.168.001.1",
     .expected = false},
    {.name = "invalid_port_appended", .value = "1.2.3.4:80", .expected = false},
    {.name = "invalid_only_dots", .value = "...", .expected = false},
    {.name = "invalid_four_dots", .value = "1.2.3.4.5.", .expected = false},
    {.name = "invalid_words", .value = "one.two.three.four", .expected = false},
    {.name = "invalid_octet_260", .value = "260.0.0.0", .expected = false},
    {.name = "invalid_four_digit_octet",
     .value = "1000.0.0.0",
     .expected = false},
    {.name = "invalid_just_dot", .value = ".", .expected = false},
    {.name = "invalid_three_empty_dots", .value = "..", .expected = false},
    {.name = "invalid_plus_sign", .value = "+1.2.3.4", .expected = false},
    {.name = "invalid_leading_zero_first_octet_200",
     .value = "0200.0.0.0",
     .expected = false},
    {.name = "valid_boundary_199",
     .value = "199.199.199.199",
     .expected = true},
    {.name = "valid_boundary_200",
     .value = "200.200.200.200",
     .expected = true},
    {.name = "valid_boundary_9", .value = "9.9.9.9", .expected = true},
    {.name = "valid_boundary_10", .value = "10.10.10.10", .expected = true},
    {.name = "valid_boundary_99", .value = "99.99.99.99", .expected = true},
    {.name = "valid_boundary_100",
     .value = "100.100.100.100",
     .expected = true},
    {.name = "valid_boundary_250",
     .value = "250.250.250.250",
     .expected = true},
    {.name = "invalid_second_octet_overflow",
     .value = "0.256.0.0",
     .expected = false},
    {.name = "invalid_third_octet_overflow",
     .value = "0.0.256.0",
     .expected = false},
    {.name = "invalid_third_octet_300",
     .value = "0.0.300.0",
     .expected = false},
    {.name = "invalid_leading_zero_last_octet_double",
     .value = "0.0.0.00",
     .expected = false},
    {.name = "invalid_trailing_tab", .value = "1.2.3.4\t", .expected = false},
    {.name = "invalid_leading_tab", .value = "\t1.2.3.4", .expected = false},
    {.name = "invalid_trailing_newline",
     .value = "1.2.3.4\n",
     .expected = false},
    {.name = "invalid_leading_newline",
     .value = "\n1.2.3.4",
     .expected = false},
    {.name = "invalid_trailing_crlf",
     .value = "1.2.3.4\r\n",
     .expected = false},
    {.name = "invalid_space_after_dot", .value = "1. 2.3.4", .expected = false},
    {.name = "invalid_space_before_dot",
     .value = "1.2 .3.4",
     .expected = false},
    {.name = "invalid_comma_separators", .value = "1,2,3,4", .expected = false},
    {.name = "invalid_semicolon_separators",
     .value = "1;2;3;4",
     .expected = false},
    {.name = "invalid_colon_separators", .value = "1:2:3:4", .expected = false},
    {.name = "invalid_very_long_octet",
     .value = "12345678901234567890.0.0.0",
     .expected = false},
    {.name = "invalid_eight_octets",
     .value = "255.255.255.255.255.255.255.255",
     .expected = false},
    {.name = "invalid_whitespace_only", .value = " ", .expected = false},

    // valid-looking but fullwidth (U+FF10 block) digits
    {.name = "invalid_fullwidth_digits_all",
     .value = "１９２.１６８.１.１",
     .expected = false},

    // one fullwidth digit in first octet
    {.name = "invalid_fullwidth_digit_first_octet",
     .value = "１92.168.0.1",
     .expected = false},

    // fullwidth digit in last octet
    {.name = "invalid_fullwidth_digit_last_octet",
     .value = "192.168.0.１",
     .expected = false},

    // Arabic-Indic digits (U+0660 block)
    {.name = "invalid_arabic_indic_digits",
     .value = "١٩٢.١٦٨.٠.١",
     .expected = false},

    // Extended Arabic-Indic digits (U+06F0 block)
    {.name = "invalid_ext_arabic_indic_digits",
     .value = "۱۹۲.۱۶۸.۰.۱",
     .expected = false},

    // Devanagari digits (U+0966 block)
    {.name = "invalid_devanagari_digits",
     .value = "१९२.१६८.०.१",
     .expected = false},

    // a Bengali 2 (U+09E8) inside octet one
    {.name = "invalid_bengali_digit_inner",
     .value = "1২7.0.0.1",
     .expected = false},

    // Mathematical Bold digits (U+1D7CE, astral)
    {.name = "invalid_math_bold_digits",
     .value = "𝟏𝟗𝟐.𝟏𝟔𝟖.𝟏.𝟏",
     .expected = false},

    // superscript two (U+00B2)
    {.name = "invalid_superscript_two", .value = "².2.3.4", .expected = false},

    // circled digit one (U+2460, not a decimal digit)
    {.name = "invalid_circled_digit", .value = "①.2.3.4", .expected = false},

    // valid address then NUL then trailing junk
    {.name = "invalid_embedded_nul_trailing",
     .value = "192.168.0.1\0.evil.com"sv,
     .expected = false},

    // valid address then a single trailing NUL
    {.name = "invalid_trailing_nul",
     .value = "192.168.0.1\0"sv,
     .expected = false},

    // inet_aton 2-part shorthand
    {.name = "invalid_two_part_shorthand", .value = "127.1", .expected = false},

    // inet_aton 3-part shorthand
    {.name = "invalid_three_part_shorthand",
     .value = "127.0.1",
     .expected = false},

    // the 32-bit integer for 127.0.0.1
    {.name = "invalid_decimal_integer_form",
     .value = "2130706433",
     .expected = false},

    // the 32-bit integer for 192.168.0.1
    {.name = "invalid_decimal_integer_form_high",
     .value = "3232235521",
     .expected = false},

    // 2^32, one past the 32-bit range
    {.name = "invalid_integer_overflow_2_32",
     .value = "4294967296",
     .expected = false},

    // hex integer form
    {.name = "invalid_hex_integer", .value = "0x7f000001", .expected = false},

    // 0x-prefixed first octet
    {.name = "invalid_hex_octet_first",
     .value = "0x7f.0.0.1",
     .expected = false},

    // explicit 0o octal prefix
    {.name = "invalid_octal_prefix_explicit",
     .value = "0o10.0.0.1",
     .expected = false},

    // octal-looking leading-zero form
    {.name = "invalid_octal_leading_zero_form",
     .value = "0300.0250.0.1",
     .expected = false},

    // bare trailing carriage return
    {.name = "invalid_trailing_cr_only",
     .value = "1.2.3.4\r",
     .expected = false},

    // bare leading carriage return
    {.name = "invalid_leading_cr_only",
     .value = "\r1.2.3.4",
     .expected = false},

    // trailing vertical tab
    {.name = "invalid_trailing_vertical_tab",
     .value = "1.2.3.4\v",
     .expected = false},

    // trailing form feed
    {.name = "invalid_trailing_form_feed",
     .value = "1.2.3.4\f",
     .expected = false},

    // trailing non-breaking space (U+00A0)
    {.name = "invalid_trailing_nbsp", .value = "1.2.3.4 ", .expected = false},

    // non-breaking space before an octet
    {.name = "invalid_internal_nbsp", .value = "1.2. 3.4", .expected = false},

    // exponent notation in first octet
    {.name = "invalid_exponent_octet", .value = "1e2.0.0.1", .expected = false},

    // plus sign on an inner octet
    {.name = "invalid_plus_inner_octet",
     .value = "1.+2.3.4",
     .expected = false},

    // extra fractional-looking component
    {.name = "invalid_float_octet", .value = "1.5.3.4.0", .expected = false},

    // pipe separators
    {.name = "invalid_pipe_separators", .value = "1|2|3|4", .expected = false},

    // space separators
    {.name = "invalid_space_separators", .value = "1 2 3 4", .expected = false},

    // 256 in the first octet
    {.name = "invalid_first_octet_256",
     .value = "256.1.1.1",
     .expected = false},

    // 256 in the second octet
    {.name = "invalid_second_octet_256",
     .value = "1.256.1.1",
     .expected = false},

    // 256 in the third octet
    {.name = "invalid_third_octet_256_b",
     .value = "1.1.256.1",
     .expected = false},

    // 256 in the fourth octet
    {.name = "invalid_fourth_octet_256",
     .value = "1.1.1.256",
     .expected = false},

    // dec-octet branch 2 %x30-34 DIGIT, low end
    {.name = "valid_branch_200_249_low",
     .value = "200.0.0.0",
     .expected = true},

    // dec-octet branch 2 %x30-34 DIGIT, high end
    {.name = "valid_branch_200_249_high",
     .value = "249.1.2.3",
     .expected = true},

    // every octet in the %x31-39 DIGIT (10-99) branch
    {.name = "valid_all_two_digit_octets",
     .value = "10.20.30.40",
     .expected = true},

    // one octet from each of the four multi-value branches
    {.name = "valid_mixed_all_branches",
     .value = "9.42.200.255",
     .expected = true},

    // A trailing separator leaves the loop looking for a fourth octet with
    // nothing left to read
    {.name = "invalid_three_octets_and_a_trailing_dot",
     .value = "1.2.3.",
     .expected = false}) {
  EXPECT_EQ(sourcemeta::core::is_ipv4(test_case.value), test_case.expected);
}
