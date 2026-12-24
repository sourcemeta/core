#include <sourcemeta/core/test.h>
#include <sourcemeta/core/uri.h>

TEST(example_1) {
  sourcemeta::core::URI uri{"https://example.com/foo?bar=baz#test"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "https://example.com/foo?bar=baz#test");
}

// RFC 3986 Section 4.2: a recomposed path beginning with "//" and no authority
// must not re-parse as an authority
TEST(recompose_double_slash_path_stays_authority_less) {
  sourcemeta::core::URI uri{"a:/.//b"};
  uri.canonicalize();
  const auto recomposed{uri.recompose()};
  EXPECT_EQ(recomposed, "a:/.//b");
  const sourcemeta::core::URI reparsed{recomposed};
  EXPECT_FALSE(reparsed.host().has_value());
}

// The empty fragment is optional
TEST(example_2) {
  sourcemeta::core::URI uri{"http://example.com/foo#"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://example.com/foo");
}

// Explicit 80 port for http scheme
TEST(example_3) {
  sourcemeta::core::URI uri{"http://example.com:80/default/port"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://example.com/default/port");
}

// Explicit 443 port for https scheme
TEST(example_4) {
  sourcemeta::core::URI uri{"https://example.com:443/default/port"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "https://example.com/default/port");
}

TEST(example_5) {
  sourcemeta::core::URI uri{"https://example.com:80/default/port"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "https://example.com:80/default/port");
}

TEST(example_6) {
  sourcemeta::core::URI uri{"http://example.com:443/default/port"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://example.com:443/default/port");
}

// Schemes are case insensitive
TEST(example_7) {
  sourcemeta::core::URI uri{"hTtP://example.com/case-insensitive-scheme"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://example.com/case-insensitive-scheme");
}

// Hosts are case insensitive
TEST(example_8) {
  sourcemeta::core::URI uri{"http://exAmpLe.com/case-insensitive-host"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://example.com/case-insensitive-host");
}

// A percent-encoded uppercase letter in the host folds to lowercase
TEST(percent_encoded_uppercase_host_letter) {
  sourcemeta::core::URI uri{"http://%41EXAMPLE.com/path"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://aexample.com/path");
}

// RFC 3986 Section 6.2.2.1: percent-encoding triplet hex is normalized to
// uppercase, so a non-ASCII host octet keeps uppercase hex after case folding
TEST(percent_encoded_non_ascii_host_keeps_uppercase_hex) {
  sourcemeta::core::URI uri{"http://caf%C3%A9.example/"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://caf%C3%A9.example/");
}

// RFC 3986 Section 6.2.2.1: a reserved host octet stays percent-encoded with
// uppercase hex even though the host is folded to lowercase
TEST(percent_encoded_reserved_host_keeps_uppercase_hex) {
  sourcemeta::core::URI uri{"http://ex%3Dample.com/"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://ex%3Dample.com/");
}

// A percent-encoded unreserved host octet is decoded and then folded to
// lowercase
TEST(percent_encoded_unreserved_host_octet_decodes_and_folds) {
  sourcemeta::core::URI uri{"http://%41.example/"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://a.example/");
}

// Paths are case sensitive
TEST(example_9) {
  sourcemeta::core::URI uri{"hTtP://exAmpLe.com/case-SENSITIVE-path"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://example.com/case-SENSITIVE-path");
}

TEST(example_10) {
  sourcemeta::core::URI uri{"urn:example:schema"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "urn:example:schema");
}

TEST(example_relative_1) {
  sourcemeta::core::URI uri{"../foo"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "../foo");
}

TEST(example_relative_2) {
  sourcemeta::core::URI uri{"./foo"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "foo");
}

TEST(example_relative_3) {
  sourcemeta::core::URI uri{"foo"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "foo");
}

TEST(example_relative_4) {
  sourcemeta::core::URI uri{"foo/bar"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "foo/bar");
}

TEST(example_relative_6) {
  sourcemeta::core::URI uri{"/foo"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "/foo");
}

TEST(example_12) {
  sourcemeta::core::URI uri{"#foo"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "#foo");
}

TEST(example_13) {
  sourcemeta::core::URI uri{
      "tag:bowtie.report,2023-11:referencing-suite-tag-uris-id"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(),
            "tag:bowtie.report,2023-11:referencing-suite-tag-uris-id");
}

TEST(example_14) {
  sourcemeta::core::URI uri{"http://example.com/escapes/a%c2%b1b"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://example.com/escapes/a%C2%B1b");
}

TEST(example_15) {
  sourcemeta::core::URI uri{"http://example.com/unreserved/%7Efoo"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://example.com/unreserved/~foo");
}

TEST(example_16) {
  sourcemeta::core::URI uri{"http://example.com/foo/"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://example.com/foo/");
}

TEST(example_17) {
  sourcemeta::core::URI uri{"http://example.com/"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://example.com/");
}

TEST(empty_fragment) {
  sourcemeta::core::URI uri{"#"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "");
}

TEST(static_from_string) {
  const std::string uri{"hTtP://exAmpLe.com:80/TEST"};
  const auto result{sourcemeta::core::URI::canonicalize(uri)};
  EXPECT_EQ(result, "http://example.com/TEST");
}

TEST(path_with_dotdot_absolute) {
  sourcemeta::core::URI uri{"http://example.com/foo/bar/../baz"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://example.com/foo/baz");
}

TEST(path_with_multiple_dotdot_absolute) {
  sourcemeta::core::URI uri{"http://example.com/foo/bar/qux/../../baz"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://example.com/foo/baz");
}

TEST(path_with_dotdot_at_root) {
  sourcemeta::core::URI uri{"http://example.com/../foo"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://example.com/foo");
}

TEST(path_with_dot_segments) {
  sourcemeta::core::URI uri{"http://example.com/foo/./bar"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://example.com/foo/bar");
}

TEST(path_with_mixed_dot_segments) {
  sourcemeta::core::URI uri{"http://example.com/foo/./bar/../baz"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://example.com/foo/baz");
}

TEST(relative_path_with_dotdot) {
  sourcemeta::core::URI uri{"../foo/bar"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "../foo/bar");
}

TEST(relative_path_with_dotdot_middle) {
  sourcemeta::core::URI uri{"foo/../bar"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "bar");
}

TEST(relative_path_multiple_dotdot) {
  sourcemeta::core::URI uri{"../../foo"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "../../foo");
}

TEST(relative_path_only_dotdot) {
  sourcemeta::core::URI uri{".."};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "../");
}

TEST(relative_path_two_dotdot_no_segment) {
  sourcemeta::core::URI uri{"../.."};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "../../");
}

TEST(relative_path_three_dotdot_no_segment) {
  sourcemeta::core::URI uri{"../../.."};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "../../../");
}

TEST(absolute_path_with_dotdot) {
  sourcemeta::core::URI uri{"/foo/bar/../baz"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "/foo/baz");
}

TEST(absolute_path_excess_dotdot) {
  sourcemeta::core::URI uri{"/foo/../../bar"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "/bar");
}

TEST(empty_uri_default_constructor) {
  sourcemeta::core::URI uri;
  uri.canonicalize();
  EXPECT_TRUE(uri.empty());
  EXPECT_EQ(uri.recompose(), "");
}

TEST(empty_uri_string_constructor) {
  sourcemeta::core::URI uri{""};
  uri.canonicalize();
  EXPECT_TRUE(uri.empty());
  EXPECT_EQ(uri.recompose(), "");
}

// Inspired from https://cr.openjdk.org/~dfuchs/writeups/updating-uri/
TEST(rfc3986_1) {
  sourcemeta::core::URI uri{"s://h/a/../../b"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "s://h/b");
}

// Inspired from
// https://github.com/uriparser/uriparser/blob/master/test/test.cpp#L1438
TEST(rfc3986_2) {
  sourcemeta::core::URI uri{"eXAMPLE://a/./b/../b/%63/%7bfoo%7d"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "example://a/b/c/%7Bfoo%7D");
}

TEST(percent_encoding) {
  sourcemeta::core::URI uri{"http://examp%4Ce.com/"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://example.com/");
}

TEST(dot_segments_percent_encoded) {
  sourcemeta::core::URI uri{"http://example.com/a/b/%2E%2E/"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://example.com/a/");
}

TEST(case_normalization) {
  sourcemeta::core::URI uri{"http://user:pass@SOMEHOST.COM:123"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://user:pass@somehost.com:123/");
}

TEST(complex_case) {
  sourcemeta::core::URI uri{"HTTP://a:b@HOST:123/./1/2/../%41?abc#def"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://a:b@host:123/1/A?abc#def");
}

TEST(component_aware_decode) {
  sourcemeta::core::URI uri{"http://example.com/%3a%3b%2f?foo%3dbar#baz%2fqux"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(),
            "http://example.com/%3A%3B%2F?foo%3Dbar#baz%2Fqux");
}

TEST(fragment_encoded_colon) {
  sourcemeta::core::URI uri{
      "https://www.example.com#/$defs/https%3A~1~1example.com~1schema/type"};
  uri.canonicalize();
  EXPECT_EQ(
      uri.recompose(),
      "https://www.example.com/#/$defs/https%3A~1~1example.com~1schema/type");
}

TEST(relative_path_no_canonicalize) {
  const sourcemeta::core::URI uri{"../../abc"};
  EXPECT_EQ(uri.recompose(), "../../abc");
}

TEST(relative_path_dotdot_trailing) {
  sourcemeta::core::URI uri{"../../abc/.."};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "../../");
}

TEST(relative_path_dotdot_middle_with_segment) {
  sourcemeta::core::URI uri{"../../abc/../def"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "../../def");
}

TEST(relative_path_cancel_to_empty) {
  sourcemeta::core::URI uri{"abc/.."};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "");
}

TEST(relative_path_cancel_to_empty_trailing_slash) {
  sourcemeta::core::URI uri{"abc/../"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "");
}

TEST(relative_path_multiple_dotdot_with_dot) {
  sourcemeta::core::URI uri{"../../abc/./def"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "../../abc/def");
}

TEST(relative_path_leading_dot_removed) {
  sourcemeta::core::URI uri{"./def"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "def");
}

TEST(relative_path_trailing_dot) {
  sourcemeta::core::URI uri{"def/."};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "def/");
}

TEST(relative_path_colon_ambiguity) {
  const sourcemeta::core::URI uri{"./abc:def"};
  EXPECT_EQ(uri.recompose(), "./abc:def");
}

// Inspired from
// https://github.com/uriparser/uriparser/blob/master/test/test.cpp#L1531
TEST(path_multiple_dotdot_to_root) {
  sourcemeta::core::URI uri{"http://a/b/c/../../.."};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://a/");
}

TEST(path_mixed_dotdot_to_root) {
  sourcemeta::core::URI uri{"http://a/b/../c/../.."};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://a/");
}

TEST(path_single_dotdot_at_root) {
  sourcemeta::core::URI uri{"http://a/.."};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://a/");
}

TEST(path_dotdot_only_no_canonicalize) {
  const sourcemeta::core::URI uri{"/.."};
  EXPECT_EQ(uri.recompose(), "/..");
}

TEST(path_empty_segments_after_dotdot) {
  sourcemeta::core::URI uri{"http://a/..///"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://a///");
}

TEST(path_empty_segments_with_trailing_dotdot) {
  sourcemeta::core::URI uri{"http://a/..///.."};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://a//");
}

TEST(relative_path_collapse_completely) {
  sourcemeta::core::URI uri{"a/b/c/../../.."};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "");
}

TEST(relative_path_nested_collapse) {
  sourcemeta::core::URI uri{"a/b/../../c/.."};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "");
}

TEST(ipv6_uppercase_to_lowercase) {
  sourcemeta::core::URI uri{"http://[1080::8:800:200C:417A]/foo"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://[1080::8:800:200c:417a]/foo");
}

TEST(ipv6_mixed_case_to_lowercase) {
  sourcemeta::core::URI uri{"http://[::FFFF:129.144.52.38]:80/index.html"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://[::ffff:129.144.52.38]/index.html");
}

TEST(ipv6_hex_uppercase_to_lowercase) {
  sourcemeta::core::URI uri{"http://[2010:836B:4179::836B:4179]"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://[2010:836b:4179::836b:4179]/");
}

TEST(iri_preserves_literal_ucschar) {
  auto uri{sourcemeta::core::URI::from_iri("https://example.com/caf\xC3\xA9")};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "https://example.com/caf\xC3\xA9");
}

TEST(iri_decodes_percent_encoded_ucschar) {
  // RFC 3987 Section 5.3.2.3: percent-encoded octets that form characters an
  // IRI may carry unencoded are decoded to their literal form
  auto uri{sourcemeta::core::URI::from_iri("https://example.com/caf%C3%A9")};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "https://example.com/caf\xC3\xA9");
}

TEST(iri_removes_dot_segments_preserving_ucschar) {
  auto uri{
      sourcemeta::core::URI::from_iri("https://example.com/a/../caf\xC3\xA9")};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "https://example.com/caf\xC3\xA9");
}

TEST(iri_leaves_private_use_percent_encoded) {
  // Private-use characters are not among those an IRI may carry unencoded, so
  // they must stay percent-encoded even though allowed literally in the query
  auto uri{sourcemeta::core::URI::from_iri("https://example.com/?x=%EE%80%80")};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "https://example.com/?x=%EE%80%80");
}

TEST(iri_removes_default_port_preserving_host_ucschar) {
  auto uri{sourcemeta::core::URI::from_iri(
      "https://\xE4\xBE\x8B\xE3\x81\x88.jp:443/")};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "https://\xE4\xBE\x8B\xE3\x81\x88.jp/");
}

TEST(static_rejects_non_ascii) {
  // The static entry point parses as a plain URI, so IRI input is rejected
  try {
    sourcemeta::core::URI::canonicalize("https://example.com/caf\xC3\xA9");
    FAIL();
  } catch (const sourcemeta::core::URIParseError &error) {
    EXPECT_EQ(error.column(), 24);
  }
}

TEST(iri_decodes_percent_encoded_lower_boundary) {
  // U+00A0 is the lowest non-ASCII character an IRI may carry unencoded; its
  // percent-encoded form must decode to its literal bytes
  auto uri{sourcemeta::core::URI::from_iri("https://example.com/%C2%A0")};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "https://example.com/\xC2\xA0");
}

TEST(iri_leaves_noncharacter_percent_encoded) {
  // U+FFFF is a valid codepoint but not one an IRI may carry unencoded, so it
  // must stay percent-encoded
  auto uri{sourcemeta::core::URI::from_iri("https://example.com/%EF%BF%BF")};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "https://example.com/%EF%BF%BF");
}

TEST(iri_leaves_incomplete_percent_sequence_encoded) {
  // A percent-encoded lead byte not followed by its continuation is not a valid
  // character and must remain encoded
  auto uri{sourcemeta::core::URI::from_iri("https://example.com/%C3x")};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "https://example.com/%C3x");
}

TEST(iri_decodes_percent_encoded_ascii_unreserved) {
  // RFC 3987 Section 2.2 builds `iunreserved` on top of the URI `unreserved`
  // set, so a percent-encoded ASCII octet from that set must be decoded
  auto uri{sourcemeta::core::URI::from_iri("https://example.com/a%7Eb")};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "https://example.com/a~b");
}

TEST(iri_leaves_percent_encoded_ascii_reserved) {
  // RFC 3986 Section 2.2 gives reserved characters a meaning that is lost by
  // decoding them, so a percent-encoded slash must stay encoded
  auto uri{sourcemeta::core::URI::from_iri("https://example.com/a%2Fb")};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "https://example.com/a%2Fb");
}

TEST(iri_decodes_percent_encoded_ascii_alphanumeric) {
  auto uri{sourcemeta::core::URI::from_iri("https://example.com/%41%2D%39")};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "https://example.com/A-9");
}

TEST(iri_leaves_percent_encoded_continuation_byte) {
  // A continuation byte on its own is not the lead of any character, so it
  // cannot be decoded
  auto uri{sourcemeta::core::URI::from_iri("https://example.com/%80")};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "https://example.com/%80");
}

TEST(iri_path_setter_decodes_percent_encoded_ascii_unreserved) {
  auto uri{sourcemeta::core::URI::from_iri("https://example.com/")};
  uri.path("/%41");
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "https://example.com/A");
}

TEST(path_setter_decodes_percent_encoded_ascii_unreserved) {
  sourcemeta::core::URI uri{"https://example.com/"};
  uri.path("/%41");
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "https://example.com/A");
}

TEST(iri_leaves_a_lead_byte_whose_continuation_is_missing) {
  auto uri{sourcemeta::core::URI::from_iri("https://example.com/%C3")};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "https://example.com/%C3");
}

TEST(iri_leaves_a_lead_byte_followed_by_a_byte_that_is_no_continuation) {
  auto uri{sourcemeta::core::URI::from_iri("https://example.com/%C3%41")};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "https://example.com/%C3A");
}

TEST(iri_leaves_a_surrogate_written_as_three_bytes) {
  auto uri{sourcemeta::core::URI::from_iri("https://example.com/%ED%A0%80")};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "https://example.com/%ED%A0%80");
}

TEST(iri_leaves_an_overlong_encoding) {
  auto uri{sourcemeta::core::URI::from_iri("https://example.com/%E0%80%80")};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "https://example.com/%E0%80%80");
}

// RFC 3986 Section 3.2.3 reads the default port from the scheme, so a port
// with no scheme to compare it against is kept as it is
TEST(port_without_a_scheme_is_kept) {
  sourcemeta::core::URI uri{"//example.com:443/foo"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "//example.com:443/foo");
}

// A percent-encoded reserved character survives the normalisation that decodes
// the unreserved ones, so it reaches the character reading as a triplet that is
// no continuation byte
TEST(iri_leaves_a_lead_byte_followed_by_an_encoded_reserved_character) {
  auto uri{sourcemeta::core::URI::from_iri("https://example.com/%C3%3A")};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "https://example.com/%C3%3A");
}

