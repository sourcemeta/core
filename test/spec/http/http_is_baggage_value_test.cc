#include <sourcemeta/core/http_baggage.h>
#include <sourcemeta/core/test.h>

#include <cstddef>     // std::size_t
#include <string>      // std::string
#include <string_view> // std::string_view

using namespace std::literals::string_view_literals;

struct BaggageValue {
  std::string_view name;
  std::string_view value;
  bool expected;
};

TEST_TABLE(
    BaggageValue, {.name = "a_plain_value", .value = "alice", .expected = true},

    // The value production counts zero or more octets, so nothing at all is a
    // value, where a tracestate value has to end in a mandatory non-blank
    // character and so cannot be empty
    // https://www.w3.org/TR/baggage/#value
    // https://www.w3.org/TR/trace-context/#value
    {.name = "an_empty_value_is_accepted", .value = "", .expected = true},

    // The permitted octets leave out whitespace, so a space has to be encoded
    // https://www.w3.org/TR/baggage/#definition
    {.name = "a_space_is_rejected", .value = "DF 28", .expected = false},
    {.name = "an_encoded_space_is_accepted",
     .value = "DF%2028",
     .expected = true},

    // "The uppercase hexadecimal digits 'A' through 'F' are equivalent to the
    // lowercase digits 'a' through 'f', respectively", so an escape is read in
    // either case
    // https://www.rfc-editor.org/rfc/rfc3986#section-2.1
    {.name = "a_lowercase_escape_is_accepted",
     .value = "%3b%2c",
     .expected = true},
    {.name = "an_uppercase_escape_is_accepted",
     .value = "%3B%2C",
     .expected = true},

    // A comma separates members, so a comma inside a value has to be
    // percent-encoded, and a value may carry as many of them as it likes
    // https://www.w3.org/TR/baggage/#definition
    {.name = "an_encoded_comma_is_accepted",
     .value = "a%2Cb",
     .expected = true},
    {.name = "several_encoded_commas_are_accepted",
     .value = "a%2Cb%2Cc%2C",
     .expected = true},
    {.name = "a_null_byte_is_rejected", .value = "a\0b"sv, .expected = false},
    {.name = "an_encoded_non_ascii_character_is_accepted",
     .value = "Am%C3%A9lie",
     .expected = true},

    // The grammar's own comment lists what the octet ranges leave out, and the
    // double quote, the comma, the semicolon and the backslash are four of them
    // https://www.w3.org/TR/baggage/#definition
    {.name = "a_double_quote_is_rejected",
     .value = "say\"what",
     .expected = false},
    {.name = "a_comma_is_rejected", .value = "a,b", .expected = false},
    {.name = "a_semicolon_is_rejected", .value = "a;b", .expected = false},
    {.name = "a_backslash_is_rejected",
     .value = "back\\slash",
     .expected = false},
    {.name = "a_tab_is_rejected", .value = "a\tb", .expected = false},
    {.name = "a_newline_is_rejected", .value = "a\nb", .expected = false},
    {.name = "a_delete_is_rejected",
     .value = "a\x7f"
              "b",
     .expected = false},
    {.name = "a_byte_above_ascii_is_rejected",
     .value = "caf\xc3\xa9",
     .expected = false},

    // "Note, value MAY contain any number of the equal sign (U+003D) code
    // points" https://www.w3.org/TR/baggage/#value
    {.name = "an_equals_sign_is_accepted", .value = "a=b=c", .expected = true},

    // A percent is inside the permitted octet ranges, so the grammar alone
    // would admit a bare one. This is stricter on the strength of the prose:
    // "The percent code point (U+0025) MUST be percent-encoded"
    // https://www.w3.org/TR/baggage/#value
    {.name = "a_bare_percent_is_rejected", .value = "100%", .expected = false},
    {.name = "an_encoded_percent_is_accepted",
     .value = "100%25",
     .expected = true},
    {.name = "a_non_hexadecimal_escape_is_rejected",
     .value = "%ZZ",
     .expected = false},
    {.name = "a_truncated_escape_is_rejected",
     .value = "%A",
     .expected = false},
    {.name = "an_escape_at_the_end_is_rejected",
     .value = "a%",
     .expected = false}) {
  EXPECT_EQ(sourcemeta::core::http_is_baggage_value(test_case.value),
            test_case.expected);
}

// A value is not capped by the grammar, and the byte figure in the limits is
// about what a platform must propagate rather than what is well formed
// https://www.w3.org/TR/baggage/#limits
// A value is not capped by the grammar, and the byte figure in the limits is
// about what a platform must propagate rather than what is well formed, so the
// case that says so states a count rather than a value anyone would write out
// https://www.w3.org/TR/baggage/#limits
struct BaggageValueLength {
  std::string_view name;
  std::size_t length;
  bool expected;
};

TEST_TABLE(BaggageValueLength, {.name = "a_very_long_value_is_accepted",
                                .length = 9000,
                                .expected = true}) {
  EXPECT_EQ(sourcemeta::core::http_is_baggage_value(
                std::string(test_case.length, 'x')),
            test_case.expected);
}
