#include <sourcemeta/core/io.h>
#include <sourcemeta/core/json.h>
#include <sourcemeta/core/test.h>

#include <cstdint>     // std::uint32_t
#include <exception>   // std::exception
#include <limits>      // std::numeric_limits
#include <sstream>     // std::istringstream
#include <string>      // std::string
#include <string_view> // std::string_view, std::string_view_literals

using namespace std::literals::string_view_literals;

#define __EXPECT_PARSE_ERROR(input, expected_line, expected_column,            \
                             expected_error, expected_message)                 \
  try {                                                                        \
    sourcemeta::core::parse_json((input));                                     \
    FAIL();                                                                    \
  } catch (const sourcemeta::core::expected_error &error) {                    \
    EXPECT_EQ(error.line(), expected_line);                                    \
    EXPECT_EQ(error.column(), expected_column);                                \
    EXPECT_STREQ(error.what(), expected_message);                              \
  } catch (const std::exception &) {                                           \
    FAIL();                                                                    \
  }

#define EXPECT_PARSE_ERROR(input, expected_line, expected_column)              \
  __EXPECT_PARSE_ERROR(input, expected_line, expected_column, JSONParseError,  \
                       "Failed to parse the JSON document");

TEST(boolean_true_invalid) {
  std::istringstream input{"trrue"};
  EXPECT_PARSE_ERROR(input, 1, 3);
}

TEST(new_lines_before_invalid_true) {
  std::istringstream input{"\n\n\n\ntrrue"};
  EXPECT_PARSE_ERROR(input, 5, 3);
}

TEST(whitespace_before_invalid_true) {
  std::istringstream input{" \t\rtrrue"};
  EXPECT_PARSE_ERROR(input, 1, 6);
}

TEST(invalid_start_character) {
  std::istringstream input{"xxxxxxx"};
  EXPECT_PARSE_ERROR(input, 1, 1);
}

TEST(boolean_true_invalid_with_spaces) {
  std::istringstream input{"   trrue   "};
  EXPECT_PARSE_ERROR(input, 1, 6);
}

TEST(invalid_object_delimiter) {
  std::istringstream input{R"EOF({
    "foo": {
      "bar" "baz"
    }
  })EOF"};
  EXPECT_PARSE_ERROR(input, 3, 13);
}

TEST(array_comma_before_element) {
  std::istringstream input{"[,]"};
  EXPECT_PARSE_ERROR(input, 1, 2);
}

TEST(array_without_end) {
  std::istringstream input{"["};
  EXPECT_PARSE_ERROR(input, 1, 2);
}

TEST(empty_array_incomplete_right_with_inner_space) {
  std::istringstream input{"[  "};
  EXPECT_PARSE_ERROR(input, 1, 4);
}

TEST(array_empty_with_comma_and_no_right_bracket) {
  std::istringstream input{"[,"};
  EXPECT_PARSE_ERROR(input, 1, 2);
}

TEST(array_empty_with_comma_and_spacing) {
  std::istringstream input{"[   ,   ]"};
  EXPECT_PARSE_ERROR(input, 1, 5);
}

TEST(array_boolean_incomplete) {
  std::istringstream input{"[true"};
  EXPECT_PARSE_ERROR(input, 1, 6);
}

TEST(array_incomplete_boolean) {
  std::istringstream input{"[tru]"};
  EXPECT_PARSE_ERROR(input, 1, 5);
}

TEST(array_without_comma_after_element) {
  std::istringstream input{"[1[2]]"};
  EXPECT_PARSE_ERROR(input, 1, 3);
}

TEST(array_unclosed_string_element) {
  std::istringstream input{"[\"foo]"};
  EXPECT_PARSE_ERROR(input, 1, 7);
}

TEST(array_single_element_trailing_comma) {
  std::istringstream input{"[true,]"};
  EXPECT_PARSE_ERROR(input, 1, 7);
}

TEST(array_single_element_trailing_commas) {
  std::istringstream input{"[true,,,]"};
  EXPECT_PARSE_ERROR(input, 1, 7);
}

TEST(array_single_element_middle_comma) {
  std::istringstream input{"[true,,true]"};
  EXPECT_PARSE_ERROR(input, 1, 7);
}

