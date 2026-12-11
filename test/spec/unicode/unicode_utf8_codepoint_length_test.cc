#include <sourcemeta/core/test.h>
#include <sourcemeta/core/unicode.h>

#include <string_view> // std::string_view

using namespace std::literals::string_view_literals;

struct UTF8CodepointLength {
  std::string_view name;
  std::string_view value;
  std::size_t position;
  std::size_t expected;
};

TEST_TABLE(
    UTF8CodepointLength,
    {.name = "empty_input_returns_zero",
     .value = "",
     .position = 0,
     .expected = 0u},
    {.name = "position_at_size_returns_zero",
     .value = "A",
     .position = 1,
     .expected = 0u},
    {.name = "position_past_size_returns_zero",
     .value = "A",
     .position = 5,
     .expected = 0u},
    {.name = "ascii_letter_returns_one",
     .value = "A",
     .position = 0,
     .expected = 1u},
    {.name = "ascii_low_boundary_returns_one",
     .value = "\x01",
     .position = 0,
     .expected = 1u},
    {.name = "ascii_high_boundary_returns_one",
     .value = "\x7f",
     .position = 0,
     .expected = 1u},
    {.name = "ascii_digit_returns_one",
     .value = "0",
     .position = 0,
     .expected = 1u},
    {.name = "ascii_space_returns_one",
     .value = " ",
     .position = 0,
     .expected = 1u},

    // U+0080: \xC2\x80 (smallest 2-byte codepoint)
    {.name = "two_byte_lead_low_boundary",
     .value = "\xc2\x80",
     .position = 0,
     .expected = 2u},

    // U+07FF: \xDF\xBF (largest 2-byte codepoint)
    {.name = "two_byte_lead_high_boundary",
     .value = "\xdf\xbf",
     .position = 0,
     .expected = 2u},

    // U+03B1 GREEK SMALL ALPHA: \xCE\xB1
    {.name = "two_byte_greek_alpha",
     .value = "\xce\xb1",
     .position = 0,
     .expected = 2u},

    // U+00E9 LATIN SMALL E ACUTE: \xC3\xA9
    {.name = "two_byte_latin_e_acute",
     .value = "\xc3\xa9",
     .position = 0,
     .expected = 2u},

    // %xC0 is forbidden (overlong encoding of U+0000)
    {.name = "two_byte_overlong_c0_zero",
     .value = "\xc0\x80",
     .position = 0,
     .expected = 0u},

    // %xC1 is forbidden (overlong encoding of U+007F)
    {.name = "two_byte_overlong_c1_max",
     .value = "\xc1\xbf",
     .position = 0,
     .expected = 0u},

    // UTF8-tail = %x80-BF; \x7F is below range
    {.name = "two_byte_invalid_tail_below_range",
     .value = "\xce\x7f",
     .position = 0,
     .expected = 0u},

    // UTF8-tail = %x80-BF; \xC0 is above range
    {.name = "two_byte_invalid_tail_above_range",
     .value = "\xce\xc0",
     .position = 0,
     .expected = 0u},

    // Lead byte with no continuation
    {.name = "two_byte_truncated",
     .value = "\xce",
     .position = 0,
     .expected = 0u},

    // U+0800: \xE0\xA0\x80 (smallest 3-byte codepoint)
    {.name = "three_byte_e0_low_boundary",
     .value = "\xe0\xa0\x80",
     .position = 0,
     .expected = 3u},

    // U+0FFF: \xE0\xBF\xBF
    {.name = "three_byte_e0_high_boundary",
     .value = "\xe0\xbf\xbf",
     .position = 0,
     .expected = 3u},

    // %xE0 %x80-9F is overlong (codepoints < U+0800)
    {.name = "three_byte_e0_overlong_low",
     .value = "\xe0\x80\x80",
     .position = 0,
     .expected = 0u},

    // %xE0 %x9F is just below the valid %xA0
    {.name = "three_byte_e0_overlong_boundary",
     .value = "\xe0\x9f\xbf",
     .position = 0,
     .expected = 0u},

    // %xE0 admits %xA0-BF, so a second byte above that range is no continuation
    {.name = "three_byte_e0_above_the_continuation_range",
     .value = "\xe0\xc0\x80",
     .position = 0,
     .expected = 0u},

    // U+1000 MYANMAR: \xE1\x80\x80
    {.name = "three_byte_e1_letter",
     .value = "\xe1\x80\x80",
     .position = 0,
     .expected = 3u},

    // U+4E2D CJK 中: \xE4\xB8\xAD
    {.name = "three_byte_e4_cjk",
     .value = "\xe4\xb8\xad",
     .position = 0,
     .expected = 3u},

    // %xEC range is fully open: \xEC\xBF\xBF (U+CFFF)
    {.name = "three_byte_ec_high_boundary",
     .value = "\xec\xbf\xbf",
     .position = 0,
     .expected = 3u},

    // U+C2E4 실 (Hangul SI): \xEC\x8B\xA4
    {.name = "three_byte_ec_korean_si",
     .value = "\xec\x8b\xa4",
     .position = 0,
     .expected = 3u},

    // U+D000: \xED\x80\x80 (just below surrogate range)
    {.name = "three_byte_ed_low_boundary",
     .value = "\xed\x80\x80",
     .position = 0,
     .expected = 3u},

    // U+D7FF: \xED\x9F\xBF (the last codepoint before the surrogate range)
    {.name = "three_byte_ed_high_boundary",
     .value = "\xed\x9f\xbf",
     .position = 0,
     .expected = 3u},

    // %xED admits %x80-9F, so a second byte below that range is no continuation
    {.name = "three_byte_ed_below_the_continuation_range",
     .value = "\xed\x7f\x80",
     .position = 0,
     .expected = 0u},

    // U+D800: \xED\xA0\x80 (forbidden surrogate range)
    {.name = "three_byte_surrogate_low",
     .value = "\xed\xa0\x80",
     .position = 0,
     .expected = 0u},

    // U+DFFF: \xED\xBF\xBF (forbidden surrogate range)
    {.name = "three_byte_surrogate_high",
     .value = "\xed\xbf\xbf",
     .position = 0,
     .expected = 0u},

    // U+E000 (first codepoint after the surrogate range): \xEE\x80\x80
    {.name = "three_byte_ee_low_boundary",
     .value = "\xee\x80\x80",
     .position = 0,
     .expected = 3u},

    // U+FFFF (largest 3-byte codepoint): \xEF\xBF\xBF
    {.name = "three_byte_ef_high_boundary",
     .value = "\xef\xbf\xbf",
     .position = 0,
     .expected = 3u},
    {.name = "three_byte_truncated_one_byte",
     .value = "\xe4",
     .position = 0,
     .expected = 0u},
    {.name = "three_byte_truncated_two_bytes",
     .value = "\xe4\xb8",
     .position = 0,
     .expected = 0u},

    // Third byte must be %x80-BF
    {.name = "three_byte_invalid_third_byte",
     .value = "\xe4\xb8\x7f",
     .position = 0,
     .expected = 0u},

    // U+10000 (smallest 4-byte codepoint): \xF0\x90\x80\x80
    {.name = "four_byte_f0_low_boundary",
     .value = "\xf0\x90\x80\x80",
     .position = 0,
     .expected = 4u},

    // %xF0 %xBF\xBF\xBF (U+3FFFF)
    {.name = "four_byte_f0_high_boundary",
     .value = "\xf0\xbf\xbf\xbf",
     .position = 0,
     .expected = 4u},

    // %xF0 %x80-8F is overlong (codepoints < U+10000)
    {.name = "four_byte_f0_overlong_low",
     .value = "\xf0\x80\x80\x80",
     .position = 0,
     .expected = 0u},

    // %xF0 %x8F is just below the valid %x90
    {.name = "four_byte_f0_overlong_high_boundary",
     .value = "\xf0\x8f\xbf\xbf",
     .position = 0,
     .expected = 0u},

    // %xF0 admits %x90-BF, so a second byte above that range is no continuation
    {.name = "four_byte_f0_above_the_continuation_range",
     .value = "\xf0\xc0\x80\x80",
     .position = 0,
     .expected = 0u},

    // U+40000: \xF1\x80\x80\x80
    {.name = "four_byte_f1_low",
     .value = "\xf1\x80\x80\x80",
     .position = 0,
     .expected = 4u},

    // U+FFFFF: \xF3\xBF\xBF\xBF
    {.name = "four_byte_f3_high",
     .value = "\xf3\xbf\xbf\xbf",
     .position = 0,
     .expected = 4u},

    // U+1F600 😀: \xF0\x9F\x98\x80
    {.name = "four_byte_emoji_grinning",
     .value = "\xf0\x9f\x98\x80",
     .position = 0,
     .expected = 4u},

    // U+100000: \xF4\x80\x80\x80
    {.name = "four_byte_f4_low_boundary",
     .value = "\xf4\x80\x80\x80",
     .position = 0,
     .expected = 4u},

    // U+10FFFF (last valid Unicode codepoint): \xF4\x8F\xBF\xBF
    {.name = "four_byte_f4_high_boundary",
     .value = "\xf4\x8f\xbf\xbf",
     .position = 0,
     .expected = 4u},

    // %xF4 admits %x80-8F, so a second byte below that range is no continuation
    {.name = "four_byte_f4_below_the_continuation_range",
     .value = "\xf4\x7f\x80\x80",
     .position = 0,
     .expected = 0u},

    // %xF4 %x90+ would encode codepoints > U+10FFFF (forbidden)
    {.name = "four_byte_above_max_codepoint",
     .value = "\xf4\x90\x80\x80",
     .position = 0,
     .expected = 0u},

    // %xF4 %xBF\xBF\xBF would encode U+13FFFF (forbidden)
    {.name = "four_byte_above_max_high",
     .value = "\xf4\xbf\xbf\xbf",
     .position = 0,
     .expected = 0u},
    {.name = "four_byte_truncated_one_byte",
     .value = "\xf0",
     .position = 0,
     .expected = 0u},
    {.name = "four_byte_truncated_two_bytes",
     .value = "\xf0\x9f",
     .position = 0,
     .expected = 0u},
    {.name = "four_byte_truncated_three_bytes",
     .value = "\xf0\x9f\x98",
     .position = 0,
     .expected = 0u},

    // Third byte must be %x80-BF
    {.name = "four_byte_invalid_third",
     .value = "\xf0\x9f\x7f\x80",
     .position = 0,
     .expected = 0u},

    // Fourth byte must be %x80-BF
    {.name = "four_byte_invalid_fourth",
     .value = "\xf0\x9f\x98\xc0",
     .position = 0,
     .expected = 0u},

    // %xF5-FF are not valid lead bytes per RFC 6532 §3.1
    {.name = "four_byte_f5_forbidden_lead",
     .value = "\xf5\x80\x80\x80",
     .position = 0,
     .expected = 0u},

    // %xFE is not a valid lead byte
    {.name = "lead_byte_fe_forbidden",
     .value = "\xfe\x80\x80\x80",
     .position = 0,
     .expected = 0u},

    // %xFF is not a valid lead byte
    {.name = "lead_byte_ff_forbidden",
     .value = "\xff",
     .position = 0,
     .expected = 0u},
    {.name = "lone_continuation_low",
     .value = "\x80",
     .position = 0,
     .expected = 0u},
    {.name = "lone_continuation_high",
     .value = "\xbf",
     .position = 0,
     .expected = 0u},
    {.name = "lone_continuation_middle",
     .value = "\xa0",
     .position = 0,
     .expected = 0u},
    {.name = "ascii_at_offset", .value = "ABC", .position = 1, .expected = 1u},
    {.name = "two_byte_at_offset",
     .value = "xy\xce\xb1z",
     .position = 2,
     .expected = 2u},
    {.name = "three_byte_at_offset",
     .value = "xy\xe4\xb8\xad",
     .position = 2,
     .expected = 3u},
    {.name = "four_byte_at_offset",
     .value = "xy\xf0\x9f\x98\x80",
     .position = 2,
     .expected = 4u},
    {.name = "two_byte_truncated_at_offset",
     .value = "xy\xce",
     .position = 2,
     .expected = 0u},

    // Only one byte after the lead at position 2
    {.name = "three_byte_truncated_at_offset",
     .value = "xy\xe4\xb8",
     .position = 2,
     .expected = 0u},
    {.name = "ascii_null_returns_one",
     .value = "\x00"sv,
     .position = 0,
     .expected = 1}) {
  EXPECT_EQ(sourcemeta::core::utf8_codepoint_length(test_case.value,
                                                    test_case.position),
            test_case.expected);
}
