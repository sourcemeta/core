#include <sourcemeta/core/test.h>
#include <sourcemeta/core/uri.h>

#include <string_view> // std::string_view

struct AbsolutePathReference {
  std::string_view name;
  std::string_view value;
  bool expected;
};

TEST_TABLE(
    AbsolutePathReference,

    // RFC 3986 §4.2: "A relative reference that begins with a single slash
    // character is termed an absolute-path reference"
    {.name = "is_absolute_path_reference_root", .value = "/", .expected = true},
    {.name = "is_absolute_path_reference_single_segment",
     .value = "/schemas",
     .expected = true},
    {.name = "is_absolute_path_reference_several_segments",
     .value = "/schemas/example",
     .expected = true},

    // RFC 3986 §3.3: segment = *pchar, so a trailing empty segment is well
    // formed
    {.name = "is_absolute_path_reference_trailing_slash",
     .value = "/schemas/",
     .expected = true},

    // RFC 3986 §4.2: a reference beginning with two slashes is a network-path
    // reference, which resolves against another authority
    {.name = "is_absolute_path_reference_network_path",
     .value = "//example.com/evil",
     .expected = false},
    {.name = "is_absolute_path_reference_two_slashes_alone",
     .value = "//",
     .expected = false},
    {.name = "is_absolute_path_reference_empty",
     .value = "",
     .expected = false},

    // RFC 3986 §4.2: a reference not beginning with a slash is a relative-path
    // reference
    {.name = "is_absolute_path_reference_relative_path",
     .value = "schemas",
     .expected = false},
    {.name = "is_absolute_path_reference_absolute_uri",
     .value = "https://example.com/evil",
     .expected = false},
    {.name = "is_absolute_path_reference_scheme_relative_without_slash",
     .value = "https:/evil",
     .expected = false},

    // RFC 3986 §3.3: the backslash is not a pchar, and a browser folds it to a
    // slash, which would make this a network-path reference
    {.name = "is_absolute_path_reference_backslash_after_slash",
     .value = "/\\example.com",
     .expected = false},
    {.name = "is_absolute_path_reference_leading_backslashes",
     .value = "\\\\example.com",
     .expected = false},
    {.name = "is_absolute_path_reference_backslash_within_a_segment",
     .value = "/a\\b",
     .expected = false},

    // RFC 3986 §4.2: relative-ref = relative-part [ "?" query ] [ "#" fragment
    // ]
    {.name = "is_absolute_path_reference_with_a_query",
     .value = "/schemas?page=2",
     .expected = true},
    {.name = "is_absolute_path_reference_with_a_fragment",
     .value = "/schemas#section",
     .expected = true},
    {.name = "is_absolute_path_reference_with_a_query_and_a_fragment",
     .value = "/schemas?page=2#section",
     .expected = true},
    {.name = "is_absolute_path_reference_with_an_empty_query",
     .value = "/schemas?",
     .expected = true},
    {.name = "is_absolute_path_reference_with_an_empty_fragment",
     .value = "/schemas#",
     .expected = true},

    // RFC 3986 §3.4: query = *( pchar / "/" / "?" )
    {.name = "is_absolute_path_reference_query_admits_slashes_and_questions",
     .value = "/a?b=/c?d=e",
     .expected = true},

    // RFC 3986 §3.5: fragment = *( pchar / "/" / "?" )
    {.name = "is_absolute_path_reference_fragment_admits_slashes_and_questions",
     .value = "/a#b/c?d",
     .expected = true},

    // RFC 3986 §3.5: the number sign is not admitted within a fragment, so only
    // the first one delimits
    {.name = "is_absolute_path_reference_second_number_sign",
     .value = "/a#b#c",
     .expected = false},

    // RFC 3986 §2.1: pct-encoded = "%" HEXDIG HEXDIG
    {.name = "is_absolute_path_reference_percent_encoded",
     .value = "/a%20b",
     .expected = true},
    {.name = "is_absolute_path_reference_percent_encoded_lowercase",
     .value = "/a%2fb",
     .expected = true},
    {.name = "is_absolute_path_reference_bare_percent",
     .value = "/a%",
     .expected = false},
    {.name = "is_absolute_path_reference_truncated_percent_encoding",
     .value = "/a%2",
     .expected = false},
    {.name = "is_absolute_path_reference_non_hexadecimal_percent_encoding",
     .value = "/a%zz",
     .expected = false},
    {.name = "is_absolute_path_reference_second_percent_digit_not_hexadecimal",
     .value = "/a%2z",
     .expected = false},
    {.name = "is_absolute_path_reference_percent_encoding_in_a_query",
     .value = "/a?b=%20",
     .expected = true},
    {.name = "is_absolute_path_reference_bare_percent_in_a_fragment",
     .value = "/a#%",
     .expected = false},

    // RFC 3986 §3.3: pchar = unreserved / pct-encoded / sub-delims / ":" / "@"
    {.name = "is_absolute_path_reference_unreserved_characters",
     .value = "/aZ9-._~",
     .expected = true},
    {.name = "is_absolute_path_reference_sub_delimiters",
     .value = "/a!$&'()*+,;=",
     .expected = true},
    {.name = "is_absolute_path_reference_colon_and_at_sign",
     .value = "/a:b@c",
     .expected = true},
    {.name = "is_absolute_path_reference_space",
     .value = "/a b",
     .expected = false},
    {.name = "is_absolute_path_reference_control_character",
     .value = "/a\x01"
              "b",
     .expected = false},
    {.name = "is_absolute_path_reference_carriage_return",
     .value = "/a\r\nb",
     .expected = false},
    {.name = "is_absolute_path_reference_delete_character",
     .value = "/a\x7f",
     .expected = false},
    {.name = "is_absolute_path_reference_non_ascii",
     .value = "/a\xc3\xa9",
     .expected = false},

    // Every one of these is outside pchar, so a faithful validator refuses
    // them where a permissive one would let them reach a Location header
    // unencoded
    {.name = "is_absolute_path_reference_less_than_sign",
     .value = "/a<b",
     .expected = false},
    {.name = "is_absolute_path_reference_greater_than_sign",
     .value = "/a>b",
     .expected = false},
    {.name = "is_absolute_path_reference_quotation_mark",
     .value = "/a\"b",
     .expected = false},
    {.name = "is_absolute_path_reference_left_curly_bracket",
     .value = "/a{b",
     .expected = false},
    {.name = "is_absolute_path_reference_right_curly_bracket",
     .value = "/a}b",
     .expected = false},
    {.name = "is_absolute_path_reference_vertical_line",
     .value = "/a|b",
     .expected = false},
    {.name = "is_absolute_path_reference_circumflex_accent",
     .value = "/a^b",
     .expected = false},
    {.name = "is_absolute_path_reference_grave_accent",
     .value = "/a`b",
     .expected = false},
    {.name = "is_absolute_path_reference_left_square_bracket",
     .value = "/a[b",
     .expected = false},
    {.name = "is_absolute_path_reference_right_square_bracket",
     .value = "/a]b",
     .expected = false},

    // The check is syntactic and says nothing about where a reference resolves
    // within the origin, so a dot-segment is well formed and stays the
    // caller's concern
    {.name = "is_absolute_path_reference_dot_segment",
     .value = "/..",
     .expected = true},
    {.name = "is_absolute_path_reference_dot_segments_in_a_path",
     .value = "/../../etc/passwd",
     .expected = true}) {
  EXPECT_EQ(sourcemeta::core::URI::is_absolute_path_reference(test_case.value),
            test_case.expected);
}