TEST(array_single_element_leading_comma) {
  std::istringstream input{"[,true]"};
  EXPECT_PARSE_ERROR(input, 1, 2);
}

TEST(array_single_element_leading_commas) {
  std::istringstream input{"[,,,true]"};
  EXPECT_PARSE_ERROR(input, 1, 2);
}

TEST(concat_array_middle_unbalanced_right) {
  std::istringstream input{"[true,[false]"};
  EXPECT_PARSE_ERROR(input, 1, 14);
}

TEST(true_incomplete_1) {
  std::istringstream input{"tru"};
  EXPECT_PARSE_ERROR(input, 1, 4);
}

TEST(true_incomplete_2) {
  std::istringstream input{"tr"};
  EXPECT_PARSE_ERROR(input, 1, 3);
}

TEST(true_incomplete_3) {
  std::istringstream input{"t"};
  EXPECT_PARSE_ERROR(input, 1, 2);
}

TEST(false_incomplete_1) {
  std::istringstream input{"fals"};
  EXPECT_PARSE_ERROR(input, 1, 5);
}

TEST(false_incomplete_2) {
  std::istringstream input{"fal"};
  EXPECT_PARSE_ERROR(input, 1, 4);
}

TEST(false_incomplete_3) {
  std::istringstream input{"fa"};
  EXPECT_PARSE_ERROR(input, 1, 3);
}

TEST(false_incomplete_4) {
  std::istringstream input{"f"};
  EXPECT_PARSE_ERROR(input, 1, 2);
}

TEST(null_incomplete_1) {
  std::istringstream input{"nul"};
  EXPECT_PARSE_ERROR(input, 1, 4);
}

TEST(null_incomplete_2) {
  std::istringstream input{"nu"};
  EXPECT_PARSE_ERROR(input, 1, 3);
}

TEST(null_incomplete_3) {
  std::istringstream input{"n"};
  EXPECT_PARSE_ERROR(input, 1, 2);
}

TEST(empty_object_missing_left_curly) {
  std::istringstream input{"}"};
  EXPECT_PARSE_ERROR(input, 1, 1);
}

TEST(empty_object_missing_right_curly) {
  std::istringstream input{"{"};
  EXPECT_PARSE_ERROR(input, 1, 2);
}

TEST(object_missing_closing_curly) {
  std::istringstream input{"{\"foo\":{}"};
  EXPECT_PARSE_ERROR(input, 1, 10);
}

TEST(object_integer_key) {
  std::istringstream input{"{1:false}"};
  EXPECT_PARSE_ERROR(input, 1, 2);
}

TEST(object_colon_but_no_key) {
  std::istringstream input{"{:false}"};
  EXPECT_PARSE_ERROR(input, 1, 2);
}

TEST(object_colon_but_no_key_with_space) {
  std::istringstream input{"{  :  false  }"};
  EXPECT_PARSE_ERROR(input, 1, 4);
}

TEST(object_colon_but_no_value) {
  std::istringstream input{"{\"x\":}"};
  EXPECT_PARSE_ERROR(input, 1, 6);
}

TEST(object_colon_but_no_value_with_space) {
  std::istringstream input{"{   \"x\"   :   }"};
  EXPECT_PARSE_ERROR(input, 1, 15);
}

TEST(object_missing_key_left_quote) {
  std::istringstream input{"{foo\":true}"};
  EXPECT_PARSE_ERROR(input, 1, 2);
}

TEST(object_missing_key_right_quote) {
  std::istringstream input{"{\"foo:true}"};
  EXPECT_PARSE_ERROR(input, 1, 12);
}

TEST(object_missing_key_both_quotes) {
  std::istringstream input{"{foo:true}"};
  EXPECT_PARSE_ERROR(input, 1, 2);
}

TEST(object_missing_colon) {
  std::istringstream input{"{\"foo\" true}"};
  EXPECT_PARSE_ERROR(input, 1, 8);
}

TEST(object_multiple_colons) {
  std::istringstream input{"{\"foo\"::true}"};
  EXPECT_PARSE_ERROR(input, 1, 8);
}

