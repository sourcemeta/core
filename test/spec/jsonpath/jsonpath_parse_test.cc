#include <sourcemeta/core/jsonpath.h>
#include <sourcemeta/core/test.h>

#include <cstddef> // std::size_t
#include <string>  // std::string

#define EXPECT_JSONPATH_PARSE_ERROR(input, expected_column)                    \
  try {                                                                        \
    const sourcemeta::core::JSONPath path{input};                              \
    FAIL();                                                                    \
  } catch (const sourcemeta::core::JSONPathParseError &error) {                \
    EXPECT_STREQ(error.what(), "The input is not a valid JSON Path query");    \
    EXPECT_EQ(error.column(), expected_column);                                \
  } catch (...) {                                                              \
    FAIL();                                                                    \
  }

// A valid query must parse without throwing and survive a serialization
// round trip unchanged
#define EXPECT_JSONPATH_VALID(input)                                           \
  {                                                                            \
    const sourcemeta::core::JSONPath path{input};                              \
    const auto path_json{path.to_json()};                                      \
    const auto reparsed{sourcemeta::core::JSONPath::from_json(path_json)};     \
    EXPECT_TRUE(reparsed.has_value());                                         \
    EXPECT_EQ(reparsed.value().to_json(), path_json);                          \
  }

TEST(jsonpath_parse_root_only) {
  EXPECT_JSONPATH_VALID("$");
}

TEST(jsonpath_parse_shorthand_name) {
  EXPECT_JSONPATH_VALID("$.foo");
}

TEST(jsonpath_parse_shorthand_chain) {
  EXPECT_JSONPATH_VALID("$.foo.bar");
}

TEST(jsonpath_parse_shorthand_underscore) {
  EXPECT_JSONPATH_VALID("$._foo");
}

TEST(jsonpath_parse_shorthand_non_ascii) {
  EXPECT_JSONPATH_VALID("$.á");
}

TEST(jsonpath_parse_bracket_single_quoted) {
  EXPECT_JSONPATH_VALID("$['a']");
}

TEST(jsonpath_parse_bracket_double_quoted) {
  EXPECT_JSONPATH_VALID("$[\"a\"]");
}

TEST(jsonpath_parse_bracket_index) {
  EXPECT_JSONPATH_VALID("$[0]");
}

TEST(jsonpath_parse_bracket_negative_index) {
  EXPECT_JSONPATH_VALID("$[-1]");
}

TEST(jsonpath_parse_wildcard_shorthand) {
  EXPECT_JSONPATH_VALID("$.*");
}

TEST(jsonpath_parse_wildcard_bracket) {
  EXPECT_JSONPATH_VALID("$[*]");
}

TEST(jsonpath_parse_descendant_shorthand) {
  EXPECT_JSONPATH_VALID("$..foo");
}

TEST(jsonpath_parse_descendant_wildcard) {
  EXPECT_JSONPATH_VALID("$..*");
}

TEST(jsonpath_parse_descendant_bracket) {
  EXPECT_JSONPATH_VALID("$..[0]");
}

TEST(jsonpath_parse_slice_full) {
  EXPECT_JSONPATH_VALID("$[1:5:2]");
}

TEST(jsonpath_parse_slice_no_step) {
  EXPECT_JSONPATH_VALID("$[1:5]");
}

TEST(jsonpath_parse_slice_open_ended) {
  EXPECT_JSONPATH_VALID("$[1:]");
}

TEST(jsonpath_parse_slice_open_start) {
  EXPECT_JSONPATH_VALID("$[:5]");
}

TEST(jsonpath_parse_slice_bare_colon) {
  EXPECT_JSONPATH_VALID("$[:]");
}

TEST(jsonpath_parse_slice_negative_step) {
  EXPECT_JSONPATH_VALID("$[::-1]");
}

TEST(jsonpath_parse_multiple_selectors) {
  EXPECT_JSONPATH_VALID("$['a', 'b', 1]");
}

TEST(jsonpath_parse_filter_existence) {
  EXPECT_JSONPATH_VALID("$[?@.a]");
}

TEST(jsonpath_parse_filter_comparison) {
  EXPECT_JSONPATH_VALID("$[?@.a == 1]");
}

TEST(jsonpath_parse_filter_logical) {
  EXPECT_JSONPATH_VALID("$[?@.a && (@.b || !@.c)]");
}

