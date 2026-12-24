#include <sourcemeta/core/email.h>
#include <sourcemeta/core/test.h>

// RFC 7565 §4: "acct:foobar@status.example.net"
TEST(is_acct_uri_rfc_plain_account) {
  EXPECT_TRUE(sourcemeta::core::is_acct_uri("acct:foobar@status.example.net"));
}

// RFC 7565 §4: "acct:juliet%40capulet.example@shoppingsite.example"
TEST(is_acct_uri_rfc_encoded_at_sign) {
  EXPECT_TRUE(sourcemeta::core::is_acct_uri(
      "acct:juliet%40capulet.example@shoppingsite.example"));
}

// RFC 3986 §3.1: the scheme is case-insensitive
TEST(is_acct_uri_uppercase_scheme) {
  EXPECT_TRUE(sourcemeta::core::is_acct_uri("ACCT:joe@example.com"));
}

// RFC 3986 §3.2.2: the host is case-insensitive, so it is not refused
TEST(is_acct_uri_uppercase_host) {
  EXPECT_TRUE(sourcemeta::core::is_acct_uri("acct:joe@Example.COM"));
}

// RFC 7565 §7: the userpart admits every unreserved character
TEST(is_acct_uri_unreserved_userpart) {
  EXPECT_TRUE(sourcemeta::core::is_acct_uri("acct:a-b.c_d~e@example.com"));
}

// RFC 7565 §7: the userpart admits every sub-delimiter
TEST(is_acct_uri_sub_delims_userpart) {
  EXPECT_TRUE(sourcemeta::core::is_acct_uri("acct:a!$&'()*+,;=b@example.com"));
}

// RFC 7565 Erratum 7998: the userpart may begin with a percent-encoded octet
TEST(is_acct_uri_leading_percent_encoded_octet) {
  EXPECT_TRUE(sourcemeta::core::is_acct_uri("acct:%21joe@example.com"));
}

// RFC 7564 §9.11: an encoded colon decodes into the IdentifierClass
TEST(is_acct_uri_encoded_colon) {
  EXPECT_TRUE(sourcemeta::core::is_acct_uri("acct:joe%3Asecret@example.com"));
}

// RFC 3986 §2.1: either case of hexadecimal digit is an escape
TEST(is_acct_uri_lowercase_escape) {
  EXPECT_TRUE(sourcemeta::core::is_acct_uri("acct:joe%3asecret@example.com"));
}

// RFC 7565 §4: the host is a DNS domain name, and a single label is one
TEST(is_acct_uri_single_label_host) {
  EXPECT_TRUE(sourcemeta::core::is_acct_uri("acct:joe@localhost"));
}

TEST(is_acct_uri_empty) {
  EXPECT_FALSE(sourcemeta::core::is_acct_uri(""));
}

TEST(is_acct_uri_other_scheme) {
  EXPECT_FALSE(sourcemeta::core::is_acct_uri("mailto:joe@example.com"));
}

TEST(is_acct_uri_scheme_alone) {
  EXPECT_FALSE(sourcemeta::core::is_acct_uri("acct:"));
}

// RFC 7565 §7: the "@" between the userpart and the host is required
TEST(is_acct_uri_without_at_sign) {
  EXPECT_FALSE(sourcemeta::core::is_acct_uri("acct:example.com"));
}

// RFC 7565 §7: the userpart holds at least one character
TEST(is_acct_uri_empty_userpart) {
  EXPECT_FALSE(sourcemeta::core::is_acct_uri("acct:@example.com"));
}

TEST(is_acct_uri_empty_host) {
  EXPECT_FALSE(sourcemeta::core::is_acct_uri("acct:joe@"));
}

// RFC 7565 §7: a colon is neither unreserved nor a sub-delimiter
TEST(is_acct_uri_raw_colon_in_userpart) {
  EXPECT_FALSE(sourcemeta::core::is_acct_uri("acct:joe:secret@example.com"));
}