TEST(object_no_right_curly_bracket) {
  std::istringstream input{"{\"foo\":true"};
  EXPECT_PARSE_ERROR(input, 1, 12);
}

TEST(object_incomplete_boolean) {
  std::istringstream input{"{\"foo\":tru}"};
  EXPECT_PARSE_ERROR(input, 1, 11);
}

TEST(object_key_without_value) {
  std::istringstream input{"{\"foo\"}"};
  EXPECT_PARSE_ERROR(input, 1, 7);
}

TEST(object_key_without_value_after_valid_key) {
  std::istringstream input{R"({"foo": 1,"bar"})"};
  EXPECT_PARSE_ERROR(input, 1, 16);
}

TEST(object_trailing_comma_after_element) {
  std::istringstream input{R"({"foo": 1,"bar":0,})"};
  EXPECT_PARSE_ERROR(input, 1, 19);
}

TEST(object_trailing_comma) {
  std::istringstream input{"{\"foo\": 1,}"};
  EXPECT_PARSE_ERROR(input, 1, 11);
}

TEST(object_trailing_comma_with_spacing) {
  std::istringstream input{"{\"foo\": 1  ,   } "};
  EXPECT_PARSE_ERROR(input, 1, 16);
}

TEST(object_trailing_comma_with_left_spacing) {
  std::istringstream input{"{\"foo\": 1  ,}"};
  EXPECT_PARSE_ERROR(input, 1, 13);
}

TEST(object_multiple_commas) {
  std::istringstream input{"{\"foo\": 1,,,,,}"};
  EXPECT_PARSE_ERROR(input, 1, 11);
}

TEST(object_multiple_commas_with_spacing) {
  std::istringstream input{"{\"foo\": 1 ,  ,  , , }"};
  EXPECT_PARSE_ERROR(input, 1, 14);
}

TEST(string_no_right_quote) {
  std::istringstream input{"\"foo"};
  EXPECT_PARSE_ERROR(input, 1, 5);
}

TEST(string_no_left_quote) {
  std::istringstream input{"foo\""};
  EXPECT_PARSE_ERROR(input, 1, 2);
}

TEST(string_single_quotes) {
  std::istringstream input{"'foo'"};
  EXPECT_PARSE_ERROR(input, 1, 1);
}

TEST(string_only_quote) {
  std::istringstream input{"\""};
  EXPECT_PARSE_ERROR(input, 1, 2);
}

TEST(string_escaped_invalid) {
  std::istringstream input{R"("foo\xbar")"};
  EXPECT_PARSE_ERROR(input, 1, 6);
}

TEST(string_escaped_incomplete) {
  std::istringstream input{R"("foo\")"};
  EXPECT_PARSE_ERROR(input, 1, 7);
}

