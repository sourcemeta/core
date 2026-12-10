#include <sourcemeta/core/email.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view, std::string_view_literals

using namespace std::literals::string_view_literals;

struct EmailASCII {
  std::string_view name;
  std::string_view value;
  bool expected;
};

TEST_TABLE(
    EmailASCII,

    // RFC 5234 §2.3: the literal string is case-insensitive, so each letter of
    // the tag answers to either case on its own
    {.name = "valid_ipv6_literal_tag_leading_capital",
     .value = "a@[Ipv6:::1]",
     .expected = true},
    {.name = "valid_ipv6_literal_tag_trailing_capitals",
     .value = "a@[iPV6:::1]",
     .expected = true},
    {.name = "invalid_ipv6_literal_tag_with_a_wrong_letter",
     .value = "a@[Iqv6:::1]",
     .expected = false},

    // RFC 5891 §5.3: an A-label domain is lowercased before validation, so the
    // uppercase form of a valid A-label is equally acceptable here
    {.name = "valid_uppercase_a_label_domain_lowercase_prefix",
     .value = "user@xn--NXASMQ6B.com",
     .expected = true},
    {.name = "valid_uppercase_a_label_domain_uppercase_prefix",
     .value = "user@XN--NXASMQ6B.COM",
     .expected = true},
    {.name = "invalid_uppercase_a_label_domain",
     .value = "user@XN--HELLO-TXK",
     .expected = false},

    // RFC 5321 Section 4.1.2 pairs the backslash with the character after it,
    // so one at the very end pairs with nothing
    {.name = "invalid_quoted_local_part_ending_in_a_backslash",
     .value = "\"a\\",
     .expected = false},

    // Atoms are joined by single dots, so one dot may not follow another
    {.name = "invalid_local_part_with_two_consecutive_dots",
     .value = "a..b@example.com",
     .expected = false}) {
  EXPECT_EQ(sourcemeta::core::is_email(test_case.value), test_case.expected);
}

struct Email {
  std::string_view name;
  std::string_view value;
  bool email;
  bool idn_email;
};

