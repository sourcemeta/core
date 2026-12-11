#include <sourcemeta/core/dns.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

struct IDNHostnameOnly {
  std::string_view name;
  std::string_view value;
  bool expected;
};

TEST_TABLE(
    IDNHostnameOnly,
    // RFC 5893 sec 2: a digit-first label is invalid in a Bidi domain name
    // (whole-name rule)
    {.name = "invalid_bidi_digit_first_in_bidi_domain",
     .value = "\x30\x61\x2e\xd7\x90",
     .expected = false},
    // RFC 5893 sec 2 cond 1: label must start with L, R or AL
    {.name = "invalid_bidi_single_label_digit_then_rtl",
     .value = "\x30\xd8\xa7",
     .expected = false},
    // RFC 5893 sec 2 cond 5: an LTR label may not contain an RTL letter
    {.name = "invalid_bidi_ltr_label_with_rtl_letter",
     .value = "\x61\xd7\x90",
     .expected = false},
    // RFC 5890 sec 2.3.2.1 + 5892 sec 2.6: decodes to U+00A1 (DISALLOWED)
    {.name = "invalid_a_label_decodes_to_disallowed",
     .value = "\x78\x6e\x2d\x2d\x37\x61",
     .expected = false},
    // RFC 5890 sec 2.3.2.1: A-label decodes to the all-ASCII label example
    {.name = "invalid_a_label_decodes_to_ascii_only",
     .value = "\x78\x6e\x2d\x2d\x65\x78\x61\x6d\x70\x6c\x65\x2d",
     .expected = false},
    // RFC 5890 sec 2.3.2.1 + 5893: decodes to a-grave + Hebrew aleph
    {.name = "invalid_a_label_decodes_to_bidi_violation",
     .value = "\x78\x6e\x2d\x2d\x30\x63\x61\x32\x34\x77",
     .expected = false},
    // RFC 5891 sec 5.4: non-canonical Punycode; canonical form is xn--9uc
    {.name = "invalid_noncanonical_punycode",
     .value = "\x78\x6e\x2d\x2d\x2d\x39\x75\x63",
     .expected = false},
    // RFC 5892 sec 2.6: fullwidth digits U+FF11..U+FF13 are DISALLOWED
    {.name = "invalid_fullwidth_digits",
     .value = "\xef\xbc\x91\xef\xbc\x92\xef\xbc\x93",
     .expected = false},
    // RFC 5892 sec 2.6: U+200B (ZERO WIDTH SPACE) is DISALLOWED
    {.name = "invalid_zero_width_space",
     .value = "\x61\xe2\x80\x8b\x62",
     .expected = false},
    // RFC 5892 appendix A.1 (errata 3312): the ZWNJ rule must hold at every
    // occurrence
    {.name = "invalid_zwnj_failing_at_one_occurrence",
     .value =
         "\xe0\xa4\x95\xe0\xa5\x8d\xe2\x80\x8c\xe0\xa4\xb7\x78\xe2\x80\x8c\x79",
     .expected = false},
    // RFC 5891 Section 4.2.4 caps a label at 63 octets in its A-label form,
    // which a long enough U-label exceeds however compactly it encodes
    {.name = "invalid_u_label_far_past_63_octets",
     .value =
         "\xcf\x80\xce\xb1\xcf\x81\xce\xac\xce\xb4\xce\xb5\xce\xb9\xce\xb3\xce"
         "\xbc\xce\xb1\xcf\x80\xce\xb1\xcf\x81\xce\xac\xce\xb4\xce\xb5\xce\xb9"
         "\xce\xb3\xce\xbc\xce\xb1\xcf\x80\xce\xb1\xcf\x81\xce\xac\xce\xb4\xce"
         "\xb5\xce\xb9\xce\xb3\xce\xbc\xce\xb1\xcf\x80\xce\xb1\xcf\x81\xce\xac"
         "\xce\xb4\xce\xb5\xce\xb9\xce\xb3\xce\xbc\xce\xb1\xcf\x80\xce\xb1\xcf"
         "\x81\xce\xac\xce\xb4\xce\xb5\xce\xb9\xce\xb3\xce\xbc\xce\xb1\xcf\x80"
         "\xce\xb1\xcf\x81\xce\xac\xce\xb4\xce\xb5\xce\xb9\xce\xb3\xce\xbc\xce"
         "\xb1\xcf\x80\xce\xb1\xcf\x81\xce\xac\xce\xb4\xce\xb5\xce\xb9\xce\xb3"
         "\xce\xbc\xce\xb1\xcf\x80\xce\xb1\xcf\x81\xce\xac\xce\xb4\xce\xb5\xce"
         "\xb9\xce\xb3\xce\xbc\xce\xb1\xcf\x80\xce\xb1\xcf\x81\xce\xac\xce\xb4"
         "\xce\xb5\xce\xb9\xce\xb3\xce\xbc\xce\xb1\xcf\x80\xce\xb1\xcf\x81\xce"
         "\xac\xce\xb4\xce\xb5\xce\xb9\xce\xb3\xce\xbc\xce\xb1",
     .expected = false}) {
  EXPECT_EQ(sourcemeta::core::is_idn_hostname(test_case.value),
            test_case.expected);
}