TEST(string_invalid_control_characters) {
  std::istringstream input00{std::string{"\"foo \x00"
                                         " bar\""sv}};
  std::istringstream input01{"\"foo \u0001 bar\""};
  std::istringstream input02{"\"foo \u0002 bar\""};
  std::istringstream input03{"\"foo \u0003 bar\""};
  std::istringstream input04{"\"foo \u0004 bar\""};
  std::istringstream input05{"\"foo \u0005 bar\""};
  std::istringstream input06{"\"foo \u0006 bar\""};
  std::istringstream input07{"\"foo \u0007 bar\""};
  std::istringstream input08{"\"foo \u0008 bar\""};
  std::istringstream input09{"\"foo \u0009 bar\""};
  std::istringstream input0_a{"\"foo \u000A bar\""};
  std::istringstream input0_b{"\"foo \u000B bar\""};
  std::istringstream input0_c{"\"foo \u000C bar\""};
  std::istringstream input0_d{"\"foo \u000D bar\""};
  std::istringstream input0_e{"\"foo \u000E bar\""};
  std::istringstream input0_f{"\"foo \u000F bar\""};
  std::istringstream input10{"\"foo \u0010 bar\""};
  std::istringstream input11{"\"foo \u0011 bar\""};
  std::istringstream input12{"\"foo \u0012 bar\""};
  std::istringstream input13{"\"foo \u0013 bar\""};
  std::istringstream input14{"\"foo \u0014 bar\""};
  std::istringstream input15{"\"foo \u0015 bar\""};
  std::istringstream input16{"\"foo \u0016 bar\""};
  std::istringstream input17{"\"foo \u0017 bar\""};
  std::istringstream input18{"\"foo \u0018 bar\""};
  std::istringstream input19{"\"foo \u0019 bar\""};
  std::istringstream input1_a{"\"foo \u001A bar\""};
  std::istringstream input1_b{"\"foo \u001B bar\""};
  std::istringstream input1_c{"\"foo \u001C bar\""};
  std::istringstream input1_d{"\"foo \u001D bar\""};
  std::istringstream input1_e{"\"foo \u001E bar\""};
  std::istringstream input1_f{"\"foo \u001F bar\""};

  EXPECT_PARSE_ERROR(input00, 1, 6);
  EXPECT_PARSE_ERROR(input01, 1, 6);
  EXPECT_PARSE_ERROR(input02, 1, 6);
  EXPECT_PARSE_ERROR(input03, 1, 6);
  EXPECT_PARSE_ERROR(input04, 1, 6);
  EXPECT_PARSE_ERROR(input05, 1, 6);
  EXPECT_PARSE_ERROR(input06, 1, 6);
  EXPECT_PARSE_ERROR(input07, 1, 6);
  EXPECT_PARSE_ERROR(input08, 1, 6);
  EXPECT_PARSE_ERROR(input09, 1, 6);
  EXPECT_PARSE_ERROR(input0_a, 1, 6);
  EXPECT_PARSE_ERROR(input0_b, 1, 6);
  EXPECT_PARSE_ERROR(input0_c, 1, 6);
  EXPECT_PARSE_ERROR(input0_d, 1, 6);
  EXPECT_PARSE_ERROR(input0_e, 1, 6);
  EXPECT_PARSE_ERROR(input0_f, 1, 6);
  EXPECT_PARSE_ERROR(input10, 1, 6);
  EXPECT_PARSE_ERROR(input11, 1, 6);
  EXPECT_PARSE_ERROR(input12, 1, 6);
  EXPECT_PARSE_ERROR(input13, 1, 6);
  EXPECT_PARSE_ERROR(input14, 1, 6);
  EXPECT_PARSE_ERROR(input15, 1, 6);
  EXPECT_PARSE_ERROR(input16, 1, 6);
  EXPECT_PARSE_ERROR(input17, 1, 6);
  EXPECT_PARSE_ERROR(input18, 1, 6);
  EXPECT_PARSE_ERROR(input19, 1, 6);
  EXPECT_PARSE_ERROR(input1_a, 1, 6);
  EXPECT_PARSE_ERROR(input1_b, 1, 6);
  EXPECT_PARSE_ERROR(input1_c, 1, 6);
  EXPECT_PARSE_ERROR(input1_d, 1, 6);
  EXPECT_PARSE_ERROR(input1_e, 1, 6);
  EXPECT_PARSE_ERROR(input1_f, 1, 6);
}

TEST(string_invalid_code_point) {
  std::istringstream input{R"("\uXXXX")"};
  EXPECT_PARSE_ERROR(input, 1, 4);
}

TEST(string_invalid_lowercase_code_point) {
  std::istringstream input{R"("\uqqqq")"};
  EXPECT_PARSE_ERROR(input, 1, 4);
}

TEST(string_incomplete_code_point_0) {
  std::istringstream input{R"("\u")"};
  EXPECT_PARSE_ERROR(input, 1, 4);
}

TEST(string_incomplete_code_point_1) {
  std::istringstream input{R"("\u6")"};
  EXPECT_PARSE_ERROR(input, 1, 5);
}

TEST(string_incomplete_code_point_2) {
  std::istringstream input{R"("\u2F")"};
  EXPECT_PARSE_ERROR(input, 1, 6);
}

TEST(string_incomplete_code_point_3) {
  std::istringstream input{R"("\u02F")"};
  EXPECT_PARSE_ERROR(input, 1, 7);
}

TEST(string_incomplete_code_point_space) {
  std::istringstream input{R"("\u0F 2F")"};
  EXPECT_PARSE_ERROR(input, 1, 6);
}

