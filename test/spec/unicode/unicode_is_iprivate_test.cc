#include <sourcemeta/core/test.h>
#include <sourcemeta/core/unicode.h>

#include <string_view> // std::string_view
#include <vector>      // std::vector

struct IPrivate {
  std::string_view name;
  char32_t codepoint;
  bool expected;
};

TEST_TABLE(
    IPrivate,
    {.name = "ascii_letter_excluded", .codepoint = U'A', .expected = false},
    {.name = "before_bmp_private_use_excluded",
     .codepoint = 0xDFFF,
     .expected = false},

    // BMP private use area: U+E000..U+F8FF
    {.name = "bmp_lower_bound", .codepoint = 0xE000, .expected = true},
    {.name = "bmp_middle", .codepoint = 0xE800, .expected = true},
    {.name = "bmp_upper_bound", .codepoint = 0xF8FF, .expected = true},
    {.name = "just_above_bmp_excluded", .codepoint = 0xF900, .expected = false},

    // Plane 15 supplementary private use: U+F0000..U+FFFFD
    {.name = "plane15_lower_bound", .codepoint = 0xF0000, .expected = true},
    {.name = "plane15_middle", .codepoint = 0xF8000, .expected = true},
    {.name = "plane15_upper_bound", .codepoint = 0xFFFFD, .expected = true},
    {.name = "plane15_fffe_excluded", .codepoint = 0xFFFFE, .expected = false},
    {.name = "plane15_ffff_excluded", .codepoint = 0xFFFFF, .expected = false},

    // Plane 16 supplementary private use: U+100000..U+10FFFD
    {.name = "plane16_lower_bound", .codepoint = 0x100000, .expected = true},
    {.name = "plane16_middle", .codepoint = 0x108000, .expected = true},
    {.name = "plane16_upper_bound", .codepoint = 0x10FFFD, .expected = true},
    {.name = "plane16_fffe_excluded", .codepoint = 0x10FFFE, .expected = false},
    {.name = "beyond_max_codepoint", .codepoint = 0x110000, .expected = false},

    // Plane 14 (ucschar) is not iprivate
    {.name = "plane14_excluded", .codepoint = 0xE1000, .expected = false},

    // BMP non-ASCII letters are not iprivate
    {.name = "latin_extended_excluded", .codepoint = 0x00C0, .expected = false},
    {.name = "han_excluded", .codepoint = 0x4E2D, .expected = false}) {
  EXPECT_EQ(sourcemeta::core::is_iprivate(test_case.codepoint),
            test_case.expected);
}

// The last plane of private use ends at U+10FFFD, so the two noncharacters
// past it are not private use. The value is built at runtime so the answer
// comes from the code that ships rather than from constant evaluation
TEST(past_the_last_plane_of_private_use_excluded) {
  std::vector<char32_t> codepoints{0x10FFFE, 0x10FFFF};
  EXPECT_FALSE(sourcemeta::core::is_iprivate(codepoints.at(0)));
  EXPECT_FALSE(sourcemeta::core::is_iprivate(codepoints.at(1)));
}
