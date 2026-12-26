#include <sourcemeta/core/json.h>
#include <sourcemeta/core/jsonpointer.h>
#include <sourcemeta/core/test.h>

#include <exception>   // std::exception
#include <string_view> // std::string_view

using namespace std::literals::string_view_literals;

#define EXPECT_POINTER_PARSE_ERROR(input, expected_column)                     \
  try {                                                                        \
    sourcemeta::core::to_pointer(input);                                       \
    FAIL();                                                                    \
  } catch (const sourcemeta::core::PointerParseError &error) {                 \
    EXPECT_EQ(error.column(), expected_column);                                \
  } catch (const std::exception &) {                                           \
    FAIL();                                                                    \
  }

struct PointerParseError {
  std::string_view name;
  std::string_view value;
  std::size_t column;
};

TEST_TABLE(
    PointerParseError,
    {.name = "missing_initial_slash", .value = "1", .column = 1},
    {.name = "tilde", .value = "/~", .column = 3},
    {.name = "tilde_2", .value = "/~2", .column = 3},
    {.name = "tilde_tilde", .value = "/~~", .column = 3},
    {.name = "foo_tilde", .value = "/foo~", .column = 6},
    {.name = "index_foo_tilde", .value = "/123/foo~", .column = 10},
    {.name = "zero_index_foo_tilde", .value = "/0/foo~", .column = 8},
    {.name = "slash_slash_foo_tilde", .value = "//foo~", .column = 7},
    {.name = "foo_tilde_2", .value = "/foo~2", .column = 6},
    {.name = "foo_tilde_tilde", .value = "/foo~~", .column = 6},
    {.name = "invalid_tilde_3", .value = "/~3", .column = 3},
    {.name = "invalid_tilde_9", .value = "/~9", .column = 3},
    {.name = "invalid_tilde_letter", .value = "/~a", .column = 3},
    {.name = "invalid_tilde_dash", .value = "/~-1", .column = 3},
    {.name = "invalid_tilde_slash", .value = "/~/", .column = 3},
    {.name = "invalid_partial_escape_1", .value = "/~0~", .column = 5},
    {.name = "invalid_partial_escape_2", .value = "/~0/~", .column = 6},
    {.name = "invalid_interior_dangling", .value = "/a~", .column = 4},
    {.name = "invalid_multitoken_dangling", .value = "/foo/bar~", .column = 10},
    {.name = "invalid_tilde_before_space", .value = "/~ ", .column = 3},
    {.name = "invalid_tilde_run", .value = "/foo~~~~~~~~", .column = 6},
    {.name = "invalid_no_slash_letter", .value = "a", .column = 1},
    {.name = "invalid_no_slash_digit", .value = "0", .column = 1},
    {.name = "invalid_no_slash_path", .value = "a/a", .column = 1},
    {.name = "invalid_no_slash_word", .value = "foo", .column = 1},
    {.name = "invalid_leading_space", .value = " /foo", .column = 1},
    {.name = "invalid_leading_tab", .value = "\011/foo", .column = 1},
    {.name = "invalid_leading_newline", .value = "\012/foo", .column = 1},
    {.name = "invalid_leading_letter_slash", .value = "x/foo", .column = 1},
    {.name = "invalid_fragment_hash", .value = "#", .column = 1},
    {.name = "invalid_fragment_hash_slash", .value = "#/", .column = 1},
    {.name = "invalid_fragment_hash_a", .value = "#a", .column = 1},
    {.name = "invalid_fragment_tail", .value = "#/foo", .column = 1},
    {.name = "invalid_fragment_tail_index", .value = "#/foo/0", .column = 1},
    {.name = "invalid_fragment_tail_escape", .value = "#/a~1b", .column = 1},
    {.name = "tilde_fullwidth_zero", .value = "/~\357\274\220", .column = 3},
    {.name = "fullwidth_solidus_leading",
     .value = "\357\274\217foo",
     .column = 1},
    // The literal operator takes its length from the literal, so the embedded
    // NUL survives
    {.name = "nul_then_dangling_tilde", .value = "/foo\000~"sv, .column = 7},
    {.name = "nul_then_bad_escape", .value = "/foo\000~2"sv, .column = 7},
    {.name = "nul_first_token_dangling", .value = "/\000~"sv, .column = 4},
    {.name = "nul_valid_escape_then_dangling",
     .value = "/a~1\000~"sv,
     .column = 7},
    {.name = "leading_nul", .value = "\000/foo"sv, .column = 1},
    {.name = "lone_nul", .value = "\000"sv, .column = 1},
    {.name = "invalid_truncated_two_byte_sequence",
     .value = "/\xC3",
     .column = 3},
    {.name = "invalid_truncated_four_byte_sequence",
     .value = "/\xF0\x9F\x98",
     .column = 5},
    {.name = "invalid_lone_continuation_byte", .value = "/\x80", .column = 2},
    {.name = "invalid_byte_that_never_appears_in_utf8",
     .value = "/\xFF",
     .column = 2},
    {.name = "invalid_overlong_encoding_of_slash",
     .value = "/\xC0\xAF",
     .column = 2},
    {.name = "invalid_encoded_surrogate",
     .value = "/\xED\xA0\x80",
     .column = 3},
    {.name = "invalid_code_point_above_unicode_range",
     .value = "/\xF4\x90\x80\x80",
     .column = 3},
    {.name = "invalid_sequence_in_a_later_token",
     .value = "/foo/bar\xC3",
     .column = 10},
    {.name = "invalid_sequence_before_an_escape",
     .value = "/\xC3~0",
     .column = 3},
    {.name = "invalid_sequence_in_an_index_like_token",
     .value = "/0\x80",
     .column = 3}) {
  EXPECT_POINTER_PARSE_ERROR(test_case.value, test_case.column);
  EXPECT_FALSE(sourcemeta::core::is_pointer(test_case.value));
}
