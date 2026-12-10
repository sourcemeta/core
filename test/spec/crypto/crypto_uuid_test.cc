#include <sourcemeta/core/crypto.h>
#include <sourcemeta/core/regex.h>
#include <sourcemeta/core/test.h>

#include <algorithm>   // std::ranges::fill
#include <cstdint>     // std::uint8_t
#include <span>        // std::span
#include <string_view> // std::string_view

namespace {
auto zeroed_source(const std::span<std::uint8_t> buffer) -> bool {
  std::ranges::fill(buffer, std::uint8_t{0x00});
  return true;
}

auto saturated_source(const std::span<std::uint8_t> buffer) -> bool {
  std::ranges::fill(buffer, std::uint8_t{0xff});
  return true;
}
} // namespace

struct UUIDLike {
  std::string_view name;
  std::string_view value;
  bool expected;
};

TEST_TABLE(UUIDLike,
           {.name = "valid_all_upper_case",
            .value = "2EB8AA08-AA98-11EA-B4AA-73B441D16380",
            .expected = true},
           {.name = "valid_all_lower_case",
            .value = "2eb8aa08-aa98-11ea-b4aa-73b441d16380",
            .expected = true},
           {.name = "valid_mixed_case",
            .value = "2eb8aa08-AA98-11ea-B4Aa-73B441D16380",
            .expected = true},
           {.name = "valid_all_zeroes",
            .value = "00000000-0000-0000-0000-000000000000",
            .expected = true},
           {.name = "valid_version_4",
            .value = "98d80576-482e-427f-8434-7f86890ab222",
            .expected = true},
           {.name = "valid_version_5",
            .value = "99c17cbb-656f-564a-940f-1a4568f03487",
            .expected = true},
           {.name = "valid_hypothetical_version_6",
            .value = "99c17cbb-656f-664a-940f-1a4568f03487",
            .expected = true},
           {.name = "valid_hypothetical_version_15",
            .value = "99c17cbb-656f-f64a-940f-1a4568f03487",
            .expected = true},
           {.name = "invalid_wrong_length",
            .value = "2eb8aa08-aa98-11ea-b4aa-73b441d1638",
            .expected = false},
           {.name = "invalid_missing_section",
            .value = "2eb8aa08-aa98-11ea-73b441d16380",
            .expected = false},
           {.name = "invalid_non_hex_character",
            .value = "2eb8aa08-aa98-11ea-b4ga-73b441d16380",
            .expected = false},
           {.name = "invalid_no_dashes",
            .value = "2eb8aa08aa9811eab4aa73b441d16380",
            .expected = false},
           {.name = "invalid_too_few_dashes",
            .value = "2eb8aa08aa98-11ea-b4aa73b441d16380",
            .expected = false},
           {.name = "invalid_too_many_dashes",
            .value = "2eb8-aa08-aa98-11ea-b4aa73b44-1d16380",
            .expected = false},
           {.name = "invalid_dashes_in_wrong_spot",
            .value = "2eb8aa08aa9811eab4aa73b441d16380----",
            .expected = false},
           {.name = "invalid_shifted_dashes",
            .value = "2eb8aa0-8aa98-11e-ab4aa7-3b441d16380",
            .expected = false},
           {.name = "invalid_empty", .value = "", .expected = false},
           {.name = "invalid_trailing_space",
            .value = "2eb8aa08-aa98-11ea-b4aa-73b441d16380 ",
            .expected = false},
           {.name = "invalid_leading_space",
            .value = " 2eb8aa08-aa98-11ea-b4aa-73b441d16380",
            .expected = false},
           {.name = "invalid_braces",
            .value = "{2eb8aa08-aa98-11ea-b4aa-73b441d16380}",
            .expected = false},
           {.name = "invalid_urn_prefix",
            .value = "urn:uuid:2eb8aa08-aa98-11ea-b4aa-73b441d16380",
            .expected = false},
           {.name = "valid_max",
            .value = "ffffffff-ffff-ffff-ffff-ffffffffffff",
            .expected = true},

           // RFC 9562 Section 4.2: the version nibble (index 14) is a semantic
           // field, not a syntactic constraint - every nibble 0-f is a valid
           // string representation. RFC 9562 Section 4.1: the variant nibble
           // (index 19) is likewise unconstrained.
           {.name = "valid_version_nibble_0",
            .value = "2eb8aa08-aa98-01ea-b4aa-73b441d16380",
            .expected = true},
           {.name = "valid_version_nibble_1",
            .value = "2eb8aa08-aa98-11ea-b4aa-73b441d16380",
            .expected = true},
           {.name = "valid_version_nibble_2",
            .value = "2eb8aa08-aa98-21ea-b4aa-73b441d16380",
            .expected = true},
           {.name = "valid_version_nibble_3",
            .value = "2eb8aa08-aa98-31ea-b4aa-73b441d16380",
            .expected = true},
           {.name = "valid_version_nibble_4",
            .value = "2eb8aa08-aa98-41ea-b4aa-73b441d16380",
            .expected = true},
           {.name = "valid_version_nibble_5",
            .value = "2eb8aa08-aa98-51ea-b4aa-73b441d16380",
            .expected = true},
           {.name = "valid_version_nibble_6",
            .value = "2eb8aa08-aa98-61ea-b4aa-73b441d16380",
            .expected = true},
           {.name = "valid_version_nibble_7",
            .value = "2eb8aa08-aa98-71ea-b4aa-73b441d16380",
            .expected = true},
           {.name = "valid_version_nibble_8",
            .value = "2eb8aa08-aa98-81ea-b4aa-73b441d16380",
            .expected = true},
           {.name = "valid_version_nibble_9",
            .value = "2eb8aa08-aa98-91ea-b4aa-73b441d16380",
            .expected = true},
           {.name = "valid_version_nibble_a",
            .value = "2eb8aa08-aa98-a1ea-b4aa-73b441d16380",
            .expected = true},
           {.name = "valid_version_nibble_b",
            .value = "2eb8aa08-aa98-b1ea-b4aa-73b441d16380",
            .expected = true},
           {.name = "valid_version_nibble_c",
            .value = "2eb8aa08-aa98-c1ea-b4aa-73b441d16380",
            .expected = true},
           {.name = "valid_version_nibble_d",
            .value = "2eb8aa08-aa98-d1ea-b4aa-73b441d16380",
            .expected = true},
           {.name = "valid_version_nibble_e",
            .value = "2eb8aa08-aa98-e1ea-b4aa-73b441d16380",
            .expected = true},
           {.name = "valid_version_nibble_f",
            .value = "2eb8aa08-aa98-f1ea-b4aa-73b441d16380",
            .expected = true},
           {.name = "valid_variant_nibble_0",
            .value = "2eb8aa08-aa98-11ea-04aa-73b441d16380",
            .expected = true},
           {.name = "valid_variant_nibble_1",
            .value = "2eb8aa08-aa98-11ea-14aa-73b441d16380",
            .expected = true},
           {.name = "valid_variant_nibble_2",
            .value = "2eb8aa08-aa98-11ea-24aa-73b441d16380",
            .expected = true},
           {.name = "valid_variant_nibble_3",
            .value = "2eb8aa08-aa98-11ea-34aa-73b441d16380",
            .expected = true},
           {.name = "valid_variant_nibble_4",
            .value = "2eb8aa08-aa98-11ea-44aa-73b441d16380",
            .expected = true},
           {.name = "valid_variant_nibble_5",
            .value = "2eb8aa08-aa98-11ea-54aa-73b441d16380",
            .expected = true},
           {.name = "valid_variant_nibble_6",
            .value = "2eb8aa08-aa98-11ea-64aa-73b441d16380",
            .expected = true},
           {.name = "valid_variant_nibble_7",
            .value = "2eb8aa08-aa98-11ea-74aa-73b441d16380",
            .expected = true},
           {.name = "valid_variant_nibble_8",
            .value = "2eb8aa08-aa98-11ea-84aa-73b441d16380",
            .expected = true},
           {.name = "valid_variant_nibble_9",
            .value = "2eb8aa08-aa98-11ea-94aa-73b441d16380",
            .expected = true},
           {.name = "valid_variant_nibble_a",
            .value = "2eb8aa08-aa98-11ea-a4aa-73b441d16380",
            .expected = true},
           {.name = "valid_variant_nibble_b",
            .value = "2eb8aa08-aa98-11ea-b4aa-73b441d16380",
            .expected = true},
           {.name = "valid_variant_nibble_c",
            .value = "2eb8aa08-aa98-11ea-c4aa-73b441d16380",
            .expected = true},
           {.name = "valid_variant_nibble_d",
            .value = "2eb8aa08-aa98-11ea-d4aa-73b441d16380",
            .expected = true},
           {.name = "valid_variant_nibble_e",
            .value = "2eb8aa08-aa98-11ea-e4aa-73b441d16380",
            .expected = true},
           {.name = "valid_variant_nibble_f",
            .value = "2eb8aa08-aa98-11ea-f4aa-73b441d16380",
            .expected = true},
           {.name = "invalid_underscore_separator",
            .value = "2eb8aa08-aa98-11ea-b4aa-73b441d1_380",
            .expected = false},
           {.name = "invalid_leading_plus",
            .value = "+eb8aa08-aa98-11ea-b4aa-73b441d16380",
            .expected = false},
           {.name = "invalid_hex_radix_prefix",
            .value = "0x000000-0000-0000-0000-000000000000",
            .expected = false},

           // U+0968 DEVANAGARI DIGIT TWO is not a HEXDIG.
           {.name = "invalid_non_ascii_digit",
            .value = "\xe0\xa5\xa8"
                     "eb8aa08-aa98-11ea-b4aa-73b441d16380",
            .expected = false},
           {.name = "invalid_trailing_newline",
            .value = "2eb8aa08-aa98-11ea-b4aa-73b441d16380\n",
            .expected = false},

           // Every one of the four separators sits at a fixed offset, so a
           // value short of any of them is not a UUID
           {.name = "invalid_separator_at_the_second_position",
            .value = "2eb8aa08-aa98x11ea-b4aa-73b441d16380",
            .expected = false},
           {.name = "invalid_separator_at_the_third_position",
            .value = "2eb8aa08-aa98-11eaxb4aa-73b441d16380",
            .expected = false},
           {.name = "invalid_separator_at_the_fourth_position",
            .value = "2eb8aa08-aa98-11ea-b4aax73b441d16380",
            .expected = false}) {
  EXPECT_EQ(sourcemeta::core::is_uuid_like(test_case.value),
            test_case.expected);
}