TEST(jsonpath_parse_filter_functions) {
  EXPECT_JSONPATH_VALID("$[?length(@.a) >= 2 && match(@.b, 'x.*')]");
}

TEST(jsonpath_parse_filter_nested_function) {
  EXPECT_JSONPATH_VALID("$[?length(value($..a)) == 3]");
}

TEST(jsonpath_parse_name_with_escapes) {
  EXPECT_JSONPATH_VALID("$['\\n\\t\\\\\\'']");
}

TEST(jsonpath_parse_name_with_unicode_escape) {
  EXPECT_JSONPATH_VALID("$['\\u0041']");
}

TEST(jsonpath_parse_name_with_surrogate_pair) {
  EXPECT_JSONPATH_VALID("$['\\uD834\\uDD1E']");
}

TEST(jsonpath_parse_whitespace_between_segments) {
  EXPECT_JSONPATH_VALID("$ .foo");
}

TEST(jsonpath_parse_whitespace_in_brackets) {
  EXPECT_JSONPATH_VALID("$[ 'a' , 1 ]");
}

TEST(jsonpath_parse_empty) {
  EXPECT_JSONPATH_PARSE_ERROR("", 1);
}

TEST(jsonpath_parse_missing_root) {
  EXPECT_JSONPATH_PARSE_ERROR(".foo", 1);
}

TEST(jsonpath_parse_double_root) {
  EXPECT_JSONPATH_PARSE_ERROR("$$", 2);
}

TEST(jsonpath_parse_trailing_garbage) {
  EXPECT_JSONPATH_PARSE_ERROR("$.a!", 4);
}

TEST(jsonpath_parse_trailing_whitespace) {
  EXPECT_JSONPATH_PARSE_ERROR("$.a ", 4);
}

TEST(jsonpath_parse_trailing_dot) {
  EXPECT_JSONPATH_PARSE_ERROR("$.", 3);
}

TEST(jsonpath_parse_dot_before_bracket) {
  EXPECT_JSONPATH_PARSE_ERROR("$.['a']", 3);
}

TEST(jsonpath_parse_bare_descendant) {
  EXPECT_JSONPATH_PARSE_ERROR("$..", 4);
}

TEST(jsonpath_parse_triple_dot) {
  EXPECT_JSONPATH_PARSE_ERROR("$...foo", 4);
}

TEST(jsonpath_parse_shorthand_starting_digit) {
  EXPECT_JSONPATH_PARSE_ERROR("$.1foo", 3);
}

TEST(jsonpath_parse_whitespace_inside_shorthand) {
  EXPECT_JSONPATH_PARSE_ERROR("$. foo", 3);
}

TEST(jsonpath_parse_unterminated_bracket) {
  EXPECT_JSONPATH_PARSE_ERROR("$['a'", 6);
}

TEST(jsonpath_parse_empty_bracket) {
  EXPECT_JSONPATH_PARSE_ERROR("$[]", 3);
}

TEST(jsonpath_parse_unterminated_string) {
  EXPECT_JSONPATH_PARSE_ERROR("$['a]", 6);
}

TEST(jsonpath_parse_raw_control_in_string) {
  EXPECT_JSONPATH_PARSE_ERROR("$['\n']", 4);
}

TEST(jsonpath_parse_invalid_escape) {
  EXPECT_JSONPATH_PARSE_ERROR("$['\\x']", 5);
}

TEST(jsonpath_parse_wrong_quote_escape) {
  EXPECT_JSONPATH_PARSE_ERROR("$[\"\\'\"]", 5);
}

TEST(jsonpath_parse_lone_high_surrogate) {
  EXPECT_JSONPATH_PARSE_ERROR("$['\\uD834']", 10);
}

TEST(jsonpath_parse_lone_low_surrogate) {
  EXPECT_JSONPATH_PARSE_ERROR("$['\\uDD1E']", 10);
}

TEST(jsonpath_parse_index_leading_zero) {
  EXPECT_JSONPATH_PARSE_ERROR("$[01]", 4);
}

TEST(jsonpath_parse_index_negative_zero) {
  EXPECT_JSONPATH_PARSE_ERROR("$[-0]", 5);
}

TEST(jsonpath_parse_index_too_large) {
  EXPECT_JSONPATH_PARSE_ERROR("$[9007199254740992]", 19);
}