TEST(invalid_integer_trailing_minus) {
  std::istringstream input{"[-0-]"};
  EXPECT_PARSE_ERROR(input, 1, 4);
}

TEST(invalid_integer_trailing_character) {
  std::istringstream input{"[-0x]"};
  EXPECT_PARSE_ERROR(input, 1, 4);
}

TEST(invalid_minus_in_between_integer) {
  std::istringstream input{"[123-45]"};
  EXPECT_PARSE_ERROR(input, 1, 5);
}

TEST(integer_invalid_double_minus) {
  std::istringstream input{"--123"};
  EXPECT_PARSE_ERROR(input, 1, 2);
}

TEST(integer_two_zeroes) {
  std::istringstream input{"[00]"};
  EXPECT_PARSE_ERROR(input, 1, 3);
}

TEST(integer_multiple_zeroes) {
  std::istringstream input{"[000]"};
  EXPECT_PARSE_ERROR(input, 1, 3);
}

TEST(leading_zero_with_one_digit_integer) {
  std::istringstream input{"[01]"};
  EXPECT_PARSE_ERROR(input, 1, 3);
}

TEST(leading_zero_with_two_digits_integer) {
  std::istringstream input{"[012]"};
  EXPECT_PARSE_ERROR(input, 1, 3);
}

TEST(real_leading_period) {
  std::istringstream input{".0"};
  EXPECT_PARSE_ERROR(input, 1, 1);
}

TEST(real_trailing_period) {
  std::istringstream input{"0."};
  EXPECT_PARSE_ERROR(input, 1, 3);
}

TEST(real_trailing_period_and_minus) {
  std::istringstream input{"[0.-]"};
  EXPECT_PARSE_ERROR(input, 1, 4);
}

TEST(integer_double_minus_at_start) {
  std::istringstream input{"--5"};
  EXPECT_PARSE_ERROR(input, 1, 2);
}

TEST(integer_leading_minus_and_period) {
  std::istringstream input{"-.0"};
  EXPECT_PARSE_ERROR(input, 1, 2);
}

TEST(integer_multiple_leading_plus) {
  std::istringstream input{"++5"};
  EXPECT_PARSE_ERROR(input, 1, 1);
}

TEST(real_multiple_sibling_periods) {
  std::istringstream input{"123..56"};
  EXPECT_PARSE_ERROR(input, 1, 5);
}

TEST(real_multiple_separate_periods) {
  std::istringstream input{"[12.34.56]"};
  EXPECT_PARSE_ERROR(input, 1, 7);
}

TEST(integer_with_plus) {
  std::istringstream input{"+5"};
  EXPECT_PARSE_ERROR(input, 1, 1);
}

TEST(integer_string_zero_with_plus) {
  std::istringstream input{"+0"};
  EXPECT_PARSE_ERROR(input, 1, 1);
}

TEST(integer_negative_with_leading_zero) {
  std::istringstream input{"-05"};
  EXPECT_PARSE_ERROR(input, 1, 3);
}

TEST(integer_negative_with_leading_zero_and_space) {
  std::istringstream input{"[-0 5]"};
  EXPECT_PARSE_ERROR(input, 1, 5);
}

TEST(leading_zero_positive_integer_number) {
  std::istringstream input{"[02]"};
  EXPECT_PARSE_ERROR(input, 1, 3);
}

TEST(leading_zero_negative_integer_number) {
  std::istringstream input{"[-02]"};
  EXPECT_PARSE_ERROR(input, 1, 4);
}

TEST(two_leading_zeroes_real_number) {
  std::istringstream input{"[-00.2]"};
  EXPECT_PARSE_ERROR(input, 1, 4);
}

TEST(multiple_leading_zeroes_real_number) {
  std::istringstream input{"[-00000.2]"};
  EXPECT_PARSE_ERROR(input, 1, 4);
}

TEST(decimal_invalid_standalone_exponent) {
  std::istringstream input{"e10"};
  EXPECT_PARSE_ERROR(input, 1, 1);
}

TEST(decimal_invalid_standalone_negative_sign) {
  std::istringstream input{"-"};
  EXPECT_PARSE_ERROR(input, 1, 2);
}

