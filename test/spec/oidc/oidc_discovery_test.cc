#include <sourcemeta/core/json.h>
#include <sourcemeta/core/oidc.h>
#include <sourcemeta/core/test.h>

TEST(discovery_url_appends_the_well_known_suffix) {
  const auto url{sourcemeta::core::oidc_discovery_url("https://example.com")};
  EXPECT_TRUE(url.has_value());
  EXPECT_EQ(url.value(),
            "https://example.com/.well-known/openid-configuration");
}

TEST(discovery_url_retains_the_issuer_path) {
  const auto url{
      sourcemeta::core::oidc_discovery_url("https://example.com/tenant1")};
  EXPECT_TRUE(url.has_value());
  EXPECT_EQ(url.value(),
            "https://example.com/tenant1/.well-known/openid-configuration");
}

TEST(discovery_url_removes_a_trailing_slash) {
  const auto url{sourcemeta::core::oidc_discovery_url("https://example.com/")};
  EXPECT_TRUE(url.has_value());
  EXPECT_EQ(url.value(),
            "https://example.com/.well-known/openid-configuration");
}

TEST(discovery_url_rejects_a_non_https_issuer) {
  EXPECT_FALSE(
      sourcemeta::core::oidc_discovery_url("http://example.com").has_value());
}

TEST(discovery_url_rejects_an_issuer_with_a_fragment) {
  EXPECT_FALSE(sourcemeta::core::oidc_discovery_url("https://example.com#frag")
                   .has_value());
}

TEST(discovery_url_rejects_an_issuer_with_a_query) {
  EXPECT_FALSE(sourcemeta::core::oidc_discovery_url("https://example.com?a=b")
                   .has_value());
}

TEST(webfinger_request_normalizes_an_acct_identifier) {
  const auto request{
      sourcemeta::core::oidc_webfinger_request("acct:joe@example.com")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource, "acct:joe@example.com");
  EXPECT_EQ(request.value().url,
            "https://example.com/.well-known/"
            "webfinger?resource=acct%3Ajoe%40example.com&rel=http%3A%2F%2F"
            "openid.net%2Fspecs%2Fconnect%2F1.0%2Fissuer");
}

TEST(webfinger_request_normalizes_a_bare_user_and_host) {
  const auto request{
      sourcemeta::core::oidc_webfinger_request("joe@example.com")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource, "acct:joe@example.com");
  EXPECT_TRUE(request.value().url.starts_with(
      "https://example.com/.well-known/webfinger?"));
}

TEST(webfinger_request_normalizes_a_url_identifier) {
  const auto request{
      sourcemeta::core::oidc_webfinger_request("https://example.com/joe")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource, "https://example.com/joe");
  EXPECT_TRUE(request.value().url.starts_with(
      "https://example.com/.well-known/webfinger?"));
}

TEST(webfinger_request_normalizes_a_bare_host) {
  const auto request{sourcemeta::core::oidc_webfinger_request("example.com")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource, "https://example.com");
}

TEST(webfinger_request_keeps_an_acct_scheme_with_a_digit_userinfo) {
  const auto request{
      sourcemeta::core::oidc_webfinger_request("acct:123@example.com")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource, "acct:123@example.com");
  EXPECT_EQ(request.value().url,
            "https://example.com/.well-known/"
            "webfinger?resource=acct%3A123%40example.com&rel="
            "http%3A%2F%2Fopenid.net%2Fspecs%2Fconnect%2F1.0%2Fissuer");
}

TEST(webfinger_request_recognizes_an_uppercase_acct_scheme) {
  const auto request{
      sourcemeta::core::oidc_webfinger_request("ACCT:joe@example.com")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource, "ACCT:joe@example.com");
  EXPECT_EQ(request.value().url,
            "https://example.com/.well-known/"
            "webfinger?resource=ACCT%3Ajoe%40example.com&rel="
            "http%3A%2F%2Fopenid.net%2Fspecs%2Fconnect%2F1.0%2Fissuer");
}

TEST(webfinger_request_rejects_a_non_https_url_identifier) {
  EXPECT_FALSE(
      sourcemeta::core::oidc_webfinger_request("http://example.com/joe")
          .has_value());
}

TEST(webfinger_request_brackets_an_ipv6_host) {
  const auto request{
      sourcemeta::core::oidc_webfinger_request("https://[::1]/joe")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource, "https://[::1]/joe");
  EXPECT_EQ(request.value().url,
            "https://[::1]/.well-known/"
            "webfinger?resource=https%3A%2F%2F%5B%3A%3A1%5D%2Fjoe&rel=http%3A%"
            "2F%2Fopenid.net%2Fspecs%2Fconnect%2F1.0%2Fissuer");
}

TEST(webfinger_request_preserves_a_non_default_port) {
  const auto request{
      sourcemeta::core::oidc_webfinger_request("https://example.com:8443/joe")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource, "https://example.com:8443/joe");
  EXPECT_TRUE(request.value().url.starts_with(
      "https://example.com:8443/.well-known/webfinger?"));
}

TEST(webfinger_request_preserves_a_port_with_an_ipv6_host) {
  const auto request{
      sourcemeta::core::oidc_webfinger_request("https://[::1]:8443/joe")};
  EXPECT_TRUE(request.has_value());
  EXPECT_TRUE(request.value().url.starts_with(
      "https://[::1]:8443/.well-known/webfinger?"));
}

