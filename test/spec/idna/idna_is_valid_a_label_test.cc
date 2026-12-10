#include <sourcemeta/core/idna.h>
#include <sourcemeta/core/test.h>

#include <cstddef>     // std::size_t
#include <string>      // std::string
#include <string_view> // std::string_view

struct ValidALabel {
  std::string_view name;
  std::string_view value;
  bool expected;
};

TEST_TABLE(
    ValidALabel,

    // xn--mnchen-3ya decodes to "M\u00FCnchen"
    {.name = "munich_german", .value = "xn--mnchen-3ya", .expected = true},

    // xn--nxasmq6b decodes to "\u03B2\u03CC\u03BB\u03BF\u03C3"
    {.name = "volos_greek", .value = "xn--nxasmq6b", .expected = true},

    // xn--dj-kia8a decodes to "d\u00E9j\u00E0"
    {.name = "deja_french", .value = "xn--dj-kia8a", .expected = true},
    {.name = "missing_prefix", .value = "abc", .expected = false},
    {.name = "partial_prefix", .value = "xn-abc", .expected = false},
    {.name = "empty_input", .value = "", .expected = false},
    {.name = "only_prefix", .value = "xn--", .expected = false},

    // The body "abc-" is a Punycode encoding whose result has no non-ASCII
    {.name = "decodes_to_pure_ascii", .value = "xn--abc-", .expected = false},

    // A trailing hyphen with garbage extension chars is invalid Punycode
    {.name = "malformed_punycode_body",
     .value = "xn--abc-zzzzzzzz!",
     .expected = false},

    // U+00E4 ä is non-ASCII, so the whole input fails the ASCII requirement
    {.name = "non_ascii_byte_in_input",
     .value = "xn--\u00E4",
     .expected = false},

    // RFC 5890 §2.3.2.4: A-labels "should be produced only in lowercase,
    // despite matching other (mixed-case or uppercase) potential labels in the
    // DNS", so lowercase is a producer convention rather than grounds for
    // rejection
    {.name = "uppercase_in_body", .value = "xn--MNCHEN-3ya", .expected = true},

    // RFC 3492 §5: "A decoder MUST recognize the letters in both uppercase and
    // lowercase forms (including mixtures of both forms)"
    {.name = "uppercase_body", .value = "xn--NXASMQ6B", .expected = true},
    {.name = "mixed_case_body", .value = "xn--NxAsMq6B", .expected = true},

    // RFC 5891 §5.3: the ACE prefix is "interpreted case-insensitively"
    {.name = "uppercase_prefix", .value = "XN--nxasmq6b", .expected = true},
    {.name = "uppercase_prefix_and_body",
     .value = "XN--NXASMQ6B",
     .expected = true},

    // RFC 3492 §5: basic code points are copied verbatim by the decoder, so the
    // literal portion of the body is lowercased before decoding too
    {.name = "uppercase_basic_portion",
     .value = "xn--Mnchen-3ya",
     .expected = true},
    {.name = "uppercase_extended_portion",
     .value = "xn--mnchen-3YA",
     .expected = true},
    {.name = "uppercase_whole_label_with_basic_portion",
     .value = "XN--MNCHEN-3YA",
     .expected = true},
    {.name = "uppercase_accented_label",
     .value = "XN--DJ-KIA8A",
     .expected = true},

    // Case folding must not make an otherwise invalid label pass
    {.name = "uppercase_empty_body", .value = "XN--", .expected = false},
    {.name = "uppercase_pure_ascii_decode",
     .value = "XN--ABC-",
     .expected = false},
    {.name = "uppercase_leading_spacing_combining_mark",
     .value = "XN--HELLO-TXK",
     .expected = false},
    {.name = "uppercase_non_ascii_body", .value = "XN--Ä", .expected = false},
    {.name = "uppercase_partial_prefix", .value = "XN-ABC", .expected = false},

    // RFC 5890 §2.3.2.4: the prefix is matched without regard to case, so a
    // prefix that mixes the two is still a prefix
    {.name = "mixed_case_prefix_leading_capital",
     .value = "Xn--nxasmq6b",
     .expected = true},
    {.name = "mixed_case_prefix_second_capital",
     .value = "xN--nxasmq6b",
     .expected = true}) {
  EXPECT_EQ(sourcemeta::core::idna_is_valid_a_label(test_case.value),
            test_case.expected);
}

// RFC 5890 §2.3.2.1: a label in A-label form is at most 63 octets. A 64-octet
// input is rejected on length alone, before any Punycode decoding. The case
// states the body it needs and the size that body has to add up to, so a
// miscounted label fails here rather than passing for the wrong reason
struct ValidALabelLength {
  std::string_view name;
  std::size_t body;
  std::size_t size;
  bool expected;
};

TEST_TABLE(ValidALabelLength, {.name = "exceeds_63_octets",
                               .body = 60,
                               .size = 64,
                               .expected = false}) {
  const std::string label{"xn--" + std::string(test_case.body, 'a')};
  EXPECT_EQ(label.size(), test_case.size);
  EXPECT_EQ(sourcemeta::core::idna_is_valid_a_label(label), test_case.expected);
}