TEST(decimal_invalid_standalone_decimal_point) {
  std::istringstream input{"."};
  EXPECT_PARSE_ERROR(input, 1, 1);
}

TEST(decimal_exponent_no_digits) {
  std::istringstream input{"1e"};
  EXPECT_PARSE_ERROR(input, 1, 3);
}

TEST(decimal_exponent_sign_no_digits) {
  std::istringstream input{"1e+"};
  EXPECT_PARSE_ERROR(input, 1, 4);
}

TEST(exponential_notation_error_double_upper_e) {
  std::istringstream input{"3EE2"};
  EXPECT_PARSE_ERROR(input, 1, 3);
}

TEST(exponential_notation_error_double_lower_e) {
  std::istringstream input{"3ee2"};
  EXPECT_PARSE_ERROR(input, 1, 3);
}

TEST(exponential_notation_error_double_mixed_e) {
  std::istringstream input{"3eE2"};
  EXPECT_PARSE_ERROR(input, 1, 3);
}

TEST(exponential_notation_error_trailing_upper_e) {
  std::istringstream input{"3E"};
  EXPECT_PARSE_ERROR(input, 1, 3);
}

TEST(exponential_notation_error_trailing_lower_e) {
  std::istringstream input{"3e"};
  EXPECT_PARSE_ERROR(input, 1, 3);
}

TEST(exponential_notation_error_trailing_upper_e_minus) {
  std::istringstream input{"3E-"};
  EXPECT_PARSE_ERROR(input, 1, 4);
}

TEST(exponential_notation_error_trailing_lower_e_minus) {
  std::istringstream input{"3e-"};
  EXPECT_PARSE_ERROR(input, 1, 4);
}

TEST(exponential_notation_error_leading_upper_e) {
  std::istringstream input{"E2"};
  EXPECT_PARSE_ERROR(input, 1, 1);
}

TEST(exponential_notation_error_leading_lower_e) {
  std::istringstream input{"e2"};
  EXPECT_PARSE_ERROR(input, 1, 1);
}

TEST(exponential_notation_error_minus_leading_upper_e) {
  std::istringstream input{"-E2"};
  EXPECT_PARSE_ERROR(input, 1, 2);
}

TEST(exponential_notation_error_minus_leading_lower_e) {
  std::istringstream input{"-e2"};
  EXPECT_PARSE_ERROR(input, 1, 2);
}

TEST(exponential_notation_error_double_e_with_digits) {
  std::istringstream input{"[3E1E2]"};
  EXPECT_PARSE_ERROR(input, 1, 5);
}

TEST(exponential_notation_error_left_e_space) {
  std::istringstream input{"[3 E2]"};
  EXPECT_PARSE_ERROR(input, 1, 4);
}

TEST(exponential_notation_error_right_e_space) {
  std::istringstream input{"3E 2"};
  EXPECT_PARSE_ERROR(input, 1, 3);
}

TEST(exponential_notation_error_double_minus_after_e) {
  std::istringstream input{"3E--2"};
  EXPECT_PARSE_ERROR(input, 1, 4);
}

TEST(exponential_notation_error_double_minus_with_digits_after_e) {
  std::istringstream input{"[3E-2-2]"};
  EXPECT_PARSE_ERROR(input, 1, 6);
}

TEST(backspace_is_not_whitespace) {
  std::istringstream input{"\bfalse\b"};
  EXPECT_PARSE_ERROR(input, 1, 1);
}

TEST(read_json_invalid_1) {
  try {
    sourcemeta::core::read_json(std::filesystem::path{TEST_DIRECTORY} /
                                "stub_invalid_1.json");
  } catch (const sourcemeta::core::JSONFileParseError &error) {
    EXPECT_EQ(error.path(),
              std::filesystem::path{TEST_DIRECTORY} / "stub_invalid_1.json");
    EXPECT_EQ(error.line(), 3);
    EXPECT_EQ(error.column(), 9);
    EXPECT_STREQ(error.what(), "Failed to parse the JSON document");
  } catch (...) {
    FAIL();
  }
}