// RFC 3986 Section 6.2.3 names "http://example.com/" the normal form for the
// scheme, so eliding a default port has to arrive at that same spelling
TEST(empty_path_with_an_authority_gains_a_root) {
  sourcemeta::core::URI uri{"https://www.example.com"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "https://www.example.com/");
}

TEST(default_port_and_empty_path_agree_on_one_spelling) {
  sourcemeta::core::URI with_port{"https://www.example.com:443"};
  with_port.canonicalize();
  sourcemeta::core::URI with_root{"https://www.example.com/"};
  with_root.canonicalize();
  EXPECT_EQ(with_port.recompose(), with_root.recompose());
}

// An authority that names no host has nothing to tell apart from anything
// else, so giving it a path would buy none of what that section is for, and
// resolving a network-path reference leans on it staying as it is
TEST(an_authority_naming_no_host_is_left_alone) {
  sourcemeta::core::URI uri{"file://"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "file://");
}

// Whether an empty path means a root is the scheme's to say, and a scheme
// that reads one as a name of its own would be answered for wrongly
TEST(empty_path_is_left_alone_for_a_scheme_that_defines_no_equivalence) {
  sourcemeta::core::URI uri{"amqp://broker"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "amqp://broker");
}

TEST(empty_path_gains_a_root_for_http) {
  sourcemeta::core::URI uri{"http://www.example.com"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://www.example.com/");
}

// RFC 3986 Section 6.2.2.3 has a normalizer remove dot segments, and a URI
// that carries a scheme has no later resolution for a leading block to matter
// to, so resolution and canonicalisation agree on one spelling for it
TEST(a_rootless_path_leading_with_a_parent_segment) {
  sourcemeta::core::URI uri{"urn:../entry"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "urn:entry");
}

TEST(a_relative_reference_keeps_its_leading_parent_segment) {
  sourcemeta::core::URI uri{"../entry"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "../entry");
}

TEST(canonicalising_agrees_with_resolving_for_an_absolute_uri) {
  sourcemeta::core::URI canonicalised{"urn:../entry"};
  canonicalised.canonicalize();
  sourcemeta::core::URI resolved{"urn:../entry"};
  resolved.resolve_from(sourcemeta::core::URI{"urn:example:base"});
  EXPECT_EQ(canonicalised.recompose(), resolved.recompose());
}

// RFC 3986 Section 6.2.3 ties a default port to the scheme that names it, so
// the port of the sibling scheme is content rather than a default
TEST(http_keeps_the_default_port_of_https) {
  sourcemeta::core::URI uri{"http://example.com:443/foo"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://example.com:443/foo");
}

TEST(https_keeps_the_default_port_of_http) {
  sourcemeta::core::URI uri{"https://example.com:80/foo"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "https://example.com:80/foo");
}

// Neither of these is the default port of ftp, so both are content under it
TEST(another_scheme_keeps_a_port_that_is_a_default_elsewhere) {
  sourcemeta::core::URI uri{"ftp://example.com:443/foo"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "ftp://example.com:443/foo");
}

TEST(static_try_from_string) {
  const std::string uri{"hTtP://exAmpLe.com:80/TEST"};
  const auto result{sourcemeta::core::URI::try_canonicalize(uri)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), "http://example.com/TEST");
}

TEST(static_try_refuses_an_input_that_is_no_uri) {
  const auto result{sourcemeta::core::URI::try_canonicalize("not a uri")};
  EXPECT_FALSE(result.has_value());
}

TEST(static_try_refuses_non_ascii) {
  // The static entry point parses as a plain URI, so IRI input is rejected
  const auto result{sourcemeta::core::URI::try_canonicalize(
      "https://example.com/caf\xC3\xA9")};
  EXPECT_FALSE(result.has_value());
}

TEST(static_try_keeps_a_relative_reference) {
  const auto result{sourcemeta::core::URI::try_canonicalize("../entry")};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), "../entry");
}