// Drawing from a source that answers the same way every time is what fixes
// the whole identifier, so the version and variant the format reserves can be
// read off it (RFC 9562 Section 5.4)
// A source is not a literal type, so a case holds the draw as a plain function
// and leaves the recipe to make the source over it
struct UUIDv4Source {
  std::string_view name;
  bool (*draw)(std::span<std::uint8_t>);
  std::string_view expected;
};

TEST_TABLE(UUIDv4Source,
           {.name = "every_bit_clear",
            .draw = zeroed_source,
            .expected = "00000000-0000-4000-8000-000000000000"},
           {.name = "every_bit_set",
            .draw = saturated_source,
            .expected = "ffffffff-ffff-4fff-bfff-ffffffffffff"}) {
  EXPECT_EQ(sourcemeta::core::uuidv4(test_case.draw), test_case.expected);
}

TEST(regex) {
  const auto uuid{sourcemeta::core::uuidv4()};
  EXPECT_EQ(
      sourcemeta::core::matches_if_valid("^[0-9a-f]{8}-[0-9a-f]{4}-4[0-9a-f]{3}"
                                         "-[89ab][0-9a-f]{3}-[0-9a-f]{12}$",
                                         uuid),
      sourcemeta::core::RegexMatchResult::Match);
  EXPECT_TRUE(sourcemeta::core::is_uuid_like(uuid));
}

TEST(version_and_variant) {
  for (auto count = 0; count < 100; ++count) {
    const auto uuid{sourcemeta::core::uuidv4()};
    EXPECT_EQ(uuid[14], '4');
    EXPECT_TRUE(uuid[19] == '8' || uuid[19] == '9' || uuid[19] == 'a' ||
                uuid[19] == 'b');
    EXPECT_TRUE(sourcemeta::core::is_uuid_like(uuid));
  }
}

TEST(idempotent) {
  const auto uuid_1{sourcemeta::core::uuidv4()};
  const auto uuid_2{sourcemeta::core::uuidv4()};
  const auto uuid_3{sourcemeta::core::uuidv4()};
  EXPECT_NE(uuid_1, uuid_2);
  EXPECT_NE(uuid_2, uuid_3);
  EXPECT_NE(uuid_3, uuid_1);
  EXPECT_TRUE(sourcemeta::core::is_uuid_like(uuid_1));
  EXPECT_TRUE(sourcemeta::core::is_uuid_like(uuid_2));
  EXPECT_TRUE(sourcemeta::core::is_uuid_like(uuid_3));
}