TEST(is_acct_uri_leading_colon_in_userpart) {
  EXPECT_FALSE(sourcemeta::core::is_acct_uri("acct::secret@example.com"));
}

// RFC 7565 §4: an at-sign in the account name "needs to be percent-encoded"
TEST(is_acct_uri_raw_at_sign_in_userpart) {
  EXPECT_FALSE(
      sourcemeta::core::is_acct_uri("acct:joe@example.com@example.org"));
}

// RFC 7565 §7: the form carries no authority
TEST(is_acct_uri_authority_form) {
  EXPECT_FALSE(sourcemeta::core::is_acct_uri("acct://joe@example.com"));
}

// RFC 3986 §2.1: an escape is "%" followed by two hexadecimal digits
TEST(is_acct_uri_truncated_escape) {
  EXPECT_FALSE(sourcemeta::core::is_acct_uri("acct:joe%2@example.com"));
}

TEST(is_acct_uri_truncated_escape_at_end_of_userpart) {
  EXPECT_FALSE(sourcemeta::core::is_acct_uri("acct:joe%@example.com"));
}

TEST(is_acct_uri_non_hexadecimal_escape) {
  EXPECT_FALSE(sourcemeta::core::is_acct_uri("acct:joe%zz@example.com"));
}

// RFC 7564 §4.2.3 disallows spaces in the IdentifierClass
TEST(is_acct_uri_encoded_space) {
  EXPECT_FALSE(sourcemeta::core::is_acct_uri("acct:joe%20doe@example.com"));
}

// RFC 7564 §4.2.3 disallows control characters in the IdentifierClass
TEST(is_acct_uri_encoded_control_character) {
  EXPECT_FALSE(sourcemeta::core::is_acct_uri("acct:joe%00@example.com"));
}

TEST(is_acct_uri_encoded_delete) {
  EXPECT_FALSE(sourcemeta::core::is_acct_uri("acct:joe%7F@example.com"));
}

// Internationalized account names are deliberately not supported
TEST(is_acct_uri_encoded_non_ascii) {
  EXPECT_FALSE(sourcemeta::core::is_acct_uri("acct:caf%C3%A9@example.com"));
}

TEST(is_acct_uri_raw_non_ascii) {
  EXPECT_FALSE(sourcemeta::core::is_acct_uri("acct:caf\xC3\xA9@example.com"));
}

TEST(is_acct_uri_raw_space) {
  EXPECT_FALSE(sourcemeta::core::is_acct_uri("acct:joe doe@example.com"));
}

// RFC 7565 §6 restricts the host to RFC 5892 code points, which disallow the
// colon and the brackets of an IP literal
TEST(is_acct_uri_ipv6_host) {
  EXPECT_FALSE(sourcemeta::core::is_acct_uri("acct:joe@[::1]"));
}

// RFC 7565 §7: the form carries no port
TEST(is_acct_uri_host_with_port) {
  EXPECT_FALSE(sourcemeta::core::is_acct_uri("acct:joe@example.com:8080"));
}

TEST(is_acct_uri_host_with_empty_port) {
  EXPECT_FALSE(sourcemeta::core::is_acct_uri("acct:joe@example.com:"));
}

TEST(is_acct_uri_host_with_non_numeric_suffix) {
  EXPECT_FALSE(sourcemeta::core::is_acct_uri("acct:joe@example.com:abc"));
}

TEST(is_acct_uri_host_with_path) {
  EXPECT_FALSE(sourcemeta::core::is_acct_uri("acct:joe@example.com/x"));
}

TEST(is_acct_uri_host_with_query) {
  EXPECT_FALSE(sourcemeta::core::is_acct_uri("acct:joe@example.com?x"));
}

TEST(is_acct_uri_host_with_fragment) {
  EXPECT_FALSE(sourcemeta::core::is_acct_uri("acct:joe@example.com#x"));
}

TEST(is_acct_uri_host_with_invalid_label) {
  EXPECT_FALSE(sourcemeta::core::is_acct_uri("acct:joe@-example.com"));
}