// RFC 9110 Section 4.3.1 normalizes "the port to remove any leading zeros"
TEST(port_leading_zeros_are_removed) {
  sourcemeta::core::URI uri{"http://example.com:08080/path"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://example.com:8080/path");
}

TEST(port_of_zeros_keeps_one) {
  sourcemeta::core::URI uri{"http://example.com:000/path"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://example.com:0/path");
}

// A default port written with leading zeros is still the default port
TEST(default_port_with_leading_zeros_is_removed) {
  sourcemeta::core::URI uri{"http://example.com:0080/path"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "http://example.com/path");
}

TEST(https_default_port_with_leading_zeros_is_removed) {
  sourcemeta::core::URI uri{"https://example.com:00443/path"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "https://example.com/path");
}

// RFC 3986 Section 6.2.3 leaves any further port rule to the scheme, and
// Section 6.1 has comparison "strictly avoiding false positives", so a scheme
// with no such rule keeps its leading zeros
TEST(port_leading_zeros_are_kept_for_other_schemes) {
  sourcemeta::core::URI uri{"foo://example.com:0080/path"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(), "foo://example.com:0080/path");
}

// RFC 3986 Section 3.2.3: "port = *DIGIT" sets no bound on the number of digits
TEST(port_beyond_sixty_four_bits_is_kept) {
  sourcemeta::core::URI uri{
      "http://example.com:0999999999999999999999999999999/path"};
  uri.canonicalize();
  EXPECT_EQ(uri.recompose(),
            "http://example.com:999999999999999999999999999999/path");
}