TEST(jsonpath_parse_index_fractional) {
  EXPECT_JSONPATH_PARSE_ERROR("$[1.5]", 4);
}

TEST(jsonpath_parse_slice_step_leading_zero) {
  EXPECT_JSONPATH_PARSE_ERROR("$[1:2:03]", 8);
}

TEST(jsonpath_parse_filter_empty) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?]", 4);
}

TEST(jsonpath_parse_filter_literal_alone) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?42]", 6);
}

TEST(jsonpath_parse_filter_single_equal) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?@.a = 1]", 8);
}

TEST(jsonpath_parse_filter_non_singular_comparison) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?@.* == 1]", 8);
}

TEST(jsonpath_parse_filter_descendant_comparison) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?@..a == 1]", 9);
}

TEST(jsonpath_parse_filter_unknown_function) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?foo(@.a)]", 7);
}

TEST(jsonpath_parse_filter_length_no_arguments) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?length() == 1]", 12);
}

TEST(jsonpath_parse_filter_length_two_arguments) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?length(@.a, @.b) == 1]", 20);
}

TEST(jsonpath_parse_filter_length_non_singular_argument) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?length(@.*) == 1]", 15);
}

TEST(jsonpath_parse_filter_count_literal_argument) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?count(1) == 1]", 12);
}

TEST(jsonpath_parse_filter_count_as_test) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?count(@..*)]", 15);
}

TEST(jsonpath_parse_filter_length_as_test) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?length(@.a)]", 15);
}

TEST(jsonpath_parse_filter_match_compared) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?match(@.a, 'x') == true]", 20);
}

TEST(jsonpath_parse_filter_match_one_argument) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?match(@.a)]", 14);
}

TEST(jsonpath_parse_filter_value_as_test) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?value(@..a)]", 15);
}

TEST(jsonpath_parse_filter_number_leading_zero) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?@.a == 01]", 12);
}

TEST(jsonpath_parse_filter_number_bare_fraction) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?@.a == 1.]", 13);
}

TEST(jsonpath_parse_filter_number_bare_exponent) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?@.a == 1e]", 13);
}

TEST(jsonpath_parse_filter_unterminated_parenthesis) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?(@.a]", 8);
}

TEST(jsonpath_parse_filter_number_negative_zero_allowed) {
  EXPECT_JSONPATH_VALID("$[?@.a == -0]");
}

TEST(jsonpath_parse_filter_number_real_allowed) {
  EXPECT_JSONPATH_VALID("$[?@.a == 1.5e-2]");
}

TEST(jsonpath_parse_overlong_utf8_in_name){
    EXPECT_JSONPATH_PARSE_ERROR("$['\xE0\x80\xAF']", 4)}

TEST(jsonpath_parse_surrogate_utf8_in_name){
    EXPECT_JSONPATH_PARSE_ERROR("$['\xED\xA0\x80']", 4)}

TEST(jsonpath_parse_utf8_beyond_unicode_in_name){
    EXPECT_JSONPATH_PARSE_ERROR("$['\xF4\x90\x80\x80']", 4)}

TEST(jsonpath_parse_overlong_utf8_in_shorthand){
    EXPECT_JSONPATH_PARSE_ERROR("$.\xE0\x80\xAF", 3)}

TEST(jsonpath_parse_deep_parenthesis_nesting_rejected) {
  std::string expression{"$[?"};
  expression += std::string(100, '(');
  expression += "@.a";
  expression += std::string(100, ')');
  expression += ']';
  try {
    const sourcemeta::core::JSONPath path{expression};
    FAIL();
  } catch (const sourcemeta::core::JSONPathParseError &error) {
    EXPECT_TRUE(error.column() > 0);
  } catch (...) {
    FAIL();
  }
}

TEST(jsonpath_parse_deep_filter_nesting_rejected) {
  std::string expression{"$"};
  for (std::size_t index = 0; index < 100; ++index) {
    expression += "[?@";
  }

  expression += std::string(100, ']');
  try {
    const sourcemeta::core::JSONPath path{expression};
    FAIL();
  } catch (const sourcemeta::core::JSONPathParseError &error) {
    EXPECT_TRUE(error.column() > 0);
  } catch (...) {
    FAIL();
  }
}