TEST(webfinger_request_accepts_an_uppercase_https_scheme) {
  const auto request{
      sourcemeta::core::oidc_webfinger_request("HTTPS://example.com/joe")};
  EXPECT_TRUE(request.has_value());
  EXPECT_TRUE(request.value().url.starts_with(
      "https://example.com/.well-known/webfinger?"));
}

TEST(webfinger_request_uses_https_for_a_user_and_host_with_a_port) {
  const auto request{
      sourcemeta::core::oidc_webfinger_request("joe@example.com:8080")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource, "https://joe@example.com:8080");
  EXPECT_EQ(request.value().url,
            "https://example.com:8080/.well-known/"
            "webfinger?resource=https%3A%2F%2Fjoe%40example.com%3A8080&rel="
            "http%3A%2F%2Fopenid.net%2Fspecs%2Fconnect%2F1.0%2Fissuer");
}

// A colon that opens a run of digits names a port rather than a scheme, so a
// bare host carrying one is still read as a host and given the https scheme
TEST(webfinger_request_uses_https_for_a_bare_host_with_a_port) {
  const auto request{
      sourcemeta::core::oidc_webfinger_request("example.com:8080")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource, "https://example.com:8080");
  EXPECT_EQ(request.value().url,
            "https://example.com:8080/.well-known/"
            "webfinger?resource=https%3A%2F%2Fexample.com%3A8080&rel="
            "http%3A%2F%2Fopenid.net%2Fspecs%2Fconnect%2F1.0%2Fissuer");
}

TEST(webfinger_request_uses_https_for_a_user_and_host_with_a_path) {
  const auto request{
      sourcemeta::core::oidc_webfinger_request("joe@example.com/path")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource, "https://joe@example.com/path");
  EXPECT_EQ(request.value().url,
            "https://example.com/.well-known/"
            "webfinger?resource=https%3A%2F%2Fjoe%40example.com%2Fpath&rel="
            "http%3A%2F%2Fopenid.net%2Fspecs%2Fconnect%2F1.0%2Fissuer");
}

TEST(webfinger_request_strips_a_fragment_from_a_url_identifier) {
  const auto request{
      sourcemeta::core::oidc_webfinger_request("https://example.com/joe#top")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource, "https://example.com/joe");
  EXPECT_EQ(request.value().url,
            "https://example.com/.well-known/"
            "webfinger?resource=https%3A%2F%2Fexample.com%2Fjoe&rel="
            "http%3A%2F%2Fopenid.net%2Fspecs%2Fconnect%2F1.0%2Fissuer");
}

TEST(webfinger_request_normalizes_a_bare_host_and_path) {
  const auto request{
      sourcemeta::core::oidc_webfinger_request("example.com/joe")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource, "https://example.com/joe");
  EXPECT_EQ(request.value().url,
            "https://example.com/.well-known/"
            "webfinger?resource=https%3A%2F%2Fexample.com%2Fjoe&rel="
            "http%3A%2F%2Fopenid.net%2Fspecs%2Fconnect%2F1.0%2Fissuer");
}

TEST(webfinger_issuer_extracts_the_href) {
  const auto descriptor{sourcemeta::core::parse_json(R"JSON({
    "subject": "acct:joe@example.com",
    "links": [
      {
        "rel": "http://openid.net/specs/connect/1.0/issuer",
        "href": "https://example.com"
      }
    ]
  })JSON")};
  const auto issuer{sourcemeta::core::oidc_webfinger_issuer(descriptor)};
  EXPECT_TRUE(issuer.has_value());
  EXPECT_EQ(issuer.value(), "https://example.com");
}

TEST(webfinger_issuer_accepts_an_uppercase_https_href) {
  const auto descriptor{sourcemeta::core::parse_json(R"JSON({
    "subject": "acct:joe@example.com",
    "links": [
      {
        "rel": "http://openid.net/specs/connect/1.0/issuer",
        "href": "HTTPS://example.com"
      }
    ]
  })JSON")};
  const auto issuer{sourcemeta::core::oidc_webfinger_issuer(descriptor)};
  EXPECT_TRUE(issuer.has_value());
  EXPECT_EQ(issuer.value(), "HTTPS://example.com");
}

