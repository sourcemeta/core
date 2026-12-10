#include <sourcemeta/core/test.h>
#include <sourcemeta/core/unicode.h>

#include <string_view> // std::string_view

struct Ucschar {
  std::string_view name;
  char32_t codepoint;
  bool expected;
};

TEST_TABLE(
    Ucschar,

    // ASCII range is excluded from ucschar (those are in the URI ASCII set)
    {.name = "ascii_letter_excluded", .codepoint = U'A', .expected = false},
    {.name = "ascii_digit_excluded", .codepoint = U'0', .expected = false},
    {.name = "null_excluded", .codepoint = 0x0000, .expected = false},
    {.name = "c0_control_excluded", .codepoint = 0x001F, .expected = false},
    {.name = "latin1_below_a0_excluded",
     .codepoint = 0x009F,
     .expected = false},

    // BMP non-ASCII letters are in ucschar
    {.name = "nbsp_lower_bound", .codepoint = 0x00A0, .expected = true},
    {.name = "latin_extended", .codepoint = 0x00C0, .expected = true},
    {.name = "greek_alpha", .codepoint = 0x03B1, .expected = true},
    {.name = "hebrew_alef", .codepoint = 0x05D0, .expected = true},
    {.name = "han_zhong", .codepoint = 0x4E2D, .expected = true},
    {.name = "before_surrogates", .codepoint = 0xD7FF, .expected = true},

    // Surrogates are excluded
    // U+D800 is a high (leading) surrogate
    {.name = "surrogate_high_excluded", .codepoint = 0xD800, .expected = false},

    // U+DFFF is a low (trailing) surrogate
    {.name = "surrogate_low_excluded", .codepoint = 0xDFFF, .expected = false},

    // BMP private use area is iprivate, not ucschar
    {.name = "bmp_private_use_excluded",
     .codepoint = 0xE000,
     .expected = false},
    {.name = "bmp_private_use_top_excluded",
     .codepoint = 0xF8FF,
     .expected = false},

    // Compatibility ideographs gap
    {.name = "before_compatibility_excluded",
     .codepoint = 0xF8FF,
     .expected = false},
    {.name = "compatibility_lower_bound",
     .codepoint = 0xF900,
     .expected = true},
    {.name = "compatibility_upper_bound",
     .codepoint = 0xFDCF,
     .expected = true},

    // Arabic presentation forms-A noncharacters gap
    {.name = "fdd0_noncharacter_excluded",
     .codepoint = 0xFDD0,
     .expected = false},
    {.name = "fdef_noncharacter_excluded",
     .codepoint = 0xFDEF,
     .expected = false},
    {.name = "after_fdef_gap", .codepoint = 0xFDF0, .expected = true},
    {.name = "ffef_upper_bound", .codepoint = 0xFFEF, .expected = true},

    // End-of-plane-0 noncharacters
    {.name = "fff0_excluded", .codepoint = 0xFFF0, .expected = false},
    {.name = "fffe_excluded", .codepoint = 0xFFFE, .expected = false},
    {.name = "ffff_excluded", .codepoint = 0xFFFF, .expected = false},

    // Supplementary planes 1..13 each allow 0..FFFD
    {.name = "plane1_lower_bound", .codepoint = 0x10000, .expected = true},
    {.name = "plane1_upper_bound", .codepoint = 0x1FFFD, .expected = true},
    {.name = "plane1_fffe_excluded", .codepoint = 0x1FFFE, .expected = false},
    {.name = "plane1_ffff_excluded", .codepoint = 0x1FFFF, .expected = false},
    {.name = "plane2", .codepoint = 0x20000, .expected = true},
    {.name = "plane13_upper_bound", .codepoint = 0xDFFFD, .expected = true},

    // Plane 14 starts at offset 0x1000 (E1000), not E0000
    {.name = "plane14_e0000_excluded", .codepoint = 0xE0000, .expected = false},
    {.name = "plane14_e0fff_excluded", .codepoint = 0xE0FFF, .expected = false},
    {.name = "plane14_lower_bound", .codepoint = 0xE1000, .expected = true},
    {.name = "plane14_upper_bound", .codepoint = 0xEFFFD, .expected = true},

    // Planes 15 and 16 are iprivate, not ucschar
    {.name = "plane15_excluded", .codepoint = 0xF0000, .expected = false},
    {.name = "plane16_excluded", .codepoint = 0x100000, .expected = false},
    {.name = "beyond_max_codepoint",
     .codepoint = 0x110000,
     .expected = false}) {
  EXPECT_EQ(sourcemeta::core::is_ucschar(test_case.codepoint),
            test_case.expected);
}