TEST(jsonpath_parse_deep_function_nesting_rejected) {
  std::string expression{"$[?"};
  for (std::size_t index = 0; index < 100; ++index) {
    expression += "length(";
  }

  expression += "@.a";
  expression += std::string(100, ')');
  expression += " == 1]";
  try {
    const sourcemeta::core::JSONPath path{expression};
    FAIL();
  } catch (const sourcemeta::core::JSONPathParseError &error) {
    EXPECT_TRUE(error.column() > 0);
  } catch (...) {
    FAIL();
  }
}

TEST(jsonpath_parse_invalid_selector_character) {
  EXPECT_JSONPATH_PARSE_ERROR("$[!]", 3);
}

TEST(jsonpath_parse_error_truncated_after_bracket){
    EXPECT_JSONPATH_PARSE_ERROR("$[", 3)}

TEST(jsonpath_parse_error_truncated_escape){
    EXPECT_JSONPATH_PARSE_ERROR("$['a\\", 6)}

TEST(jsonpath_parse_error_surrogate_followed_by_other_escape){
    EXPECT_JSONPATH_PARSE_ERROR("$[\"\\uD834\\t\"]", 11)}

TEST(jsonpath_parse_error_truncated_hex_quad){
    EXPECT_JSONPATH_PARSE_ERROR("$[\"\\u12", 8)}

TEST(jsonpath_parse_error_truncated_after_unicode_escape){
    EXPECT_JSONPATH_PARSE_ERROR("$[\"\\u", 6)}

TEST(jsonpath_parse_error_truncated_shorthand){
    EXPECT_JSONPATH_PARSE_ERROR("$.", 3)}

TEST(jsonpath_parse_error_truncated_filter){
    EXPECT_JSONPATH_PARSE_ERROR("$[?", 4)}

TEST(jsonpath_parse_error_truncated_negation){
    EXPECT_JSONPATH_PARSE_ERROR("$[?!", 5)}

TEST(jsonpath_parse_error_truncated_filter_query){
    EXPECT_JSONPATH_PARSE_ERROR("$[?@", 5)}

TEST(jsonpath_parse_error_value_function_as_test){
    EXPECT_JSONPATH_PARSE_ERROR("$[?length(@.a)]", 15)}

TEST(jsonpath_parse_error_non_singular_comparable){
    EXPECT_JSONPATH_PARSE_ERROR("$[?@..a == 1]", 9)}

TEST(jsonpath_parse_error_logical_function_as_comparable){
    EXPECT_JSONPATH_PARSE_ERROR("$[?match(@.a, \"x\") == 1]", 20)}

TEST(jsonpath_parse_error_integer_literal_beyond_ijson_range){
    EXPECT_JSONPATH_PARSE_ERROR("$[?@.a == 9007199254740992]", 27)}

TEST(jsonpath_parse_error_real_literal_overflow){
    EXPECT_JSONPATH_PARSE_ERROR("$[?@.a == 1e999]", 16)}

TEST(jsonpath_parse_error_function_without_parenthesis){
    EXPECT_JSONPATH_PARSE_ERROR("$[?count]", 9)}

TEST(jsonpath_parse_error_truncated_function_arguments){
    EXPECT_JSONPATH_PARSE_ERROR("$[?count(", 10)}

TEST(jsonpath_parse_error_unterminated_function_arguments){
    EXPECT_JSONPATH_PARSE_ERROR("$[?count(@.a", 13)}

TEST(jsonpath_parse_error_truncated_after_argument_comma){
    EXPECT_JSONPATH_PARSE_ERROR("$[?count(@.a,", 14)}

TEST(jsonpath_parse_error_parenthesized_function_argument){
    EXPECT_JSONPATH_PARSE_ERROR("$[?count((@.a))]", 10)}

TEST(jsonpath_parse_error_single_equals_comparison){
    EXPECT_JSONPATH_PARSE_ERROR("$[?@.a =1]", 8)}

TEST(jsonpath_parse_error_negation_without_equals){
    EXPECT_JSONPATH_PARSE_ERROR("$[?@.a !< 1]", 8)}

TEST(jsonpath_parse_multibyte_shorthand){EXPECT_JSONPATH_VALID("$.a\xc3\xa9")}

TEST(jsonpath_parse_error_truncated_after_test_query){
    EXPECT_JSONPATH_PARSE_ERROR("$[?@.a", 7)}

TEST(jsonpath_parse_error_truncated_after_comparison_operator){
    EXPECT_JSONPATH_PARSE_ERROR("$[?@.a ==", 10)}