TEST(webfinger_issuer_ignores_other_relations) {
  const auto descriptor{sourcemeta::core::parse_json(R"JSON({
    "links": [
      {
        "rel": "http://webfinger.net/rel/avatar",
        "href": "https://example.com/pic"
      }
    ]
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_issuer(descriptor).has_value());
}

TEST(webfinger_issuer_rejects_a_missing_links) {
  const auto descriptor{sourcemeta::core::parse_json(R"JSON({
    "subject": "acct:joe@example.com"
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_issuer(descriptor).has_value());
}

TEST(webfinger_issuer_rejects_a_non_https_href) {
  const auto descriptor{sourcemeta::core::parse_json(R"JSON({
    "links": [
      {
        "rel": "http://openid.net/specs/connect/1.0/issuer",
        "href": "http://example.com"
      }
    ]
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_issuer(descriptor).has_value());
}

TEST(webfinger_issuer_rejects_an_href_with_a_fragment) {
  const auto descriptor{sourcemeta::core::parse_json(R"JSON({
    "links": [
      {
        "rel": "http://openid.net/specs/connect/1.0/issuer",
        "href": "https://example.com#frag"
      }
    ]
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_issuer(descriptor).has_value());
}

TEST(webfinger_issuer_skips_an_invalid_matching_link) {
  const auto descriptor{sourcemeta::core::parse_json(R"JSON({
    "links": [
      {
        "rel": "http://openid.net/specs/connect/1.0/issuer",
        "href": "http://example.com"
      },
      {
        "rel": "http://openid.net/specs/connect/1.0/issuer",
        "href": "https://example.com"
      }
    ]
  })JSON")};
  const auto issuer{sourcemeta::core::oidc_webfinger_issuer(descriptor)};
  EXPECT_TRUE(issuer.has_value());
  EXPECT_EQ(issuer.value(), "https://example.com");
}

// A response is not held to having been written by anything in particular, so
// an address that cannot be read as a URI at all is passed over the same way as
// one that reads as the wrong kind, and the search goes on
TEST(webfinger_issuer_skips_a_matching_link_whose_href_is_unparseable) {
  const auto descriptor{sourcemeta::core::parse_json(R"JSON({
    "links": [
      {
        "rel": "http://openid.net/specs/connect/1.0/issuer",
        "href": "http://[vA.123456"
      },
      {
        "rel": "http://openid.net/specs/connect/1.0/issuer",
        "href": "https://example.com"
      }
    ]
  })JSON")};
  const auto issuer{sourcemeta::core::oidc_webfinger_issuer(descriptor)};
  EXPECT_TRUE(issuer.has_value());
  EXPECT_EQ(issuer.value(), "https://example.com");
}

TEST(webfinger_request_rejects_empty_scheme_candidate) {
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_request(":8080").has_value());
}

TEST(webfinger_request_rejects_scheme_first_char_non_alpha) {
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_request("1:foo").has_value());
}

TEST(webfinger_request_rejects_invalid_scheme_character) {
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_request("a b:x").has_value());
}

TEST(webfinger_request_rejects_acct_without_at) {
  EXPECT_FALSE(
      sourcemeta::core::oidc_webfinger_request("acct:foo").has_value());
}

TEST(webfinger_request_rejects_acct_with_empty_host) {
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_request("foo@").has_value());
}

TEST(webfinger_issuer_rejects_non_object) {
  EXPECT_FALSE(
      sourcemeta::core::oidc_webfinger_issuer(sourcemeta::core::JSON{"string"})
          .has_value());
}

TEST(webfinger_issuer_rejects_non_array_links) {
  const auto descriptor{
      sourcemeta::core::parse_json(R"JSON({ "links": "x" })JSON")};
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_issuer(descriptor).has_value());
}

TEST(webfinger_issuer_rejects_non_object_link) {
  const auto descriptor{
      sourcemeta::core::parse_json(R"JSON({ "links": [ 123 ] })JSON")};
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_issuer(descriptor).has_value());
}

