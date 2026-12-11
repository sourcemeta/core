#include <sourcemeta/core/dns.h>
#include <sourcemeta/core/test.h>

#include <string>      // std::string
#include <string_view> // std::string_view

using namespace std::literals::string_view_literals;

struct HostnamePaired {
  std::string_view name;
  std::string_view value;
  bool hostname;
  bool idn_hostname;
};

TEST_TABLE(
    HostnamePaired,

    // RFC 952 §B: <hname> ::= <name>*["."<name>]  (three labels, TS d7+ #7)
    {.name = "valid_simple_dotted",
     .value = "www.example.com",
     .hostname = true,
     .idn_hostname = true},

    // RFC 952 §B: <hname> allows a single <name> (TS d7+ #8)
    {.name = "valid_single_label",
     .value = "hostname",
     .hostname = true,
     .idn_hostname = true},

    // RFC 952 §B: interior digits are let-dig-hyp (TS d7+ #9)
    {.name = "valid_single_label_with_digits",
     .value = "h0stn4me",
     .hostname = true,
     .idn_hostname = true},

    // RFC 1123 §2.1: first character may be a digit (TS d7+ #10)
    {.name = "valid_starts_with_digit",
     .value = "1host",
     .hostname = true,
     .idn_hostname = true},

    // RFC 952 §B: <name> ends with <let-or-digit> (TS d7+ #11)
    {.name = "valid_ends_with_digit",
     .value = "hostnam3",
     .hostname = true,
     .idn_hostname = true},

    // RFC 952 §B: interior '-' is let-dig-hyp (TS d7+ #17)
    {.name = "valid_interior_hyphen",
     .value = "host-name",
     .hostname = true,
     .idn_hostname = true},

    // RFC 952 §B: two minimal single-character labels
    {.name = "valid_two_labels",
     .value = "a.b",
     .hostname = true,
     .idn_hostname = true},

    // RFC 952 §B: single <let> is a valid <name>
    {.name = "valid_single_letter",
     .value = "a",
     .hostname = true,
     .idn_hostname = true},

    // RFC 1123 §2.1: single digit is a valid label
    {.name = "valid_single_digit",
     .value = "0",
     .hostname = true,
     .idn_hostname = true},

    // RFC 952 ASSUMPTIONS: no distinction between upper and lower case
    {.name = "valid_single_uppercase",
     .value = "A",
     .hostname = true,
     .idn_hostname = true},

    // RFC 952 ASSUMPTIONS: case-insensitive — mixed case is valid
    {.name = "valid_mixed_case",
     .value = "HosT.CoM",
     .hostname = true,
     .idn_hostname = true},

    // RFC 952 §B: xn-- labels are plain ASCII; grammar accepts (TS d4 #8)
    {.name = "valid_punycoded_draft4",
     .value = "xn--4gbwdl.xn--wgbh1c",
     .hostname = true,
     .idn_hostname = true},

    // RFC 5891 §4.2.3.1: case-insensitive xn-- detection treats this as an
    // A-label whose Punycode body fails the IDNA 2008 validation
    {.name = "xn_positions_34_both_hyphen",
     .value = "XN--aa---o47jg78q",
     .hostname = false,
     .idn_hostname = false},

    // RFC 5890 §2.3.2.1: a one-character Punycode body that does not decode to
    // a valid U-label cannot be a real A-label
    {.name = "xn_undecodable_punycode_body",
     .value = "xn--X",
     .hostname = false,
     .idn_hostname = false},

    // RFC 5891 §4.2.3.2: decoded A-label must not start with a Spacing
    // Combining Mark
    {.name = "xn_leading_spacing_combining_mark",
     .value = "xn--hello-txk",
     .hostname = false,
     .idn_hostname = false},

    // RFC 5891 §4.2.3.2: decoded A-label must not start with a Nonspacing Mark
    {.name = "xn_leading_nonspacing_mark",
     .value = "xn--hello-zed",
     .hostname = false,
     .idn_hostname = false},

    // RFC 5891 §4.2.3.2: decoded A-label must not start with an Enclosing Mark
    {.name = "xn_leading_enclosing_mark",
     .value = "xn--hello-6bf",
     .hostname = false,
     .idn_hostname = false},

    // RFC 5892 §2.6: DISALLOWED code points (e.g. U+302E HANGUL SINGLE DOT
    // TONE MARK) must not appear in the decoded U-label
    {.name = "xn_disallowed_codepoint_in_first_label",
     .value = "xn--07jt112bpxg.xn--9t4b11yi5a",
     .hostname = false,
     .idn_hostname = false},

    // RFC 5892 §2.6: DISALLOWED right-to-left exception code point
    {.name = "xn_disallowed_rtl_exception",
     .value = "xn--chb89f",
     .hostname = false,
     .idn_hostname = false},

    // RFC 5892 §2.6: DISALLOWED combining marks in non-leading position
    {.name = "xn_disallowed_non_leading_combining_marks",
     .value = "xn--07jceefgh4c",
     .hostname = false,
     .idn_hostname = false},

    // RFC 5892 Appendix A.3: MIDDLE DOT must sit between two ASCII "l"
    {.name = "xn_middle_dot_no_leading_l",
     .value = "xn--al-0ea",
     .hostname = false,
     .idn_hostname = false},
    {.name = "xn_middle_dot_no_preceding_codepoint",
     .value = "xn--l-fda",
     .hostname = false,
     .idn_hostname = false},
    {.name = "xn_middle_dot_no_trailing_l",
     .value = "xn--la-0ea",
     .hostname = false,
     .idn_hostname = false},
    {.name = "xn_middle_dot_no_following_codepoint",
     .value = "xn--l-gda",
     .hostname = false,
     .idn_hostname = false},

    // RFC 5892 Appendix A.4: Greek KERAIA must be followed by a Greek code
    // point
    {.name = "xn_keraia_followed_by_non_greek",
     .value = "xn--S-jib3p",
     .hostname = false,
     .idn_hostname = false},
    {.name = "xn_keraia_at_end_of_label",
     .value = "xn--wva3j",
     .hostname = false,
     .idn_hostname = false},

    // RFC 5892 Appendix A.5: Hebrew GERESH must be preceded by a Hebrew
    // code point
    {.name = "xn_geresh_preceded_by_latin",
     .value = "xn--A-2hc5h",
     .hostname = false,
     .idn_hostname = false},
    {.name = "xn_geresh_at_start_of_label",
     .value = "xn--5db1e",
     .hostname = false,
     .idn_hostname = false},

    // RFC 5892 Appendix A.6: Hebrew GERSHAYIM must be preceded by a Hebrew
    // code point
    {.name = "xn_gershayim_preceded_by_latin",
     .value = "xn--A-2hc8h",
     .hostname = false,
     .idn_hostname = false},
    {.name = "xn_gershayim_at_start_of_label",
     .value = "xn--5db3e",
     .hostname = false,
     .idn_hostname = false},

    // RFC 5892 Appendix A.7: KATAKANA MIDDLE DOT requires an adjacent
    // Hiragana, Katakana, or Han code point
    {.name = "xn_katakana_middle_dot_only_latin_neighbours",
     .value = "xn--defabc-k64e",
     .hostname = false,
     .idn_hostname = false},
    {.name = "xn_katakana_middle_dot_no_neighbours",
     .value = "xn--vek",
     .hostname = false,
     .idn_hostname = false},

    // RFC 5892 Appendix A.8: Arabic-Indic digits and Extended Arabic-Indic
    // digits must not coexist in the same label
    {.name = "xn_mixed_arabic_indic_digit_kinds",
     .value = "xn--ngb6iyr",
     .hostname = false,
     .idn_hostname = false},

    // RFC 5892 Appendix A.2: ZERO WIDTH JOINER must be preceded by a Virama
    {.name = "xn_zwj_not_preceded_by_virama",
     .value = "xn--11b2er09f",
     .hostname = false,
     .idn_hostname = false},
    {.name = "xn_zwj_at_start_of_label",
     .value = "xn--02b508i",
     .hostname = false,
     .idn_hostname = false},

    // RFC 952 §B: grammar has no rule against consecutive interior hyphens
    {.name = "valid_consecutive_interior_hyphens",
     .value = "a--b",
     .hostname = true,
     .idn_hostname = true},

    // RFC 1123 §2.1 DISCUSSION: numeric TLD is not forbidden by grammar
    {.name = "valid_numeric_tld",
     .value = "example.123",
     .hostname = true,
     .idn_hostname = true},

    // RFC 952 §B: any number of labels separated by dots
    {.name = "valid_many_labels",
     .value = "a.b.c.d.e.f",
     .hostname = true,
     .idn_hostname = true},

    // RFC 952 §B: <hname> requires at least one <name> / label (TS d7+ #12)
    {.name = "invalid_empty",
     .value = "",
     .hostname = false,
     .idn_hostname = false},

    // RFC 952 §B: bare '.' has no <name> before or after (TS d7+ #13)
    {.name = "invalid_single_dot",
     .value = ".",
     .hostname = false,
     .idn_hostname = false},

    // RFC 952 §B: leading '.' yields an empty label (TS d7+ #14)
    {.name = "invalid_leading_dot",
     .value = ".example",
     .hostname = false,
     .idn_hostname = false},

    // JSON Schema test suite: trailing dot is invalid from draft 4 onward (TS
    // d7+ #15)
    {.name = "invalid_trailing_dot",
     .value = "example.",
     .hostname = false,
     .idn_hostname = false},

    // JSON Schema test suite: trailing dot generalised to single label
    {.name = "invalid_trailing_dot_single",
     .value = "host.",
     .hostname = false,
     .idn_hostname = false},

    // RFC 952 §B: double dot yields an empty label
    {.name = "invalid_double_dot",
     .value = "example..com",
     .hostname = false,
     .idn_hostname = false},

    // RFC 952 §B: double trailing dot yields empty labels
    {.name = "invalid_double_trailing_dot",
     .value = "example..",
     .hostname = false,
     .idn_hostname = false},

    // RFC 1123 §2.1: first char of label must be letter or digit (TS d7+ #18)
    {.name = "invalid_label_starts_with_hyphen",
     .value = "-hostname",
     .hostname = false,
     .idn_hostname = false},

    // RFC 952 §B + ASSUMPTIONS: last char must not be minus sign (TS d7+ #19)
    {.name = "invalid_label_ends_with_hyphen",
     .value = "hostname-",
     .hostname = false,
     .idn_hostname = false},

    // RFC 1123 §2.1: first-char rule applies to every label, not just the first
    {.name = "invalid_middle_label_starts_with_hyphen",
     .value = "a.-b.c",
     .hostname = false,
     .idn_hostname = false},

    // RFC 952 §B: final-char rule applies to every label, not just the last
    {.name = "invalid_middle_label_ends_with_hyphen",
     .value = "a.b-.c",
     .hostname = false,
     .idn_hostname = false},

    // RFC 952 ASSUMPTIONS: underscore is not in the alphabet (TS d4 #14)
    {.name = "invalid_underscore_start",
     .value = "_hostname",
     .hostname = false,
     .idn_hostname = false},

    // RFC 952 ASSUMPTIONS: underscore is not in the alphabet (TS d4 #15)
    {.name = "invalid_underscore_end",
     .value = "hostname_",
     .hostname = false,
     .idn_hostname = false},

    // RFC 952 ASSUMPTIONS: underscore is not in the alphabet (TS d4 #16, d7+
    // #21)
    {.name = "invalid_underscore_middle",
     .value = "host_name",
     .hostname = false,
     .idn_hostname = false},

    // RFC 952 ASSUMPTIONS: no blank or space characters are permitted
    {.name = "invalid_space",
     .value = "host name",
     .hostname = false,
     .idn_hostname = false},

    // RFC 1035 §2.3.4 via RFC 1123 §2.1: exact TS d7+ #22 input (259 bytes,
    // mislabelled "256" in the test suite description)
    {.name = "invalid_ts_256_string",
     .value = "abcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyzabcdefghijk."
              "abcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyzabcdefghijk."
              "abcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyzabcdefghijk."
              "abcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyzabcdefghijk."
              "com",
     .hostname = false,
     .idn_hostname = false},

    // RFC 952 ASSUMPTIONS: U+FF0E (fullwidth full stop) is not in the ASCII
    // alphabet; UTF-8 bytes 0xEF 0xBC 0x8E (TS d4 #27, d7+ #16)
    // RFC 1123 §2.1: U+FF0E (FULLWIDTH FULL STOP) is not the ASCII label
    // separator. is_idn_hostname accepts it as a normal UTF-8 codepoint within
    // a label per RFC 5890 §2.3.2.3 (best-effort lexical handling); strict
    // IDNA2008 would map and reject, but that is out of scope here
    {.name = "invalid_fullwidth_dot",
     .value = "example\xef\xbc\x8e"
              "com",
     .hostname = false,
     .idn_hostname = true},

    // RFC 952 ASSUMPTIONS: any byte >= 0x80 is outside the ASCII alphabet
    {.name = "invalid_high_bit_byte",
     .value = "a\x80"
              "b"sv,
     .hostname = false,
     .idn_hostname = false},

    // RFC 952 ASSUMPTIONS: NUL byte (0x00) is not in the ASCII alphabet
    {.name = "invalid_nul_byte",
     .value = "a\x00"
              "b"sv,
     .hostname = false,
     .idn_hostname = false},

    // RFC 952 ASSUMPTIONS: '@' is not in the alphabet (A-Z 0-9 '-' '.')
    {.name = "invalid_at_sign",
     .value = "user@host",
     .hostname = false,
     .idn_hostname = false},

    // RFC 5891 §5.3: "first ensuring that the A-label is entirely in lowercase
    // (converting it to lowercase if necessary)". RFC 5890 §2.3.2.4 notes an
    // A-label matches "other (mixed-case or uppercase) potential labels in the
    // DNS"
    {.name = "xn_uppercase_body",
     .value = "xn--NXASMQ6B",
     .hostname = true,
     .idn_hostname = true},
    {.name = "xn_uppercase_body_with_tld",
     .value = "xn--NXASMQ6B.com",
     .hostname = true,
     .idn_hostname = true},
    {.name = "xn_uppercase_prefix_and_body",
     .value = "XN--NXASMQ6B.COM",
     .hostname = true,
     .idn_hostname = true},
    {.name = "xn_mixed_case_body",
     .value = "xn--NxAsMq6B.com",
     .hostname = true,
     .idn_hostname = true},
    {.name = "xn_uppercase_basic_portion",
     .value = "XN--MNCHEN-3YA",
     .hostname = true,
     .idn_hostname = true},
    {.name = "xn_uppercase_multiple_a_labels",
     .value = "XN--4GBWDL.XN--WGBH1C",
     .hostname = true,
     .idn_hostname = true},

    // Case folding must not rescue a label that is invalid on its own merits
    {.name = "xn_uppercase_leading_spacing_combining_mark",
     .value = "XN--HELLO-TXK",
     .hostname = false,
     .idn_hostname = false},
    {.name = "xn_uppercase_leading_nonspacing_mark",
     .value = "XN--HELLO-ZED",
     .hostname = false,
     .idn_hostname = false},

    // RFC 1123 §2.1 MUST: label of exactly 63 chars (TS d4 #17, TS d7+ #23)
    {.name = "valid_label_exactly_63",
     .value =
         "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa.com",
     .hostname = true,
     .idn_hostname = true},

    // RFC 1123 §2.1 MUST: single label of exactly 63 chars
    {.name = "valid_single_label_63",
     .value = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
     .hostname = true,
     .idn_hostname = true},

    // RFC 1123 §2.1 SHOULD: 253-byte total is under the 255-char cap
    // 63 + '.' + 63 + '.' + 63 + '.' + 61 = 253 bytes
    {.name = "valid_total_253",
     .value = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
     .hostname = true,
     .idn_hostname = true},

    // RFC 1123 §2.1: 254-byte hostname is under the 255 cap.
    // RFC 1035 §3.1: IDN strict presentation form caps the total at 253 octets
    // 63 + '.' + 63 + '.' + 63 + '.' + 62 = 254 bytes
    {.name = "total_254",
     .value = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
     .hostname = true,
     .idn_hostname = false},

    // RFC 1123 §2.1: exactly at the 255-char SHOULD limit.
    // RFC 1035 §3.1: IDN strict presentation form rejects 255 octets
    // 4 * 63 + 3 dots = 255 bytes
    {.name = "total_255",
     .value = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
     .hostname = true,
     .idn_hostname = false},

    // RFC 1123 §2.1 MUST: label exceeds 63-character limit (TS d4 #18, d7+ #24)
    {.name = "invalid_label_64",
     .value =
         "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa.com",
     .hostname = false,
     .idn_hostname = false},

    // RFC 1123 §2.1 MUST: single label of 64 chars exceeds per-label limit
    {.name = "invalid_single_label_64",
     .value =
         "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
     .hostname = false,
     .idn_hostname = false},

    // RFC 1035 §2.3.4 via RFC 1123 §2.1: total length exceeds 255 (constructed)
    // 63 + '.' + 63 + '.' + 63 + '.' + 62 + '.' + 'a' = 256 bytes; all labels
    // ≤ 63
    {.name = "invalid_total_256",
     .value =
         "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
         "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
         "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
         "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa.a",
     .hostname = false,
     .idn_hostname = false}) {
  EXPECT_EQ(sourcemeta::core::is_hostname(test_case.value), test_case.hostname);
  EXPECT_EQ(sourcemeta::core::is_idn_hostname(test_case.value),
            test_case.idn_hostname);
}