TEST(jsonpath_parse_error_non_singular_right_comparable){
    EXPECT_JSONPATH_PARSE_ERROR("$[?@.a == @..b]", 15)}

TEST(jsonpath_parse_error_logical_function_as_right_comparable){
    EXPECT_JSONPATH_PARSE_ERROR("$[?@.a == match(@.b, \"x\")]", 26)}

TEST(jsonpath_parse_error_function_name_without_call_as_comparable){
    EXPECT_JSONPATH_PARSE_ERROR("$[?@.a == length]", 17)}

TEST(jsonpath_parse_error_invalid_hex_digit){
    EXPECT_JSONPATH_PARSE_ERROR("$[\"\\u12G4\"]", 8)}

TEST(jsonpath_parse_error_truncated_after_conjunction){
    EXPECT_JSONPATH_PARSE_ERROR("$[?@.a &&", 10)}

TEST(jsonpath_parse_error_truncated_after_negation_in_conjunction){
    EXPECT_JSONPATH_PARSE_ERROR("$[?@.a && !", 12)}

TEST(jsonpath_parse_error_value_function_call_as_test){
    EXPECT_JSONPATH_PARSE_ERROR("$[?value(@.a)]", 14)}

TEST(jsonpath_parse_error_negated_value_function_as_test){
    EXPECT_JSONPATH_PARSE_ERROR("$[?!length(@.a)]", 16)}

TEST(jsonpath_parse_error_negated_literal){
    EXPECT_JSONPATH_PARSE_ERROR("$[?!1]", 5)}

TEST(jsonpath_parse_error_lone_high_surrogate_at_string_end){
    EXPECT_JSONPATH_PARSE_ERROR("$[\"\\uD800\"]", 10)}

TEST(jsonpath_parse_error_high_surrogate_then_non_low){
    EXPECT_JSONPATH_PARSE_ERROR("$[\"\\uD800\\u0041\"]", 16)}

TEST(jsonpath_parse_error_fraction_without_digit){
    EXPECT_JSONPATH_PARSE_ERROR("$[?@.a==1.]", 11)}

TEST(jsonpath_parse_error_exponent_without_digit){
    EXPECT_JSONPATH_PARSE_ERROR("$[?@.a==1e]", 11)}

TEST(jsonpath_parse_error_integer_above_maximum){
    EXPECT_JSONPATH_PARSE_ERROR("$[?@.a==999999999999999999]", 27)}

TEST(jsonpath_parse_error_slice_step_non_digit){
    EXPECT_JSONPATH_PARSE_ERROR("$[1:2:x]", 7)}

// RFC 9535 Section 2.5 admits this shape, which no other query here carries
TEST(parse_member_name_shorthand_with_an_underscore) {
  EXPECT_JSONPATH_VALID("$.a_b");
}

// RFC 9535 Section 2.5 admits this shape, which no other query here carries
TEST(parse_member_name_shorthand_with_a_digit) {
  EXPECT_JSONPATH_VALID("$.a1");
}

// RFC 9535 Section 2.5 admits this shape, which no other query here carries
TEST(parse_filter_with_an_absolute_singular_query) {
  EXPECT_JSONPATH_VALID("$[?$.a]");
}

// RFC 9535 Section 2.5 admits this shape, which no other query here carries
TEST(parse_filter_comparison_without_an_equals) {
  EXPECT_JSONPATH_VALID("$[?@.a<1]");
}

// RFC 9535 Section 2 gives no production for this, so the parser stops on it
TEST(parse_rejects_a_slice_that_ends_after_its_colon) {
  EXPECT_JSONPATH_PARSE_ERROR("$[1:", 5);
}

// RFC 9535 Section 2 gives no production for this, so the parser stops on it
TEST(parse_rejects_a_slice_that_ends_after_its_second_colon) {
  EXPECT_JSONPATH_PARSE_ERROR("$[1:2:", 7);
}

// RFC 9535 Section 2 gives no production for this, so the parser stops on it
TEST(parse_rejects_a_single_pipe_in_a_filter) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?@.a|@.b]", 7);
}

// RFC 9535 Section 2 gives no production for this, so the parser stops on it
TEST(parse_rejects_a_single_ampersand_in_a_filter) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?@.a&@.b]", 7);
}

// RFC 9535 Section 2 gives no production for this, so the parser stops on it
TEST(parse_rejects_a_function_name_that_is_not_lower_case) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?Count(@)>1]", 4);
}

