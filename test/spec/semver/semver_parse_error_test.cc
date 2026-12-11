#include <sourcemeta/core/semver.h>
#include <sourcemeta/core/test.h>

#include <exception>   // std::exception
#include <string_view> // std::string_view

#define EXPECT_SEMVER_ERROR(input, expected_column)                            \
  try {                                                                        \
    sourcemeta::core::SemVer{(input)};                                         \
    FAIL();                                                                    \
  } catch (const sourcemeta::core::SemVerParseError &error) {                  \
    EXPECT_STREQ(error.what(), "The input is not a valid Semantic Version");   \
    EXPECT_EQ(error.column(), expected_column);                                \
  } catch (const std::exception &) {                                           \
    FAIL();                                                                    \
  }

#define EXPECT_SEMVER_OVERFLOW(input)                                          \
  try {                                                                        \
    sourcemeta::core::SemVer{(input)};                                         \
    FAIL();                                                                    \
  } catch (const sourcemeta::core::SemVerOverflowError &error) {               \
    EXPECT_STREQ(error.what(),                                                 \
                 "The numeric component of the Semantic Version overflows");   \
  } catch (const std::exception &) {                                           \
    FAIL();                                                                    \
  }

struct SemVerParseError {
  std::string_view name;
  std::string_view value;
  std::size_t column;
};

