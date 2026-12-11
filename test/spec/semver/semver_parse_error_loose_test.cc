#include <sourcemeta/core/semver.h>
#include <sourcemeta/core/test.h>

#include <exception>   // std::exception
#include <string_view> // std::string_view

#define EXPECT_LOOSE_ERROR(input, expected_column)                             \
  try {                                                                        \
    sourcemeta::core::SemVer{(input), sourcemeta::core::SemVer::Mode::Loose};  \
    FAIL();                                                                    \
  } catch (const sourcemeta::core::SemVerParseError &error) {                  \
    EXPECT_EQ(error.column(), expected_column);                                \
  } catch (const std::exception &) {                                           \
    FAIL();                                                                    \
  }

struct LooseParseError {
  std::string_view name;
  std::string_view value;
  std::size_t column;
};

TEST_TABLE(
    LooseParseError, {.name = "empty", .value = "", .column = 1},
    {.name = "v_only", .value = "v", .column = 2},
    {.name = "V_only", .value = "V", .column = 2},
    {.name = "v_dot", .value = "v.1.2", .column = 2},
    {.name = "double_v", .value = "vv1.2.3", .column = 2},
    {.name = "leading_zero_major", .value = "01.2.3", .column = 1},
    {.name = "v_leading_zero_major", .value = "v01.2.3", .column = 2},
    {.name = "leading_zero_minor", .value = "1.02", .column = 3},
    {.name = "v_leading_zero_minor", .value = "v1.02", .column = 4},
    {.name = "leading_zero_patch", .value = "1.2.03", .column = 5},
    {.name = "four_components", .value = "1.2.3.4", .column = 6},
    {.name = "v_four_components", .value = "v1.2.3.4", .column = 7},
    {.name = "empty_pre_release", .value = "1.2.3-", .column = 7},
    {.name = "v_empty_pre_release", .value = "v1.2.3-", .column = 8},
    {.name = "empty_build", .value = "1.2.3+", .column = 7},
    {.name = "v_empty_build", .value = "v1.2.3+", .column = 8},
    {.name = "pre_release_leading_zero", .value = "1.2.3-01", .column = 7},
    {.name = "pre_release_illegal_char", .value = "1.2.3-alpha#", .column = 7},
    {.name = "leading_space", .value = " v1.2.3", .column = 1},
    {.name = "trailing_space", .value = "v1.2.3 ", .column = 7},
    {.name = "v_negative", .value = "v-1.2.3", .column = 2},
    {.name = "major_only_empty_pre_release", .value = "1-", .column = 3},
    {.name = "major_only_empty_build", .value = "1+", .column = 3},
    {.name = "major_minor_empty_pre_release", .value = "1.2-", .column = 5},
    {.name = "major_minor_empty_build", .value = "1.2+", .column = 5},
    {.name = "major_then_letter", .value = "1x", .column = 2},
    {.name = "major_minor_then_letter", .value = "1.2x", .column = 4}) {
  EXPECT_LOOSE_ERROR(test_case.value, test_case.column);
}