// RFC 9535 Section 2.3.3 gives an index as "0" or an optionally signed digit
// run, so a sign with nothing after it ends the query early
TEST(parse_rejects_an_index_that_is_only_a_sign) {
  EXPECT_JSONPATH_PARSE_ERROR("$[-", 4);
}

TEST(parse_rejects_an_index_of_zero_that_runs_off_the_end) {
  EXPECT_JSONPATH_PARSE_ERROR("$[0", 4);
}

// RFC 9535 Section 2.3.1 pairs a high surrogate with a low one, so the escape
// that follows has to be there
TEST(parse_rejects_a_high_surrogate_at_the_end_of_the_query) {
  EXPECT_JSONPATH_PARSE_ERROR("$[\"\\uD800", 10);
}

TEST(parse_rejects_a_high_surrogate_paired_with_a_plain_code_point) {
  EXPECT_JSONPATH_PARSE_ERROR("$[\"\\uD800\\uFFFF\"]", 16);
}

// RFC 9535 Section 2.4.3 writes a function name in lower case alone
TEST(parse_rejects_a_function_name_that_starts_upper_case) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?Length(@)>1]", 4);
}

// A filter may test the root rather than the current node
TEST(parse_accepts_a_filter_comparing_against_the_root) {
  EXPECT_JSONPATH_VALID("$[?$.a==1]");
}

// The other strict comparison is spelled without an equals sign too
TEST(parse_accepts_a_strictly_greater_than_comparison) {
  EXPECT_JSONPATH_VALID("$[?@.a>1]");
}

// RFC 9535 Section 2.3.5 builds a number from an integer, an optional
// fraction, and an optional exponent, each of which needs its digits
TEST(parse_rejects_a_literal_that_is_only_a_minus_sign) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?@.a==-", 10);
}

TEST(parse_rejects_a_zero_literal_that_runs_off_the_end) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?@.a==0", 10);
}

TEST(parse_rejects_a_fraction_with_no_digits_at_the_end) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?@.a==1.", 11);
}

TEST(parse_rejects_an_exponent_with_no_digits_at_the_end) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?@.a==1e", 11);
}

TEST(parse_rejects_an_exponent_whose_sign_ends_the_query) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?@.a==1e+", 12);
}

// RFC 9535 Section 2.1 holds a query to I-JSON, which bounds an integer to
// the range a double can hold exactly
TEST(parse_rejects_an_integer_literal_too_large_to_hold) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?@.a==99999999999999999999]", 29);
}

TEST(parse_rejects_an_integer_literal_below_the_allowed_range) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?@.a==-9007199254740992]", 26);
}

// RFC 9535 Section 2.4.1 writes a function expression as the function name
// followed by its arguments in parentheses, so a name standing on its own is
// not one however well the name itself reads
TEST(jsonpath_parse_function_name_without_arguments) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?length]", 10);
}

// RFC 9535 Section 2.1 restricts a query to I-JSON, which RFC 7493 Section 2.2
// keeps within the range the double precision format reaches, so a literal
// written past that range names no value a query may carry
TEST(jsonpath_parse_number_literal_past_every_representable_value) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?@.a == 1e99999999999999999999]", 33);
}

// RFC 9535 Section 2.4.1 writes a function expression as the function name
// followed by its arguments in parentheses, so a name standing alone is not
// one, which a logical-not leaves nowhere else to be read as
TEST(jsonpath_parse_function_name_without_parentheses) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?!length]", 11);
}

// The I-JSON range above is a bound on the value, which a literal of zero
// passes however large an exponent it is spelled with, leaving a scale that no
// decimal can carry for the reading itself to turn down
TEST(jsonpath_parse_zero_with_an_exponent_past_every_scale) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?@.a == 0e2147483648]", 23);
}

// RFC 9535 Section 2.3.3 closes an index selector with the bracket of its
// segment, which an input that stops on the digits never reaches
TEST(parse_rejects_an_index_that_runs_to_the_end_of_the_input) {
  EXPECT_JSONPATH_PARSE_ERROR("$[12", 5);
}

// RFC 9535 Section 2.3.1.1 writes a code point past the basic plane as a high
// surrogate followed by an escaped low surrogate, so an input that stops on
// the escape of the second one names half a code point
TEST(parse_rejects_a_high_surrogate_whose_pair_runs_out_of_input) {
  EXPECT_JSONPATH_PARSE_ERROR("$['\\uD800\\", 11);
}