TEST_TABLE(
    SemVerParseError, {.name = "empty", .value = "", .column = 1},
    {.name = "leading_space", .value = " 1.2.3", .column = 1},
    {.name = "trailing_space", .value = "1.2.3 ", .column = 6},
    {.name = "inner_space", .value = "1. 2.3", .column = 3},
    {.name = "newline", .value = "1.2.3\n", .column = 6},
    {.name = "tab", .value = "\t1.2.3", .column = 1},
    {.name = "major_only", .value = "1", .column = 2},
    {.name = "major_minor_only", .value = "1.2", .column = 4},
    {.name = "four_components", .value = "1.2.3.4", .column = 6},
    {.name = "trailing_dot", .value = "1.2.3.", .column = 6},
    {.name = "leading_dot", .value = ".1.2.3", .column = 1},
    {.name = "double_dot", .value = "1..2.3", .column = 3},
    {.name = "empty_major", .value = ".2.3", .column = 1},
    {.name = "empty_minor", .value = "1..3", .column = 3},
    {.name = "empty_patch", .value = "1.2.", .column = 5},
    {.name = "leading_zero_major", .value = "01.2.3", .column = 1},
    {.name = "leading_zero_minor", .value = "1.02.3", .column = 3},
    {.name = "leading_zero_patch", .value = "1.2.03", .column = 5},
    {.name = "leading_zeros_all", .value = "01.02.03", .column = 1},
    {.name = "leading_zero_major_large", .value = "012.2.3", .column = 1},
    {.name = "v_prefix", .value = "v1.2.3", .column = 1},
    {.name = "V_prefix", .value = "V1.2.3", .column = 1},
    {.name = "equals_prefix", .value = "=1.2.3", .column = 1},
    {.name = "negative", .value = "-1.2.3", .column = 1},
    {.name = "text_suffix", .value = "1.2.3abc", .column = 6},
    {.name = "alpha_in_major", .value = "a.2.3", .column = 1},
    {.name = "alpha_in_minor", .value = "1.b.3", .column = 3},
    {.name = "alpha_in_patch", .value = "1.2.c", .column = 5},
    {.name = "empty_build", .value = "1.2.3+", .column = 7},
    {.name = "empty_pre_release", .value = "1.2.3-", .column = 7},
    {.name = "pre_release_empty_identifier",
     .value = "1.2.3-alpha..1",
     .column = 7},
    {.name = "pre_release_leading_zero_numeric",
     .value = "1.2.3-01",
     .column = 7},
    {.name = "pre_release_leading_zero_numeric_large",
     .value = "1.2.3-012",
     .column = 7},
    {.name = "pre_release_leading_zero_in_dotted",
     .value = "1.2.3-alpha.01",
     .column = 7},
    {.name = "pre_release_illegal_char", .value = "1.2.3-alpha#", .column = 7},
    {.name = "pre_release_exclamation", .value = "1.2.3-alpha!", .column = 7},
    {.name = "pre_release_space", .value = "1.2.3-alpha beta", .column = 7},
    {.name = "pre_release_trailing_dot", .value = "1.2.3-alpha.", .column = 7},
    {.name = "pre_release_leading_dot", .value = "1.2.3-.alpha", .column = 7},
    {.name = "build_empty_identifier", .value = "1.2.3+build..1", .column = 7},
    {.name = "build_illegal_char", .value = "1.2.3+build!", .column = 7},
    {.name = "build_trailing_dot", .value = "1.2.3+build.", .column = 7},
    {.name = "build_leading_dot", .value = "1.2.3+.build", .column = 7},
    {.name = "build_space", .value = "1.2.3+build 1", .column = 7},
    {.name = "just_dots", .value = "..", .column = 1},
    {.name = "text", .value = "not-a-version", .column = 1},
    {.name = "negative_major", .value = "-1.0.0", .column = 1},
    {.name = "star", .value = "*.0.0", .column = 1},
    {.name = "x_range", .value = "1.x.0", .column = 3},
    {.name = "unicode", .value = "1.0.0-\xc3\xa9", .column = 7},
    {.name = "pre_release_000", .value = "1.0.0-000", .column = 7},
    {.name = "pre_release_00", .value = "1.0.0-00", .column = 7},
    {.name = "underscore_in_build", .value = "1.2.3+build_1", .column = 7},
    {.name = "underscore_in_pre_release",
     .value = "1.2.3-alpha_1",
     .column = 7},
    {.name = "at_sign", .value = "1.2.3-alpha@1", .column = 7},
    {.name = "hello_world", .value = "hello, world", .column = 1},
    {.name = "xyz", .value = "xyz", .column = 1},
    {.name = "pre_release_plus_in_middle",
     .value = "1.2.3-alpha+beta+gamma",
     .column = 13},
    {.name = "empty_first_pre_release_dot", .value = "1.2.3-.", .column = 7},
    {.name = "empty_trailing_pre_release_dot",
     .value = "1.2.3-a.",
     .column = 7},
    {.name = "empty_middle_pre_release", .value = "1.2.3-a..b", .column = 7},
    {.name = "empty_first_build_dot", .value = "1.2.3+.", .column = 7},
    {.name = "empty_middle_build", .value = "1.2.3+a..b", .column = 7},
    {.name = "empty_trailing_build_dot", .value = "1.2.3+a.", .column = 7},
    {.name = "pre_release_leading_zero_007", .value = "1.0.0-007", .column = 7},
    {.name = "pre_release_leading_zero_01", .value = "1.0.0-01", .column = 7},
    {.name = "leading_zero_long_is_parse_error_not_overflow",
     .value = "09999999999999999999999.0.0",
     .column = 1},
    {.name = "major_then_pre_release", .value = "1-alpha", .column = 2},
    {.name = "major_minor_then_build", .value = "1.2+build", .column = 4}) {
  EXPECT_SEMVER_ERROR(test_case.value, test_case.column);
}

struct SemVerOverflow {
  std::string_view name;
  std::string_view value;
};

TEST_TABLE(SemVerOverflow,
           {.name = "overflow_major", .value = "99999999999999999999.0.0"},
           {.name = "overflow_minor", .value = "0.99999999999999999999.0"},
           {.name = "overflow_patch", .value = "0.0.99999999999999999999"},
           {.name = "overflow_major_boundary",
            .value = "18446744073709551616.0.0"}) {
  EXPECT_SEMVER_OVERFLOW(test_case.value);
}

TEST(overflow_major_boundary_column) {
  try {
    sourcemeta::core::SemVer{"18446744073709551616.0.0"};
    FAIL();
  } catch (const sourcemeta::core::SemVerOverflowError &error) {
    EXPECT_EQ(error.column(), 20);
  } catch (const std::exception &) {
    FAIL();
  }
}

TEST(overflow_from_returns_nullopt) {
  EXPECT_FALSE(
      sourcemeta::core::SemVer::from("99999999999999999999.0.0").has_value());
}