TEST(webfinger_issuer_skips_link_without_rel) {
  const auto descriptor{sourcemeta::core::parse_json(R"JSON({
    "links": [ { "href": "https://issuer.example.com" } ]
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_issuer(descriptor).has_value());
}

TEST(webfinger_issuer_skips_link_with_non_string_rel) {
  const auto descriptor{sourcemeta::core::parse_json(R"JSON({
    "links": [ { "rel": 123, "href": "https://issuer.example.com" } ]
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_issuer(descriptor).has_value());
}

TEST(webfinger_issuer_skips_link_with_other_rel) {
  const auto descriptor{sourcemeta::core::parse_json(R"JSON({
    "links": [ { "rel": "other", "href": "https://issuer.example.com" } ]
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_issuer(descriptor).has_value());
}

TEST(webfinger_issuer_rejects_matching_rel_with_non_string_href) {
  const auto descriptor{sourcemeta::core::parse_json(R"JSON({
    "links": [
      {
        "rel": "http://openid.net/specs/connect/1.0/issuer",
        "href": 123
      }
    ]
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_issuer(descriptor).has_value());
}

// RFC 3986 Section 3.1 admits a plus sign after the first letter of a scheme,
// so an identifier spelling one carries a scheme and is kept as it stands
// rather than being read as a host and given the https scheme, which leaves it
// naming a scheme no discovery is fetched over
TEST(webfinger_request_rejects_a_scheme_carrying_a_plus) {
  EXPECT_FALSE(
      sourcemeta::core::oidc_webfinger_request("foo+bar:joe@example.com")
          .has_value());
}

// RFC 3986 Section 3.1 admits a hyphen there on the same terms
TEST(webfinger_request_rejects_a_scheme_carrying_a_hyphen) {
  EXPECT_FALSE(
      sourcemeta::core::oidc_webfinger_request("foo-bar:joe@example.com")
          .has_value());
}

// OpenID Connect Discovery 1.0 Section 2.1: a URL identifier "MUST contain a
// host component", which an identifier carrying no authority at all does not,
// so there is no WebFinger host to ask
TEST(webfinger_request_rejects_an_https_identifier_without_an_authority) {
  EXPECT_FALSE(
      sourcemeta::core::oidc_webfinger_request("https:/joe").has_value());
}

// OpenID Connect Discovery 1.0 Section 2: an issuer identifier is an https URL
// with a host, so a matching link whose href carries no authority at all is
// passed over and the search goes on
TEST(webfinger_issuer_skips_a_matching_link_whose_href_has_no_authority) {
  const auto descriptor{sourcemeta::core::parse_json(R"JSON({
    "links": [
      {
        "rel": "http://openid.net/specs/connect/1.0/issuer",
        "href": "https:/example.com"
      },
      {
        "rel": "http://openid.net/specs/connect/1.0/issuer",
        "href": "https://example.com"
      }
    ]
  })JSON")};
  const auto issuer{sourcemeta::core::oidc_webfinger_issuer(descriptor)};
  EXPECT_TRUE(issuer.has_value());
  EXPECT_EQ(issuer.value(), "https://example.com");
}

// An authority that names no host is not one either
TEST(webfinger_issuer_skips_a_matching_link_whose_href_has_an_empty_host) {
  const auto descriptor{sourcemeta::core::parse_json(R"JSON({
    "links": [
      {
        "rel": "http://openid.net/specs/connect/1.0/issuer",
        "href": "https://"
      },
      {
        "rel": "http://openid.net/specs/connect/1.0/issuer",
        "href": "https://example.com"
      }
    ]
  })JSON")};
  const auto issuer{sourcemeta::core::oidc_webfinger_issuer(descriptor)};
  EXPECT_TRUE(issuer.has_value());
  EXPECT_EQ(issuer.value(), "https://example.com");
}

// OpenID Connect Discovery 1.0 Section 2 has an issuer identifier carry no
// query component, so a matching link whose href does is passed over
TEST(webfinger_issuer_skips_a_matching_link_whose_href_carries_a_query) {
  const auto descriptor{sourcemeta::core::parse_json(R"JSON({
    "links": [
      {
        "rel": "http://openid.net/specs/connect/1.0/issuer",
        "href": "https://example.com?tenant=1"
      },
      {
        "rel": "http://openid.net/specs/connect/1.0/issuer",
        "href": "https://example.com"
      }
    ]
  })JSON")};
  const auto issuer{sourcemeta::core::oidc_webfinger_issuer(descriptor)};
  EXPECT_TRUE(issuer.has_value());
  EXPECT_EQ(issuer.value(), "https://example.com");
}

// OpenID Connect Discovery 1.0 Section 2 has the issuer carried by the href of
// the matching link, so a link that names the relation and carries no href is
// passed over rather than read as naming one
TEST(webfinger_issuer_skips_a_matching_link_without_an_href) {
  const auto descriptor{sourcemeta::core::parse_json(R"JSON({
    "links": [
      {
        "rel": "http://openid.net/specs/connect/1.0/issuer"
      },
      {
        "rel": "http://openid.net/specs/connect/1.0/issuer",
        "href": "https://example.com"
      }
    ]
  })JSON")};
  const auto issuer{sourcemeta::core::oidc_webfinger_issuer(descriptor)};
  EXPECT_TRUE(issuer.has_value());
  EXPECT_EQ(issuer.value(), "https://example.com");
}

// A matching link that is passed over leaves nothing to return when no valid
// link follows it
TEST(
    webfinger_issuer_rejects_a_lone_matching_link_whose_href_has_no_authority) {
  const auto descriptor{sourcemeta::core::parse_json(R"JSON({
    "links": [
      {
        "rel": "http://openid.net/specs/connect/1.0/issuer",
        "href": "https:/example.com"
      }
    ]
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_issuer(descriptor).has_value());
}

// The same holds for an href whose authority names no host
TEST(
    webfinger_issuer_rejects_a_lone_matching_link_whose_href_has_an_empty_host) {
  const auto descriptor{sourcemeta::core::parse_json(R"JSON({
    "links": [
      {
        "rel": "http://openid.net/specs/connect/1.0/issuer",
        "href": "https://"
      }
    ]
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_issuer(descriptor).has_value());
}

// The same holds for an href that carries a query
TEST(webfinger_issuer_rejects_a_lone_matching_link_whose_href_carries_a_query) {
  const auto descriptor{sourcemeta::core::parse_json(R"JSON({
    "links": [
      {
        "rel": "http://openid.net/specs/connect/1.0/issuer",
        "href": "https://example.com?tenant=1"
      }
    ]
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_issuer(descriptor).has_value());
}

// The same holds for a matching link that carries no href
TEST(webfinger_issuer_rejects_a_lone_matching_link_without_an_href) {
  const auto descriptor{sourcemeta::core::parse_json(R"JSON({
    "links": [
      {
        "rel": "http://openid.net/specs/connect/1.0/issuer"
      }
    ]
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_issuer(descriptor).has_value());
}

// OpenID Connect Discovery 1.0 Section 2.1.2 reads a scheme-less identifier as
// "[userinfo "@"] host [":" port]", and RFC 3986 Section 3.2.1 lets the
// userinfo carry a colon, so a colon before the "@" begins no port and the
// acct scheme is assumed. RFC 7565 Section 7 admits no colon in the userpart,
// and RFC 3986 Section 3.2.1 lets an application reject the deprecated
// "user:password" form, so no request is produced
TEST(webfinger_request_rejects_a_user_and_host_with_a_colon_in_the_userinfo) {
  EXPECT_FALSE(
      sourcemeta::core::oidc_webfinger_request("jane_doe:secret@example.com")
          .has_value());
}

// Digits after a colon in the userinfo are part of the userinfo rather than a
// port, which only a colon after the "@" begins, so the same holds
TEST(
    webfinger_request_rejects_a_user_and_host_with_digits_after_the_userinfo_colon) {
  EXPECT_FALSE(
      sourcemeta::core::oidc_webfinger_request("jane_doe:8080@example.com")
          .has_value());
}

// RFC 3986 Section 3.2.1 lets the userinfo end in a colon, which RFC 7565
// Section 7 still does not admit in the userpart
TEST(
    webfinger_request_rejects_a_user_and_host_with_an_empty_userinfo_password) {
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_request("jane_doe:@example.com")
                   .has_value());
}

// The same holds for any number of colons in the userinfo
TEST(webfinger_request_rejects_a_user_and_host_with_several_userinfo_colons) {
  EXPECT_FALSE(
      sourcemeta::core::oidc_webfinger_request("jane_doe:a:b@example.com")
          .has_value());
}

// The userinfo may open with its colon, which still leaves no port after the
// host, so the acct scheme is assumed, and RFC 7565 Section 7 admits neither
// the colon nor an empty account name
TEST(webfinger_request_rejects_a_userinfo_with_an_empty_user_and_a_password) {
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_request(":secret@example.com")
                   .has_value());
}

// OpenID Connect Discovery 1.0 Section 2.1.1: "User input Identifiers starting
// with the XRI global context symbols ('=','@', and '!') are RESERVED"
TEST(webfinger_request_rejects_an_identifier_starting_with_an_at_sign) {
  EXPECT_FALSE(
      sourcemeta::core::oidc_webfinger_request("@example.com").has_value());
}

// OpenID Connect Discovery 1.0 Section 2.1.2 assumes acct only when the port,
// path, query, and fragment are all absent, so a userinfo with a colon beside
// any of them takes the https scheme, and the port stays in the authority
TEST(webfinger_request_uses_https_for_a_colon_userinfo_with_a_port) {
  const auto request{sourcemeta::core::oidc_webfinger_request(
      "jane_doe:secret@example.com:8080")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource,
            "https://jane_doe:secret@example.com:8080");
  EXPECT_EQ(request.value().url,
            "https://example.com:8080/.well-known/"
            "webfinger?resource=https%3A%2F%2Fjane_doe%3Asecret%40example.com%"
            "3A8080&rel="
            "http%3A%2F%2Fopenid.net%2Fspecs%2Fconnect%2F1.0%2Fissuer");
}

// The same holds beside a path
TEST(webfinger_request_uses_https_for_a_colon_userinfo_with_a_path) {
  const auto request{sourcemeta::core::oidc_webfinger_request(
      "jane_doe:secret@example.com/path")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource,
            "https://jane_doe:secret@example.com/path");
  EXPECT_EQ(request.value().url,
            "https://example.com/.well-known/"
            "webfinger?resource=https%3A%2F%2Fjane_doe%3Asecret%40example.com%"
            "2Fpath&rel="
            "http%3A%2F%2Fopenid.net%2Fspecs%2Fconnect%2F1.0%2Fissuer");
}

// The same holds beside a query
TEST(webfinger_request_uses_https_for_a_colon_userinfo_with_a_query) {
  const auto request{sourcemeta::core::oidc_webfinger_request(
      "jane_doe:secret@example.com?query")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource,
            "https://jane_doe:secret@example.com?query");
  EXPECT_EQ(request.value().url,
            "https://example.com/.well-known/"
            "webfinger?resource=https%3A%2F%2Fjane_doe%3Asecret%40example.com%"
            "3Fquery&rel="
            "http%3A%2F%2Fopenid.net%2Fspecs%2Fconnect%2F1.0%2Fissuer");
}

// The same holds beside a fragment, which is stripped only after the scheme is
// chosen
TEST(webfinger_request_uses_https_for_a_colon_userinfo_with_a_fragment) {
  const auto request{sourcemeta::core::oidc_webfinger_request(
      "jane_doe:secret@example.com#fragment")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource, "https://jane_doe:secret@example.com");
  EXPECT_EQ(
      request.value().url,
      "https://example.com/.well-known/"
      "webfinger?resource=https%3A%2F%2Fjane_doe%3Asecret%40example.com&rel="
      "http%3A%2F%2Fopenid.net%2Fspecs%2Fconnect%2F1.0%2Fissuer");
}

// OpenID Connect Discovery 1.0 Section 2.2.4 lets an End-User input an e-mail
// address as the userinfo of an account at another host, and Section 2.1.2 has
// an "@" in the userinfo percent-encoded, so only the last "@" stays raw
TEST(webfinger_request_percent_encodes_an_at_sign_in_the_userinfo) {
  const auto request{
      sourcemeta::core::oidc_webfinger_request("joe@example.com@example.org")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource, "acct:joe%40example.com@example.org");
  EXPECT_EQ(request.value().url,
            "https://example.org/.well-known/"
            "webfinger?resource=acct%3Ajoe%2540example.com%40example.org&rel="
            "http%3A%2F%2Fopenid.net%2Fspecs%2Fconnect%2F1.0%2Fissuer");
}

// An at-sign in the userinfo is percent-encoded, but a colon beside it still
// leaves the userpart outside RFC 7565 Section 7
TEST(webfinger_request_rejects_an_at_sign_beside_a_userinfo_colon) {
  EXPECT_FALSE(
      sourcemeta::core::oidc_webfinger_request("joe@work:x@example.com")
          .has_value());
}

// Every "@" before the last one is part of the userinfo, so each is encoded
TEST(webfinger_request_percent_encodes_every_at_sign_in_the_userinfo) {
  const auto request{
      sourcemeta::core::oidc_webfinger_request("joe@a@b@example.org")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource, "acct:joe%40a%40b@example.org");
  EXPECT_EQ(request.value().url,
            "https://example.org/.well-known/"
            "webfinger?resource=acct%3Ajoe%2540a%2540b%40example.org&rel="
            "http%3A%2F%2Fopenid.net%2Fspecs%2Fconnect%2F1.0%2Fissuer");
}

// OpenID Connect Discovery 1.0 Section 2.1.2 performs no input normalization
// on an identifier that already carries a scheme, and RFC 7565 Section 4 has an
// at-sign in the account name percent-encoded, so an explicit acct resource
// with a raw one is not an acct URI and yields no request
TEST(
    webfinger_request_rejects_the_raw_at_signs_of_an_explicit_acct_identifier) {
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_request(
                   "acct:joe@example.com@example.org")
                   .has_value());
}

// OpenID Connect Discovery 1.0 Section 2.1 strips a fragment from an acct
// resource as from any other
TEST(webfinger_request_strips_a_fragment_from_an_acct_identifier) {
  const auto request{
      sourcemeta::core::oidc_webfinger_request("acct:joe@example.com#section")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource, "acct:joe@example.com");
  EXPECT_EQ(request.value().url,
            "https://example.com/.well-known/"
            "webfinger?resource=acct%3Ajoe%40example.com&rel="
            "http%3A%2F%2Fopenid.net%2Fspecs%2Fconnect%2F1.0%2Fissuer");
}

// The resource is checked once its fragment is stripped, so text that would
// not be valid in a fragment does not refuse an identifier that is otherwise
// one
TEST(webfinger_request_strips_a_fragment_before_checking_the_resource) {
  const auto request{
      sourcemeta::core::oidc_webfinger_request("acct:joe@example.com#to p")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource, "acct:joe@example.com");
  EXPECT_EQ(request.value().url,
            "https://example.com/.well-known/"
            "webfinger?resource=acct%3Ajoe%40example.com&rel="
            "http%3A%2F%2Fopenid.net%2Fspecs%2Fconnect%2F1.0%2Fissuer");
}

// An "@" the End-User already percent-encoded is kept as given rather than
// encoded a second time
TEST(webfinger_request_keeps_an_encoded_at_sign_in_the_userinfo) {
  const auto request{sourcemeta::core::oidc_webfinger_request(
      "joe%40example.com@example.org")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource, "acct:joe%40example.com@example.org");
  EXPECT_EQ(request.value().url,
            "https://example.org/.well-known/"
            "webfinger?resource=acct%3Ajoe%2540example.com%40example.org&rel="
            "http%3A%2F%2Fopenid.net%2Fspecs%2Fconnect%2F1.0%2Fissuer");
}

// RFC 7565 Section 7 defines no authority form, so an acct resource that
// opens with two slashes is not an acct URI
TEST(webfinger_request_rejects_an_acct_resource_with_an_authority) {
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_request(
                   "acct://authority.example:4294967296/user@example.com")
                   .has_value());
}

// The same holds for one that carries a port after its host
TEST(webfinger_request_rejects_an_acct_resource_with_an_authority_and_a_port) {
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_request(
                   "acct://joe@example.com:4294967296")
                   .has_value());
}

// RFC 7565 Section 4 makes the host a DNS domain name, which carries no
// colon, so the suffix is not turned into a WebFinger port
TEST(webfinger_request_rejects_an_acct_resource_with_a_non_numeric_suffix) {
  EXPECT_FALSE(
      sourcemeta::core::oidc_webfinger_request("acct:joe@example.com:abc")
          .has_value());
}

// RFC 3986 Section 2.1 writes a percent-encoded octet as "%" followed by two
// hexadecimal digits, so an acct resource with a shorter escape is not a URI
TEST(webfinger_request_rejects_an_acct_resource_with_a_truncated_escape) {
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_request("joe%2@example.com")
                   .has_value());
  EXPECT_FALSE(
      sourcemeta::core::oidc_webfinger_request("acct:joe%2@example.com")
          .has_value());
}

// The same holds for an escape whose digits are not hexadecimal
TEST(webfinger_request_rejects_an_acct_resource_with_a_non_hexadecimal_escape) {
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_request("joe%zz@example.com")
                   .has_value());
  EXPECT_FALSE(
      sourcemeta::core::oidc_webfinger_request("acct:joe%zz@example.com")
          .has_value());
}

// RFC 3986 Section 2 admits only ASCII characters in a URI, so an acct resource
// with a raw non-ASCII character is not one
TEST(
    webfinger_request_rejects_an_acct_resource_with_a_raw_non_ascii_character) {
  EXPECT_FALSE(
      sourcemeta::core::oidc_webfinger_request("caf\xC3\xA9@example.com")
          .has_value());
  EXPECT_FALSE(
      sourcemeta::core::oidc_webfinger_request("acct:caf\xC3\xA9@example.com")
          .has_value());
}

// RFC 7565 Section 6 has the userpart conform to the PRECIS IdentifierClass,
// which disallows spaces (RFC 7564 Section 4.2.3), so an escape that decodes
// to one yields no request
TEST(webfinger_request_rejects_a_percent_encoded_space_in_a_user_and_host) {
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_request("joe%20doe@example.com")
                   .has_value());
}