// RFC 9535 Section 2.3.5.1 closes a parenthesized expression, which an input
// that stops within one never reaches
TEST(parse_rejects_a_parenthesized_expression_left_open) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?(@.a", 8);
}

// RFC 9535 Section 2.3.5.1 reads a test expression over a query of either
// kind, so the one the root identifier opens stands under a negation too
TEST(jsonpath_parse_negated_absolute_query_test) {
  EXPECT_JSONPATH_VALID("$[?!$.a]");
}

// RFC 9535 Section 2.4.1 spells a function name in lowercase letters, so a
// name that opens with a capital is none of the ones a test admits
TEST(parse_rejects_a_negated_function_name_opening_with_a_capital) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?!Match(@.a,'b')]", 5);
}

// RFC 9535 Section 2.3.5.1 writes the inequality operator as the exclamation
// mark together with the equals sign, so the mark alone compares nothing
TEST(parse_rejects_an_exclamation_mark_without_its_equals_sign) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?@.a!b]", 7);
}

TEST(parse_rejects_an_equals_sign_that_ends_the_input) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?@.a=", 7);
}

// RFC 9535 Section 2.3.5.1 reads a comparison as the operator followed by
// what it compares against, which an input that stops on the operator lacks
TEST(parse_rejects_a_less_than_operator_that_ends_the_input) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?@.a<", 8);
}

// RFC 9535 Section 2.3.5.1: "comparable = literal / singular-query /
// function-expr", so a literal stands on the left of a comparison as well
TEST(jsonpath_parse_string_literal_on_the_left_of_a_comparison) {
  EXPECT_JSONPATH_VALID("$[?\"a\" == @.b]");
}

TEST(jsonpath_parse_negative_number_on_the_left_of_a_comparison) {
  EXPECT_JSONPATH_VALID("$[?-1 == @.a]");
}

TEST(parse_rejects_an_integer_literal_that_ends_the_input) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?@.a==1", 10);
}

TEST(parse_rejects_a_fraction_that_ends_the_input) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?@.a==1.5", 12);
}

TEST(parse_rejects_an_exponent_that_ends_the_input) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?@.a==1e5", 12);
}

// RFC 9535 Section 2.3.5.1 admits the three literal names and a function
// expression where a word opens an expression, and none of them is a word
// that the input stops in the middle of
TEST(parse_rejects_a_word_that_runs_to_the_end_of_the_input) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?tru", 7);
}

// RFC 9535 Section 2.4.1 draws a function name from lowercase letters,
// digits, and the underscore, so a capital ends the name rather than
// continuing it
TEST(parse_rejects_a_literal_name_followed_by_a_capital) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?trueX]", 8);
}

TEST(parse_rejects_a_word_carrying_a_digit_that_names_no_function) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?a1]", 6);
}

TEST(parse_rejects_a_word_carrying_an_underscore_that_names_no_function) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?a_b]", 7);
}

// RFC 9535 Section 2.4.1 follows a function name with its parentheses, which
// an input that stops on the name never reaches
TEST(parse_rejects_a_negated_function_name_that_ends_the_input) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?!length", 11);
}

// RFC 9535 Section 2.4.1 separates arguments with commas and closes them
// with a parenthesis, so a second argument standing on its own closes
// nothing
TEST(parse_rejects_an_argument_list_missing_its_separator) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?length(@.a x)]", 15);
}

// RFC 9535 Section 2.4.4 declares the length parameter as a value, which a
// number literal is one of
TEST(jsonpath_parse_length_of_a_negative_number_literal) {
  EXPECT_JSONPATH_VALID("$[?length(-1) == 1]");
}

TEST(parse_rejects_an_argument_opening_with_a_capital) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?length(True)]", 11);
}

// RFC 9535 Section 2.4.6 declares both match parameters as values, and
// Section 2.4.3 holds a query handed to such a parameter to selecting at
// most one node
TEST(parse_rejects_match_over_a_query_that_selects_many_nodes) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?match(@.*, 'a')]", 19);
}

TEST(parse_rejects_match_against_a_query_that_selects_many_nodes) {
  EXPECT_JSONPATH_PARSE_ERROR("$[?match(@.a, @.*)]", 19);
}
