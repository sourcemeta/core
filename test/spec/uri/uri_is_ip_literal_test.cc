#include <sourcemeta/core/test.h>
#include <sourcemeta/core/uri.h>

// RFC 3986 Section 3.2.2: "IP-literal = "[" ( IPv6address / IPvFuture ) "]""
TEST(ip_literal_ipv6) {
  const sourcemeta::core::URI uri{"http://[::1]/foo"};
  EXPECT_TRUE(uri.is_ip_literal());
  EXPECT_EQ(uri.host().value(), "::1");
}

TEST(ip_literal_ipv6_with_port) {
  const sourcemeta::core::URI uri{"http://[::1]:8080/foo"};
  EXPECT_TRUE(uri.is_ip_literal());
  EXPECT_EQ(uri.host().value(), "::1");
}

TEST(ip_literal_ipvfuture) {
  const sourcemeta::core::URI uri{"http://[v1.fe]/foo"};
  EXPECT_TRUE(uri.is_ip_literal());
  EXPECT_FALSE(uri.is_ipv6());
  EXPECT_EQ(uri.host().value(), "v1.fe");
}

TEST(ip_literal_ipvfuture_with_colon) {
  const sourcemeta::core::URI uri{"http://[v1.a:b]"};
  EXPECT_TRUE(uri.is_ip_literal());
  EXPECT_EQ(uri.host().value(), "v1.a:b");
}

// RFC 3986 Section 3.2.2: an IPv4 address is written without brackets
TEST(ip_literal_ipv4) {
  const sourcemeta::core::URI uri{"http://192.168.1.1/foo"};
  EXPECT_FALSE(uri.is_ip_literal());
}

TEST(ip_literal_registered_name) {
  const sourcemeta::core::URI uri{"http://example.com/foo"};
  EXPECT_FALSE(uri.is_ip_literal());
}

TEST(ip_literal_empty_host) {
  const sourcemeta::core::URI uri{"file:///path"};
  EXPECT_FALSE(uri.is_ip_literal());
}

TEST(ip_literal_without_authority) {
  const sourcemeta::core::URI uri{"urn:example:foo"};
  EXPECT_FALSE(uri.is_ip_literal());
}

TEST(ip_literal_relative_reference) {
  const sourcemeta::core::URI uri{"../foo"};
  EXPECT_FALSE(uri.is_ip_literal());
}
