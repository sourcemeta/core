#include <sourcemeta/core/test.h>
#include <sourcemeta/core/uritemplate.h>

#include <string_view> // std::string_view

using namespace std::literals::string_view_literals;

#define EXPECT_URITEMPLATE_PARSE_ERROR(input, expected_column)                 \
  try {                                                                        \
    const sourcemeta::core::URITemplate uri_template{input};                   \
    FAIL();                                                                    \
  } catch (const sourcemeta::core::URITemplateParseError &error) {             \
    EXPECT_STREQ(error.what(), "The input is not a valid URI Template");       \
    EXPECT_EQ(error.column(), expected_column);                                \
  } catch (...) {                                                              \
    FAIL();                                                                    \
  }                                                                            \
  EXPECT_FALSE(sourcemeta::core::URITemplate::is_uritemplate(input))

struct URITemplateParseError {
  std::string_view name;
  std::string_view value;
  std::size_t column;
};

TEST_TABLE(
    URITemplateParseError,
    {.name = "unclosed_brace", .value = "{var", .column = 1},
    {.name = "unclosed_brace_at_end", .value = "foo{", .column = 4},
    {.name = "empty_variable", .value = "{}", .column = 2},
    {.name = "unmatched_close_brace", .value = "foo}bar", .column = 4},
    {.name = "invalid_varname_start", .value = "{-var}", .column = 2},
    {.name = "invalid_character_in_varname",
     .value = "{var!name}",
     .column = 5},
    {.name = "dot_at_end", .value = "{var.}", .column = 6},
    {.name = "consecutive_dots", .value = "{foo..bar}", .column = 6},
    {.name = "incomplete_percent_encoding", .value = "{%3}", .column = 2},
    {.name = "invalid_percent_encoding", .value = "{%GG}", .column = 2},
    {.name = "reserved_expansion_empty", .value = "{+}", .column = 3},
    {.name = "reserved_expansion_unclosed", .value = "{+var", .column = 1},
    {.name = "fragment_expansion_empty", .value = "{#}", .column = 3},
    {.name = "fragment_expansion_unclosed", .value = "{#var", .column = 1},
    {.name = "variable_list_trailing_comma", .value = "{x,}", .column = 4},
    {.name = "variable_list_empty_between_commas",
     .value = "{x,,y}",
     .column = 4},
    {.name = "prefix_zero", .value = "{var:0}", .column = 6},
    {.name = "prefix_too_large", .value = "{var:10000}", .column = 10},
    {.name = "prefix_no_digits", .value = "{var:}", .column = 6},
    {.name = "reserved_operator_equals", .value = "{=var}", .column = 2},
    {.name = "reserved_operator_pipe", .value = "{|var}", .column = 2},
    {.name = "reserved_operator_exclamation", .value = "{!var}", .column = 2},
    {.name = "reserved_operator_at", .value = "{@var}", .column = 2},
    {.name = "prefix_and_explode", .value = "{var:3*}", .column = 7},
    {.name = "explode_and_prefix", .value = "{var*:3}", .column = 6},
    {.name = "variable_list_leading_comma", .value = "{,x}", .column = 2},
    {.name = "nested_open_brace", .value = "{{var}", .column = 2},
    {.name = "space_in_varname", .value = "{var name}", .column = 5},
    {.name = "space_before_varname", .value = "{ var}", .column = 2},
    {.name = "space_after_varname", .value = "{var }", .column = 5},
    {.name = "percent_at_end_of_varname", .value = "{var%}", .column = 5},
    {.name = "percent_one_hex_at_end", .value = "{var%3}", .column = 5},
    {.name = "double_explode", .value = "{var**}", .column = 6},
    {.name = "caret_in_varname", .value = "{var^name}", .column = 5},
    {.name = "backtick_in_varname", .value = "{var`name}", .column = 5},
    {.name = "backslash_in_varname", .value = "{var\\name}", .column = 5},
    {.name = "bracket_in_varname", .value = "{var[0]}", .column = 5},
    {.name = "dot_start_in_list", .value = "{x,.y}", .column = 4},
    {.name = "label_expansion_empty", .value = "{.}", .column = 3},
    {.name = "path_expansion_empty", .value = "{/}", .column = 3},
    {.name = "path_parameter_expansion_empty", .value = "{;}", .column = 3},
    {.name = "query_expansion_empty", .value = "{?}", .column = 3},
    {.name = "query_continuation_expansion_empty", .value = "{&}", .column = 3},
    {.name = "literal_space", .value = "a b", .column = 2},
    {.name = "literal_double_quote", .value = "a\"b", .column = 2},
    {.name = "literal_less_than", .value = "a<b", .column = 2},
    {.name = "literal_greater_than", .value = "a>b", .column = 2},
    {.name = "literal_backslash", .value = "a\\b", .column = 2},
    {.name = "literal_caret", .value = "a^b", .column = 2},
    {.name = "literal_backtick", .value = "a`b", .column = 2},
    {.name = "literal_pipe", .value = "a|b", .column = 2},
    {.name = "literal_delete",
     .value = "a\x7F"
              "b",
     .column = 2},
    {.name = "literal_line_feed", .value = "a\nb", .column = 2},
    {.name = "literal_carriage_return", .value = "a\rb", .column = 2},
    {.name = "literal_tab", .value = "a\tb", .column = 2},
    {.name = "literal_unit_separator",
     .value = "a\x1F"
              "b",
     .column = 2},
    {.name = "literal_percent_at_end", .value = "a%", .column = 2},
    {.name = "literal_percent_one_digit", .value = "a%4", .column = 2},
    {.name = "literal_percent_bad_second_digit", .value = "a%4G", .column = 2},
    {.name = "literal_percent_bad_first_digit", .value = "a%G4", .column = 2},
    {.name = "literal_percent_alone", .value = "%", .column = 1},
    {.name = "literal_space_at_start", .value = " {var}", .column = 1},
    {.name = "prefix_leading_zero", .value = "{var:01}", .column = 6},
    {.name = "prefix_leading_zero_four_digits",
     .value = "{var:0001}",
     .column = 6},
    {.name = "varname_dot_then_invalid", .value = "{a.-}", .column = 4},
    {.name = "open_brace_alone", .value = "{", .column = 1},
    {.name = "close_brace_alone", .value = "}", .column = 1},
    {.name = "expression_trailing_dot_joiner", .value = "{a.}", .column = 4},
    {.name = "unclosed_brace_after_expression", .value = "{a}{", .column = 4},
    {.name = "unclosed_brace_after_comma", .value = "{a,", .column = 4},
    {.name = "modifier_without_varname", .value = "{:1}", .column = 2},
    {.name = "two_prefix_modifiers", .value = "{a:1:2}", .column = 5},
    {.name = "varname_after_explode", .value = "{a*b}", .column = 4},
    {.name = "prefix_colon_not_followed_by_positive_digit",
     .value = "{a:x}",
     .column = 4},
    {.name = "reserved_expansion_with_nothing_after_the_operator",
     .value = "{+",
     .column = 3},
    {.name = "fragment_expansion_with_nothing_after_the_operator",
     .value = "{#",
     .column = 3},
    {.name = "label_expansion_with_nothing_after_the_operator",
     .value = "{.",
     .column = 3},
    {.name = "path_expansion_with_nothing_after_the_operator",
     .value = "{/",
     .column = 3},
    {.name = "path_parameter_expansion_with_nothing_after_the_operator",
     .value = "{;",
     .column = 3},
    {.name = "query_expansion_with_nothing_after_the_operator",
     .value = "{?",
     .column = 3},
    {.name = "query_continuation_expansion_with_nothing_after_the_operator",
     .value = "{&",
     .column = 3},

    // RFC 6570 Section 2.3 writes a name as `varchar *( ["."] varchar )`, so a
    // dot has to be followed by another name character and running out of input
    // leaves it with none
    {.name = "dot_at_the_end_of_the_input", .value = "{var.", .column = 6},

    // RFC 6570 Section 2.4.1 writes the prefix as `":" max-length`, so the
    // colon has to be followed by the length
    {.name = "prefix_with_nothing_after_the_colon",
     .value = "{var:",
     .column = 6},
    {.name = "prefix_read_to_the_end_of_the_input",
     .value = "{var:1",
     .column = 1},
    {.name = "prefix_of_four_digits_read_to_the_end_of_the_input",
     .value = "{var:9999",
     .column = 1},

    // RFC 6570 Section 2.1 writes a literal over the characters RFC 3987
    // Section 2.2 defines, so a byte that decodes to no character at all is
    // none of them
    {.name = "literal_with_a_lone_continuation_byte",
     .value = "a\x80",
     .column = 2},
    {.name = "literal_with_a_truncated_two_byte_sequence",
     .value = "a\xC3",
     .column = 2},
    {.name = "literal_with_a_truncated_three_byte_sequence",
     .value = "\xE2\x82",
     .column = 1},
    // The literal operator takes its length from the literal, so the embedded
    // NUL survives. The split is load-bearing, as the escape would otherwise
    // swallow the character that follows
    {.name = "literal_null",
     .value = "a\x00"
              "b"sv,
     .column = 2}) {
  EXPECT_URITEMPLATE_PARSE_ERROR(test_case.value, test_case.column);
}
