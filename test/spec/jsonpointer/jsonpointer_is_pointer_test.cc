#include <sourcemeta/core/jsonpointer.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

// RFC 6901 Section 3 defines a JSON Pointer as a Unicode string, so these cases
// pin the UTF-8 encoding of its reference tokens rather than their grammar
struct IsPointer {
  std::string_view name;
  std::string_view value;
  bool expected;
};

TEST_TABLE(IsPointer,
           {.name = "valid_two_byte_sequence",
            .value = "/caf\xC3\xA9",
            .expected = true},
           {.name = "valid_three_byte_sequence",
            .value = "/\xE2\x82\xAC",
            .expected = true},
           {.name = "valid_four_byte_sequence",
            .value = "/\xF0\x9F\x98\x80",
            .expected = true},
           {.name = "valid_highest_code_point",
            .value = "/\xF4\x8F\xBF\xBF",
            .expected = true},
           {.name = "valid_multibyte_sequence_next_to_escapes",
            .value = "/~0\xC3\xA9~1",
            .expected = true},
           {.name = "invalid_truncated_two_byte_sequence",
            .value = "/\xC3",
            .expected = false},
           {.name = "invalid_truncated_four_byte_sequence",
            .value = "/\xF0\x9F\x98",
            .expected = false},
           {.name = "invalid_lone_continuation_byte",
            .value = "/\x80",
            .expected = false},
           {.name = "invalid_byte_that_never_appears_in_utf8",
            .value = "/\xFF",
            .expected = false},
           {.name = "invalid_overlong_encoding_of_slash",
            .value = "/\xC0\xAF",
            .expected = false},
           {.name = "invalid_encoded_surrogate",
            .value = "/\xED\xA0\x80",
            .expected = false},
           {.name = "invalid_code_point_above_unicode_range",
            .value = "/\xF4\x90\x80\x80",
            .expected = false},
           {.name = "invalid_sequence_in_a_later_token",
            .value = "/foo/bar\xC3",
            .expected = false},
           {.name = "invalid_sequence_before_an_escape",
            .value = "/\xC3~0",
            .expected = false},
           {.name = "invalid_sequence_in_an_index_like_token",
            .value = "/0\x80",
            .expected = false}) {
  EXPECT_EQ(sourcemeta::core::is_pointer(test_case.value), test_case.expected);
}