// The same holds for an identifier that spells the acct scheme itself
TEST(webfinger_request_rejects_a_percent_encoded_space_in_an_acct_identifier) {
  EXPECT_FALSE(
      sourcemeta::core::oidc_webfinger_request("acct:joe%20doe@example.com")
          .has_value());
}

// An "@" after the first "/" sits in the path rather than ending a userinfo,
// and a path rules out the acct scheme
TEST(webfinger_request_uses_https_for_a_bare_host_with_an_at_sign_in_the_path) {
  const auto request{
      sourcemeta::core::oidc_webfinger_request("example.com/a@b")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource, "https://example.com/a@b");
  EXPECT_EQ(request.value().url,
            "https://example.com/.well-known/"
            "webfinger?resource=https%3A%2F%2Fexample.com%2Fa%40b&rel="
            "http%3A%2F%2Fopenid.net%2Fspecs%2Fconnect%2F1.0%2Fissuer");
}

// RFC 7033 Section 4.1 has the resource parameter "contain the query target
// (URI)", and RFC 3986 Section 2 admits no space in a URI, so an identifier
// normalized to acct that is not a URI yields no request
TEST(webfinger_request_rejects_a_user_and_host_with_a_colon_that_is_not_a_uri) {
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_request(
                   "jane_doe:invalid password@example.com")
                   .has_value());
}

