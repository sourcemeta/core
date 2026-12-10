#include <sourcemeta/core/css.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

struct CSS2ColorKeyword {
  std::string_view name;
  std::string_view value;
  bool expected;
};

TEST_TABLE(
    CSS2ColorKeyword, {.name = "valid_aqua", .value = "aqua", .expected = true},
    {.name = "valid_black", .value = "black", .expected = true},
    {.name = "valid_blue", .value = "blue", .expected = true},
    {.name = "valid_fuchsia", .value = "fuchsia", .expected = true},
    {.name = "valid_gray", .value = "gray", .expected = true},
    {.name = "valid_green", .value = "green", .expected = true},
    {.name = "valid_lime", .value = "lime", .expected = true},
    {.name = "valid_maroon", .value = "maroon", .expected = true},
    {.name = "valid_navy", .value = "navy", .expected = true},
    {.name = "valid_olive", .value = "olive", .expected = true},
    {.name = "valid_orange", .value = "orange", .expected = true},
    {.name = "valid_purple", .value = "purple", .expected = true},
    {.name = "valid_red", .value = "red", .expected = true},
    {.name = "valid_silver", .value = "silver", .expected = true},
    {.name = "valid_teal", .value = "teal", .expected = true},
    {.name = "valid_white", .value = "white", .expected = true},
    {.name = "valid_yellow", .value = "yellow", .expected = true},
    {.name = "valid_uppercase_red", .value = "RED", .expected = true},
    {.name = "valid_mixed_case_fuchsia", .value = "FuChSiA", .expected = true},
    {.name = "invalid_unknown_puce", .value = "puce", .expected = false},
    {.name = "invalid_underscore_dash",
     .value = "light_grayish_red-violet",
     .expected = false},
    {.name = "invalid_empty", .value = "", .expected = false},
    {.name = "invalid_leading_space", .value = " red", .expected = false},
    {.name = "invalid_trailing_space", .value = "red ", .expected = false},
    {.name = "invalid_transparent", .value = "transparent", .expected = false},
    {.name = "invalid_system_color", .value = "ButtonFace", .expected = false},
    {.name = "invalid_extended_x11", .value = "papayawhip", .expected = false},
    {.name = "invalid_hex_value", .value = "#C89", .expected = false}) {
  EXPECT_EQ(sourcemeta::core::is_css2_color_keyword(test_case.value),
            test_case.expected);
}