struct Hostname {
  std::string_view name;
  std::string_view value;
  bool expected;
};

TEST_TABLE(
    Hostname,

    // RFC 952 §B: a lone hyphen (or two) has no leading let-dig
    // a lone hyphen has no leading let-dig
    {.name = "invalid_hyphen_only", .value = "-", .expected = false},

    // two hyphens still have no leading let-dig
    {.name = "invalid_double_hyphen_only", .value = "--", .expected = false},

    // RFC 952 ASSUMPTIONS + RFC 1123 §2.1: shortest leading/trailing hyphen
    // label shortest label ending in a hyphen
    {.name = "invalid_minimal_trailing_hyphen",
     .value = "a-",
     .expected = false},

    // shortest label starting with a hyphen
    {.name = "invalid_minimal_leading_hyphen",
     .value = "-a",
     .expected = false},

    // RFC 1123 §2.1 + RFC 952 ASSUMPTIONS: the hyphen rule on a non-last label
    // first label of two starts with a hyphen
    {.name = "invalid_first_of_two_leading_hyphen",
     .value = "-a.b",
     .expected = false},

    // first label of two ends with a hyphen
    {.name = "invalid_first_of_two_trailing_hyphen",
     .value = "a-.b",
     .expected = false},

    // RFC 1123 §2.1 + RFC 952 ASSUMPTIONS: the hyphen rule on the last label
    // last label starts with a hyphen
    {.name = "invalid_last_label_leading_hyphen",
     .value = "a.-b",
     .expected = false},

    // last label ends with a hyphen
    {.name = "invalid_last_label_trailing_hyphen",
     .value = "a.b-",
     .expected = false},

    // RFC 952 §B: a whole label that is just a hyphen
    // a whole label that is just a hyphen, first
    {.name = "invalid_hyphen_label_first", .value = "-.a", .expected = false},

    // a whole label that is just a hyphen, last
    {.name = "invalid_hyphen_label_last", .value = "a.-", .expected = false},

    // RFC 952 §B: grammar has no rule against consecutive interior hyphens
    // three consecutive interior hyphens
    {.name = "valid_three_interior_hyphens",
     .value = "a---b",
     .expected = true},

    // an interior hyphen in each of three labels
    {.name = "valid_hyphen_in_every_label",
     .value = "a-b.c-d.e-f",
     .expected = true},

    // RFC 952 §B: <hname> requires a <name> between dots
    // two dots with no label anywhere
    {.name = "invalid_two_dots_only", .value = "..", .expected = false},

    // three dots with no label anywhere
    {.name = "invalid_three_dots_only", .value = "...", .expected = false},

    // RFC 952 §B: shortest empty-label forms, leading, trailing and interior
    // shortest trailing-dot form
    {.name = "invalid_minimal_trailing_dot", .value = "a.", .expected = false},

    // shortest leading-dot form
    {.name = "invalid_minimal_leading_dot", .value = ".a", .expected = false},

    // shortest empty interior label
    {.name = "invalid_minimal_double_dot", .value = "a..b", .expected = false},

    // RFC 952 §B: empty-label rule on names with more than one label
    // root-anchored FQDN form with three labels
    {.name = "invalid_fqdn_trailing_dot",
     .value = "www.example.com.",
     .expected = false},

    // leading dot before a two-label name
    {.name = "invalid_leading_dot_multi_label",
     .value = ".example.com",
     .expected = false},

    // two trailing dots after a two-label name
    {.name = "invalid_double_dot_before_tld",
     .value = "example.com..",
     .expected = false},

    // RFC 952 §B: <hname> ::= <name>*["."<name>] places no cap on label count
    // twenty single-character labels
    {.name = "valid_twenty_labels",
     .value = "a.b.c.d.e.f.g.h.i.j.k.l.m.n.o.p.q.r.s.t",
     .expected = true},

    // RFC 5890 §2.3.2.1: bare ACE prefix caught by the trailing-hyphen rule
    // first the bare ACE prefix: the trailing-hyphen rule rejects it before the
    // A-label check runs
    {.name = "xn_prefix_only", .value = "xn--", .expected = false},

    // RFC 5890 §2.3.2.1: the ACE prefix is case-insensitive
    // the same, in uppercase
    {.name = "xn_prefix_only_uppercase", .value = "XN--", .expected = false},

    // too short, or missing, the two-hyphen ACE prefix
    // two characters, too short to carry the ACE prefix
    {.name = "xn_two_characters", .value = "xn", .expected = true},

    // three characters, ends in a hyphen
    {.name = "xn_three_characters", .value = "xn-", .expected = false},

    // hyphen at position 3 only, so not an A-label
    {.name = "xn_single_hyphen_at_three", .value = "xn-a", .expected = true},

    // RFC 5890 §2.3.2.1: a body that does not decode to a valid U-label
    // a one-character Punycode body that does not decode to a U-label
    {.name = "xn_body_single_letter", .value = "xn--a", .expected = false},

    // RFC 5890 §2.3.2.1: the ACE prefix only counts at the start of a label
    // the ACE prefix only counts at the start of a label
    {.name = "xn_prefix_not_at_label_start",
     .value = "axn--1234",
     .expected = true},

    // RFC 5890 §2.3.2.1: the case-insensitive ACE prefix, every case
    // combination mixed-case prefix, lowercase body
    {.name = "xn_prefix_mixed_case_lower_body",
     .value = "Xn--4gbwdl",
     .expected = true},

    // mixed-case prefix on the second character
    {.name = "xn_prefix_mixed_case_second_char",
     .value = "xN--4gbwdl",
     .expected = true},

    // uppercase prefix, lowercase body
    {.name = "xn_prefix_uppercase_lower_body",
     .value = "XN--4gbwdl",
     .expected = true},

    // RFC 5890 §2.3.2.1: a valid A-label, alone and after an ASCII label
    // a valid A-label on its own
    {.name = "xn_single_label_valid", .value = "xn--4gbwdl", .expected = true},

    // a valid A-label after an ASCII label
    {.name = "xn_valid_second_label",
     .value = "example.xn--wgbh1c",
     .expected = true},

    // RFC 5890 §2.3.2.1: the A-label check also runs on non-leading labels
    // the A-label check also runs on non-leading labels
    {.name = "xn_invalid_second_label",
     .value = "example.xn--X",
     .expected = false},

    // RFC 5890 §2.3.2.1: real A-labels, including two around an ASCII label
    // the A-label for the Cyrillic .rf top-level domain
    {.name = "xn_valid_russian_tld", .value = "xn--p1ai", .expected = true},

    // A-labels around an ASCII label
    {.name = "xn_valid_two_a_labels_and_ascii",
     .value = "xn--p1ai.example.xn--p1ai",
     .expected = true},

    // RFC 952 ASSUMPTIONS: the last-character rule runs before the A-label
    // check an ACE-prefixed label ending in a hyphen, rejected by the LDH rule
    // first
    {.name = "xn_body_trailing_hyphen", .value = "xn--a-", .expected = false},

    // RFC 5890 §2.3.2.1: the bare ACE prefix as a middle label
    // the bare ACE prefix as a middle label
    {.name = "xn_prefix_only_middle_label",
     .value = "a.xn--.b",
     .expected = false},

    // RFC 5890 §2.3.2.1: Fake A-label, LDH-clean but not real Punycode
    // RFC 5890 §2.3.2.1 Fake A-label: LDH-clean, but the Punycode body starts
    // with the delimiter
    {.name = "xn_fake_body_leading_delimiter",
     .value = "xn---p1ai",
     .expected = false},

    // RFC 5890 §2.3.2.1 Fake A-label: the body does not round-trip through
    // Punycode
    {.name = "xn_fake_body_trailing_basic",
     .value = "xn--p1ai-a",
     .expected = false},

    // RFC 5890 §2.3.2.1: a valid A-label followed by an ASCII label
    // a valid A-label followed by an ASCII label
    {.name = "xn_valid_a_label_then_ascii",
     .value = "xn--p1ai.example",
     .expected = true},

    // RFC 952 ASSUMPTIONS: no blank characters permitted (trailing terminator)
    // a trailing newline, the classic line-oriented reader artefact
    {.name = "invalid_trailing_newline",
     .value = "example.com\n",
     .expected = false},

    // a trailing carriage return
    {.name = "invalid_trailing_carriage_return",
     .value = "example.com\r",
     .expected = false},

    // a trailing CRLF pair
    {.name = "invalid_trailing_crlf",
     .value = "example.com\r\n",
     .expected = false},

    // RFC 952 ASSUMPTIONS: no blank characters permitted (leading newline)
    // a leading newline
    {.name = "invalid_leading_newline",
     .value = "\nexample.com",
     .expected = false},

    // a lone newline
    {.name = "invalid_newline_only", .value = "\n", .expected = false},

    // RFC 952 ASSUMPTIONS: no blank characters permitted (tab and space)
    // a trailing tab
    {.name = "invalid_trailing_tab",
     .value = "example.com\t",
     .expected = false},

    // a leading space
    {.name = "invalid_leading_space",
     .value = " example.com",
     .expected = false},

    // a trailing space
    {.name = "invalid_trailing_space",
     .value = "example.com ",
     .expected = false},

    // a lone space
    {.name = "invalid_space_only", .value = " ", .expected = false},

    // RFC 952 ASSUMPTIONS: a newline where the label separator would go
    // a newline where the label separator would go
    {.name = "invalid_interior_newline",
     .value = "example\ncom",
     .expected = false},

    // RFC 952 ASSUMPTIONS: NUL is outside the alphabet, kept at an explicit
    // length a lone NUL byte
    {.name = "invalid_nul_only", .value = "\0"sv, .expected = false},

    // a valid name followed by a NUL
    {.name = "invalid_trailing_nul",
     .value = "example.com\0"sv,
     .expected = false},

    // a NUL before a valid name
    {.name = "invalid_leading_nul",
     .value = "\0example.com"sv,
     .expected = false},

    // a NUL that would truncate the name in a C string reader
    {.name = "invalid_nul_truncation_payload",
     .value = "example.com\0.evil.test"sv,
     .expected = false},

    // RFC 952 ASSUMPTIONS: an ASCII-case-fold is still outside the alphabet
    // U+212A KELVIN SIGN, which case-folds to ASCII k
    {.name = "invalid_kelvin_sign",
     .value = "a\xe2\x84\xaa"
              "b",
     .expected = false},

    // U+017F LATIN SMALL LETTER LONG S, which case-folds to ASCII s
    {.name = "invalid_long_s",
     .value = "a\xc5\xbf"
              "b",
     .expected = false},

    // U+0131 LATIN SMALL LETTER DOTLESS I
    {.name = "invalid_dotless_i",
     .value = "a\xc4\xb1"
              "b",
     .expected = false},

    // RFC 952 ASSUMPTIONS: only ASCII 0-9 are digits; other digit scripts are
    // not U+0660 ARABIC-INDIC DIGIT ZERO
    {.name = "invalid_arabic_indic_digit",
     .value = "a\xd9\xa0"
              "b",
     .expected = false},

    // U+FF10 FULLWIDTH DIGIT ZERO
    {.name = "invalid_fullwidth_digit",
     .value = "a\xef\xbc\x90"
              "b",
     .expected = false},

    // U+0966 DEVANAGARI DIGIT ZERO
    {.name = "invalid_devanagari_digit",
     .value = "a\xe0\xa5\xa6"
              "b",
     .expected = false},

    // RFC 952 ASSUMPTIONS: an accented letter, a non-ASCII space, both outside
    // it U+00E9, a plain accented Latin letter
    {.name = "invalid_latin_small_e_acute",
     .value = "caf\xc3\xa9.test",
     .expected = false},

    // U+00A0 NO-BREAK SPACE
    {.name = "invalid_non_breaking_space",
     .value = "a\xc2\xa0"
              "b",
     .expected = false},

    // RFC 952 ASSUMPTIONS: only U+002E is the dot; IDNA separators are not
    // U+3002 IDEOGRAPHIC FULL STOP, an IDNA separator but not an ASCII dot
    {.name = "invalid_ideographic_full_stop",
     .value = "example\xe3\x80\x82"
              "com",
     .expected = false},

    // U+FF61 HALFWIDTH IDEOGRAPHIC FULL STOP
    {.name = "invalid_halfwidth_ideographic_full_stop",
     .value = "example\xef\xbd\xa1"
              "com",
     .expected = false},

    // U+2024 ONE DOT LEADER, a full stop look-alike
    {.name = "invalid_one_dot_leader",
     .value = "example\xe2\x80\xa4"
              "com",
     .expected = false},

    // RFC 952 ASSUMPTIONS: a zero-width joiner is not in the alphabet
    // U+200D ZERO WIDTH JOINER
    {.name = "invalid_zero_width_joiner",
     .value = "a\xe2\x80\x8d"
              "b",
     .expected = false},

    // RFC 952 ASSUMPTIONS: malformed and lone UTF-8 bytes are outside the
    // alphabet a lone UTF-8 continuation byte in leading position
    {.name = "invalid_high_byte_leading",
     .value = "\x80"
              "ab",
     .expected = false},

    // 0xFF, which never appears in valid UTF-8
    {.name = "invalid_high_byte_trailing",
     .value = "ab\xff",
     .expected = false},

    // an overlong UTF-8 encoding of the ASCII full stop
    {.name = "invalid_overlong_full_stop",
     .value = "example\xc0\xae"
              "com",
     .expected = false},

    // a truncated two-byte UTF-8 sequence
    {.name = "invalid_truncated_utf8", .value = "ab\xc3", .expected = false},

    // RFC 1123 §2.1 DISCUSSION: a numeric TLD is not forbidden by the grammar
    // the single-label name every resolver ships with
    {.name = "valid_localhost", .value = "localhost", .expected = true},

    // RFC 1123 §2.1 mentions the dotted-decimal form only in a DISCUSSION
    // block, and the §2.5 requirements table has no entry for it, so the
    // grammar accepts it
    {.name = "valid_all_numeric_dotted_quad",
     .value = "127.0.0.1",
     .expected = true},

    // a label with no letters at all
    {.name = "valid_all_numeric_single_label",
     .value = "1234567890",
     .expected = true},

    // the all-numeric form at its widest
    {.name = "valid_max_dotted_quad",
     .value = "255.255.255.255",
     .expected = true},

    // RFC 1123 §2.1: the first-character relaxation applies in every label
    // RFC 1123 §2.1 relaxes the first character to let-dig in every label
    {.name = "valid_digit_first_every_label",
     .value = "1a.2b.3c",
     .expected = true},

    // RFC 952 §B: <let-dig> covers the full A-Z, a-z and 0-9 ranges
    // an entirely uppercase name
    {.name = "valid_uppercase_only", .value = "EXAMPLE.COM", .expected = true},

    // the top of the uppercase range
    {.name = "valid_single_uppercase_z", .value = "Z", .expected = true},

    // the top of the lowercase range
    {.name = "valid_single_lowercase_z", .value = "z", .expected = true},

    // the top of the digit range
    {.name = "valid_single_digit_nine", .value = "9", .expected = true},

    // RFC 1035 §2.3.4: a 63-octet label, not in the first position
    // 63-character label between two other labels
    {.name = "valid_middle_label_63",
     .value =
         "a.aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa.b",
     .expected = true},

    // 63-character label in last position
    {.name = "valid_last_label_63",
     .value =
         "a.aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
     .expected = true},

    // RFC 1035 §2.3.4: a 64-octet label, not in the first position
    // 64-character label between two other labels
    {.name = "invalid_middle_label_64",
     .value =
         "a.aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa.b",
     .expected = false},

    // 64-character label in last position
    {.name = "invalid_last_label_64",
     .value =
         "a.aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
     .expected = false},

    // 63 characters that are hyphens except the two required let-dig ends
    {.name = "valid_hyphen_heavy_label_63",
     .value = "a-------------------------------------------------------------b",
     .expected = true},

    // RFC 1035 §2.3.4: a real A-label at the 63-octet cap and one octet past it
    // the A-label for 55 letter a followed by U+00E4, exactly at the 63-octet
    // cap
    {.name = "xn_real_a_label_at_63",
     .value = "xn--aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa-uve",
     .expected = true},

    // the same shape with one more letter a, one octet past the cap
    {.name = "xn_real_a_label_at_64",
     .value =
         "xn--aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa-qye",
     .expected = false},

    // RFC 1123 §2.1: leading-position let-dig, every byte value 0x00-0xFF
    {.name = "byte_alphabet_leading_0x00",
     .value = "\x00"
              "ab"sv,
     .expected = false},
    {.name = "byte_alphabet_leading_0x01",
     .value = "\x01"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x02",
     .value = "\x02"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x03",
     .value = "\x03"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x04",
     .value = "\x04"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x05",
     .value = "\x05"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x06",
     .value = "\x06"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x07", .value = "\aab", .expected = false},
    {.name = "byte_alphabet_leading_0x08", .value = "\bab", .expected = false},
    {.name = "byte_alphabet_leading_0x09", .value = "\tab", .expected = false},
    {.name = "byte_alphabet_leading_0x0a", .value = "\nab", .expected = false},
    {.name = "byte_alphabet_leading_0x0b", .value = "\vab", .expected = false},
    {.name = "byte_alphabet_leading_0x0c", .value = "\fab", .expected = false},
    {.name = "byte_alphabet_leading_0x0d", .value = "\rab", .expected = false},
    {.name = "byte_alphabet_leading_0x0e",
     .value = "\x0e"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x0f",
     .value = "\x0f"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x10",
     .value = "\x10"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x11",
     .value = "\x11"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x12",
     .value = "\x12"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x13",
     .value = "\x13"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x14",
     .value = "\x14"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x15",
     .value = "\x15"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x16",
     .value = "\x16"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x17",
     .value = "\x17"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x18",
     .value = "\x18"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x19",
     .value = "\x19"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x1a",
     .value = "\x1a"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x1b",
     .value = "\x1b"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x1c",
     .value = "\x1c"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x1d",
     .value = "\x1d"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x1e",
     .value = "\x1e"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x1f",
     .value = "\x1f"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x20", .value = " ab", .expected = false},
    {.name = "byte_alphabet_leading_0x21", .value = "!ab", .expected = false},
    {.name = "byte_alphabet_leading_0x22", .value = "\"ab", .expected = false},
    {.name = "byte_alphabet_leading_0x23", .value = "#ab", .expected = false},
    {.name = "byte_alphabet_leading_0x24", .value = "$ab", .expected = false},
    {.name = "byte_alphabet_leading_0x25", .value = "%ab", .expected = false},
    {.name = "byte_alphabet_leading_0x26", .value = "&ab", .expected = false},
    {.name = "byte_alphabet_leading_0x27", .value = "'ab", .expected = false},
    {.name = "byte_alphabet_leading_0x28", .value = "(ab", .expected = false},
    {.name = "byte_alphabet_leading_0x29", .value = ")ab", .expected = false},
    {.name = "byte_alphabet_leading_0x2a", .value = "*ab", .expected = false},
    {.name = "byte_alphabet_leading_0x2b", .value = "+ab", .expected = false},
    {.name = "byte_alphabet_leading_0x2c", .value = ",ab", .expected = false},
    {.name = "byte_alphabet_leading_0x2d", .value = "-ab", .expected = false},
    {.name = "byte_alphabet_leading_0x2e", .value = ".ab", .expected = false},
    {.name = "byte_alphabet_leading_0x2f", .value = "/ab", .expected = false},
    {.name = "byte_alphabet_leading_0x30", .value = "0ab", .expected = true},
    {.name = "byte_alphabet_leading_0x31", .value = "1ab", .expected = true},
    {.name = "byte_alphabet_leading_0x32", .value = "2ab", .expected = true},
    {.name = "byte_alphabet_leading_0x33", .value = "3ab", .expected = true},
    {.name = "byte_alphabet_leading_0x34", .value = "4ab", .expected = true},
    {.name = "byte_alphabet_leading_0x35", .value = "5ab", .expected = true},
    {.name = "byte_alphabet_leading_0x36", .value = "6ab", .expected = true},
    {.name = "byte_alphabet_leading_0x37", .value = "7ab", .expected = true},
    {.name = "byte_alphabet_leading_0x38", .value = "8ab", .expected = true},
    {.name = "byte_alphabet_leading_0x39", .value = "9ab", .expected = true},
    {.name = "byte_alphabet_leading_0x3a", .value = ":ab", .expected = false},
    {.name = "byte_alphabet_leading_0x3b", .value = ";ab", .expected = false},
    {.name = "byte_alphabet_leading_0x3c", .value = "<ab", .expected = false},
    {.name = "byte_alphabet_leading_0x3d", .value = "=ab", .expected = false},
    {.name = "byte_alphabet_leading_0x3e", .value = ">ab", .expected = false},
    {.name = "byte_alphabet_leading_0x3f", .value = "?ab", .expected = false},
    {.name = "byte_alphabet_leading_0x40", .value = "@ab", .expected = false},
    {.name = "byte_alphabet_leading_0x41", .value = "Aab", .expected = true},
    {.name = "byte_alphabet_leading_0x42", .value = "Bab", .expected = true},
    {.name = "byte_alphabet_leading_0x43", .value = "Cab", .expected = true},
    {.name = "byte_alphabet_leading_0x44", .value = "Dab", .expected = true},
    {.name = "byte_alphabet_leading_0x45", .value = "Eab", .expected = true},
    {.name = "byte_alphabet_leading_0x46", .value = "Fab", .expected = true},
    {.name = "byte_alphabet_leading_0x47", .value = "Gab", .expected = true},
    {.name = "byte_alphabet_leading_0x48", .value = "Hab", .expected = true},
    {.name = "byte_alphabet_leading_0x49", .value = "Iab", .expected = true},
    {.name = "byte_alphabet_leading_0x4a", .value = "Jab", .expected = true},
    {.name = "byte_alphabet_leading_0x4b", .value = "Kab", .expected = true},
    {.name = "byte_alphabet_leading_0x4c", .value = "Lab", .expected = true},
    {.name = "byte_alphabet_leading_0x4d", .value = "Mab", .expected = true},
    {.name = "byte_alphabet_leading_0x4e", .value = "Nab", .expected = true},
    {.name = "byte_alphabet_leading_0x4f", .value = "Oab", .expected = true},
    {.name = "byte_alphabet_leading_0x50", .value = "Pab", .expected = true},
    {.name = "byte_alphabet_leading_0x51", .value = "Qab", .expected = true},
    {.name = "byte_alphabet_leading_0x52", .value = "Rab", .expected = true},
    {.name = "byte_alphabet_leading_0x53", .value = "Sab", .expected = true},
    {.name = "byte_alphabet_leading_0x54", .value = "Tab", .expected = true},
    {.name = "byte_alphabet_leading_0x55", .value = "Uab", .expected = true},
    {.name = "byte_alphabet_leading_0x56", .value = "Vab", .expected = true},
    {.name = "byte_alphabet_leading_0x57", .value = "Wab", .expected = true},
    {.name = "byte_alphabet_leading_0x58", .value = "Xab", .expected = true},
    {.name = "byte_alphabet_leading_0x59", .value = "Yab", .expected = true},
    {.name = "byte_alphabet_leading_0x5a", .value = "Zab", .expected = true},
    {.name = "byte_alphabet_leading_0x5b", .value = "[ab", .expected = false},
    {.name = "byte_alphabet_leading_0x5c", .value = "\\ab", .expected = false},
    {.name = "byte_alphabet_leading_0x5d", .value = "]ab", .expected = false},
    {.name = "byte_alphabet_leading_0x5e", .value = "^ab", .expected = false},
    {.name = "byte_alphabet_leading_0x5f", .value = "_ab", .expected = false},
    {.name = "byte_alphabet_leading_0x60", .value = "`ab", .expected = false},
    {.name = "byte_alphabet_leading_0x61", .value = "aab", .expected = true},
    {.name = "byte_alphabet_leading_0x62", .value = "bab", .expected = true},
    {.name = "byte_alphabet_leading_0x63", .value = "cab", .expected = true},
    {.name = "byte_alphabet_leading_0x64", .value = "dab", .expected = true},
    {.name = "byte_alphabet_leading_0x65", .value = "eab", .expected = true},
    {.name = "byte_alphabet_leading_0x66", .value = "fab", .expected = true},
    {.name = "byte_alphabet_leading_0x67", .value = "gab", .expected = true},
    {.name = "byte_alphabet_leading_0x68", .value = "hab", .expected = true},
    {.name = "byte_alphabet_leading_0x69", .value = "iab", .expected = true},
    {.name = "byte_alphabet_leading_0x6a", .value = "jab", .expected = true},
    {.name = "byte_alphabet_leading_0x6b", .value = "kab", .expected = true},
    {.name = "byte_alphabet_leading_0x6c", .value = "lab", .expected = true},
    {.name = "byte_alphabet_leading_0x6d", .value = "mab", .expected = true},
    {.name = "byte_alphabet_leading_0x6e", .value = "nab", .expected = true},
    {.name = "byte_alphabet_leading_0x6f", .value = "oab", .expected = true},
    {.name = "byte_alphabet_leading_0x70", .value = "pab", .expected = true},
    {.name = "byte_alphabet_leading_0x71", .value = "qab", .expected = true},
    {.name = "byte_alphabet_leading_0x72", .value = "rab", .expected = true},
    {.name = "byte_alphabet_leading_0x73", .value = "sab", .expected = true},
    {.name = "byte_alphabet_leading_0x74", .value = "tab", .expected = true},
    {.name = "byte_alphabet_leading_0x75", .value = "uab", .expected = true},
    {.name = "byte_alphabet_leading_0x76", .value = "vab", .expected = true},
    {.name = "byte_alphabet_leading_0x77", .value = "wab", .expected = true},
    {.name = "byte_alphabet_leading_0x78", .value = "xab", .expected = true},
    {.name = "byte_alphabet_leading_0x79", .value = "yab", .expected = true},
    {.name = "byte_alphabet_leading_0x7a", .value = "zab", .expected = true},
    {.name = "byte_alphabet_leading_0x7b", .value = "{ab", .expected = false},
    {.name = "byte_alphabet_leading_0x7c", .value = "|ab", .expected = false},
    {.name = "byte_alphabet_leading_0x7d", .value = "}ab", .expected = false},
    {.name = "byte_alphabet_leading_0x7e", .value = "~ab", .expected = false},
    {.name = "byte_alphabet_leading_0x7f",
     .value = "\x7f"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x80",
     .value = "\x80"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x81",
     .value = "\x81"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x82",
     .value = "\x82"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x83",
     .value = "\x83"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x84",
     .value = "\x84"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x85",
     .value = "\x85"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x86",
     .value = "\x86"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x87",
     .value = "\x87"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x88",
     .value = "\x88"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x89",
     .value = "\x89"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x8a",
     .value = "\x8a"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x8b",
     .value = "\x8b"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x8c",
     .value = "\x8c"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x8d",
     .value = "\x8d"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x8e",
     .value = "\x8e"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x8f",
     .value = "\x8f"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x90",
     .value = "\x90"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x91",
     .value = "\x91"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x92",
     .value = "\x92"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x93",
     .value = "\x93"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x94",
     .value = "\x94"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x95",
     .value = "\x95"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x96",
     .value = "\x96"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x97",
     .value = "\x97"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x98",
     .value = "\x98"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x99",
     .value = "\x99"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x9a",
     .value = "\x9a"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x9b",
     .value = "\x9b"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x9c",
     .value = "\x9c"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x9d",
     .value = "\x9d"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x9e",
     .value = "\x9e"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0x9f",
     .value = "\x9f"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xa0",
     .value = "\xa0"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xa1",
     .value = "\xa1"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xa2",
     .value = "\xa2"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xa3",
     .value = "\xa3"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xa4",
     .value = "\xa4"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xa5",
     .value = "\xa5"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xa6",
     .value = "\xa6"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xa7",
     .value = "\xa7"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xa8",
     .value = "\xa8"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xa9",
     .value = "\xa9"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xaa",
     .value = "\xaa"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xab",
     .value = "\xab"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xac",
     .value = "\xac"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xad",
     .value = "\xad"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xae",
     .value = "\xae"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xaf",
     .value = "\xaf"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xb0",
     .value = "\xb0"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xb1",
     .value = "\xb1"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xb2",
     .value = "\xb2"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xb3",
     .value = "\xb3"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xb4",
     .value = "\xb4"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xb5",
     .value = "\xb5"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xb6",
     .value = "\xb6"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xb7",
     .value = "\xb7"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xb8",
     .value = "\xb8"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xb9",
     .value = "\xb9"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xba",
     .value = "\xba"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xbb",
     .value = "\xbb"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xbc",
     .value = "\xbc"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xbd",
     .value = "\xbd"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xbe",
     .value = "\xbe"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xbf",
     .value = "\xbf"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xc0",
     .value = "\xc0"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xc1",
     .value = "\xc1"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xc2",
     .value = "\xc2"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xc3",
     .value = "\xc3"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xc4",
     .value = "\xc4"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xc5",
     .value = "\xc5"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xc6",
     .value = "\xc6"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xc7",
     .value = "\xc7"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xc8",
     .value = "\xc8"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xc9",
     .value = "\xc9"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xca",
     .value = "\xca"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xcb",
     .value = "\xcb"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xcc",
     .value = "\xcc"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xcd",
     .value = "\xcd"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xce",
     .value = "\xce"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xcf",
     .value = "\xcf"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xd0",
     .value = "\xd0"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xd1",
     .value = "\xd1"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xd2",
     .value = "\xd2"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xd3",
     .value = "\xd3"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xd4",
     .value = "\xd4"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xd5",
     .value = "\xd5"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xd6",
     .value = "\xd6"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xd7",
     .value = "\xd7"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xd8",
     .value = "\xd8"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xd9",
     .value = "\xd9"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xda",
     .value = "\xda"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xdb",
     .value = "\xdb"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xdc",
     .value = "\xdc"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xdd",
     .value = "\xdd"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xde",
     .value = "\xde"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xdf",
     .value = "\xdf"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xe0",
     .value = "\xe0"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xe1",
     .value = "\xe1"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xe2",
     .value = "\xe2"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xe3",
     .value = "\xe3"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xe4",
     .value = "\xe4"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xe5",
     .value = "\xe5"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xe6",
     .value = "\xe6"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xe7",
     .value = "\xe7"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xe8",
     .value = "\xe8"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xe9",
     .value = "\xe9"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xea",
     .value = "\xea"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xeb",
     .value = "\xeb"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xec",
     .value = "\xec"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xed",
     .value = "\xed"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xee",
     .value = "\xee"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xef",
     .value = "\xef"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xf0",
     .value = "\xf0"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xf1",
     .value = "\xf1"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xf2",
     .value = "\xf2"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xf3",
     .value = "\xf3"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xf4",
     .value = "\xf4"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xf5",
     .value = "\xf5"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xf6",
     .value = "\xf6"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xf7",
     .value = "\xf7"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xf8",
     .value = "\xf8"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xf9",
     .value = "\xf9"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xfa",
     .value = "\xfa"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xfb",
     .value = "\xfb"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xfc",
     .value = "\xfc"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xfd",
     .value = "\xfd"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xfe",
     .value = "\xfe"
              "ab",
     .expected = false},
    {.name = "byte_alphabet_leading_0xff",
     .value = "\xff"
              "ab",
     .expected = false},

    // RFC 952 §B: interior-position let-dig-hyp and the dot, every byte value
    {.name = "byte_alphabet_interior_0x00",
     .value = "a\x00"
              "b"sv,
     .expected = false},
    {.name = "byte_alphabet_interior_0x01",
     .value = "a\x01"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x02",
     .value = "a\x02"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x03",
     .value = "a\x03"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x04",
     .value = "a\x04"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x05",
     .value = "a\x05"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x06",
     .value = "a\x06"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x07", .value = "a\ab", .expected = false},
    {.name = "byte_alphabet_interior_0x08", .value = "a\bb", .expected = false},
    {.name = "byte_alphabet_interior_0x09", .value = "a\tb", .expected = false},
    {.name = "byte_alphabet_interior_0x0a", .value = "a\nb", .expected = false},
    {.name = "byte_alphabet_interior_0x0b", .value = "a\vb", .expected = false},
    {.name = "byte_alphabet_interior_0x0c", .value = "a\fb", .expected = false},
    {.name = "byte_alphabet_interior_0x0d", .value = "a\rb", .expected = false},
    {.name = "byte_alphabet_interior_0x0e",
     .value = "a\x0e"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x0f",
     .value = "a\x0f"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x10",
     .value = "a\x10"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x11",
     .value = "a\x11"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x12",
     .value = "a\x12"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x13",
     .value = "a\x13"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x14",
     .value = "a\x14"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x15",
     .value = "a\x15"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x16",
     .value = "a\x16"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x17",
     .value = "a\x17"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x18",
     .value = "a\x18"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x19",
     .value = "a\x19"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x1a",
     .value = "a\x1a"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x1b",
     .value = "a\x1b"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x1c",
     .value = "a\x1c"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x1d",
     .value = "a\x1d"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x1e",
     .value = "a\x1e"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x1f",
     .value = "a\x1f"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x20", .value = "a b", .expected = false},
    {.name = "byte_alphabet_interior_0x21", .value = "a!b", .expected = false},
    {.name = "byte_alphabet_interior_0x22", .value = "a\"b", .expected = false},
    {.name = "byte_alphabet_interior_0x23", .value = "a#b", .expected = false},
    {.name = "byte_alphabet_interior_0x24", .value = "a$b", .expected = false},
    {.name = "byte_alphabet_interior_0x25", .value = "a%b", .expected = false},
    {.name = "byte_alphabet_interior_0x26", .value = "a&b", .expected = false},
    {.name = "byte_alphabet_interior_0x27", .value = "a'b", .expected = false},
    {.name = "byte_alphabet_interior_0x28", .value = "a(b", .expected = false},
    {.name = "byte_alphabet_interior_0x29", .value = "a)b", .expected = false},
    {.name = "byte_alphabet_interior_0x2a", .value = "a*b", .expected = false},
    {.name = "byte_alphabet_interior_0x2b", .value = "a+b", .expected = false},
    {.name = "byte_alphabet_interior_0x2c", .value = "a,b", .expected = false},
    {.name = "byte_alphabet_interior_0x2d", .value = "a-b", .expected = true},
    {.name = "byte_alphabet_interior_0x2e", .value = "a.b", .expected = true},
    {.name = "byte_alphabet_interior_0x2f", .value = "a/b", .expected = false},
    {.name = "byte_alphabet_interior_0x30", .value = "a0b", .expected = true},
    {.name = "byte_alphabet_interior_0x31", .value = "a1b", .expected = true},
    {.name = "byte_alphabet_interior_0x32", .value = "a2b", .expected = true},
    {.name = "byte_alphabet_interior_0x33", .value = "a3b", .expected = true},
    {.name = "byte_alphabet_interior_0x34", .value = "a4b", .expected = true},
    {.name = "byte_alphabet_interior_0x35", .value = "a5b", .expected = true},
    {.name = "byte_alphabet_interior_0x36", .value = "a6b", .expected = true},
    {.name = "byte_alphabet_interior_0x37", .value = "a7b", .expected = true},
    {.name = "byte_alphabet_interior_0x38", .value = "a8b", .expected = true},
    {.name = "byte_alphabet_interior_0x39", .value = "a9b", .expected = true},
    {.name = "byte_alphabet_interior_0x3a", .value = "a:b", .expected = false},
    {.name = "byte_alphabet_interior_0x3b", .value = "a;b", .expected = false},
    {.name = "byte_alphabet_interior_0x3c", .value = "a<b", .expected = false},
    {.name = "byte_alphabet_interior_0x3d", .value = "a=b", .expected = false},
    {.name = "byte_alphabet_interior_0x3e", .value = "a>b", .expected = false},
    {.name = "byte_alphabet_interior_0x3f", .value = "a?b", .expected = false},
    {.name = "byte_alphabet_interior_0x40", .value = "a@b", .expected = false},
    {.name = "byte_alphabet_interior_0x41", .value = "aAb", .expected = true},
    {.name = "byte_alphabet_interior_0x42", .value = "aBb", .expected = true},
    {.name = "byte_alphabet_interior_0x43", .value = "aCb", .expected = true},
    {.name = "byte_alphabet_interior_0x44", .value = "aDb", .expected = true},
    {.name = "byte_alphabet_interior_0x45", .value = "aEb", .expected = true},
    {.name = "byte_alphabet_interior_0x46", .value = "aFb", .expected = true},
    {.name = "byte_alphabet_interior_0x47", .value = "aGb", .expected = true},
    {.name = "byte_alphabet_interior_0x48", .value = "aHb", .expected = true},
    {.name = "byte_alphabet_interior_0x49", .value = "aIb", .expected = true},
    {.name = "byte_alphabet_interior_0x4a", .value = "aJb", .expected = true},
    {.name = "byte_alphabet_interior_0x4b", .value = "aKb", .expected = true},
    {.name = "byte_alphabet_interior_0x4c", .value = "aLb", .expected = true},
    {.name = "byte_alphabet_interior_0x4d", .value = "aMb", .expected = true},
    {.name = "byte_alphabet_interior_0x4e", .value = "aNb", .expected = true},
    {.name = "byte_alphabet_interior_0x4f", .value = "aOb", .expected = true},
    {.name = "byte_alphabet_interior_0x50", .value = "aPb", .expected = true},
    {.name = "byte_alphabet_interior_0x51", .value = "aQb", .expected = true},
    {.name = "byte_alphabet_interior_0x52", .value = "aRb", .expected = true},
    {.name = "byte_alphabet_interior_0x53", .value = "aSb", .expected = true},
    {.name = "byte_alphabet_interior_0x54", .value = "aTb", .expected = true},
    {.name = "byte_alphabet_interior_0x55", .value = "aUb", .expected = true},
    {.name = "byte_alphabet_interior_0x56", .value = "aVb", .expected = true},
    {.name = "byte_alphabet_interior_0x57", .value = "aWb", .expected = true},
    {.name = "byte_alphabet_interior_0x58", .value = "aXb", .expected = true},
    {.name = "byte_alphabet_interior_0x59", .value = "aYb", .expected = true},
    {.name = "byte_alphabet_interior_0x5a", .value = "aZb", .expected = true},
    {.name = "byte_alphabet_interior_0x5b", .value = "a[b", .expected = false},
    {.name = "byte_alphabet_interior_0x5c", .value = "a\\b", .expected = false},
    {.name = "byte_alphabet_interior_0x5d", .value = "a]b", .expected = false},
    {.name = "byte_alphabet_interior_0x5e", .value = "a^b", .expected = false},
    {.name = "byte_alphabet_interior_0x5f", .value = "a_b", .expected = false},
    {.name = "byte_alphabet_interior_0x60", .value = "a`b", .expected = false},
    {.name = "byte_alphabet_interior_0x61", .value = "aab", .expected = true},
    {.name = "byte_alphabet_interior_0x62", .value = "abb", .expected = true},
    {.name = "byte_alphabet_interior_0x63", .value = "acb", .expected = true},
    {.name = "byte_alphabet_interior_0x64", .value = "adb", .expected = true},
    {.name = "byte_alphabet_interior_0x65", .value = "aeb", .expected = true},
    {.name = "byte_alphabet_interior_0x66", .value = "afb", .expected = true},
    {.name = "byte_alphabet_interior_0x67", .value = "agb", .expected = true},
    {.name = "byte_alphabet_interior_0x68", .value = "ahb", .expected = true},
    {.name = "byte_alphabet_interior_0x69", .value = "aib", .expected = true},
    {.name = "byte_alphabet_interior_0x6a", .value = "ajb", .expected = true},
    {.name = "byte_alphabet_interior_0x6b", .value = "akb", .expected = true},
    {.name = "byte_alphabet_interior_0x6c", .value = "alb", .expected = true},
    {.name = "byte_alphabet_interior_0x6d", .value = "amb", .expected = true},
    {.name = "byte_alphabet_interior_0x6e", .value = "anb", .expected = true},
    {.name = "byte_alphabet_interior_0x6f", .value = "aob", .expected = true},
    {.name = "byte_alphabet_interior_0x70", .value = "apb", .expected = true},
    {.name = "byte_alphabet_interior_0x71", .value = "aqb", .expected = true},
    {.name = "byte_alphabet_interior_0x72", .value = "arb", .expected = true},
    {.name = "byte_alphabet_interior_0x73", .value = "asb", .expected = true},
    {.name = "byte_alphabet_interior_0x74", .value = "atb", .expected = true},
    {.name = "byte_alphabet_interior_0x75", .value = "aub", .expected = true},
    {.name = "byte_alphabet_interior_0x76", .value = "avb", .expected = true},
    {.name = "byte_alphabet_interior_0x77", .value = "awb", .expected = true},
    {.name = "byte_alphabet_interior_0x78", .value = "axb", .expected = true},
    {.name = "byte_alphabet_interior_0x79", .value = "ayb", .expected = true},
    {.name = "byte_alphabet_interior_0x7a", .value = "azb", .expected = true},
    {.name = "byte_alphabet_interior_0x7b", .value = "a{b", .expected = false},
    {.name = "byte_alphabet_interior_0x7c", .value = "a|b", .expected = false},
    {.name = "byte_alphabet_interior_0x7d", .value = "a}b", .expected = false},
    {.name = "byte_alphabet_interior_0x7e", .value = "a~b", .expected = false},
    {.name = "byte_alphabet_interior_0x7f",
     .value = "a\x7f"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x80",
     .value = "a\x80"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x81",
     .value = "a\x81"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x82",
     .value = "a\x82"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x83",
     .value = "a\x83"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x84",
     .value = "a\x84"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x85",
     .value = "a\x85"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x86",
     .value = "a\x86"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x87",
     .value = "a\x87"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x88",
     .value = "a\x88"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x89",
     .value = "a\x89"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x8a",
     .value = "a\x8a"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x8b",
     .value = "a\x8b"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x8c",
     .value = "a\x8c"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x8d",
     .value = "a\x8d"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x8e",
     .value = "a\x8e"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x8f",
     .value = "a\x8f"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x90",
     .value = "a\x90"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x91",
     .value = "a\x91"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x92",
     .value = "a\x92"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x93",
     .value = "a\x93"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x94",
     .value = "a\x94"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x95",
     .value = "a\x95"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x96",
     .value = "a\x96"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x97",
     .value = "a\x97"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x98",
     .value = "a\x98"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x99",
     .value = "a\x99"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x9a",
     .value = "a\x9a"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x9b",
     .value = "a\x9b"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x9c",
     .value = "a\x9c"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x9d",
     .value = "a\x9d"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x9e",
     .value = "a\x9e"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0x9f",
     .value = "a\x9f"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xa0",
     .value = "a\xa0"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xa1",
     .value = "a\xa1"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xa2",
     .value = "a\xa2"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xa3",
     .value = "a\xa3"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xa4",
     .value = "a\xa4"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xa5",
     .value = "a\xa5"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xa6",
     .value = "a\xa6"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xa7",
     .value = "a\xa7"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xa8",
     .value = "a\xa8"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xa9",
     .value = "a\xa9"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xaa",
     .value = "a\xaa"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xab",
     .value = "a\xab"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xac",
     .value = "a\xac"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xad",
     .value = "a\xad"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xae",
     .value = "a\xae"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xaf",
     .value = "a\xaf"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xb0",
     .value = "a\xb0"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xb1",
     .value = "a\xb1"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xb2",
     .value = "a\xb2"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xb3",
     .value = "a\xb3"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xb4",
     .value = "a\xb4"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xb5",
     .value = "a\xb5"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xb6",
     .value = "a\xb6"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xb7",
     .value = "a\xb7"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xb8",
     .value = "a\xb8"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xb9",
     .value = "a\xb9"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xba",
     .value = "a\xba"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xbb",
     .value = "a\xbb"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xbc",
     .value = "a\xbc"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xbd",
     .value = "a\xbd"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xbe",
     .value = "a\xbe"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xbf",
     .value = "a\xbf"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xc0",
     .value = "a\xc0"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xc1",
     .value = "a\xc1"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xc2",
     .value = "a\xc2"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xc3",
     .value = "a\xc3"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xc4",
     .value = "a\xc4"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xc5",
     .value = "a\xc5"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xc6",
     .value = "a\xc6"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xc7",
     .value = "a\xc7"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xc8",
     .value = "a\xc8"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xc9",
     .value = "a\xc9"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xca",
     .value = "a\xca"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xcb",
     .value = "a\xcb"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xcc",
     .value = "a\xcc"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xcd",
     .value = "a\xcd"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xce",
     .value = "a\xce"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xcf",
     .value = "a\xcf"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xd0",
     .value = "a\xd0"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xd1",
     .value = "a\xd1"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xd2",
     .value = "a\xd2"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xd3",
     .value = "a\xd3"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xd4",
     .value = "a\xd4"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xd5",
     .value = "a\xd5"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xd6",
     .value = "a\xd6"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xd7",
     .value = "a\xd7"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xd8",
     .value = "a\xd8"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xd9",
     .value = "a\xd9"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xda",
     .value = "a\xda"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xdb",
     .value = "a\xdb"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xdc",
     .value = "a\xdc"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xdd",
     .value = "a\xdd"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xde",
     .value = "a\xde"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xdf",
     .value = "a\xdf"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xe0",
     .value = "a\xe0"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xe1",
     .value = "a\xe1"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xe2",
     .value = "a\xe2"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xe3",
     .value = "a\xe3"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xe4",
     .value = "a\xe4"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xe5",
     .value = "a\xe5"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xe6",
     .value = "a\xe6"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xe7",
     .value = "a\xe7"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xe8",
     .value = "a\xe8"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xe9",
     .value = "a\xe9"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xea",
     .value = "a\xea"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xeb",
     .value = "a\xeb"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xec",
     .value = "a\xec"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xed",
     .value = "a\xed"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xee",
     .value = "a\xee"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xef",
     .value = "a\xef"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xf0",
     .value = "a\xf0"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xf1",
     .value = "a\xf1"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xf2",
     .value = "a\xf2"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xf3",
     .value = "a\xf3"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xf4",
     .value = "a\xf4"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xf5",
     .value = "a\xf5"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xf6",
     .value = "a\xf6"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xf7",
     .value = "a\xf7"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xf8",
     .value = "a\xf8"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xf9",
     .value = "a\xf9"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xfa",
     .value = "a\xfa"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xfb",
     .value = "a\xfb"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xfc",
     .value = "a\xfc"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xfd",
     .value = "a\xfd"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xfe",
     .value = "a\xfe"
              "b",
     .expected = false},
    {.name = "byte_alphabet_interior_0xff",
     .value = "a\xff"
              "b",
     .expected = false},

    // RFC 952 §B: trailing-position let-dig, every byte value 0x00-0xFF
    {.name = "byte_alphabet_trailing_0x00",
     .value = "ab\x00"sv,
     .expected = false},
    {.name = "byte_alphabet_trailing_0x01",
     .value = "ab\x01",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x02",
     .value = "ab\x02",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x03",
     .value = "ab\x03",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x04",
     .value = "ab\x04",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x05",
     .value = "ab\x05",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x06",
     .value = "ab\x06",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x07", .value = "ab\a", .expected = false},
    {.name = "byte_alphabet_trailing_0x08", .value = "ab\b", .expected = false},
    {.name = "byte_alphabet_trailing_0x09", .value = "ab\t", .expected = false},
    {.name = "byte_alphabet_trailing_0x0a", .value = "ab\n", .expected = false},
    {.name = "byte_alphabet_trailing_0x0b", .value = "ab\v", .expected = false},
    {.name = "byte_alphabet_trailing_0x0c", .value = "ab\f", .expected = false},
    {.name = "byte_alphabet_trailing_0x0d", .value = "ab\r", .expected = false},
    {.name = "byte_alphabet_trailing_0x0e",
     .value = "ab\x0e",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x0f",
     .value = "ab\x0f",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x10",
     .value = "ab\x10",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x11",
     .value = "ab\x11",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x12",
     .value = "ab\x12",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x13",
     .value = "ab\x13",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x14",
     .value = "ab\x14",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x15",
     .value = "ab\x15",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x16",
     .value = "ab\x16",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x17",
     .value = "ab\x17",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x18",
     .value = "ab\x18",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x19",
     .value = "ab\x19",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x1a",
     .value = "ab\x1a",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x1b",
     .value = "ab\x1b",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x1c",
     .value = "ab\x1c",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x1d",
     .value = "ab\x1d",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x1e",
     .value = "ab\x1e",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x1f",
     .value = "ab\x1f",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x20", .value = "ab ", .expected = false},
    {.name = "byte_alphabet_trailing_0x21", .value = "ab!", .expected = false},
    {.name = "byte_alphabet_trailing_0x22", .value = "ab\"", .expected = false},
    {.name = "byte_alphabet_trailing_0x23", .value = "ab#", .expected = false},
    {.name = "byte_alphabet_trailing_0x24", .value = "ab$", .expected = false},
    {.name = "byte_alphabet_trailing_0x25", .value = "ab%", .expected = false},
    {.name = "byte_alphabet_trailing_0x26", .value = "ab&", .expected = false},
    {.name = "byte_alphabet_trailing_0x27", .value = "ab'", .expected = false},
    {.name = "byte_alphabet_trailing_0x28", .value = "ab(", .expected = false},
    {.name = "byte_alphabet_trailing_0x29", .value = "ab)", .expected = false},
    {.name = "byte_alphabet_trailing_0x2a", .value = "ab*", .expected = false},
    {.name = "byte_alphabet_trailing_0x2b", .value = "ab+", .expected = false},
    {.name = "byte_alphabet_trailing_0x2c", .value = "ab,", .expected = false},
    {.name = "byte_alphabet_trailing_0x2d", .value = "ab-", .expected = false},
    {.name = "byte_alphabet_trailing_0x2e", .value = "ab.", .expected = false},
    {.name = "byte_alphabet_trailing_0x2f", .value = "ab/", .expected = false},
    {.name = "byte_alphabet_trailing_0x30", .value = "ab0", .expected = true},
    {.name = "byte_alphabet_trailing_0x31", .value = "ab1", .expected = true},
    {.name = "byte_alphabet_trailing_0x32", .value = "ab2", .expected = true},
    {.name = "byte_alphabet_trailing_0x33", .value = "ab3", .expected = true},
    {.name = "byte_alphabet_trailing_0x34", .value = "ab4", .expected = true},
    {.name = "byte_alphabet_trailing_0x35", .value = "ab5", .expected = true},
    {.name = "byte_alphabet_trailing_0x36", .value = "ab6", .expected = true},
    {.name = "byte_alphabet_trailing_0x37", .value = "ab7", .expected = true},
    {.name = "byte_alphabet_trailing_0x38", .value = "ab8", .expected = true},
    {.name = "byte_alphabet_trailing_0x39", .value = "ab9", .expected = true},
    {.name = "byte_alphabet_trailing_0x3a", .value = "ab:", .expected = false},
    {.name = "byte_alphabet_trailing_0x3b", .value = "ab;", .expected = false},
    {.name = "byte_alphabet_trailing_0x3c", .value = "ab<", .expected = false},
    {.name = "byte_alphabet_trailing_0x3d", .value = "ab=", .expected = false},
    {.name = "byte_alphabet_trailing_0x3e", .value = "ab>", .expected = false},
    {.name = "byte_alphabet_trailing_0x3f", .value = "ab?", .expected = false},
    {.name = "byte_alphabet_trailing_0x40", .value = "ab@", .expected = false},
    {.name = "byte_alphabet_trailing_0x41", .value = "abA", .expected = true},
    {.name = "byte_alphabet_trailing_0x42", .value = "abB", .expected = true},
    {.name = "byte_alphabet_trailing_0x43", .value = "abC", .expected = true},
    {.name = "byte_alphabet_trailing_0x44", .value = "abD", .expected = true},
    {.name = "byte_alphabet_trailing_0x45", .value = "abE", .expected = true},
    {.name = "byte_alphabet_trailing_0x46", .value = "abF", .expected = true},
    {.name = "byte_alphabet_trailing_0x47", .value = "abG", .expected = true},
    {.name = "byte_alphabet_trailing_0x48", .value = "abH", .expected = true},
    {.name = "byte_alphabet_trailing_0x49", .value = "abI", .expected = true},
    {.name = "byte_alphabet_trailing_0x4a", .value = "abJ", .expected = true},
    {.name = "byte_alphabet_trailing_0x4b", .value = "abK", .expected = true},
    {.name = "byte_alphabet_trailing_0x4c", .value = "abL", .expected = true},
    {.name = "byte_alphabet_trailing_0x4d", .value = "abM", .expected = true},
    {.name = "byte_alphabet_trailing_0x4e", .value = "abN", .expected = true},
    {.name = "byte_alphabet_trailing_0x4f", .value = "abO", .expected = true},
    {.name = "byte_alphabet_trailing_0x50", .value = "abP", .expected = true},
    {.name = "byte_alphabet_trailing_0x51", .value = "abQ", .expected = true},
    {.name = "byte_alphabet_trailing_0x52", .value = "abR", .expected = true},
    {.name = "byte_alphabet_trailing_0x53", .value = "abS", .expected = true},
    {.name = "byte_alphabet_trailing_0x54", .value = "abT", .expected = true},
    {.name = "byte_alphabet_trailing_0x55", .value = "abU", .expected = true},
    {.name = "byte_alphabet_trailing_0x56", .value = "abV", .expected = true},
    {.name = "byte_alphabet_trailing_0x57", .value = "abW", .expected = true},
    {.name = "byte_alphabet_trailing_0x58", .value = "abX", .expected = true},
    {.name = "byte_alphabet_trailing_0x59", .value = "abY", .expected = true},
    {.name = "byte_alphabet_trailing_0x5a", .value = "abZ", .expected = true},
    {.name = "byte_alphabet_trailing_0x5b", .value = "ab[", .expected = false},
    {.name = "byte_alphabet_trailing_0x5c", .value = "ab\\", .expected = false},
    {.name = "byte_alphabet_trailing_0x5d", .value = "ab]", .expected = false},
    {.name = "byte_alphabet_trailing_0x5e", .value = "ab^", .expected = false},
    {.name = "byte_alphabet_trailing_0x5f", .value = "ab_", .expected = false},
    {.name = "byte_alphabet_trailing_0x60", .value = "ab`", .expected = false},
    {.name = "byte_alphabet_trailing_0x61", .value = "aba", .expected = true},
    {.name = "byte_alphabet_trailing_0x62", .value = "abb", .expected = true},
    {.name = "byte_alphabet_trailing_0x63", .value = "abc", .expected = true},
    {.name = "byte_alphabet_trailing_0x64", .value = "abd", .expected = true},
    {.name = "byte_alphabet_trailing_0x65", .value = "abe", .expected = true},
    {.name = "byte_alphabet_trailing_0x66", .value = "abf", .expected = true},
    {.name = "byte_alphabet_trailing_0x67", .value = "abg", .expected = true},
    {.name = "byte_alphabet_trailing_0x68", .value = "abh", .expected = true},
    {.name = "byte_alphabet_trailing_0x69", .value = "abi", .expected = true},
    {.name = "byte_alphabet_trailing_0x6a", .value = "abj", .expected = true},
    {.name = "byte_alphabet_trailing_0x6b", .value = "abk", .expected = true},
    {.name = "byte_alphabet_trailing_0x6c", .value = "abl", .expected = true},
    {.name = "byte_alphabet_trailing_0x6d", .value = "abm", .expected = true},
    {.name = "byte_alphabet_trailing_0x6e", .value = "abn", .expected = true},
    {.name = "byte_alphabet_trailing_0x6f", .value = "abo", .expected = true},
    {.name = "byte_alphabet_trailing_0x70", .value = "abp", .expected = true},
    {.name = "byte_alphabet_trailing_0x71", .value = "abq", .expected = true},
    {.name = "byte_alphabet_trailing_0x72", .value = "abr", .expected = true},
    {.name = "byte_alphabet_trailing_0x73", .value = "abs", .expected = true},
    {.name = "byte_alphabet_trailing_0x74", .value = "abt", .expected = true},
    {.name = "byte_alphabet_trailing_0x75", .value = "abu", .expected = true},
    {.name = "byte_alphabet_trailing_0x76", .value = "abv", .expected = true},
    {.name = "byte_alphabet_trailing_0x77", .value = "abw", .expected = true},
    {.name = "byte_alphabet_trailing_0x78", .value = "abx", .expected = true},
    {.name = "byte_alphabet_trailing_0x79", .value = "aby", .expected = true},
    {.name = "byte_alphabet_trailing_0x7a", .value = "abz", .expected = true},
    {.name = "byte_alphabet_trailing_0x7b", .value = "ab{", .expected = false},
    {.name = "byte_alphabet_trailing_0x7c", .value = "ab|", .expected = false},
    {.name = "byte_alphabet_trailing_0x7d", .value = "ab}", .expected = false},
    {.name = "byte_alphabet_trailing_0x7e", .value = "ab~", .expected = false},
    {.name = "byte_alphabet_trailing_0x7f",
     .value = "ab\x7f",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x80",
     .value = "ab\x80",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x81",
     .value = "ab\x81",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x82",
     .value = "ab\x82",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x83",
     .value = "ab\x83",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x84",
     .value = "ab\x84",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x85",
     .value = "ab\x85",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x86",
     .value = "ab\x86",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x87",
     .value = "ab\x87",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x88",
     .value = "ab\x88",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x89",
     .value = "ab\x89",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x8a",
     .value = "ab\x8a",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x8b",
     .value = "ab\x8b",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x8c",
     .value = "ab\x8c",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x8d",
     .value = "ab\x8d",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x8e",
     .value = "ab\x8e",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x8f",
     .value = "ab\x8f",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x90",
     .value = "ab\x90",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x91",
     .value = "ab\x91",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x92",
     .value = "ab\x92",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x93",
     .value = "ab\x93",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x94",
     .value = "ab\x94",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x95",
     .value = "ab\x95",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x96",
     .value = "ab\x96",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x97",
     .value = "ab\x97",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x98",
     .value = "ab\x98",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x99",
     .value = "ab\x99",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x9a",
     .value = "ab\x9a",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x9b",
     .value = "ab\x9b",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x9c",
     .value = "ab\x9c",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x9d",
     .value = "ab\x9d",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x9e",
     .value = "ab\x9e",
     .expected = false},
    {.name = "byte_alphabet_trailing_0x9f",
     .value = "ab\x9f",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xa0",
     .value = "ab\xa0",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xa1",
     .value = "ab\xa1",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xa2",
     .value = "ab\xa2",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xa3",
     .value = "ab\xa3",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xa4",
     .value = "ab\xa4",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xa5",
     .value = "ab\xa5",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xa6",
     .value = "ab\xa6",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xa7",
     .value = "ab\xa7",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xa8",
     .value = "ab\xa8",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xa9",
     .value = "ab\xa9",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xaa",
     .value = "ab\xaa",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xab",
     .value = "ab\xab",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xac",
     .value = "ab\xac",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xad",
     .value = "ab\xad",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xae",
     .value = "ab\xae",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xaf",
     .value = "ab\xaf",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xb0",
     .value = "ab\xb0",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xb1",
     .value = "ab\xb1",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xb2",
     .value = "ab\xb2",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xb3",
     .value = "ab\xb3",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xb4",
     .value = "ab\xb4",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xb5",
     .value = "ab\xb5",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xb6",
     .value = "ab\xb6",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xb7",
     .value = "ab\xb7",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xb8",
     .value = "ab\xb8",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xb9",
     .value = "ab\xb9",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xba",
     .value = "ab\xba",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xbb",
     .value = "ab\xbb",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xbc",
     .value = "ab\xbc",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xbd",
     .value = "ab\xbd",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xbe",
     .value = "ab\xbe",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xbf",
     .value = "ab\xbf",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xc0",
     .value = "ab\xc0",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xc1",
     .value = "ab\xc1",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xc2",
     .value = "ab\xc2",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xc3",
     .value = "ab\xc3",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xc4",
     .value = "ab\xc4",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xc5",
     .value = "ab\xc5",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xc6",
     .value = "ab\xc6",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xc7",
     .value = "ab\xc7",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xc8",
     .value = "ab\xc8",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xc9",
     .value = "ab\xc9",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xca",
     .value = "ab\xca",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xcb",
     .value = "ab\xcb",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xcc",
     .value = "ab\xcc",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xcd",
     .value = "ab\xcd",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xce",
     .value = "ab\xce",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xcf",
     .value = "ab\xcf",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xd0",
     .value = "ab\xd0",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xd1",
     .value = "ab\xd1",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xd2",
     .value = "ab\xd2",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xd3",
     .value = "ab\xd3",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xd4",
     .value = "ab\xd4",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xd5",
     .value = "ab\xd5",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xd6",
     .value = "ab\xd6",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xd7",
     .value = "ab\xd7",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xd8",
     .value = "ab\xd8",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xd9",
     .value = "ab\xd9",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xda",
     .value = "ab\xda",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xdb",
     .value = "ab\xdb",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xdc",
     .value = "ab\xdc",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xdd",
     .value = "ab\xdd",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xde",
     .value = "ab\xde",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xdf",
     .value = "ab\xdf",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xe0",
     .value = "ab\xe0",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xe1",
     .value = "ab\xe1",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xe2",
     .value = "ab\xe2",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xe3",
     .value = "ab\xe3",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xe4",
     .value = "ab\xe4",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xe5",
     .value = "ab\xe5",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xe6",
     .value = "ab\xe6",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xe7",
     .value = "ab\xe7",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xe8",
     .value = "ab\xe8",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xe9",
     .value = "ab\xe9",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xea",
     .value = "ab\xea",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xeb",
     .value = "ab\xeb",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xec",
     .value = "ab\xec",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xed",
     .value = "ab\xed",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xee",
     .value = "ab\xee",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xef",
     .value = "ab\xef",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xf0",
     .value = "ab\xf0",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xf1",
     .value = "ab\xf1",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xf2",
     .value = "ab\xf2",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xf3",
     .value = "ab\xf3",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xf4",
     .value = "ab\xf4",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xf5",
     .value = "ab\xf5",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xf6",
     .value = "ab\xf6",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xf7",
     .value = "ab\xf7",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xf8",
     .value = "ab\xf8",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xf9",
     .value = "ab\xf9",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xfa",
     .value = "ab\xfa",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xfb",
     .value = "ab\xfb",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xfc",
     .value = "ab\xfc",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xfd",
     .value = "ab\xfd",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xfe",
     .value = "ab\xfe",
     .expected = false},
    {.name = "byte_alphabet_trailing_0xff",
     .value = "ab\xff",
     .expected = false},

    // 63 digits in a single label
    {.name = "valid_all_digit_label_63",
     .value = "111111111111111111111111111111111111111111111111111111111111111",
     .expected = true},

    // RFC 1123 §2.1: 255-byte cap via many short labels, not four long ones
    {.name = "valid_total_255_many_short_labels",
     .value = "a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a."
              "a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a."
              "a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a."
              "a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a",
     .expected = true},

    // RFC 1123 §2.1: one byte over the 255 cap, same many-short-labels shape
    {.name = "invalid_total_256_many_short_labels",
     .value =
         "aa.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a."
         "a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a."
         "a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a."
         "a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a.a",
     .expected = false}) {
  EXPECT_EQ(sourcemeta::core::is_hostname(test_case.value), test_case.expected);
}

struct HostnameLabel {
  std::string_view name;
  std::string_view value;
  bool expected;
};

TEST_TABLE(
    HostnameLabel,
    {.name = "label_letters", .value = "example", .expected = true},
    {.name = "label_starting_with_a_digit", .value = "1host", .expected = true},
    {.name = "label_of_one_character", .value = "a", .expected = true},
    {.name = "label_with_inner_hyphens", .value = "a--b", .expected = true},
    {.name = "label_starting_with_a_hyphen",
     .value = "-bad",
     .expected = false},
    {.name = "label_ending_with_a_hyphen", .value = "bad-", .expected = false},
    {.name = "label_that_is_empty", .value = "", .expected = false},
    {.name = "label_with_a_period", .value = "a.b", .expected = false},
    {.name = "label_with_an_underscore", .value = "a_b", .expected = false},
    {.name = "label_of_sixty_three_characters",
     .value = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
     .expected = true},
    {.name = "label_of_sixty_four_characters",
     .value =
         "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
     .expected = false}) {
  EXPECT_EQ(sourcemeta::core::is_hostname_label(test_case.value),
            test_case.expected);
}

// RFC 1123 §2.1: the length check runs before any label scan
TEST(invalid_total_far_over_cap) {
  // the total-length check runs before any label scan, so an input far past
  // the cap is rejected without walking it
  EXPECT_FALSE(sourcemeta::core::is_hostname(std::string(100000, 'a')));
}