// The same holds for a bare user and host with no colon in its userinfo
TEST(webfinger_request_rejects_a_bare_user_and_host_that_is_not_a_uri) {
  EXPECT_FALSE(sourcemeta::core::oidc_webfinger_request("joe doe@example.com")
                   .has_value());
}

// The colons of an IPv6 host sit inside its brackets and begin no port, so the
// identifier takes the acct scheme, and RFC 7565 Section 6 restricts the host
// to RFC 5892 code points, which disallow the colon and the brackets
TEST(webfinger_request_rejects_an_account_with_an_ipv6_host) {
  EXPECT_FALSE(
      sourcemeta::core::oidc_webfinger_request("joe@[::1]").has_value());
}

// A colon past the brackets of an IPv6 host begins a port, so the identifier
// keeps the https scheme
TEST(webfinger_request_uses_https_for_a_user_and_an_ipv6_host_with_a_port) {
  const auto request{
      sourcemeta::core::oidc_webfinger_request("joe@[::1]:8443")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource, "https://joe@[::1]:8443");
  EXPECT_EQ(request.value().url,
            "https://[::1]:8443/.well-known/"
            "webfinger?resource=https%3A%2F%2Fjoe%40%5B%3A%3A1%5D%3A8443&rel="
            "http%3A%2F%2Fopenid.net%2Fspecs%2Fconnect%2F1.0%2Fissuer");
}

