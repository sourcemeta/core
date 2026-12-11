#include <sourcemeta/core/email.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

struct IDNEmailALabel {
  std::string_view name;
  std::string_view value;
  bool expected;
};

TEST_TABLE(
    IDNEmailALabel,

    // RFC 5891 §5.3: an A-label domain is lowercased before validation, so the
    // uppercase form of a valid A-label is equally acceptable here
    {.name = "valid_uppercase_a_label_domain_lowercase_prefix",
     .value = "\xce\xb1@xn--NXASMQ6B.com",
     .expected = true},
    {.name = "valid_uppercase_a_label_domain_uppercase_prefix",
     .value = "\xce\xb1@XN--NXASMQ6B.COM",
     .expected = true},
    {.name = "invalid_uppercase_a_label_domain",
     .value = "\xce\xb1@XN--HELLO-TXK",
     .expected = false}) {
  EXPECT_EQ(sourcemeta::core::is_idn_email(test_case.value),
            test_case.expected);
}

struct IDNEmail {
  std::string_view name;
  std::string_view value;
  bool idn_email;
  bool email;
};

TEST_TABLE(
    IDNEmail,

    // example@example.test rendered in Hangul (RFC 6531 §3.3)
    // Bytes: 실=EC8BA4 례=EBA180 @=40 실=EC8BA4 례=EBA180 .=2E 테=ED858C
    // 스=EC8AA4 트=ED8AB8
    {.name = "valid_hangul_example_at_example_test",
     .value = "\xec\x8b\xa4\xeb\xa1\x80"
              "@"
              "\xec\x8b\xa4\xeb\xa1\x80.\xed\x85\x8c\xec\x8a\xa4\xed\x8a\xb8",
     .idn_email = true,
     .email = false},
    {.name = "invalid_bare_number",
     .value = "2962",
     .idn_email = false,
     .email = false},
    {.name = "valid_typical_ascii_address",
     .value = "joe.bloggs@example.com",
     .idn_email = true,
     .email = true},

    // RFC 5321 §4.1.2: ASCII Dot-string is a subset of the extended grammar
    {.name = "valid_ascii_single_atom",
     .value = "a@b",
     .idn_email = true,
     .email = true},
    {.name = "valid_ascii_two_atoms",
     .value = "a.b@c",
     .idn_email = true,
     .email = true},
    {.name = "valid_ascii_many_atoms",
     .value = "a.b.c.d@example.com",
     .idn_email = true,
     .email = true},
    {.name = "valid_ascii_atext_symbols",
     .value = "a!#$%&'*+-/=?^_`{|}~@example.com",
     .idn_email = true,
     .email = true},
    {.name = "valid_ascii_uppercase_local",
     .value = "ABC@example.com",
     .idn_email = true,
     .email = true},
    {.name = "valid_ascii_digit_local",
     .value = "123@example.com",
     .idn_email = true,
     .email = true},

    // RFC 6531 §3.3: atext =/ UTF8-non-ascii (2-byte: U+03B1 GREEK SMALL ALPHA)
    {.name = "valid_local_two_byte_utf8",
     .value = "\xce\xb1@b",
     .idn_email = true,
     .email = false},

    // RFC 6531 §3.3: atext =/ UTF8-non-ascii (3-byte: U+4E2D CJK 中)
    {.name = "valid_local_three_byte_utf8",
     .value = "\xe4\xb8\xad@b",
     .idn_email = true,
     .email = false},

    // RFC 6531 §3.3: atext =/ UTF8-non-ascii (4-byte: U+1F600 GRINNING FACE)
    {.name = "valid_local_four_byte_utf8",
     .value = "\xf0\x9f\x98\x80@b",
     .idn_email = true,
     .email = false},
    {.name = "valid_local_mixed_ascii_and_utf8",
     .value = "user.\xce\xb1@example.com",
     .idn_email = true,
     .email = false},
    {.name = "valid_local_multi_atom_with_utf8",
     .value = "\xe4\xb8\xad.\xce\xb1.user@example.com",
     .idn_email = true,
     .email = false},
    {.name = "valid_local_utf8_only_two_atoms",
     .value = "\xce\xb1.\xe4\xb8\xad@example.com",
     .idn_email = true,
     .email = false},

    // RFC 6531 §3.3: sub-domain =/ U-label (2-byte U-label only)
    {.name = "valid_domain_two_byte_utf8",
     .value = "a@\xce\xb1",
     .idn_email = true,
     .email = false},

    // RFC 6531 §3.3: sub-domain =/ U-label (3-byte U-label only)
    {.name = "valid_domain_three_byte_utf8",
     .value = "a@\xe4\xb8\xad",
     .idn_email = true,
     .email = false},
    {.name = "valid_domain_mixed_labels",
     .value = "a@example.\xce\xb1.com",
     .idn_email = true,
     .email = false},

    // U-labels may contain hyphens; just not at the start/end of a label
    {.name = "valid_domain_utf8_with_hyphen",
     .value = "a@\xce\xb1-\xe4\xb8\xad",
     .idn_email = true,
     .email = false},
    {.name = "valid_domain_many_labels",
     .value = "a@a.b.c.\xce\xb1.d.e",
     .idn_email = true,
     .email = false},

    // RFC 5321 §4.1.2: Quoted-string with ASCII-only content
    {.name = "valid_quoted_ascii",
     .value = "\"a b\"@example.com",
     .idn_email = true,
     .email = true},

    // RFC 6531 §3.3: qtextSMTP =/ UTF8-non-ascii
    {.name = "valid_quoted_with_two_byte_utf8",
     .value = "\"\xce\xb1\"@example.com",
     .idn_email = true,
     .email = false},
    {.name = "valid_quoted_with_three_byte_utf8",
     .value = "\"\xe4\xb8\xad\"@example.com",
     .idn_email = true,
     .email = false},
    {.name = "valid_quoted_with_four_byte_utf8",
     .value = "\"\xf0\x9f\x98\x80\"@example.com",
     .idn_email = true,
     .email = false},
    {.name = "valid_quoted_mixed_ascii_and_utf8",
     .value = "\"\xce\xb1 \xe4\xb8\xad\"@example.com",
     .idn_email = true,
     .email = false},
    {.name = "valid_quoted_with_quoted_pair",
     .value = "\"a\\\"b\"@example.com",
     .idn_email = true,
     .email = true},

    // RFC 5321 §4.1.3: address-literal IPv4 stays ASCII (no IDNA applies)
    {.name = "valid_address_literal_ipv4",
     .value = "user@[192.168.1.1]",
     .idn_email = true,
     .email = true},
    {.name = "valid_address_literal_ipv6",
     .value = "user@[IPv6:::1]",
     .idn_email = true,
     .email = true},
    {.name = "valid_address_literal_ipv6_lowercase_tag",
     .value = "user@[ipv6:::1]",
     .idn_email = true,
     .email = true},
    {.name = "valid_address_literal_with_utf8_local",
     .value = "\xce\xb1@[192.168.1.1]",
     .idn_email = true,
     .email = false},
    {.name = "invalid_missing_at",
     .value = "plain",
     .idn_email = false,
     .email = false},
    {.name = "invalid_empty_local",
     .value = "@example.com",
     .idn_email = false,
     .email = false},
    {.name = "invalid_empty_domain",
     .value = "user@",
     .idn_email = false,
     .email = false},
    {.name = "invalid_empty", .value = "", .idn_email = false, .email = false},
    {.name = "invalid_two_at_signs",
     .value = "a@b@c",
     .idn_email = false,
     .email = false},
    {.name = "invalid_local_leading_dot",
     .value = ".user@example.com",
     .idn_email = false,
     .email = false},
    {.name = "invalid_local_trailing_dot",
     .value = "user.@example.com",
     .idn_email = false,
     .email = false},
    {.name = "invalid_local_consecutive_dots",
     .value = "a..b@example.com",
     .idn_email = false,
     .email = false},
    {.name = "invalid_local_just_dot",
     .value = ".@example.com",
     .idn_email = false,
     .email = false},

    // RFC 6532 §3.1: lone continuation byte 0xBF is not the start of UTF-8
    {.name = "invalid_lone_continuation_byte",
     .value = "\xbf@b",
     .idn_email = false,
     .email = false},

    // RFC 6532 §3.1: 2-byte starter with no continuation byte
    {.name = "invalid_truncated_two_byte_at_end_of_local",
     .value = "\xce@b",
     .idn_email = false,
     .email = false},

    // RFC 6532 §3.1: %xE0 %x80-9F is overlong (codepoints < U+0800)
    {.name = "invalid_overlong_three_byte",
     .value = "\xe0\x80\xa0@b",
     .idn_email = false,
     .email = false},

    // RFC 6532 §3.1: U+D800 surrogate is forbidden
    {.name = "invalid_surrogate_codepoint_in_local",
     .value = "\xed\xa0\x80@b",
     .idn_email = false,
     .email = false},

    // RFC 6532 §3.1: codepoints above U+10FFFF are forbidden
    {.name = "invalid_above_max_codepoint_in_local",
     .value = "\xf4\x90\x80\x80@b",
     .idn_email = false,
     .email = false},

    // RFC 6532 §3.1: 4-byte starter with truncated continuation
    {.name = "invalid_truncated_four_byte_in_local",
     .value = "\xf0\x9f\x98@b",
     .idn_email = false,
     .email = false},

    // RFC 6532 §3.1: %xC0 is a forbidden lead byte (overlong U+0000)
    {.name = "invalid_overlong_c0_in_local",
     .value = "\xc0\x80@b",
     .idn_email = false,
     .email = false},

    // RFC 6532 §3.1: %xF5 is not a valid lead byte
    {.name = "invalid_lead_f5_in_local",
     .value = "\xf5\x80\x80\x80@b",
     .idn_email = false,
     .email = false},
    {.name = "invalid_invalid_utf8_in_domain",
     .value = "a@\xc0\x80",
     .idn_email = false,
     .email = false},
    {.name = "invalid_surrogate_in_domain",
     .value = "a@\xed\xa0\x80",
     .idn_email = false,
     .email = false},
    {.name = "invalid_lone_continuation_in_domain",
     .value = "a@\xbf",
     .idn_email = false,
     .email = false},
    {.name = "invalid_invalid_utf8_in_quoted",
     .value = "\"\xc0\x80\"@example.com",
     .idn_email = false,
     .email = false},
    {.name = "invalid_truncated_utf8_in_quoted",
     .value = "\"\xce\"@example.com",
     .idn_email = false,
     .email = false},

    // RFC 5321 §4.1.2: Quoted-string = DQUOTE *QcontentSMTP DQUOTE, so a quote
    // that nothing closes carries no mailbox
    {.name = "invalid_unterminated_quoted_local_part",
     .value = "\"abc",
     .idn_email = false,
     .email = false},

    // RFC 5321 §4.1.2: quoted-pairSMTP = %d92 %d32-126, so the escape needs the
    // octet it escapes
    {.name = "invalid_trailing_backslash_in_quoted",
     .value = "\"abc\\",
     .idn_email = false,
     .email = false},
    {.name = "invalid_control_octet_after_a_backslash_in_quoted",
     .value = "\"a\\\x01\"@example.com",
     .idn_email = false,
     .email = false},
    {.name = "invalid_delete_octet_after_a_backslash_in_quoted",
     .value = "\"a\\\x7f\"@example.com",
     .idn_email = false,
     .email = false},
    {.name = "invalid_bare_control_octet_in_quoted",
     .value = "\"a\x01"
              "b\"@example.com",
     .idn_email = false,
     .email = false},

    // RFC 5321 §4.1.2: Mailbox = Local-part "@" Domain, so the octet after the
    // Local-part is the separator and nothing else
    {.name = "invalid_octet_after_the_closing_quote",
     .value = "\"abc\"x@example.com",
     .idn_email = false,
     .email = false},

    // RFC 6531 §3.3: domain label cannot start with a hyphen
    {.name = "invalid_domain_leading_hyphen",
     .value = "a@-example.com",
     .idn_email = false,
     .email = false},

    // RFC 6531 §3.3: domain label cannot end with a hyphen
    {.name = "invalid_domain_trailing_hyphen",
     .value = "a@example-.com",
     .idn_email = false,
     .email = false},
    {.name = "invalid_domain_label_trailing_hyphen_with_utf8",
     .value = "a@\xce\xb1-",
     .idn_email = false,
     .email = false},
    {.name = "invalid_domain_trailing_dot",
     .value = "a@example.com.",
     .idn_email = false,
     .email = false},
    {.name = "invalid_domain_empty_label_in_middle",
     .value = "a@example..com",
     .idn_email = false,
     .email = false},
    {.name = "invalid_domain_leading_dot",
     .value = "a@.example.com",
     .idn_email = false,
     .email = false},

    // RFC 6531 §3.3 extends the local-part with UTF8-non-ascii but, unlike the
    // domain U-label (RFC 5890 §2.3.2.1), imposes no NFC requirement on it. So
    // "cafe" + U+0301 COMBINING ACUTE (NFD, bytes 63 61 66 65 CC 81) is a valid
    // local-part even though it is not in NFC.
    {.name = "valid_local_non_nfc",
     .value = "cafe\xcc\x81@example.com",
     .idn_email = true,
     .email = false},

    // RFC 5890 §2.3.2.1: a domain U-label MUST be in NFC. The same "cafe" +
    // U+0301 (NFD) sequence that is valid in the local-part is invalid as a
    // domain label.
    {.name = "invalid_domain_non_nfc",
     .value = "user@cafe\xcc\x81.com",
     .idn_email = false,
     .email = false},

    // RFC 5321 §4.1.2: SP is not atext and is only allowed inside a quoted
    // string, so an unquoted space in the local-part is invalid.
    {.name = "invalid_local_unquoted_space",
     .value = "a b@example.com",
     .idn_email = false,
     .email = false},

    // RFC 5321 §4.1.2: quoted-pairSMTP = %d92 %d32-126, so the octet after a
    // backslash must be ASCII. A backslash followed by UTF8-non-ascii (U+03B1,
    // bytes CE B1) is invalid even under RFC 6531.
    {.name = "invalid_quoted_pair_non_ascii",
     .value = "\"\\\xce\xb1\"@example.com",
     .idn_email = false,
     .email = false},

    // RFC 6531 §3.3 delegates the domain to IDNA (is_idn_hostname). Fullwidth
    // digits U+FF11 U+FF12 U+FF13 (bytes EF BC 91 EF BC 92 EF BC 93) are
    // DISALLOWED by RFC 5892 §2.6, so the domain - and the whole address - is
    // invalid.
    {.name = "invalid_domain_idna_disallowed_codepoint",
     .value = "user@\xef\xbc\x91\xef\xbc\x92\xef\xbc\x93.com",
     .idn_email = false,
     .email = false},

    // RFC 5321 §4.1.2: Quoted-string = DQUOTE *QcontentSMTP DQUOTE, so zero
    // quoted content is permitted - an empty quoted string is a valid
    // local-part.
    {.name = "valid_quoted_empty",
     .value = "\"\"@example.com",
     .idn_email = true,
     .email = true},

    // RFC 5321 §4.1.2: "@" (%d64) is qtextSMTP, so it is ordinary content
    // inside a quoted string and does not start the domain - the address has
    // one @ separator.
    {.name = "valid_quoted_local_with_at",
     .value = "\"a@b\"@example.com",
     .idn_email = true,
     .email = true},

    // RFC 5321 §4.1.2: "." (%d46) is qtextSMTP, so the Dot-string rules (no
    // leading, trailing, or consecutive dots) do not apply inside a quoted
    // string.
    {.name = "valid_quoted_local_consecutive_dots",
     .value = "\"a..b\"@example.com",
     .idn_email = true,
     .email = true},

    // RFC 6531 §3.3: atext =/ UTF8-non-ascii puts no IDNA codepoint restriction
    // on the local-part, so U+2665 BLACK HEART (bytes E2 99 A5) is a valid
    // local atom even though it is DISALLOWED (RFC 5892 §2.6) in a domain
    // U-label.
    {.name = "valid_local_symbol_codepoint",
     .value = "\xe2\x99\xa5@example.com",
     .idn_email = true,
     .email = false},

    // RFC 6531 §3.3: the local-part has no Bidi constraint (unlike a domain
    // U-label, RFC 5893), so a right-to-left character U+05D0 HEBREW ALEF
    // (bytes D7 90) is a valid local atom.
    {.name = "valid_local_rtl_codepoint",
     .value = "\xd7\x90@example.com",
     .idn_email = true,
     .email = false},

    // RFC 6531 §3.3: the local-part has no leading-combining-mark rule (unlike
    // a domain U-label, RFC 5891 §4.2.3.2), so a lone U+0301 COMBINING ACUTE
    // (bytes CC 81) is a valid local atom.
    {.name = "valid_local_combining_mark",
     .value = "\xcc\x81@example.com",
     .idn_email = true,
     .email = false},

    // RFC 5893 §2: in a domain that has a right-to-left label, every label must
    // satisfy the Bidi rule. The LTR label "0a" (starts with EN digit U+0030)
    // in a name that also has the RTL label U+05D0 (bytes D7 90) violates it.
    {.name = "invalid_domain_bidi_rule",
     .value = "user@0a.\xd7\x90",
     .idn_email = false,
     .email = false},

    // RFC 5892 §2.6: U+200B ZERO WIDTH SPACE (bytes E2 80 8B) is DISALLOWED, so
    // a domain label containing it is invalid (lenient processors silently
    // strip it).
    {.name = "invalid_domain_zero_width",
     .value = "user@a\xe2\x80\x8b"
              "b.com",
     .idn_email = false,
     .email = false},

    // RFC 5891 §4.2.3.2: a domain U-label MUST NOT begin with a combining mark.
    // A leading U+0301 COMBINING ACUTE (bytes CC 81) is invalid in the domain -
    // the mirror of valid_local_combining_mark, where the same mark is fine in
    // the local.
    {.name = "invalid_domain_leading_combining_mark",
     .value = "user@\xcc\x81"
              "a.com",
     .idn_email = false,
     .email = false},

    // RFC 6531 §3.3: a quoted non-ASCII local-part with a U-label domain. Local
    // U+03B1 GREEK ALPHA (CE B1) inside quotes; domain "m" + U+00FC (C3 BC) +
    // "nchen.de".
    {.name = "valid_quoted_local_and_ulabel_domain",
     .value = "\"\xce\xb1\"@m\xc3\xbcnchen.de",
     .idn_email = true,
     .email = false},

    // RFC 6531 §3.3 + RFC 5890 §2.3.2.1: a U-label local-part (U+03B1 GREEK
    // ALPHA, CE B1) combined with a valid A-label domain (xn--nxasmq6b).
    {.name = "valid_ulabel_local_and_alabel_domain",
     .value = "\xce\xb1@xn--nxasmq6b.com",
     .idn_email = true,
     .email = false},

    // RFC 5321 §4.1.3: Snum = 1*3DIGIT "representing a decimal integer value in
    // the range 0 through 255". The rule constrains the VALUE, not the digit
    // count, so leading zeros are inside the grammar. This is the documented
    // difference from the RFC 3986 dec-octet that backs is_ipv4, which forbids
    // them - so an implementation that reuses its ipv4 checker here is wrong.
    {.name = "valid_address_literal_snum_leading_zero",
     .value = "user@[01.0.0.1]",
     .idn_email = true,
     .email = true},
    {.name = "valid_address_literal_snum_leading_zero_last_octet",
     .value = "user@[0.0.0.01]",
     .idn_email = true,
     .email = true},
    {.name = "valid_address_literal_snum_leading_zeros_every_octet",
     .value = "user@[001.002.003.004]",
     .idn_email = true,
     .email = true},
    {.name = "valid_address_literal_snum_padded_zero_octets",
     .value = "user@[000.000.000.000]",
     .idn_email = true,
     .email = true},
    {.name = "valid_address_literal_snum_maximum",
     .value = "user@[255.255.255.255]",
     .idn_email = true,
     .email = true},

    // One over the range the comment in the ABNF gives
    {.name = "invalid_address_literal_snum_over_maximum",
     .value = "user@[256.0.0.1]",
     .idn_email = false,
     .email = false},

    // 1*3DIGIT caps the digit count at three even when the value fits
    {.name = "invalid_address_literal_snum_four_digits",
     .value = "user@[0255.0.0.1]",
     .idn_email = false,
     .email = false},

    // RFC 5321 §4.1.3: IPv4-address-literal = Snum 3("." Snum), so exactly four
    {.name = "invalid_address_literal_three_octets",
     .value = "user@[1.2.3]",
     .idn_email = false,
     .email = false},
    {.name = "invalid_address_literal_five_octets",
     .value = "user@[1.2.3.4.5]",
     .idn_email = false,
     .email = false},
    {.name = "invalid_address_literal_trailing_dot",
     .value = "user@[1.2.3.]",
     .idn_email = false,
     .email = false},
    {.name = "invalid_address_literal_leading_dot",
     .value = "user@[.1.2.3]",
     .idn_email = false,
     .email = false},
    {.name = "invalid_address_literal_empty_octet",
     .value = "user@[1..2.3]",
     .idn_email = false,
     .email = false},

    // RFC 5321 §4.1.3: a Standardized-tag MUST be registered with IANA before
    // being used, and the registry carries the IPv6 tag alone, so the general
    // form admits nothing beyond what the IPv6 branch already covers
    {.name = "invalid_general_address_literal_unregistered_tag",
     .value = "user@[unknown-tag:abc]",
     .idn_email = false,
     .email = false},

    // RFC 5321 §4.1.3: the tag names the syntax that the rest of the literal
    // follows, so a payload under the IPv6 tag that is not an address is turned
    // down rather than read as a general literal, which would otherwise leave
    // the IPv6 form unable to fail
    {.name = "invalid_address_literal_ipv6_tag_with_letters",
     .value = "user@[IPv6:zzz]",
     .idn_email = false,
     .email = false},
    {.name = "invalid_address_literal_ipv6_tag_with_non_hexadecimal_groups",
     .value = "user@[IPv6:g:g:g:g:g:g:g:g]",
     .idn_email = false,
     .email = false},
    {.name = "invalid_address_literal_ipv6_tag_with_two_elisions",
     .value = "user@[IPv6:2001:db8::1::2]",
     .idn_email = false,
     .email = false},
    {.name = "invalid_address_literal_ipv6_tag_with_only_colons",
     .value = "user@[IPv6:::::::::]",
     .idn_email = false,
     .email = false},
    {.name = "invalid_general_address_literal_open_bracket_in_content",
     .value = "user@[tag:ab[c]",
     .idn_email = false,
     .email = false},

    // IPv6-comp permits an empty prefix and suffix around "::"
    {.name = "valid_address_literal_ipv6_fully_compressed",
     .value = "user@[IPv6:::1]",
     .idn_email = true,
     .email = true},

    // RFC 5234 §2.3: ABNF literal strings are case-insensitive, so the tag
    // matches in any case. The lowercase form is already covered; this pins the
    // uppercase.
    {.name = "valid_address_literal_ipv6_uppercase_tag",
     .value = "user@[IPV6:2001:db8::1]",
     .idn_email = true,
     .email = true},

    // IPv6v4-comp = [IPv6-hex *3(":" IPv6-hex)] "::" [...] IPv4-address-literal
    {.name = "valid_address_literal_ipv6v4_comp",
     .value = "user@[IPv6:2001:db8::192.0.2.1]",
     .idn_email = true,
     .email = true},

    // IPv6v4-full = IPv6-hex 5(":" IPv6-hex) ":" IPv4-address-literal
    {.name = "valid_address_literal_ipv6v4_full",
     .value = "user@[IPv6:1:2:3:4:5:6:1.2.3.4]",
     .idn_email = true,
     .email = true},
    {.name = "invalid_address_literal_ipv6_empty",
     .value = "user@[IPv6:]",
     .idn_email = false,
     .email = false},
    {.name = "invalid_address_literal_empty",
     .value = "user@[]",
     .idn_email = false,
     .email = false},
    {.name = "invalid_address_literal_unterminated",
     .value = "user@[192.0.2.1",
     .idn_email = false,
     .email = false},
    {.name = "invalid_address_literal_doubled_brackets",
     .value = "user@[[192.0.2.1]]",
     .idn_email = false,
     .email = false},
    {.name = "invalid_address_literal_followed_by_label",
     .value = "user@[192.0.2.1].com",
     .idn_email = false,
     .email = false},
    {.name = "invalid_address_literal_trailing_space",
     .value = "user@[192.0.2.1 ]",
     .idn_email = false,
     .email = false},

    // RFC 5321 §4.1.2: Mailbox splits on U+0040. A fullwidth (U+FF20, EF BC A0)
    // or small (U+FE6B, EF B9 AB) commercial at is an ordinary character, so a
    // string carrying one instead of "@" has no delimiter at all. Both
    // codepoints map to U+0040 in the UTS #46 table, but that mapping applies
    // to the domain the split produces, so it cannot manufacture the delimiter.
    {.name = "invalid_fullwidth_commercial_at",
     .value = "user\xef\xbc\xa0"
              "example.com",
     .idn_email = false,
     .email = false},
    {.name = "invalid_small_commercial_at",
     .value = "user\xef\xb9\xab"
              "example.com",
     .idn_email = false,
     .email = false},

    // RFC 6531 §3.3 extends atext with UTF8-non-ascii and RFC 6532 §3.1 defines
    // that as UTF8-2 / UTF8-3 / UTF8-4, with no codepoint-class filter. So a C1
    // control, a noncharacter and a supplementary private-use codepoint are all
    // inside the local-part grammar even though they are unusual.
    // U+0085 NEXT LINE (C2 85)
    {.name = "valid_local_c1_control",
     .value = "\xc2\x85@example.com",
     .idn_email = true,
     .email = false},

    // U+FFFE noncharacter (EF BF BE)
    {.name = "valid_local_noncharacter",
     .value = "\xef\xbf\xbe@example.com",
     .idn_email = true,
     .email = false},

    // U+FDD0, the start of the noncharacter block (EF B7 90)
    {.name = "valid_local_noncharacter_block",
     .value = "\xef\xb7\x90@example.com",
     .idn_email = true,
     .email = false},

    // U+F0000, a supplementary private-use codepoint (F3 B0 80 80)
    {.name = "valid_local_supplementary_private_use",
     .value = "\xf3\xb0\x80\x80@example.com",
     .idn_email = true,
     .email = false},

    // RFC 5321 §4.1.2: Quoted-string = DQUOTE *QcontentSMTP DQUOTE, so the
    // closing DQUOTE is mandatory
    {.name = "invalid_quoted_local_unterminated",
     .value = "\"unterminated@example.com",
     .idn_email = false,
     .email = false},

    // Local-part = Dot-string / Quoted-string, so a quoted string cannot be
    // followed by more local-part text
    {.name = "invalid_quoted_local_trailing_text",
     .value = "\"a\"b@example.com",
     .idn_email = false,
     .email = false},

    // quoted-pairSMTP = %d92 %d32-126, so a backslash may escape the DQUOTE
    {.name = "valid_quoted_local_escaped_dquote",
     .value = "\"\\\"\"@example.com",
     .idn_email = true,
     .email = true},

    // RFC 5321 §4.5.3.1.1: Local-part is allowed up to 64 octets
    {.name = "valid_local_at_octet_limit",
     .value = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
              "@example.com",
     .idn_email = true,
     .email = true},
    {.name = "valid_local_at_octet_limit_with_utf8",
     .value = "\xce\xb1\xce\xb1\xce\xb1\xce\xb1\xce\xb1\xce\xb1\xce\xb1\xce\xb1"
              "\xce\xb1\xce\xb1\xce\xb1\xce\xb1\xce\xb1\xce\xb1\xce\xb1\xce\xb1"
              "\xce\xb1\xce\xb1\xce\xb1\xce\xb1\xce\xb1"
              "aaaaaaaaaaaaaaaaaaaaaa@example.com",
     .idn_email = true,
     .email = false},

    // RFC 5321 §4.5.3.1.1: Local-part > 64 octets is invalid
    {.name = "invalid_local_one_over_octet_limit",
     .value = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
              "a@example.com",
     .idn_email = false,
     .email = false},
    {.name = "invalid_local_one_over_octet_limit_with_utf8",
     .value = "\xce\xb1\xce\xb1\xce\xb1\xce\xb1\xce\xb1\xce\xb1\xce\xb1\xce\xb1"
              "\xce\xb1\xce\xb1\xce\xb1\xce\xb1\xce\xb1\xce\xb1\xce\xb1\xce\xb1"
              "\xce\xb1\xce\xb1\xce\xb1\xce\xb1\xce\xb1"
              "aaaaaaaaaaaaaaaaaaaaaaa@example.com",
     .idn_email = false,
     .email = false},

    // RFC 1035 §2.3.4: single label > 63 octets is invalid
    {.name = "invalid_domain_label_too_long",
     .value =
         "a@aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
     .idn_email = false,
     .email = false},
    {.name = "valid_domain_label_at_max_length",
     .value =
         "a@aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
     .idn_email = true,
     .email = true},

    // RFC 5321 §4.5.3.1.2: total domain > 255 octets is invalid.
    // Construction must avoid trailing-dot and per-label (>63) confounds: 5
    // labels of 51/51/51/51/48 'a' chars separated by 4 dots = 256 octets, no
    // trailing dot, every label within the 63-octet RFC 1035 cap
    {.name = "invalid_domain_total_too_long",
     .value = "a@aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
     .idn_email = false,
     .email = false}) {
  EXPECT_EQ(sourcemeta::core::is_idn_email(test_case.value),
            test_case.idn_email);
  EXPECT_EQ(sourcemeta::core::is_email(test_case.value), test_case.email);
}