TEST(read_json_invalid_2) {
  try {
    sourcemeta::core::read_json(std::filesystem::path{TEST_DIRECTORY} /
                                "stub_invalid_2.json");
  } catch (const sourcemeta::core::JSONFileParseError &error) {
    EXPECT_EQ(error.path(),
              std::filesystem::path{TEST_DIRECTORY} / "stub_invalid_2.json");
    EXPECT_EQ(error.line(), 2);
    EXPECT_EQ(error.column(), 1);
    EXPECT_STREQ(error.what(), "Failed to parse the JSON document");
  } catch (...) {
    FAIL();
  }
}

TEST(read_json_invalid_bigint) {
  try {
    sourcemeta::core::read_json(std::filesystem::path{TEST_DIRECTORY} /
                                "stub_bigint.json");
  } catch (const sourcemeta::core::JSONFileParseError &error) {
    EXPECT_EQ(error.path(),
              std::filesystem::path{TEST_DIRECTORY} / "stub_bigint.json");
    EXPECT_EQ(error.line(), 1);
    EXPECT_EQ(error.column(), 1);
    EXPECT_STREQ(error.what(),
                 "The JSON value is not representable by the IETF RFC 8259 "
                 "interoperable signed integer range");
  } catch (...) {
    FAIL();
  }
}

TEST(read_json_directory) {
  const std::filesystem::path path{TEST_DIRECTORY};
  try {
    sourcemeta::core::read_json(path);
    FAIL();
  } catch (const sourcemeta::core::IOIsADirectoryError &error) {
    EXPECT_EQ(error.path(), path);
  } catch (...) {
    FAIL();
  }
}

TEST(read_json_non_existent) {
  const auto path{std::filesystem::path{TEST_DIRECTORY} / "i-dont-exist"};
  try {
    sourcemeta::core::read_json(path);
    FAIL();
  } catch (const sourcemeta::core::IOFileNotFoundError &error) {
    EXPECT_EQ(error.path(), path);
  } catch (...) {
    FAIL();
  }
}

TEST(parsing_infinity_keyword_fails) {
  std::istringstream input{"Infinity"};
  EXPECT_PARSE_ERROR(input, 1, 1);
}

TEST(parsing_negative_infinity_keyword_fails) {
  std::istringstream input{"-Infinity"};
  EXPECT_PARSE_ERROR(input, 1, 2);
}

TEST(parsing_nan_keyword_fails) {
  std::istringstream input{"NaN"};
  EXPECT_PARSE_ERROR(input, 1, 1);
}

// The string_view overloads reject trailing content and report the position of
// the offending character rather than where the value ended.
TEST(trailing_content_reports_position) {
  try {
    sourcemeta::core::parse_json("1 x");
    FAIL();
  } catch (const sourcemeta::core::JSONParseError &error) {
    EXPECT_EQ(error.line(), 1);
    EXPECT_EQ(error.column(), 3);
  }
}

TEST(trailing_content_after_newline_reports_position) {
  try {
    sourcemeta::core::parse_json("1\n  x");
    FAIL();
  } catch (const sourcemeta::core::JSONParseError &error) {
    EXPECT_EQ(error.line(), 2);
    EXPECT_EQ(error.column(), 3);
  }
}

TEST(read_json_in_place_with_callback_invalid) {
  sourcemeta::core::JSON output{nullptr};
  try {
    sourcemeta::core::read_json(std::filesystem::path{TEST_DIRECTORY} /
                                    "stub_invalid_1.json",
                                output, nullptr);
    FAIL();
  } catch (const sourcemeta::core::JSONFileParseError &error) {
    EXPECT_EQ(error.path(),
              std::filesystem::path{TEST_DIRECTORY} / "stub_invalid_1.json");
    EXPECT_EQ(error.line(), 3);
    EXPECT_EQ(error.column(), 9);
    EXPECT_STREQ(error.what(), "Failed to parse the JSON document");
  } catch (...) {
    FAIL();
  }
}

TEST(number_out_of_range_exponent_at_the_root) {
  EXPECT_PARSE_ERROR("\n\n  1e999999999999999999999", 3, 3);
}

TEST(number_out_of_range_exponent_in_an_array) {
  EXPECT_PARSE_ERROR("[\n  1,\n  1e999999999999999999999\n]", 3, 3);
}