// RFC 3986 Section 5.2.1 never leaves the path undefined, so the absent path
// of OpenID Connect Discovery 1.0 Section 2.1.2 can only mean an empty one.
// Read the same way, an empty port is absent, so the acct scheme is assumed,
// and a host ending in a colon is not a DNS domain name (RFC 7565 Section 4)
TEST(webfinger_request_rejects_a_user_and_host_with_an_empty_port) {
  EXPECT_FALSE(
      sourcemeta::core::oidc_webfinger_request("joe@example.com:").has_value());
}

// And for an identifier that spells the acct scheme itself
TEST(webfinger_request_rejects_an_acct_identifier_that_is_not_a_uri) {
  EXPECT_FALSE(
      sourcemeta::core::oidc_webfinger_request("acct:joe doe@example.com")
          .has_value());
}

// OpenID Connect Discovery 1.0 Section 2.1.1: "User input Identifiers starting
// with the XRI global context symbols ('=','@', and '!') are RESERVED"
TEST(webfinger_request_rejects_an_identifier_starting_with_an_equals_sign) {
  EXPECT_FALSE(
      sourcemeta::core::oidc_webfinger_request("=example.com").has_value());
}

TEST(webfinger_request_rejects_an_identifier_starting_with_an_exclamation) {
  EXPECT_FALSE(
      sourcemeta::core::oidc_webfinger_request("!example.com").has_value());
}

// An empty query is absent under the reading OpenID Connect Discovery 1.0
// Section 2.1.2 needs for the path, so the acct scheme is assumed, and a host
// ending in a question mark is not a DNS domain name
TEST(webfinger_request_rejects_a_user_and_host_with_an_empty_query) {
  EXPECT_FALSE(
      sourcemeta::core::oidc_webfinger_request("joe@example.com?").has_value());
}