TEST_TABLE(
    Email,

    // RFC 5321 §4.1.2: minimal Dot-string Atom + minimal Domain sub-domain
    {.name = "valid_dot_string_single_letter",
     .value = "a@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: atext includes DIGIT
    {.name = "valid_dot_string_single_digit",
     .value = "1@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: Atom = 1*atext
    {.name = "valid_dot_string_multi_letter_atom",
     .value = "abc@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: atext mixes ALPHA and DIGIT
    {.name = "valid_dot_string_alpha_digit_mix",
     .value = "a1b2@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: Dot-string = Atom *("." Atom) with two atoms
    {.name = "valid_dot_string_two_atoms",
     .value = "a.b@c",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: Dot-string with many atoms
    {.name = "valid_dot_string_many_atoms",
     .value = "a.b.c.d.e@f",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: ALPHA covers A-Z
    {.name = "valid_dot_string_uppercase_atom",
     .value = "ABC@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: ALPHA covers both cases in one atom
    {.name = "valid_dot_string_mixed_case_atom",
     .value = "aBc@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: "!" is atext
    {.name = "valid_atext_bang",
     .value = "!@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: "#" is atext
    {.name = "valid_atext_hash",
     .value = "#@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: "$" is atext
    {.name = "valid_atext_dollar",
     .value = "$@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: "%" is atext
    {.name = "valid_atext_percent",
     .value = "%@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: "&" is atext
    {.name = "valid_atext_ampersand",
     .value = "&@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: "'" is atext
    {.name = "valid_atext_apostrophe",
     .value = "'@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: "*" is atext
    {.name = "valid_atext_asterisk",
     .value = "*@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: "+" is atext
    {.name = "valid_atext_plus",
     .value = "+@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: "-" is atext
    {.name = "valid_atext_hyphen",
     .value = "-@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: "/" is atext
    {.name = "valid_atext_slash",
     .value = "/@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: "=" is atext
    {.name = "valid_atext_equals",
     .value = "=@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: "?" is atext
    {.name = "valid_atext_question",
     .value = "?@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: "^" is atext
    {.name = "valid_atext_caret",
     .value = "^@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: "_" is atext
    {.name = "valid_atext_underscore",
     .value = "_@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: "`" is atext
    {.name = "valid_atext_backtick",
     .value = "`@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: "{" is atext
    {.name = "valid_atext_lbrace",
     .value = "{@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: "|" is atext
    {.name = "valid_atext_pipe",
     .value = "|@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: "}" is atext
    {.name = "valid_atext_rbrace",
     .value = "}@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: "~" is atext
    {.name = "valid_atext_tilde",
     .value = "~@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: a single Atom may include every atext special at once
    {.name = "valid_dot_string_all_specials_one_atom",
     .value = "!#$%&'*+-/=?^_`{|}~@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: Atom = 1*atext, single byte is the minimum
    {.name = "valid_local_part_length_1",
     .value = "a@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: Mailbox requires both a Local-part and a Domain
    {.name = "invalid_no_at_sign",
     .value = "plain",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: Local-part = Dot-string / Quoted-string, both non-empty
    {.name = "invalid_only_at_sign",
     .value = "@",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: Atom = 1*atext, empty Local-part is invalid
    {.name = "invalid_empty_local",
     .value = "@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: Domain = sub-domain *("." sub-domain), empty is invalid
    {.name = "invalid_empty_domain",
     .value = "a@",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: only one "@" allowed outside a Quoted-string
    {.name = "invalid_two_at_signs_unquoted",
     .value = "a@b@c",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: three unquoted "@" signs
    {.name = "invalid_three_at_signs_unquoted",
     .value = "a@b@c@d",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: Dot-string requires a leading Atom
    {.name = "invalid_local_leading_dot",
     .value = ".a@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: Dot-string requires a trailing Atom
    {.name = "invalid_local_trailing_dot",
     .value = "a.@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: Atom = 1*atext, double dot yields an empty Atom
    {.name = "invalid_local_double_dot",
     .value = "a..b@c",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: lone "." has no atext on either side
    {.name = "invalid_local_only_dot",
     .value = ".@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: ".." has no atext between the dots
    {.name = "invalid_local_only_dots",
     .value = "..@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: "(" is not in atext
    {.name = "invalid_atext_lparen",
     .value = "(@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: ")" is not in atext
    {.name = "invalid_atext_rparen",
     .value = ")@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: "," is not in atext
    {.name = "invalid_atext_comma",
     .value = ",@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: ":" is not in atext
    {.name = "invalid_atext_colon",
     .value = ":@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: ";" is not in atext
    {.name = "invalid_atext_semicolon",
     .value = ";@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: "<" is not in atext
    {.name = "invalid_atext_lt",
     .value = "<@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: ">" is not in atext
    {.name = "invalid_atext_gt",
     .value = ">@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: "[" is not in atext
    {.name = "invalid_atext_lbracket",
     .value = "[@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: "\" is not in atext (only valid inside quoted-pair)
    {.name = "invalid_atext_backslash",
     .value = "\\@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: "]" is not in atext
    {.name = "invalid_atext_rbracket",
     .value = "]@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: SP is not in atext
    {.name = "invalid_atext_space_unquoted",
     .value = " @b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: atext is ASCII; bytes >= 0x80 are excluded
    {.name = "invalid_local_high_bit_byte",
     .value = "a\x80@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: NUL is not in atext
    {.name = "invalid_local_nul_byte",
     .value = "a\x00@b"sv,
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: control characters are not in atext
    {.name = "invalid_local_control_byte",
     .value = "a\x01@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: DEL is not in atext
    {.name = "invalid_local_del_byte",
     .value = "a\x7f@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2 Domain: sub-domain *("." sub-domain) with one label
    {.name = "valid_domain_single_label",
     .value = "a@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2 Domain: two labels separated by "."
    {.name = "valid_domain_two_labels",
     .value = "a@b.c",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2 Domain: many labels
    {.name = "valid_domain_three_labels",
     .value = "a@b.c.d",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2 Domain: sub-domain = Let-dig [Ldh-str], digit is Let-dig
    {.name = "valid_domain_label_starts_with_digit",
     .value = "a@1b.c",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2 Domain: grammar allows numeric-only labels
    {.name = "valid_domain_numeric_tld",
     .value = "a@example.123",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2 Domain: case is preserved but accepted
    {.name = "valid_domain_uppercase",
     .value = "a@EXAMPLE.COM",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2 Domain: Ldh-str excludes "_"
    {.name = "invalid_domain_underscore",
     .value = "a@host_name",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2 Domain: sub-domain must start with Let-dig
    {.name = "invalid_domain_leading_hyphen",
     .value = "a@-host",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2 Domain: Ldh-str must end with Let-dig
    {.name = "invalid_domain_trailing_hyphen",
     .value = "a@host-",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2 Domain: no trailing "."
    {.name = "invalid_domain_trailing_dot",
     .value = "a@host.",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2 Domain: "." between labels requires a sub-domain on each
    // side
    {.name = "invalid_domain_double_dot",
     .value = "a@x..y",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2 Domain: no leading "."
    {.name = "invalid_domain_leading_dot",
     .value = "a@.host",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2 Domain: ASCII only, bytes >= 0x80 excluded
    {.name = "invalid_domain_high_bit_byte",
     .value = "a@hos\x80t",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2 Domain: SP is not in Ldh-str
    {.name = "invalid_domain_space",
     .value = "a@host name",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: Quoted-string = DQUOTE *QcontentSMTP DQUOTE permits zero
    // content bytes
    {.name = "valid_quoted_empty",
     .value = "\"\"@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: qtextSMTP includes %d32 SP
    {.name = "valid_quoted_single_space",
     .value = "\" \"@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: any atext byte is also in qtextSMTP
    {.name = "valid_quoted_single_atext",
     .value = "\"a\"@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: qtextSMTP %d35-91 includes "@"
    {.name = "valid_quoted_at_inside",
     .value = "\"a@b\"@c",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: Dot-string rules do not apply inside Quoted-string
    {.name = "valid_quoted_dot_inside",
     .value = "\"a.b\"@c",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: Quoted-string permits a leading "." inside
    {.name = "valid_quoted_dot_at_start",
     .value = "\".a\"@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: Quoted-string permits a trailing "." inside
    {.name = "valid_quoted_dot_at_end",
     .value = "\"a.\"@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: Quoted-string permits consecutive "." inside
    {.name = "valid_quoted_double_dot_inside",
     .value = "\"a..b\"@c",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: qtextSMTP starts at %d32 (SP)
    {.name = "valid_quoted_qtext_d32_space",
     .value = "\" \"@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: qtextSMTP includes %d33 "!"
    {.name = "valid_quoted_qtext_d33_bang",
     .value = "\"!\"@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: qtextSMTP resumes at %d35 "#" after skipping DQUOTE
    {.name = "valid_quoted_qtext_d35_hash",
     .value = "\"#\"@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: qtextSMTP %d35-91 ends at "[" (%d91)
    {.name = "valid_quoted_qtext_d91_lbracket",
     .value = "\"[\"@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: qtextSMTP resumes at "]" (%d93) after skipping "\\"
    {.name = "valid_quoted_qtext_d93_rbracket",
     .value = "\"]\"@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: qtextSMTP ends at "~" (%d126)
    {.name = "valid_quoted_qtext_d126_tilde",
     .value = "\"~\"@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: quoted-pairSMTP escapes DQUOTE
    {.name = "valid_quoted_pair_dquote",
     .value = "\"\\\"\"@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: quoted-pairSMTP escapes backslash itself
    {.name = "valid_quoted_pair_backslash",
     .value = "\"\\\\\"@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: quoted-pairSMTP body %d32 is SP
    {.name = "valid_quoted_pair_space",
     .value = "\"\\ \"@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: quoted-pairSMTP body covers any ASCII graphic
    {.name = "valid_quoted_pair_letter",
     .value = "\"\\a\"@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: quoted-pairSMTP body %d126 is "~"
    {.name = "valid_quoted_pair_tilde",
     .value = "\"\\~\"@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: Quoted-string accepts qtextSMTP and quoted-pairSMTP
    // mixed
    {.name = "valid_quoted_mixed_qtext_and_pair",
     .value = "\"a\\\"b\\\\c\"@d",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: qtextSMTP includes ',' and ';' (both in %d35-91)
    {.name = "valid_quoted_with_comma_semicolon",
     .value = "\"a,b;c\"@d",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: qtextSMTP includes '(' and ')' (both in %d35-91)
    {.name = "valid_quoted_with_parens",
     .value = "\"(comment)\"@d",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: Quoted-string must terminate with DQUOTE
    {.name = "invalid_quoted_unterminated",
     .value = "\"foo@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: extra content after closing DQUOTE is not Mailbox
    // grammar
    {.name = "invalid_quoted_followed_by_atext",
     .value = "\"a\"b@c",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: Mailbox grammar does not permit mixing Quoted-string and
    // Dot-string in a Local-part
    {.name = "invalid_quoted_followed_by_dot_atext",
     .value = "\"a\".b@c",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: a Quoted-string cannot be preceded by atext
    {.name = "invalid_quoted_preceded_by_atext",
     .value = "a\"b\"@c",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: bare DQUOTE inside a Quoted-string closes it; the
    // trailing bytes break the Mailbox grammar
    {.name = "invalid_quoted_bare_dquote_inside",
     .value = "\"a\"b\"@c",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: quoted-pairSMTP consumes the byte after "\\"; if that
    // byte is DQUOTE the Quoted-string is left unterminated
    {.name = "invalid_quoted_dangling_backslash",
     .value = "\"a\\\"@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: qtextSMTP excludes controls (%d0-31)
    {.name = "invalid_quoted_qtext_control_byte",
     .value = "\"\x01\"@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: qtextSMTP excludes NUL
    {.name = "invalid_quoted_qtext_nul",
     .value = "\"\x00\"@b"sv,
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: qtextSMTP is ASCII, bytes >= 0x80 are excluded
    {.name = "invalid_quoted_qtext_high_bit",
     .value = "\"\x80\"@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: quoted-pairSMTP body is %d32-126, controls are excluded
    {.name = "invalid_quoted_pair_control_byte",
     .value = "\"\\\x01\"@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: quoted-pairSMTP body ends at %d126, DEL is excluded
    {.name = "invalid_quoted_pair_del_byte",
     .value = "\"\\\x7f\"@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: quoted-pairSMTP body is ASCII, bytes >= 0x80 are
    // excluded
    {.name = "invalid_quoted_pair_high_bit_byte",
     .value = "\"\\\x80\"@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: a Quoted-string may contain an unquoted "@" but the
    // outer boundary "@" is still required after the closing DQUOTE
    {.name = "valid_two_at_signs_one_quoted",
     .value = "\"a@b\"@c",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: two embedded "@" inside a Quoted-string are still
    // qtextSMTP
    {.name = "valid_two_at_signs_quoted_with_atext",
     .value = "\"x@y@z\"@d",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.3: IPv4-address-literal Snum 3("." Snum) covers 0.0.0.0
    {.name = "valid_ipv4_literal_zeros",
     .value = "a@[0.0.0.0]",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.3: IPv4-address-literal Snum max is 255
    {.name = "valid_ipv4_literal_max",
     .value = "a@[255.255.255.255]",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.3: IPv4-address-literal typical RFC 1918 address
    {.name = "valid_ipv4_literal_typical",
     .value = "a@[192.168.1.1]",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.3: IPv4-address-literal loopback
    {.name = "valid_ipv4_literal_loopback",
     .value = "a@[127.0.0.1]",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.3: IPv4-address-literal one-digit Snum
    {.name = "valid_ipv4_literal_single_digit",
     .value = "a@[1.2.3.4]",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.3: IPv4-address-literal two-digit Snum
    {.name = "valid_ipv4_literal_two_digit",
     .value = "a@[10.20.30.40]",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: Domain accepts numeric-only labels without brackets
    {.name = "valid_domain_dotted_numeric",
     .value = "a@1.2.3.4",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.3: Snum value range 0-255, 256 is out of range
    {.name = "invalid_ipv4_octet_256",
     .value = "a@[256.0.0.0]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: Snum value range 0-255, 999 is out of range
    {.name = "invalid_ipv4_octet_999",
     .value = "a@[999.0.0.1]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: IPv4-address-literal requires exactly four Snum octets
    {.name = "invalid_ipv4_three_octets",
     .value = "a@[1.2.3]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: IPv4-address-literal rejects five Snum octets
    {.name = "invalid_ipv4_five_octets",
     .value = "a@[1.2.3.4.5]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: Snum = 1*3DIGIT, leading zeros are permitted
    {.name = "valid_ipv4_leading_zero",
     .value = "a@[01.2.3.4]",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.3: Snum = 1*3DIGIT, a fully zero-padded octet is permitted
    {.name = "valid_ipv4_padded_octets",
     .value = "a@[001.002.003.004]",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.3: Snum = 1*3DIGIT, an octet wider than three digits is
    // rejected
    {.name = "invalid_ipv4_four_digit_octet",
     .value = "a@[0001.2.3.4]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: IPv4-address-literal cannot end with a "."
    {.name = "invalid_ipv4_trailing_dot",
     .value = "a@[1.2.3.4.]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: IPv4-address-literal cannot begin with a "."
    {.name = "invalid_ipv4_leading_dot",
     .value = "a@[.1.2.3.4]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: Snum = 1*3DIGIT, "-" is not a digit
    {.name = "invalid_ipv4_negative_octet",
     .value = "a@[-1.2.3.4]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: Snum = 1*3DIGIT, alphabetic bytes are not digits
    {.name = "invalid_ipv4_alpha_octet",
     .value = "a@[1.2.a.4]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: address-literal requires a closing "]"
    {.name = "invalid_ipv4_missing_close_bracket",
     .value = "a@[1.2.3.4",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2 Domain: "]" is not in Ldh-str, so unbracketed forms fail
    {.name = "invalid_ipv4_missing_open_bracket",
     .value = "a@1.2.3.4]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: no content is permitted after the closing "]"
    {.name = "invalid_ipv4_trailing_garbage",
     .value = "a@[1.2.3.4]x",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2 Domain: "[" is not in Ldh-str, so embedded brackets fail
    {.name = "invalid_ipv4_leading_garbage",
     .value = "a@x[1.2.3.4]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: address-literal requires at least one of IPv4, IPv6, or
    // General-address-literal between the brackets
    {.name = "invalid_ipv4_empty_brackets",
     .value = "a@[]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: IPv6-address-literal = "IPv6:" IPv6-addr, loopback form
    {.name = "valid_ipv6_literal_loopback",
     .value = "a@[IPv6:::1]",
     .email = true,
     .idn_email = true},

    // RFC 4291 §2.2: "::" compresses an all-zeros address
    {.name = "valid_ipv6_literal_all_zeros",
     .value = "a@[IPv6:::]",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.3: IPv6-address-literal with one compressed group
    {.name = "valid_ipv6_literal_typical",
     .value = "a@[IPv6:2001:db8::1]",
     .email = true,
     .idn_email = true},

    // RFC 4291 §2.2: IPv6-full form with eight 1-4 hex groups
    {.name = "valid_ipv6_literal_full_form",
     .value = "a@[IPv6:2001:0db8:0000:0000:0000:0000:0000:0001]",
     .email = true,
     .idn_email = true},

    // RFC 4291 §2.5.6: link-local prefix fe80::/10
    {.name = "valid_ipv6_literal_link_local",
     .value = "a@[IPv6:fe80::1]",
     .email = true,
     .idn_email = true},

    // RFC 4291 §2.2: IPv4-mapped IPv6 address form
    {.name = "valid_ipv6_literal_v4_mapped",
     .value = "a@[IPv6:::ffff:192.168.1.1]",
     .email = true,
     .idn_email = true},

    // RFC 4291 §2.5.5: IPv4-compatible IPv6 address form
    {.name = "valid_ipv6_literal_v4_compat",
     .value = "a@[IPv6:::192.168.1.1]",
     .email = true,
     .idn_email = true},

    // RFC 5234 §2.3: ABNF literal strings are case-insensitive by default, so
    // the "IPv6:" prefix matches "ipv6:"
    {.name = "valid_lowercase_ipv6_literal",
     .value = "a@[ipv6:::1]",
     .email = true,
     .idn_email = true},

    // RFC 5234 §2.3: case-insensitive literal also matches "IPV6:"
    {.name = "valid_uppercase_ipv6_literal",
     .value = "a@[IPV6:::1]",
     .email = true,
     .idn_email = true},

    // RFC 5234 §2.3: mixed-case prefix also matches the IPv6 tag
    {.name = "valid_mixed_case_ipv6_literal",
     .value = "a@[iPv6:::1]",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.3: a single colon after the tag leaves ":1", which is not
    // an address, and the tag names the syntax that has to follow it
    {.name = "invalid_ipv6_prefix_single_colon",
     .value = "a@[IPv6::1]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: the IPv6 tag is the only one the registry carries, and
    // it names the address syntax, so its payload is not read as general
    // content
    {.name = "invalid_ipv6_body_garbage",
     .value = "a@[IPv6:not-an-address]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: IPv6-addr requires at least one group
    {.name = "invalid_ipv6_body_empty",
     .value = "a@[IPv6:]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: nine groups are not an address, and reading them as
    // general content instead would leave the IPv6 form unable to ever fail
    {.name = "invalid_ipv6_too_many_groups",
     .value = "a@[IPv6:1:2:3:4:5:6:7:8:9]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: a Standardized-tag MUST be registered with IANA before
    // being used, and that registry carries the IPv6 tag alone, so no other tag
    // names an address-literal however well formed the rest of it is
    {.name = "invalid_general_literal_unregistered_tag",
     .value = "a@[X400:foo]",
     .email = false,
     .idn_email = false},
    {.name = "invalid_general_literal_shortest_unregistered_tag",
     .value = "a@[X:y]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: the tag is taken whole, so one that merely resembles the
    // registered spelling is still not it
    {.name = "invalid_general_literal_ipv7_like_tag",
     .value = "a@[IPv7:foo]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: an address written without the tag that names its syntax
    // is not an address-literal either
    {.name = "invalid_untagged_ipv6_literal",
     .value = "a@[2001:db8::1]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2 + §4.1.3: a Quoted-string local part does not lend
    // standing to a literal under an unregistered tag
    {.name = "invalid_quoted_local_with_general_literal",
     .value = "\"foo\"@[X400:bar]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: address-literal needs a closing "]"
    {.name = "invalid_ipv6_missing_close_bracket",
     .value = "a@[IPv6:::1",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: no content is permitted after the closing "]"
    {.name = "invalid_ipv6_trailing_garbage",
     .value = "a@[IPv6:::1]x",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: General-address-literal = tag ":" 1*dcontent, empty
    // content is invalid
    {.name = "invalid_general_empty_dcontent",
     .value = "a@[X400:]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: General-address-literal requires ":" between tag and
    // content
    {.name = "invalid_general_no_colon",
     .value = "a@[X400foo]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: dcontent excludes "[" (%d91)
    {.name = "invalid_general_dcontent_lbracket",
     .value = "a@[X400:[]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: dcontent excludes "\\" (%d92)
    {.name = "invalid_general_dcontent_backslash",
     .value = "a@[X400:\\]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: dcontent excludes "]" (%d93)
    {.name = "invalid_general_dcontent_rbracket",
     .value = "a@[X400:a]b]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: dcontent excludes SP (%d32)
    {.name = "invalid_general_dcontent_space",
     .value = "a@[X400:a b]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: dcontent excludes controls (%d0-31)
    {.name = "invalid_general_dcontent_control",
     .value = "a@[X400:\x01]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: dcontent is ASCII, bytes >= 0x80 are excluded
    {.name = "invalid_general_dcontent_high_bit",
     .value = "a@[X400:\x80]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2 + §4.1.3: Quoted-string Local-part with IPv4
    // address-literal
    {.name = "valid_quoted_local_with_ipv4_literal",
     .value = "\"foo\"@[192.168.1.1]",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2 + §4.1.3: Quoted-string Local-part with IPv6
    // address-literal
    {.name = "valid_quoted_local_with_ipv6_literal",
     .value = "\"foo\"@[IPv6:::1]",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2 + §4.1.3: Dot-string Local-part with IPv4 address-literal
    {.name = "valid_dot_string_with_ipv4_literal",
     .value = "foo@[192.168.1.1]",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2 + §4.1.3: Dot-string Local-part with IPv6 address-literal
    {.name = "valid_dot_string_with_ipv6_literal",
     .value = "foo@[IPv6:::1]",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: Mailbox cannot be empty
    {.name = "invalid_empty_input",
     .value = "",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: SP is not in atext, qtextSMTP, or Ldh-str outside a
    // Quoted-string
    {.name = "invalid_whitespace_only",
     .value = "   ",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: leading SP is not part of Dot-string or Quoted-string
    {.name = "invalid_leading_space",
     .value = " a@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2 Domain: trailing SP is not in Ldh-str
    {.name = "invalid_trailing_space",
     .value = "a@b ",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2 Domain: NUL is not in Ldh-str
    {.name = "invalid_nul_in_domain",
     .value = "a@b\x00"
              "c"sv,
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: CRLF bytes are not in the Mailbox alphabet
    {.name = "invalid_crlf",
     .value = "a@b\r\n",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: LF is not in the Mailbox alphabet
    {.name = "invalid_lf",
     .value = "a@b\n",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: TAB is not in atext or Ldh-str
    {.name = "invalid_tab_in_local",
     .value = "a\tb@c",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2 Domain: TAB is not in Ldh-str
    {.name = "invalid_tab_in_domain",
     .value = "a@b\tc",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: two consecutive "@" produce an empty Local-part on the
    // left and a Dot-string Atom on the right that contains "@"
    {.name = "invalid_consecutive_at_signs",
     .value = "a@@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: a single Quoted-string byte must still be followed by
    // the
    // "@" boundary and a Domain
    {.name = "invalid_quoted_only",
     .value = "\"a\"",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: a lone DQUOTE is an unterminated Quoted-string
    {.name = "invalid_lone_dquote",
     .value = "\"",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: a lone "@" has neither Local-part nor Domain
    {.name = "invalid_lone_at",
     .value = "@",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: minimum-length Mailbox is a single atext byte plus "@"
    // plus a single Let-dig byte
    {.name = "valid_minimum_length_mailbox",
     .value = "a@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2 ALPHA upper bound: "Z" (%d90) is in atext
    {.name = "valid_atext_alpha_upper_Z",
     .value = "Z@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2 ALPHA upper bound: "z" (%d122) is in atext
    {.name = "valid_atext_alpha_lower_z",
     .value = "z@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2 DIGIT upper bound: "9" (%d57) is in atext
    {.name = "valid_atext_digit_nine",
     .value = "9@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: Atom = 1*atext, an all-digit atom is permitted
    {.name = "valid_dot_string_numeric_atom",
     .value = "123@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: atext mixes letters, digits, and specials in one atom
    {.name = "valid_dot_string_alpha_digit_special_mix",
     .value = "aB1!c2#@d",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: qtextSMTP %d93-126 excludes %d127 (DEL)
    {.name = "invalid_quoted_qtext_del_byte",
     .value = "\"\x7f\"@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: qtextSMTP excludes %d9 (TAB)
    {.name = "invalid_quoted_qtext_tab",
     .value = "\"a\tb\"@c",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: quoted-pairSMTP body excludes NUL (%d0)
    {.name = "invalid_quoted_pair_nul_byte",
     .value = "\"\\\x00\"@b"sv,
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: quoted-pairSMTP body permits "@" (%d64)
    {.name = "valid_quoted_pair_at_sign",
     .value = "\"\\@\"@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: two consecutive quoted-pairs back-to-back inside a
    // Quoted-string
    {.name = "valid_quoted_two_consecutive_pairs",
     .value = "\"\\\\\\\"\"@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2 Domain: a single Let-dig digit is a valid sub-domain
    {.name = "valid_domain_single_digit",
     .value = "a@1",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: a single atext byte is not a valid Mailbox without "@"
    {.name = "invalid_single_atext_no_at",
     .value = "a",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2 Domain: a stray "]" with no opening "[" cannot match
    // address-literal and "]" is not in Ldh-str
    {.name = "invalid_unbalanced_closing_bracket",
     .value = "a@b]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2 Domain: "[" embedded in a Domain is not in Ldh-str
    {.name = "invalid_bracket_in_middle_of_domain",
     .value = "a@b[c]d",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: a domain consisting of just "[" never closes the
    // address-literal
    {.name = "invalid_domain_just_open_bracket",
     .value = "a@[",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2 Domain: a domain consisting of just "]" is not Ldh-str
    {.name = "invalid_domain_just_close_bracket",
     .value = "a@]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: "::1" between brackets has no "IPv6:" prefix and an
    // empty Standardized-tag for General-address-literal, so all three
    // alternatives reject it
    {.name = "invalid_bracket_just_ipv6_addr_no_prefix",
     .value = "a@[::1]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: a bracketed word without ":" cannot match General, and
    // without digits cannot match IPv4
    {.name = "invalid_bracket_with_plain_word",
     .value = "a@[hello]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: leading SP inside the brackets fails IPv4 (non-digit)
    // and fails General (Standardized-tag has no SP)
    {.name = "invalid_bracket_with_leading_space",
     .value = "a@[ 1.2.3.4]",
     .email = false,
     .idn_email = false},

    // RFC 5234 §2.3: the tag matches without regard to case, so the lowercase
    // spelling is held to the same address syntax
    {.name = "invalid_lowercase_ipv6_body_garbage",
     .value = "a@[ipv6:not-an-address]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3 + RFC 5234 §3.2: bracketed input where the first colon
    // produces an empty tag fails the Standardized-tag rule
    {.name = "invalid_bracket_empty_tag",
     .value = "a@[:foo]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2 Domain: an address-literal whose Domain branch tries
    // is_hostname must reject a stray "[" inside what would otherwise be
    // Ldh-str
    {.name = "invalid_domain_open_bracket_inside",
     .value = "a@b[c",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2 Dot-string: a Quoted-string opener "\"" inside an
    // otherwise Dot-string Local-part is not in atext
    {.name = "invalid_dquote_inside_dot_string",
     .value = "a\"b@c",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2 Mailbox: a Mailbox cannot start with the boundary "@"
    {.name = "invalid_starts_with_at",
     .value = "@example.com",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2 Mailbox: a Mailbox cannot end with the boundary "@"
    {.name = "invalid_ends_with_at",
     .value = "user@",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: a Domain consisting of many short labels still parses
    {.name = "valid_domain_many_short_labels",
     .value = "a@a.b.c.d.e.f.g.h.i.j.k",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.3: dcontent excludes DEL (%d127)
    {.name = "invalid_general_dcontent_del_byte",
     .value = "a@[Tag:\x7f]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: a single quoted byte plus minimal Domain
    {.name = "valid_quoted_single_letter_then_minimal_domain",
     .value = "\"x\"@y",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.1.2: Dot-string ending with the boundary "@" right after the
    // dot has no terminating Atom
    {.name = "invalid_dot_then_at",
     .value = "a.@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3: IPv4-address-literal has exactly four octets
    {.name = "invalid_ipv4_literal_five_octets",
     .value = "user@[1.1.1.1.1]",
     .email = false,
     .idn_email = false},
    {.name = "valid_ipv4_literal_four_octets",
     .value = "user@[192.168.1.1]",
     .email = true,
     .idn_email = true},

    // RFC 5322 3.2.3: '"' is not atext, so a Dot-string cannot contain it
    {.name = "invalid_local_quote",
     .value = "a\"b@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5322 3.2.3: '(' is not atext, so a Dot-string cannot contain it
    {.name = "invalid_local_paren_open",
     .value = "a(b@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5322 3.2.3: ')' is not atext, so a Dot-string cannot contain it
    {.name = "invalid_local_paren_close",
     .value = "a)b@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5322 3.2.3: ',' is not atext, so a Dot-string cannot contain it
    {.name = "invalid_local_comma",
     .value = "a,b@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5322 3.2.3: ':' is not atext, so a Dot-string cannot contain it
    {.name = "invalid_local_colon",
     .value = "a:b@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5322 3.2.3: ';' is not atext, so a Dot-string cannot contain it
    {.name = "invalid_local_semicolon",
     .value = "a;b@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5322 3.2.3: '<' is not atext, so a Dot-string cannot contain it
    {.name = "invalid_local_less_than",
     .value = "a<b@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5322 3.2.3: '>' is not atext, so a Dot-string cannot contain it
    {.name = "invalid_local_greater_than",
     .value = "a>b@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5322 3.2.3: '@' is not atext, so a Dot-string cannot contain it
    {.name = "invalid_local_at",
     .value = "a@b@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5322 3.2.3: '[' is not atext, so a Dot-string cannot contain it
    {.name = "invalid_local_bracket_open",
     .value = "a[b@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5322 3.2.3: '\\' is not atext, so a Dot-string cannot contain it
    {.name = "invalid_local_backslash",
     .value = "a\\b@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5322 3.2.3: ']' is not atext, so a Dot-string cannot contain it
    {.name = "invalid_local_bracket_close",
     .value = "a]b@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5322 3.2.3: ' ' is not atext, so a Dot-string cannot contain it
    {.name = "invalid_local_space",
     .value = "a b@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.2: Dot-string = Atom *("." Atom) with 1 atoms
    {.name = "valid_dot_string_one_atoms",
     .value = "a@b.com",
     .email = true,
     .idn_email = true},

    // RFC 5321 4.1.2: Dot-string = Atom *("." Atom) with 3 atoms
    {.name = "valid_dot_string_three_atoms",
     .value = "a.a.a@b.com",
     .email = true,
     .idn_email = true},

    // RFC 5321 4.1.2: Dot-string = Atom *("." Atom) with 6 atoms
    {.name = "valid_dot_string_six_atoms",
     .value = "a.a.a.a.a.a@b.com",
     .email = true,
     .idn_email = true},

    // RFC 5321 4.1.2: Atom = 1*atext, so a leading dot leaves an empty Atom
    {.name = "invalid_dot_string_leading_dot",
     .value = ".a@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.2: Atom = 1*atext, so a trailing dot leaves an empty Atom
    {.name = "invalid_dot_string_trailing_dot",
     .value = "a.@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.2: Atom = 1*atext, so two dots leave an empty Atom between
    // them
    {.name = "invalid_dot_string_consecutive_dots",
     .value = "a..b@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.2: Atom = 1*atext, so a lone dot has no Atom on either side
    {.name = "invalid_dot_string_only_dot",
     .value = ".@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.2: Atom = 1*atext, so two dots have no Atom anywhere
    {.name = "invalid_dot_string_only_two_dots",
     .value = "..@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.2: Atom = 1*atext, so three dots have no Atom anywhere
    {.name = "invalid_dot_string_only_three_dots",
     .value = "...@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.2: Quoted-string = DQUOTE *QcontentSMTP DQUOTE permits zero
    // content
    {.name = "valid_quoted_string_empty",
     .value = "\"\"@b.com",
     .email = true,
     .idn_email = true},

    // RFC 5321 4.1.2: Quoted-string with a single QcontentSMTP
    {.name = "valid_quoted_string_one_qcontent",
     .value = "\"a\"@b.com",
     .email = true,
     .idn_email = true},

    // RFC 5321 4.1.2: Quoted-string with two QcontentSMTP
    {.name = "valid_quoted_string_two_qcontent",
     .value = "\"ab\"@b.com",
     .email = true,
     .idn_email = true},

    // RFC 5321 4.1.2: Quoted-string needs a closing DQUOTE
    {.name = "invalid_quoted_string_unterminated",
     .value = "\"@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.2: the empty Quoted-string closes at the second DQUOTE, so
    // the third is not '@'
    {.name = "invalid_quoted_string_three_dquote",
     .value = "\"\"\"@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.2: quoted-pairSMTP consumes the closing DQUOTE, leaving the
    // string open
    {.name = "invalid_quoted_string_trailing_backslash",
     .value = "\"\\\"@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.2: Local-part is Dot-string or Quoted-string, never a
    // concatenation
    {.name = "invalid_quoted_string_text_after_close",
     .value = "\"a\"b\"@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.2: qtextSMTP = %d32-33 / %d35-91 / %d93-126 excludes %d31
    {.name = "invalid_qtext_smtp_us",
     .value = "\"x\x1fy\"@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.2: qtextSMTP = %d32-33 / %d35-91 / %d93-126 includes %d32
    {.name = "valid_qtext_smtp_space",
     .value = "\"x y\"@b.com",
     .email = true,
     .idn_email = true},

    // RFC 5321 4.1.2: qtextSMTP = %d32-33 / %d35-91 / %d93-126 includes %d33
    {.name = "valid_qtext_smtp_bang",
     .value = "\"x!y\"@b.com",
     .email = true,
     .idn_email = true},

    // RFC 5321 4.1.2: qtextSMTP = %d32-33 / %d35-91 / %d93-126 excludes %d34
    {.name = "invalid_qtext_smtp_dquote",
     .value = "\"x\"y\"@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.2: qtextSMTP = %d32-33 / %d35-91 / %d93-126 includes %d35
    {.name = "valid_qtext_smtp_hash",
     .value = "\"x#y\"@b.com",
     .email = true,
     .idn_email = true},

    // RFC 5321 4.1.2: qtextSMTP = %d32-33 / %d35-91 / %d93-126 includes %d91
    {.name = "valid_qtext_smtp_bracket_open",
     .value = "\"x[y\"@b.com",
     .email = true,
     .idn_email = true},

    // RFC 5321 4.1.2: qtextSMTP = %d32-33 / %d35-91 / %d93-126 includes %d93
    {.name = "valid_qtext_smtp_bracket_close",
     .value = "\"x]y\"@b.com",
     .email = true,
     .idn_email = true},

    // RFC 5321 4.1.2: qtextSMTP = %d32-33 / %d35-91 / %d93-126 includes %d126
    {.name = "valid_qtext_smtp_tilde",
     .value = "\"x~y\"@b.com",
     .email = true,
     .idn_email = true},

    // RFC 5321 4.1.2: qtextSMTP = %d32-33 / %d35-91 / %d93-126 excludes %d127
    {.name = "invalid_qtext_smtp_del",
     .value = "\"x\x7fy\"@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.2: quoted-pairSMTP = %d92 %d32-126 excludes %d31 after the
    // backslash
    {.name = "invalid_quoted_pair_smtp_us",
     .value = "\"\\\x1f\"@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.2: quoted-pairSMTP = %d92 %d32-126 admits %d32 after the
    // backslash
    {.name = "valid_quoted_pair_smtp_space",
     .value = "\"\\ \"@b.com",
     .email = true,
     .idn_email = true},

    // RFC 5321 4.1.2: quoted-pairSMTP = %d92 %d32-126 admits %d33 after the
    // backslash
    {.name = "valid_quoted_pair_smtp_bang",
     .value = "\"\\!\"@b.com",
     .email = true,
     .idn_email = true},

    // RFC 5321 4.1.2: quoted-pairSMTP = %d92 %d32-126 admits %d92 after the
    // backslash
    {.name = "valid_quoted_pair_smtp_backslash",
     .value = "\"\\\\\"@b.com",
     .email = true,
     .idn_email = true},

    // RFC 5321 4.1.2: quoted-pairSMTP = %d92 %d32-126 admits %d126 after the
    // backslash
    {.name = "valid_quoted_pair_smtp_tilde",
     .value = "\"\\~\"@b.com",
     .email = true,
     .idn_email = true},

    // RFC 5321 4.1.2: quoted-pairSMTP = %d92 %d32-126 excludes %d127 after the
    // backslash
    {.name = "invalid_quoted_pair_smtp_del",
     .value = "\"\\\x7f\"@b.com",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.2: sub-domain = Let-dig [Ldh-str] with Ldh-str absent
    {.name = "valid_sub_domain_single_letter_label",
     .value = "a@x",
     .email = true,
     .idn_email = true},

    // RFC 5321 4.1.2: Let-dig admits DIGIT in the leading position
    {.name = "valid_sub_domain_digit_then_alpha",
     .value = "a@1a",
     .email = true,
     .idn_email = true},

    // RFC 5321 4.1.2: Ldh-str may end on a DIGIT Let-dig
    {.name = "valid_sub_domain_alpha_then_digit",
     .value = "a@a1",
     .email = true,
     .idn_email = true},

    // RFC 5321 4.1.2: Ldh-str admits a hyphen between two Let-dig
    {.name = "valid_sub_domain_interior_hyphen",
     .value = "a@x-y",
     .email = true,
     .idn_email = true},

    // RFC 5321 4.1.2: Ldh-str admits a run of hyphens
    {.name = "valid_sub_domain_two_interior_hyphens",
     .value = "a@x--y",
     .email = true,
     .idn_email = true},

    // RFC 5321 4.1.2: sub-domain begins with Let-dig, and a hyphen is not one
    {.name = "invalid_sub_domain_leading_hyphen",
     .value = "a@-x",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.2: Ldh-str ends with Let-dig, and a hyphen is not one
    {.name = "invalid_sub_domain_trailing_hyphen",
     .value = "a@x-",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.2: a lone hyphen is neither Let-dig nor Ldh-str
    {.name = "invalid_sub_domain_only_hyphen",
     .value = "a@-",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.2: a hyphen run with no Let-dig cannot end an Ldh-str
    {.name = "invalid_sub_domain_only_two_hyphens",
     .value = "a@--",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.2: Domain with three repetitions
    {.name = "valid_domain_four_labels",
     .value = "a@w.x.y.z",
     .email = true,
     .idn_email = true},

    // RFC 5321 4.1.2: a dotted quad with no brackets is an ordinary Domain, not
    // an address-literal
    {.name = "valid_domain_all_digit_labels",
     .value = "a@255.255.255.255",
     .email = true,
     .idn_email = true},

    // RFC 5321 4.1.2: a lone dot contains no sub-domain
    {.name = "invalid_domain_only_dot",
     .value = "a@.",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.3: no alternative admits '[' inside the brackets
    {.name = "invalid_address_literal_nested_brackets",
     .value = "a@[[1.2.3.4]]",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.3: IPv4-address-literal = Snum 3("." Snum) is exactly four,
    // not
    // 1
    {.name = "invalid_ipv4_address_literal_1_octets",
     .value = "a@[1]",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.3: IPv4-address-literal = Snum 3("." Snum) is exactly four,
    // not
    // 2
    {.name = "invalid_ipv4_address_literal_2_octets",
     .value = "a@[1.1]",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.3: IPv4-address-literal = Snum 3("." Snum) is exactly four,
    // not
    // 3
    {.name = "invalid_ipv4_address_literal_3_octets",
     .value = "a@[1.1.1]",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.3: IPv4-address-literal = Snum 3("." Snum) is exactly four,
    // not
    // 5
    {.name = "invalid_ipv4_address_literal_5_octets",
     .value = "a@[1.1.1.1.1]",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.3: IPv4-address-literal = Snum 3("." Snum) is exactly four,
    // not
    // 6
    {.name = "invalid_ipv4_address_literal_6_octets",
     .value = "a@[1.1.1.1.1.1]",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.3: Snum = 1*3DIGIT in the range 0 through 255, so Snum
    // admits 0
    {.name = "valid_snum_zero",
     .value = "a@[0.1.2.3]",
     .email = true,
     .idn_email = true},

    // RFC 5321 4.1.3: Snum = 1*3DIGIT in the range 0 through 255, so Snum
    // admits 255
    {.name = "valid_snum_max",
     .value = "a@[255.1.2.3]",
     .email = true,
     .idn_email = true},

    // RFC 5321 4.1.3: Snum = 1*3DIGIT in the range 0 through 255, so Snum is
    // capped at 255
    {.name = "invalid_snum_over_max",
     .value = "a@[256.1.2.3]",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.3: Snum = 1*3DIGIT in the range 0 through 255, so 999 is
    // three digits but above 255
    {.name = "invalid_snum_three_nines",
     .value = "a@[999.1.2.3]",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.3: Snum = 1*3DIGIT in the range 0 through 255, so Snum =
    // 1*3DIGIT admits at most three digits
    {.name = "invalid_snum_four_digits",
     .value = "a@[1000.1.2.3]",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.3: Snum = 1*3DIGIT in the range 0 through 255, so Snum
    // constrains the value, not the digit count
    {.name = "valid_snum_leading_zero",
     .value = "a@[00.1.2.3]",
     .email = true,
     .idn_email = true},

    // RFC 5321 4.1.3: Snum = 1*3DIGIT in the range 0 through 255, so the cap
    // applies to every Snum
    {.name = "invalid_snum_last_octet_over_max",
     .value = "a@[1.2.3.256]",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.3: Standardized-tag = Ldh-str cannot be empty
    {.name = "invalid_general_address_literal_empty_tag",
     .value = "a@[:y]",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.3: Ldh-str ends with Let-dig, so a tag cannot end in a
    // hyphen
    {.name = "invalid_general_address_literal_trailing_hyphen_tag",
     .value = "a@[x-:y]",
     .email = false,
     .idn_email = false},

    // RFC 5321 4.1.3: General-address-literal needs 1*dcontent after the colon
    {.name = "invalid_general_address_literal_no_dcontent",
     .value = "a@[x:]",
     .email = false,
     .idn_email = false},

    // RFC 5321 Section 4.1.3 spells the tag "IPv6:", so a literal that only
    // matches its first character is no address literal
    {.name = "invalid_ipv6_literal_tag_second_character",
     .value = "a@[IXv6:::1]",
     .email = false,
     .idn_email = false},
    {.name = "invalid_ipv6_literal_tag_third_character",
     .value = "a@[IPx6:::1]",
     .email = false,
     .idn_email = false},
    {.name = "invalid_ipv6_literal_tag_colon",
     .value = "a@[IPv6x::1]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.5.3.1.1: Local-part octet limit is 64
    {.name = "valid_local_part_length_64",
     .value =
         "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.5.3.1.1: Local-part may not exceed 64 octets
    {.name = "invalid_local_part_length_65",
     .value =
         "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa@b",
     .email = false,
     .idn_email = false},

    // RFC 1035 §2.3.4 via §4.1.2 Domain: 63-byte label is the cap
    {.name = "valid_domain_label_63",
     .value =
         "a@bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.5.3.1.3: a 255-octet domain pushes the mailbox past the 254
    // octet total, so the address is rejected even though the domain is within
    // its own 255-octet limit
    {.name = "domain_total_255",
     .value =
         "a@bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb."
         "ccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc."
         "ddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd."
         "eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee",
     .email = false,
     .idn_email = false},

    // RFC 1035 §2.3.4 via §4.1.2 Domain: 64-byte label exceeds cap
    {.name = "invalid_domain_label_64",
     .value =
         "a@bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.5.3.1.2 Domain: 256-byte domain exceeds cap (63 + "." + 63 +
    // "." + 63 + "." + 62 + "." + "f" = 256 bytes)
    {.name = "invalid_domain_total_256",
     .value =
         "a@bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb."
         "ccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc."
         "ddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd."
         "eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee.f",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.5.3.1.1: 62 qtext bytes plus two DQUOTEs equals 64 octets
    {.name = "valid_quoted_local_length_64",
     .value =
         "\"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\"@b",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.5.3.1.1: 63 qtext bytes plus two DQUOTEs equals 65 octets,
    // one past the cap
    {.name = "invalid_quoted_local_length_65",
     .value = "\"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
              "a\"@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.5.3.1.3: a 64-byte Local-part plus "@" plus a 254-byte Domain
    // is 319 octets, which exceeds the 254 octet mailbox total even though each
    // component is within its own limit
    {.name = "max_length_email",
     .value = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
              "@bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"
              ".ccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc"
              ".ddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd"
              ".eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.5.3.1.1: 65-byte Local-part exceeds the cap even with a valid
    // Domain
    {.name = "invalid_local_65_with_valid_domain",
     .value =
         "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa@b",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.5.3.1.2: a Domain exceeding the cap is rejected even with a
    // valid Local-part
    {.name = "invalid_local_64_with_domain_over_cap",
     .value =
         "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa@"
         "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb."
         "ccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc."
         "ddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd."
         "eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee.f",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.5.3.1.2: an address-literal whose total length equals the
    // 255-octet domain cap (including the surrounding "[" and "]") is accepted
    // RFC 5321 §4.5.3.1.3: the mailbox total is capped at 254 octets, so an
    // address literal that pushes it to 257 is rejected
    {.name = "address_literal_over_total_length_rejected",
     .value = "a@[X:"
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.5.3.1.3: a 256-octet address literal is turned down by the
    // mailbox total, which runs out before the domain cap of §4.5.3.1.2 can
    {.name = "invalid_address_literal_length_256",
     .value = "a@[X:"
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
              "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.2: Local-part = 64 octets via Dot-string that includes "."
    {.name = "valid_local_part_length_64_with_dots",
     .value =
         "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa.bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb@c",
     .email = true,
     .idn_email = true},

    // RFC 5321 §4.5.3.1.1: 65-octet Dot-string Local-part that contains "."
    {.name = "invalid_local_part_length_65_with_dots",
     .value =
         "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa.bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb@c",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.1.3 + §4.5.3.1.2: a General-address-literal whose Domain
    // total length equals the 255-octet cap ("[" + "Tag" + ":" + 249 dcontent +
    // "]") is accepted RFC 5321 §4.5.3.1.3: the mailbox total is capped at 254
    // octets, so this 257 octet address with a long general literal is rejected
    {.name = "general_literal_over_total_length_rejected",
     .value = "a@[Tag:"
              "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"
              "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"
              "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"
              "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.5.3.1.2: General-address-literal one octet past the 255-octet
    // Domain cap is rejected
    {.name = "invalid_general_literal_inner_over_cap",
     .value = "a@[Tag:"
              "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"
              "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"
              "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"
              "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx]",
     .email = false,
     .idn_email = false},

    // RFC 5321 §4.5.3.1.3: a path is at most 256 octets including the angle
    // brackets, so a mailbox is at most 254
    {.name = "valid_total_length_254",
     .value = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
              "@bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"
              ".bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"
              ".bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb",
     .email = true,
     .idn_email = true},
    {.name = "invalid_total_length_255",
     .value = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
              "@bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"
              ".bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"
              ".bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb",
     .email = false,
     .idn_email = false}) {
  EXPECT_EQ(sourcemeta::core::is_email(test_case.value), test_case.email);
  EXPECT_EQ(sourcemeta::core::is_idn_email(test_case.value),
            test_case.idn_email);
}