TEST(number_out_of_range_exponent_in_an_object) {
  EXPECT_PARSE_ERROR("{\n  \"foo\": 1,\n  \"bar\": 1e999999999999999999999\n}",
                     3, 10);
}

// A document may stop in the middle of an escape, which the scan for the four
// hexadecimal digits of one runs into
TEST(string_unicode_escape_cut_short) {
  std::istringstream input{R"("\u12)"};
  EXPECT_PARSE_ERROR(input, 1, 6);
}

TEST(string_surrogate_pair_cut_short_after_the_high_half) {
  std::istringstream input{R"("\ud83d)"};
  EXPECT_PARSE_ERROR(input, 1, 8);
}

TEST(string_surrogate_pair_cut_short_after_the_escape) {
  std::istringstream input{R"("\ud83d\)"};
  EXPECT_PARSE_ERROR(input, 1, 9);
}

// The second half of a surrogate pair has to sit in the low surrogate range
TEST(string_surrogate_pair_with_a_high_half_and_no_low_half) {
  std::istringstream input{R"("\ud83d")"};
  EXPECT_PARSE_ERROR(input, 1, 8);
}

// The second half of a surrogate pair has to sit in the low surrogate range,
// which a code point past its end is not
TEST(string_surrogate_pair_with_a_low_half_past_the_range) {
  std::istringstream input{R"("\ud83d\uffff")"};
  EXPECT_PARSE_ERROR(input, 1, 13);
}

// A number the tape reads as well formed may still name no decimal value, and
// an exponent beyond what one can carry is where the two part ways
TEST(number_with_an_exponent_beyond_the_decimal_range) {
  try {
    [[maybe_unused]] const auto result{
        sourcemeta::core::parse_json("1.5e999999999999999999")};
    FAIL();
  } catch (const sourcemeta::core::JSONParseError &error) {
    EXPECT_EQ(error.line(), 1);
    EXPECT_EQ(error.column(), 1);
  }
}

TEST(string_input_with_a_second_document) {
  EXPECT_PARSE_ERROR("[1][2]"sv, 1, 4);
}

TEST(string_input_with_trailing_garbage) {
  EXPECT_PARSE_ERROR("{} x"sv, 1, 4);
}

TEST(string_input_with_a_second_number) {
  EXPECT_PARSE_ERROR("1 2"sv, 1, 3);
}

TEST(string_input_with_an_extra_array_close) {
  EXPECT_PARSE_ERROR("[1]]"sv, 1, 4);
}

TEST(string_input_past_a_tighter_bound) {
  // The ceiling the tape imposes is what the default stands for, and a caller
  // reading input it does not trust may hold it to less than that
  try {
    sourcemeta::core::parse_json("[ 1, 2, 3 ]"sv, 4);
    FAIL();
  } catch (const sourcemeta::core::JSONParseError &error) {
    EXPECT_EQ(error.line(), 1);
    EXPECT_EQ(error.column(), 0);
  }
}

TEST(string_input_within_a_tighter_bound) {
  const auto document{sourcemeta::core::parse_json("[ 1 ]"sv, 5)};
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.at(0).is_integer());
  EXPECT_EQ(document.at(0).to_integer(), 1);
}

TEST(stream_input_past_a_tighter_bound) {
  std::istringstream input{"[ 1, 2, 3 ]"};
  try {
    sourcemeta::core::parse_json(input, 4);
    FAIL();
  } catch (const sourcemeta::core::JSONParseError &error) {
    EXPECT_EQ(error.line(), 1);
    EXPECT_EQ(error.column(), 0);
  }
}

TEST(try_parse_input_past_a_tighter_bound) {
  EXPECT_FALSE(
      sourcemeta::core::try_parse_json("[ 1, 2, 3 ]"sv, 4).has_value());
}

TEST(try_parse_input_within_a_tighter_bound) {
  EXPECT_TRUE(sourcemeta::core::try_parse_json("[ 1 ]"sv, 5).has_value());
}

TEST(the_default_bound_is_what_the_tape_can_address) {
  EXPECT_EQ(sourcemeta::core::JSON_MAXIMUM_INPUT_BYTES,
            std::numeric_limits<std::uint32_t>::max());
}