// An empty fragment is absent under the same reading, so the acct scheme is
// assumed and the fragment delimiter is then stripped (OpenID Connect Discovery
// 1.0 Section 2.1.2)
TEST(webfinger_request_normalizes_a_user_and_host_with_an_empty_fragment) {
  const auto request{
      sourcemeta::core::oidc_webfinger_request("joe@example.com#")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource, "acct:joe@example.com");
  EXPECT_EQ(request.value().url,
            "https://example.com/.well-known/"
            "webfinger?resource=acct%3Ajoe%40example.com&rel="
            "http%3A%2F%2Fopenid.net%2Fspecs%2Fconnect%2F1.0%2Fissuer");
}

// RFC 7565 Section 4 makes the host a DNS domain name, so path text after it
// does not reach the WebFinger URL
TEST(webfinger_request_rejects_an_acct_resource_with_a_path_after_its_host) {
  EXPECT_FALSE(
      sourcemeta::core::oidc_webfinger_request("acct:joe@example.com/x")
          .has_value());
}

// The same holds for query text after the host
TEST(webfinger_request_rejects_an_acct_resource_with_a_query_after_its_host) {
  EXPECT_FALSE(
      sourcemeta::core::oidc_webfinger_request("acct:joe@example.com?x")
          .has_value());
}

// The same holds for a port with no host before it
TEST(webfinger_request_rejects_an_acct_resource_with_a_port_and_no_host) {
  EXPECT_FALSE(
      sourcemeta::core::oidc_webfinger_request("acct:joe@:443").has_value());
}

// RFC 7565 Erratum 7998 lets the userpart begin with a percent-encoded octet,
// which is kept as given and is itself percent-encoded in the query
TEST(webfinger_request_keeps_a_leading_percent_encoded_octet_in_the_userpart) {
  const auto request{
      sourcemeta::core::oidc_webfinger_request("%21joe@example.com")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource, "acct:%21joe@example.com");
  EXPECT_EQ(request.value().url,
            "https://example.com/.well-known/"
            "webfinger?resource=acct%3A%2521joe%40example.com&rel="
            "http%3A%2F%2Fopenid.net%2Fspecs%2Fconnect%2F1.0%2Fissuer");
}

// A colon the End-User already percent-encoded is part of the account name,
// which the PRECIS IdentifierClass admits (RFC 7564 Section 9.11)
TEST(webfinger_request_keeps_an_encoded_colon_in_the_userinfo) {
  const auto request{sourcemeta::core::oidc_webfinger_request(
      "jane_doe%3Asecret@example.com")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource, "acct:jane_doe%3Asecret@example.com");
  EXPECT_EQ(request.value().url,
            "https://example.com/.well-known/"
            "webfinger?resource=acct%3Ajane_doe%253Asecret%40example.com&rel="
            "http%3A%2F%2Fopenid.net%2Fspecs%2Fconnect%2F1.0%2Fissuer");
}

// RFC 3986 Section 3.2.2 makes the host case-insensitive, so an uppercase one
// is kept as given rather than refused or rewritten
TEST(webfinger_request_keeps_an_uppercase_host_of_an_acct_identifier) {
  const auto request{
      sourcemeta::core::oidc_webfinger_request("acct:joe@Example.COM")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource, "acct:joe@Example.COM");
  EXPECT_EQ(request.value().url,
            "https://Example.COM/.well-known/"
            "webfinger?resource=acct%3Ajoe%40Example.COM&rel="
            "http%3A%2F%2Fopenid.net%2Fspecs%2Fconnect%2F1.0%2Fissuer");
}

// RFC 3986 Section 3.2.2 writes an IPvFuture host in brackets like an IPv6 one,
// so the WebFinger URL keeps them and names the same host
TEST(webfinger_request_keeps_the_brackets_of_an_ipvfuture_host) {
  const auto request{
      sourcemeta::core::oidc_webfinger_request("https://[v1.fe]/joe")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource, "https://[v1.fe]/joe");
  EXPECT_EQ(request.value().url,
            "https://[v1.fe]/.well-known/"
            "webfinger?resource=https%3A%2F%2F%5Bv1.fe%5D%2Fjoe&rel="
            "http%3A%2F%2Fopenid.net%2Fspecs%2Fconnect%2F1.0%2Fissuer");
}

// OpenID Connect Discovery 1.0 Section 2.1.2 makes the WebFinger Host the
// authority component, and RFC 3986 Section 3.2.3 sets no bound on the digits
// of its port, so the port is carried over as written
TEST(webfinger_request_keeps_the_port_of_a_url_identifier_as_written) {
  const auto request{sourcemeta::core::oidc_webfinger_request(
      "https://example.com:08443/joe")};
  EXPECT_TRUE(request.has_value());
  EXPECT_EQ(request.value().resource, "https://example.com:08443/joe");
  EXPECT_EQ(request.value().url,
            "https://example.com:08443/.well-known/"
            "webfinger?resource=https%3A%2F%2Fexample.com%3A08443%2Fjoe&rel="
            "http%3A%2F%2Fopenid.net%2Fspecs%2Fconnect%2F1.0%2Fissuer");
}