struct IDNHostname {
  std::string_view name;
  std::string_view value;
  bool idn_hostname;
  bool hostname;
};

TEST_TABLE(
    IDNHostname,

    // example.test rendered in Hangul (RFC 5890 §2.3.2.3)
    // Bytes: 실=EC8BA4 례=EBA180 .=2E 테=ED858C 스=EC8AA4 트=ED8AB8
    {.name = "valid_hangul_example_test",
     .value = "\xec\x8b\xa4\xeb\xa1\x80"
              ".\xed\x85\x8c\xec\x8a\xa4\xed\x8a\xb8",
     .idn_hostname = true,
     .hostname = false},

    // RFC 1123 §2.1: ASCII single label is a subset of the extended grammar
    {.name = "valid_ascii_single_label",
     .value = "hostname",
     .idn_hostname = true,
     .hostname = true},
    {.name = "valid_ascii_dotted",
     .value = "www.example.com",
     .idn_hostname = true,
     .hostname = true},
    {.name = "valid_ascii_with_hyphen",
     .value = "host-name",
     .idn_hostname = true,
     .hostname = true},
    {.name = "valid_ascii_with_digits",
     .value = "h0stn4me",
     .idn_hostname = true,
     .hostname = true},
    {.name = "valid_ascii_leading_digit",
     .value = "1host",
     .idn_hostname = true,
     .hostname = true},
    {.name = "valid_ascii_trailing_digit",
     .value = "hostnam3",
     .idn_hostname = true,
     .hostname = true},

    // RFC 5890 §2.3.2.1: A-label form xn--... (purely ASCII LDH)
    {.name = "valid_ascii_a_label_form",
     .value = "xn--ihqwcrb4cv8a8dqg056pqjye",
     .idn_hostname = true,
     .hostname = true},

    // RFC 5890 §2.3.2.3 / RFC 6532 §3.1: U-label (2-byte UTF-8: U+03B1)
    {.name = "valid_label_two_byte_utf8",
     .value = "\xce\xb1",
     .idn_hostname = true,
     .hostname = false},

    // RFC 5890 §2.3.2.3 / RFC 6532 §3.1: U-label (3-byte UTF-8: U+4E2D 中)
    {.name = "valid_label_three_byte_utf8",
     .value = "\xe4\xb8\xad",
     .idn_hostname = true,
     .hostname = false},

    // RFC 5890 §2.3.2.3 / RFC 6532 §3.1: U-label with a 4-byte UTF-8 codepoint
    // (U+20000 CJK UNIFIED IDEOGRAPH-20000, PVALID per RFC 5892)
    {.name = "valid_label_four_byte_utf8",
     .value = "\xf0\xa0\x80\x80",
     .idn_hostname = true,
     .hostname = false},
    {.name = "valid_mixed_ascii_and_utf8_labels",
     .value = "example.\xce\xb1.com",
     .idn_hostname = true,
     .hostname = false},
    {.name = "valid_utf8_label_with_internal_hyphen",
     .value = "\xce\xb1-\xe4\xb8\xad",
     .idn_hostname = true,
     .hostname = false},

    // U+03B1, U+4E2D, U+20000 are all PVALID per RFC 5892
    {.name = "valid_utf8_only_dotted",
     .value = "\xce\xb1.\xe4\xb8\xad.\xf0\xa0\x80\x80",
     .idn_hostname = true,
     .hostname = false},
    {.name = "invalid_empty",
     .value = "",
     .idn_hostname = false,
     .hostname = false},

    // RFC 1123 §2.1: a label may not begin with a hyphen
    {.name = "invalid_leading_hyphen",
     .value = "-hello",
     .idn_hostname = false,
     .hostname = false},

    // RFC 952 §B: a label may not end with a hyphen
    {.name = "invalid_trailing_hyphen",
     .value = "hello-",
     .idn_hostname = false,
     .hostname = false},
    {.name = "invalid_leading_and_trailing_hyphen",
     .value = "-hello-",
     .idn_hostname = false,
     .hostname = false},
    {.name = "invalid_utf8_label_trailing_hyphen",
     .value = "\xce\xb1-",
     .idn_hostname = false,
     .hostname = false},

    // RFC 5891 §4.2.3.1: a label must not contain "--" in the third and fourth
    // positions unless it is a valid A-label. This is a plain DNS host name
    // (accepted by is_hostname) but a reserved R-LDH label for IDNA
    {.name = "invalid_reserved_ldh_double_hyphen",
     .value = "bc--de",
     .idn_hostname = false,
     .hostname = true},
    {.name = "invalid_reserved_ldh_double_hyphen_dotted",
     .value = "a.bc--de.f",
     .idn_hostname = false,
     .hostname = true},

    // RFC 5890 §2.3.2.1: the "xn--" ACE prefix is the one permitted use of "--"
    // in the third and fourth positions, so a valid A-label is not rejected
    {.name = "valid_a_label_double_hyphen_not_rejected",
     .value = "xn--mnchen-3ya",
     .idn_hostname = true,
     .hostname = true},
    {.name = "invalid_leading_dot",
     .value = ".example",
     .idn_hostname = false,
     .hostname = false},
    {.name = "invalid_trailing_dot",
     .value = "example.",
     .idn_hostname = false,
     .hostname = false},
    {.name = "invalid_consecutive_dots",
     .value = "a..b",
     .idn_hostname = false,
     .hostname = false},

    // Space and "$" are neither ASCII LDH nor UTF-8 lead bytes
    {.name = "invalid_dollar_amount_with_arrows",
     .value = "-> $1.00 <--",
     .idn_hostname = false,
     .hostname = false},
    {.name = "invalid_internal_space",
     .value = "a b",
     .idn_hostname = false,
     .hostname = false},
    {.name = "invalid_underscore",
     .value = "a_b",
     .idn_hostname = false,
     .hostname = false},

    // RFC 6532 §3.1: lone continuation byte (0xBF) cannot start a UTF-8
    // sequence
    {.name = "invalid_lone_continuation_byte",
     .value = "\xbf",
     .idn_hostname = false,
     .hostname = false},

    // RFC 6532 §3.1: 2-byte starter without a continuation byte
    {.name = "invalid_truncated_two_byte",
     .value = "\xce",
     .idn_hostname = false,
     .hostname = false},

    // RFC 6532 §3.1: %xE0 %x80-9F is an overlong 3-byte encoding
    {.name = "invalid_overlong_three_byte",
     .value = "\xe0\x80\xa0",
     .idn_hostname = false,
     .hostname = false},

    // RFC 6532 §3.1: U+D800 surrogate codepoint is forbidden
    {.name = "invalid_surrogate_codepoint",
     .value = "\xed\xa0\x80",
     .idn_hostname = false,
     .hostname = false},

    // RFC 6532 §3.1: codepoints above U+10FFFF are forbidden
    {.name = "invalid_above_max_codepoint",
     .value = "\xf4\x90\x80\x80",
     .idn_hostname = false,
     .hostname = false},

    // RFC 6532 §3.1: 4-byte starter with truncated continuation
    {.name = "invalid_truncated_four_byte",
     .value = "\xf0\x9f\x98",
     .idn_hostname = false,
     .hostname = false},

    // RFC 6532 §3.1: %xC0 is a forbidden lead byte (overlong U+0000)
    {.name = "invalid_overlong_c0",
     .value = "\xc0\x80",
     .idn_hostname = false,
     .hostname = false},

    // RFC 6532 §3.1: %xF5 is not a valid lead byte
    {.name = "invalid_lead_f5",
     .value = "\xf5\x80\x80\x80",
     .idn_hostname = false,
     .hostname = false},
    {.name = "invalid_invalid_utf8_in_middle_label",
     .value = "a.\xc0\x80.b",
     .idn_hostname = false,
     .hostname = false},

    // RFC 5890 §2.3.2.3: 실례.테스트 ("example.test" in Hangul)
    {.name = "valid_hangul_example_test_full",
     .value = "\xec\x8b\xa4\xeb\xa1\x80.\xed\x85\x8c\xec\x8a\xa4\xed\x8a\xb8",
     .idn_hostname = true,
     .hostname = false},

    // RFC 5891 §4.2.3.2: first character must not be a combining mark.
    // U+302E (HANGUL SINGLE DOT TONE MARK) is a Spacing Combining Mark
    {.name = "invalid_first_char_combining_mark_u302e",
     .value =
         "\xe3\x80\xae\xec\x8b\xa4\xeb\xa1\x80.\xed\x85\x8c\xec\x8a\xa4\xed\x8a"
         "\xb8",
     .idn_hostname = false,
     .hostname = false},

    // RFC 5892 Table A: U+302E is DISALLOWED, so it cannot appear anywhere
    {.name = "invalid_disallowed_u302e_middle",
     .value =
         "\xec\x8b\xa4\xe3\x80\xae\xeb\xa1\x80.\xed\x85\x8c\xec\x8a\xa4\xed\x8a"
         "\xb8",
     .idn_hostname = false,
     .hostname = false},

    // RFC 5891 §4.2.3.2: first character is a Nonspacing Mark (U+0300)
    {.name = "invalid_first_char_nonspacing_mark",
     .value = "\xcc\x80hello",
     .idn_hostname = false,
     .hostname = false},

    // RFC 5891 §4.2.3.2: first character is a Spacing Combining Mark (U+0903)
    {.name = "invalid_first_char_spacing_combining_mark",
     .value = "\xe0\xa4\x83hello",
     .idn_hostname = false,
     .hostname = false},

    // RFC 5891 §4.2.3.2: first character is an Enclosing Mark (U+0488)
    {.name = "invalid_first_char_enclosing_mark",
     .value = "\xd2\x88hello",
     .idn_hostname = false,
     .hostname = false},

    // RFC 3492 §6.2: 'xn--X' has no Punycode body that decodes meaningfully,
    // and RFC 5890 §2.3.2.1 routes the ACE prefix through A-label validation
    {.name = "invalid_punycode_xn_dash_dash_X",
     .value = "xn--X",
     .idn_hostname = false,
     .hostname = false},

    // RFC 5892 §2.6: PVALID exceptions ßς་〇 (LTR)
    {.name = "valid_pvalid_exceptions_ltr",
     .value = "\xc3\x9f\xcf\x82\xe0\xbc\x8b\xe3\x80\x87",
     .idn_hostname = true,
     .hostname = false},

    // RFC 5892 §2.6: PVALID exceptions ۽۾ (RTL, Arabic signs)
    {.name = "valid_pvalid_exceptions_rtl",
     .value = "\xdb\xbd\xdb\xbe",
     .idn_hostname = true,
     .hostname = false},

    // RFC 5892 §2.6: ـ (U+0640 TATWEEL) and ߺ (U+07FA) are DISALLOWED
    {.name = "invalid_disallowed_exceptions_rtl",
     .value = "\xd9\x80\xdf\xba",
     .idn_hostname = false,
     .hostname = false},

    // RFC 5892 §2.6: 〱〲〳〴〵〮〯〻 are all DISALLOWED
    {.name = "invalid_disallowed_exceptions_ltr",
     .value =
         "\xe3\x80\xb1\xe3\x80\xb2\xe3\x80\xb3\xe3\x80\xb4\xe3\x80\xb5\xe3\x80"
         "\xae\xe3\x80\xaf\xe3\x80\xbb",
     .idn_hostname = false,
     .hostname = false},

    // RFC 5892 Appendix A.3: MIDDLE DOT requires surrounding 'l' codepoints
    {.name = "valid_middle_dot_between_l",
     .value = "l\xc2\xb7l",
     .idn_hostname = true,
     .hostname = false},
    {.name = "invalid_middle_dot_no_preceding_l",
     .value = "a\xc2\xb7l",
     .idn_hostname = false,
     .hostname = false},
    {.name = "invalid_middle_dot_no_following_l",
     .value = "l\xc2\xb7"
              "a",
     .idn_hostname = false,
     .hostname = false},
    {.name = "invalid_middle_dot_leading",
     .value = "\xc2\xb7l",
     .idn_hostname = false,
     .hostname = false},
    {.name = "invalid_middle_dot_trailing",
     .value = "l\xc2\xb7",
     .idn_hostname = false,
     .hostname = false},

    // RFC 5892 Appendix A.4: Greek KERAIA must be followed by a Greek codepoint
    {.name = "valid_keraia_followed_by_greek",
     .value = "\xce\xb1\xcd\xb5\xce\xb2",
     .idn_hostname = true,
     .hostname = false},
    {.name = "invalid_keraia_followed_by_latin",
     .value = "\xce\xb1\xcd\xb5S",
     .idn_hostname = false,
     .hostname = false},
    {.name = "invalid_keraia_trailing",
     .value = "\xce\xb1\xcd\xb5",
     .idn_hostname = false,
     .hostname = false},

    // RFC 5892 Appendix A.5: Hebrew GERESH must be preceded by a Hebrew
    // codepoint
    {.name = "valid_geresh_preceded_by_hebrew",
     .value = "\xd7\x90\xd7\xb3\xd7\x91",
     .idn_hostname = true,
     .hostname = false},
    {.name = "invalid_geresh_preceded_by_latin",
     .value = "A\xd7\xb3\xd7\x91",
     .idn_hostname = false,
     .hostname = false},
    {.name = "invalid_geresh_leading",
     .value = "\xd7\xb3\xd7\x91",
     .idn_hostname = false,
     .hostname = false},

    // RFC 5892 Appendix A.6: Hebrew GERSHAYIM must be preceded by Hebrew
    {.name = "valid_gershayim_preceded_by_hebrew",
     .value = "\xd7\x90\xd7\xb4\xd7\x91",
     .idn_hostname = true,
     .hostname = false},
    {.name = "invalid_gershayim_preceded_by_latin",
     .value = "A\xd7\xb4\xd7\x91",
     .idn_hostname = false,
     .hostname = false},

    // RFC 5892 Appendix A.7: KATAKANA MIDDLE DOT requires Hiragana/Katakana/Han
    {.name = "valid_katakana_middle_dot_with_hiragana",
     .value = "\xe3\x83\xbb\xe3\x81\x81",
     .idn_hostname = true,
     .hostname = false},
    {.name = "valid_katakana_middle_dot_with_katakana",
     .value = "\xe3\x83\xbb\xe3\x82\xa1",
     .idn_hostname = true,
     .hostname = false},
    {.name = "valid_katakana_middle_dot_with_han",
     .value = "\xe3\x83\xbb\xe4\xb8\x88",
     .idn_hostname = true,
     .hostname = false},
    {.name = "invalid_katakana_middle_dot_without_japanese",
     .value = "def\xe3\x83\xbb"
              "abc",
     .idn_hostname = false,
     .hostname = false},

    // RFC 5892 Appendix A.8/A.9: Arabic-Indic and Extended Arabic-Indic digits
    // must not mix within a label
    {.name = "valid_arabic_indic_digits_only",
     .value = "\xd8\xa8\xd9\xa0\xd8\xa8",
     .idn_hostname = true,
     .hostname = false},
    {.name = "invalid_mixed_arabic_indic_digits",
     .value = "\xd8\xa8\xd9\xa0\xdb\xb0",
     .idn_hostname = false,
     .hostname = false},

    // RFC 5892 Appendix A.2: ZERO WIDTH JOINER must be preceded by Virama
    {.name = "valid_zwj_after_virama",
     .value = "\xe0\xa4\x95\xe0\xa5\x8d\xe2\x80\x8d\xe0\xa4\xb7",
     .idn_hostname = true,
     .hostname = false},
    {.name = "invalid_zwj_not_after_virama",
     .value = "\xe0\xa4\x95\xe2\x80\x8d\xe0\xa4\xb7",
     .idn_hostname = false,
     .hostname = false},

    // RFC 5892 Appendix A.1: ZERO WIDTH NON-JOINER requires Virama or proper
    // joining-context match
    {.name = "valid_zwnj_after_virama",
     .value = "\xe0\xa4\x95\xe0\xa5\x8d\xe2\x80\x8c\xe0\xa4\xb7",
     .idn_hostname = true,
     .hostname = false},
    {.name = "valid_zwnj_between_arabic_joiners",
     .value = "\xd8\xa8\xd9\x8a\xe2\x80\x8c\xd8\xa8\xd9\x8a",
     .idn_hostname = true,
     .hostname = false},

    // UTS #46 §3.1: alternative label separators are recognised
    {.name = "valid_ideographic_full_stop_separator",
     .value = "a\xe3\x80\x82"
              "b",
     .idn_hostname = true,
     .hostname = false},
    {.name = "valid_fullwidth_full_stop_separator",
     .value = "a\xef\xbc\x8e"
              "b",
     .idn_hostname = true,
     .hostname = false},
    {.name = "valid_halfwidth_ideographic_full_stop_separator",
     .value = "a\xef\xbd\xa1"
              "b",
     .idn_hostname = true,
     .hostname = false},
    {.name = "invalid_leading_ideographic_full_stop",
     .value = "\xe3\x80\x82"
              "example",
     .idn_hostname = false,
     .hostname = false},
    {.name = "invalid_trailing_ideographic_full_stop",
     .value = "example\xe3\x80\x82",
     .idn_hostname = false,
     .hostname = false},
    {.name = "invalid_single_ideographic_full_stop",
     .value = "\xe3\x80\x82",
     .idn_hostname = false,
     .hostname = false},

    // RFC 5891 §4.1.2.A: a U-label must be in Unicode Normalisation Form C.
    // Decomposed `a` + combining grave (both PVALID) is rejected; the
    // precomposed `\u00E0` form is accepted
    // UTF-8 of "a\u0300": "a" then \xCC\x80
    {.name = "decomposed_label_rejected_not_nfc",
     .value = "a\xcc\x80",
     .idn_hostname = false,
     .hostname = false},

    // UTF-8 of U+00E0: 0xC3 0xA0
    {.name = "precomposed_label_accepted",
     .value = "\xc3\xa0",
     .idn_hostname = true,
     .hostname = false},

    // Out-of-order combining marks fail the NFC check inside the label
    // validator, so the whole hostname is rejected
    // a + U+0301 + U+0316: "a" 0xCC 0x81 0xCC 0x96
    {.name = "label_with_out_of_order_combining_marks_rejected",
     .value = "a\xcc\x81\xcc\x96",
     .idn_hostname = false,
     .hostname = false},
    // RFC 1035 §2.3.4: label may be exactly 63 octets
    {.name = "valid_ascii_label_at_63",
     .value = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
     .idn_hostname = true,
     .hostname = true},
    // RFC 1035 §2.3.4: 64-octet label exceeds the per-label cap
    {.name = "invalid_ascii_label_at_64",
     .value =
         "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
     .idn_hostname = false,
     .hostname = false},
    // RFC 5891 §4.2.4: per-label A-label form must be ≤ 63 octets. A U-label of
    // 55 Greek codepoints Punycode-encodes to a 61-character body, giving an
    // A-label of 65 octets even though the codepoint count is well under 63.
    {.name = "invalid_u_label_a_form_over_63",
     .value = "\xcf\x80\xce\xb1\xcf\x81\xce\xac\xce\xb4\xce\xb5\xce\xb9\xce\xb3"
              "\xce\xbc\xce\xb1\xcf\x80\xce\xb1\xcf\x81\xce\xac\xce\xb4\xce\xb5"
              "\xce\xb9\xce\xb3\xce\xbc\xce\xb1\xcf\x80\xce\xb1\xcf\x81\xce\xac"
              "\xce\xb4\xce\xb5\xce\xb9\xce\xb3\xce\xbc\xce\xb1\xcf\x80\xce\xb1"
              "\xcf\x81\xce\xac\xce\xb4\xce\xb5\xce\xb9\xce\xb3\xce\xbc\xce\xb1"
              "\xcf\x80\xce\xb1\xcf\x81\xce\xac\xce\xb4\xce\xb5\xce\xb9\xce\xb3"
              "\xce\xbc\xce\xb1\xcf\x80\xce\xb1\xcf\x81\xce\xac\xce\xb4",
     .idn_hostname = false,
     .hostname = false},
    // RFC 5891 §4.2.4: 52 Greek codepoints Punycode-encode to a 57-character
    // body, giving a 61-octet A-label that just fits the per-label cap
    {.name = "valid_u_label_a_form_at_61",
     .value = "\xcf\x80\xce\xb1\xcf\x81\xce\xac\xce\xb4\xce\xb5\xce\xb9\xce\xb3"
              "\xce\xbc\xce\xb1\xcf\x80\xce\xb1\xcf\x81\xce\xac\xce\xb4\xce\xb5"
              "\xce\xb9\xce\xb3\xce\xbc\xce\xb1\xcf\x80\xce\xb1\xcf\x81\xce\xac"
              "\xce\xb4\xce\xb5\xce\xb9\xce\xb3\xce\xbc\xce\xb1\xcf\x80\xce\xb1"
              "\xcf\x81\xce\xac\xce\xb4\xce\xb5\xce\xb9\xce\xb3\xce\xbc\xce\xb1"
              "\xcf\x80\xce\xb1\xcf\x81\xce\xac\xce\xb4\xce\xb5\xce\xb9\xce\xb3"
              "\xce\xbc\xce\xb1\xcf\x80\xce\xb1",
     .idn_hostname = true,
     .hostname = false},
    // RFC 1035 §3.1: A-label-form presentation total must be ≤ 253 octets. 32
    // single-α labels have UTF-8 input of only 95 bytes (well below the 255
    // RFC 1123 hostname cap) but the A-label total is 32 × 7 + 31 = 255 octets
    {.name = "invalid_a_label_total_over_253_short_utf8",
     .value = "\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1."
              "\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1."
              "\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1."
              "\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1."
              "\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1",
     .idn_hostname = false,
     .hostname = false},
    // 31 single-α labels: A-label total = 31 × 7 + 30 = 247 ≤ 253
    {.name = "valid_a_label_total_at_247_short_utf8",
     .value = "\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1."
              "\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1."
              "\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1."
              "\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1.\xce\xb1."
              "\xce\xb1.\xce\xb1.\xce\xb1",
     .idn_hostname = true,
     .hostname = false},
    // RFC 1035 §3.1: presentation form may be exactly 253 octets for IDN.
    // RFC 1123 §2.1 is more permissive and accepts up to 255 characters
    {.name = "total_length_boundary_at_255",
     .value = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
     .idn_hostname = false,
     .hostname = true},
    {.name = "total_length_boundary_at_253",
     .value = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
     .idn_hostname = true,
     .hostname = true},
    // RFC 5321 §4.5.3.1.2: 256-octet total exceeds the cap. Construction avoids
    // trailing-dot and per-label confounds (see idn_email_test.cc rationale)
    {.name = "invalid_total_at_256",
     .value = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
     .idn_hostname = false,
     .hostname = false}) {
  EXPECT_EQ(sourcemeta::core::is_idn_hostname(test_case.value),
            test_case.idn_hostname);
  EXPECT_EQ(sourcemeta::core::is_hostname(test_case.value), test_case.hostname);
}
