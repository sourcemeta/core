#include <sourcemeta/core/json.h>
#include <sourcemeta/core/oauth.h>
#include <sourcemeta/core/test.h>

#include <algorithm> // std::ranges::fill
#include <array>     // std::array
#include <chrono>    // std::chrono::seconds, std::chrono::steady_clock
#include <cstdint>   // std::uint8_t
#include <limits>    // std::numeric_limits
#include <span>      // std::span
#include <string>    // std::string

namespace {
// Every byte of this lands in the biased tail the minting rejects, as the
// alphabet is twenty characters and so the acceptable bytes stop at two
// hundred and forty
auto saturated_source(const std::span<std::uint8_t> buffer) -> bool {
  std::ranges::fill(buffer, std::uint8_t{0xff});
  return true;
}
} // namespace

TEST(build_device_authorization_request_emits_client_id_and_scope) {
  std::string body;
  sourcemeta::core::oauth_build_device_authorization_request("1406020730",
                                                             "read", {}, body);
  EXPECT_EQ(body, "client_id=1406020730&scope=read");
}

// RFC 8628 Section 3.1 sends the request in the
// "application/x-www-form-urlencoded" format, which RFC 6749 Appendix B
// spells with a space as "+"
TEST(build_device_authorization_request_with_a_space_in_the_scope) {
  std::string body;
  sourcemeta::core::oauth_build_device_authorization_request(
      "1406020730", "read write", {}, body);
  EXPECT_EQ(body, "client_id=1406020730&scope=read+write");
}

// RFC 8628 Section 3.1 writes the client identifier as required only where
// the client is not otherwise authenticated and the scope as optional, so
// neither is written out when the caller leaves it out
TEST(build_device_authorization_request_without_a_client_id_or_scope) {
  std::string body;
  sourcemeta::core::oauth_build_device_authorization_request("", "", {}, body);
  EXPECT_EQ(body, "");
}

TEST(build_device_authorization_request_without_a_scope) {
  std::string body;
  sourcemeta::core::oauth_build_device_authorization_request("1406020730", "",
                                                             {}, body);
  EXPECT_EQ(body, "client_id=1406020730");
}

TEST(build_token_request_device_emits_the_grant_and_code) {
  sourcemeta::core::SecureString body;
  sourcemeta::core::oauth_build_token_request_device("GmRhmhcxhwAzkoEqiMEg", {},
                                                     body);
  EXPECT_EQ(body, "grant_type=urn%3Aietf%3Aparams%3Aoauth%3Agrant-type%3A"
                  "device_code&device_code=GmRhmhcxhwAzkoEqiMEg");
}

TEST(device_authorization_response_reads_the_members) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "device_code": "GmRhmhcxhwAzkoEqiMEg",
    "user_code": "WDJB-MJHT",
    "verification_uri": "https://example.com/device",
    "verification_uri_complete": "https://example.com/device?user_code=WDJB-MJHT",
    "expires_in": 1800,
    "interval": 5
  })JSON")};
  const sourcemeta::core::OAuthDeviceAuthorizationResponse response{document};
  EXPECT_EQ(response.device_code().value(), "GmRhmhcxhwAzkoEqiMEg");
  EXPECT_EQ(response.user_code().value(), "WDJB-MJHT");
  EXPECT_EQ(response.verification_uri().value(), "https://example.com/device");
  EXPECT_EQ(response.verification_uri_complete().value(),
            "https://example.com/device?user_code=WDJB-MJHT");
  EXPECT_EQ(response.expires_in().value(), std::chrono::seconds{1800});
  EXPECT_EQ(response.interval(), std::chrono::seconds{5});
}

TEST(device_authorization_response_defaults_the_interval) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "device_code": "GmRh", "user_code": "WDJB-MJHT",
    "verification_uri": "https://example.com/device", "expires_in": 1800
  })JSON")};
  const sourcemeta::core::OAuthDeviceAuthorizationResponse response{document};
  EXPECT_EQ(response.interval(), std::chrono::seconds{5});
}

TEST(device_authorization_response_reads_a_non_default_interval) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "device_code": "GmRh", "user_code": "WDJB-MJHT",
    "verification_uri": "https://example.com/device", "expires_in": 1800,
    "interval": 9
  })JSON")};
  const sourcemeta::core::OAuthDeviceAuthorizationResponse response{document};
  EXPECT_EQ(response.interval(), std::chrono::seconds{9});
}

TEST(device_poller_defaults_a_zero_interval_to_five_seconds) {
  const sourcemeta::core::OAuthDevicePoller poller{
      std::chrono::seconds{0}, std::chrono::seconds{1800},
      std::chrono::steady_clock::time_point{}};
  EXPECT_EQ(poller.interval(), std::chrono::seconds{5});
}

// RFC 8628 Section 3.5 has slow_down raise the interval by five seconds, and
// an interval already at the end of its range stays there rather than wrapping
TEST(device_poller_slow_down_saturates_a_maximal_interval) {
  sourcemeta::core::OAuthDevicePoller poller{
      std::chrono::seconds{
          std::numeric_limits<std::chrono::seconds::rep>::max()},
      std::chrono::seconds{1800}, std::chrono::steady_clock::time_point{}};
  EXPECT_EQ(poller.observe(sourcemeta::core::OAuthTokenError::SlowDown),
            sourcemeta::core::OAuthDevicePollDecision::Continue);
  EXPECT_EQ(poller.interval(),
            std::chrono::seconds{
                std::numeric_limits<std::chrono::seconds::rep>::max()});
}

TEST(device_poller_slow_down_grows_the_interval_and_continues) {
  sourcemeta::core::OAuthDevicePoller poller{
      std::chrono::seconds{5}, std::chrono::seconds{1800},
      std::chrono::steady_clock::time_point{}};
  EXPECT_EQ(poller.observe(sourcemeta::core::OAuthTokenError::SlowDown),
            sourcemeta::core::OAuthDevicePollDecision::Continue);
  EXPECT_EQ(poller.interval(), std::chrono::seconds{10});
  EXPECT_EQ(poller.observe(sourcemeta::core::OAuthTokenError::SlowDown),
            sourcemeta::core::OAuthDevicePollDecision::Continue);
  EXPECT_EQ(poller.interval(), std::chrono::seconds{15});
}

TEST(device_poller_maps_the_terminal_errors) {
  sourcemeta::core::OAuthDevicePoller poller{
      std::chrono::seconds{5}, std::chrono::seconds{1800},
      std::chrono::steady_clock::time_point{}};
  EXPECT_EQ(
      poller.observe(sourcemeta::core::OAuthTokenError::AuthorizationPending),
      sourcemeta::core::OAuthDevicePollDecision::Continue);
  EXPECT_EQ(poller.observe(sourcemeta::core::OAuthTokenError::AccessDenied),
            sourcemeta::core::OAuthDevicePollDecision::Denied);
  EXPECT_EQ(poller.observe(sourcemeta::core::OAuthTokenError::ExpiredToken),
            sourcemeta::core::OAuthDevicePollDecision::Expired);
  EXPECT_EQ(poller.observe(sourcemeta::core::OAuthTokenError::InvalidGrant),
            sourcemeta::core::OAuthDevicePollDecision::Error);
}

TEST(device_poller_retries_with_a_nonce) {
  sourcemeta::core::OAuthDevicePoller poller{
      std::chrono::seconds{5}, std::chrono::seconds{1800},
      std::chrono::steady_clock::time_point{}};
  EXPECT_EQ(poller.observe(sourcemeta::core::OAuthTokenError::UseDPoPNonce),
            sourcemeta::core::OAuthDevicePollDecision::RetryWithNonce);
  // The nonce retry does not grow the interval, unlike slow_down
  EXPECT_EQ(poller.interval(), std::chrono::seconds{5});
}

TEST(device_poller_treats_an_invalid_dpop_proof_as_terminal) {
  sourcemeta::core::OAuthDevicePoller poller{
      std::chrono::seconds{5}, std::chrono::seconds{1800},
      std::chrono::steady_clock::time_point{}};
  EXPECT_EQ(poller.observe(sourcemeta::core::OAuthTokenError::InvalidDPoPProof),
            sourcemeta::core::OAuthDevicePollDecision::Error);
}

TEST(device_poller_reports_local_expiry) {
  const sourcemeta::core::OAuthDevicePoller poller{
      std::chrono::seconds{5}, std::chrono::seconds{1800},
      std::chrono::steady_clock::time_point{}};
  EXPECT_FALSE(poller.expired(std::chrono::steady_clock::time_point{} +
                              std::chrono::seconds{1799}));
  EXPECT_TRUE(poller.expired(std::chrono::steady_clock::time_point{} +
                             std::chrono::seconds{1800}));
}

TEST(make_device_authorization_response_emits_the_members) {
  const auto response{
      sourcemeta::core::oauth_make_device_authorization_response(
          "GmRh", "WDJB-MJHT", "https://example.com/device", "",
          std::chrono::seconds{1800}, std::chrono::seconds{5})};
  EXPECT_EQ(response.value().at("user_code").to_string(), "WDJB-MJHT");
  EXPECT_EQ(response.value().at("expires_in").to_integer(), 1800);
  EXPECT_FALSE(response.value().defines("interval"));
  EXPECT_FALSE(response.value().defines("verification_uri_complete"));
}

// A source that never lands outside the rejected tail leaves the minting
// with nothing to answer, which it reports rather than spinning on the draw or
// filling the code from the tail it set out to reject
TEST(device_user_code_reports_a_source_it_cannot_mint_from) {
  try {
    [[maybe_unused]] const auto code{
        sourcemeta::core::oauth_device_user_code(saturated_source)};
  } catch (const sourcemeta::core::OAuthEntropyError &error) {
    EXPECT_STREQ(error.what(),
                 "Could not draw a user code from the given source");
    return;
  }

  FAIL();
}

TEST(device_user_code_mints_from_the_alphabet) {
  const auto code{sourcemeta::core::oauth_device_user_code()};
  EXPECT_EQ(code.size(), 8);
  const std::string_view alphabet{"BCDFGHJKLMNPQRSTVWXZ"};
  EXPECT_NE(alphabet.find(code[0]), std::string_view::npos);
  EXPECT_NE(alphabet.find(code[7]), std::string_view::npos);
}

TEST(device_user_code_matches_normalizes_case_and_separators) {
  EXPECT_TRUE(sourcemeta::core::oauth_device_user_code_matches("wdjb-mjht",
                                                               "WDJBMJHT"));
  EXPECT_TRUE(sourcemeta::core::oauth_device_user_code_matches("WDJB MJHT",
                                                               "WDJBMJHT"));
  EXPECT_FALSE(sourcemeta::core::oauth_device_user_code_matches("wdjb-mjhx",
                                                                "WDJBMJHT"));
}

TEST(device_user_code_matches_keeps_the_digits_of_a_mixed_code) {
  EXPECT_TRUE(sourcemeta::core::oauth_device_user_code_matches("w4jb-9jht",
                                                               "W4JB9JHT"));
  EXPECT_FALSE(sourcemeta::core::oauth_device_user_code_matches("w4jb-9jht",
                                                                "W4JB8JHT"));
}

TEST(device_user_code_matches_drops_a_non_ascii_byte) {
  EXPECT_TRUE(sourcemeta::core::oauth_device_user_code_matches("wdjb-mjht\x80",
                                                               "WDJBMJHT"));
  EXPECT_FALSE(sourcemeta::core::oauth_device_user_code_matches("wdjb-mjhx\x80",
                                                                "WDJBMJHT"));
}

TEST(device_user_code_matches_folds_the_bounds_of_the_letters) {
  EXPECT_TRUE(sourcemeta::core::oauth_device_user_code_matches("azbc-dfgh",
                                                               "AZBCDFGH"));
  EXPECT_FALSE(sourcemeta::core::oauth_device_user_code_matches("azbc-dfgh",
                                                                "AYBCDFGH"));
}

TEST(device_user_code_matches_rejects_empty_normalized_input) {
  // Empty or punctuation-only input normalizes to "" and must not match
  EXPECT_FALSE(sourcemeta::core::oauth_device_user_code_matches("", ""));
  EXPECT_FALSE(sourcemeta::core::oauth_device_user_code_matches("----", ""));
  EXPECT_FALSE(
      sourcemeta::core::oauth_device_user_code_matches("", "WDJBMJHT"));
  EXPECT_FALSE(
      sourcemeta::core::oauth_device_user_code_matches("----", "WDJBMJHT"));
}

TEST(device_user_code_matches_folds_the_stored_side_and_length) {
  EXPECT_TRUE(sourcemeta::core::oauth_device_user_code_matches("WDJB-MJHT",
                                                               "wdjbmjht"));
  EXPECT_FALSE(
      sourcemeta::core::oauth_device_user_code_matches("WDJBMJH", "WDJBMJHT"));
}

TEST(device_user_code_matches_rejects_a_punctuation_only_stored_code) {
  EXPECT_FALSE(
      sourcemeta::core::oauth_device_user_code_matches("WDJB-MJHT", "----"));
}

TEST(device_poller_defaults_a_negative_interval_to_five_seconds) {
  const sourcemeta::core::OAuthDevicePoller poller{
      std::chrono::seconds{-3}, std::chrono::seconds{1800},
      std::chrono::steady_clock::time_point{}};
  EXPECT_EQ(poller.interval(), std::chrono::seconds{5});
}

TEST(device_user_code_every_character_is_in_the_alphabet) {
  const auto code{sourcemeta::core::oauth_device_user_code()};
  const std::string_view alphabet{"BCDFGHJKLMNPQRSTVWXZ"};
  EXPECT_NE(alphabet.find(code[0]), std::string_view::npos);
  EXPECT_NE(alphabet.find(code[1]), std::string_view::npos);
  EXPECT_NE(alphabet.find(code[2]), std::string_view::npos);
  EXPECT_NE(alphabet.find(code[3]), std::string_view::npos);
  EXPECT_NE(alphabet.find(code[4]), std::string_view::npos);
  EXPECT_NE(alphabet.find(code[5]), std::string_view::npos);
  EXPECT_NE(alphabet.find(code[6]), std::string_view::npos);
  EXPECT_NE(alphabet.find(code[7]), std::string_view::npos);
}

TEST(make_device_authorization_response_emits_a_non_default_interval) {
  const auto response{
      sourcemeta::core::oauth_make_device_authorization_response(
          "GmRh", "WDJB-MJHT", "https://example.com/device",
          "https://example.com/device?user_code=WDJB-MJHT",
          std::chrono::seconds{1800}, std::chrono::seconds{7})};
  EXPECT_TRUE(response.value().defines("interval"));
  EXPECT_EQ(response.value().at("interval").to_integer(), 7);
  EXPECT_TRUE(response.value().defines("verification_uri_complete"));
}

TEST(make_device_authorization_response_omits_a_zero_interval) {
  const auto response{
      sourcemeta::core::oauth_make_device_authorization_response(
          "GmRh", "WDJB-MJHT", "https://example.com/device",
          "https://example.com/device?user_code=WDJB-MJHT",
          std::chrono::seconds{1800}, std::chrono::seconds{0})};
  EXPECT_TRUE(response.has_value());
  EXPECT_FALSE(response.value().defines("interval"));
}

TEST(make_device_authorization_response_omits_a_negative_interval) {
  const auto response{
      sourcemeta::core::oauth_make_device_authorization_response(
          "GmRh", "WDJB-MJHT", "https://example.com/device",
          "https://example.com/device?user_code=WDJB-MJHT",
          std::chrono::seconds{1800}, std::chrono::seconds{-5})};
  EXPECT_TRUE(response.has_value());
  EXPECT_FALSE(response.value().defines("interval"));
}

TEST(make_device_authorization_response_requires_the_mandatory_members) {
  EXPECT_FALSE(sourcemeta::core::oauth_make_device_authorization_response(
                   "", "WDJB-MJHT", "https://example.com/device", "",
                   std::chrono::seconds{1800}, std::chrono::seconds{5})
                   .has_value());
  EXPECT_FALSE(sourcemeta::core::oauth_make_device_authorization_response(
                   "GmRh", "", "https://example.com/device", "",
                   std::chrono::seconds{1800}, std::chrono::seconds{5})
                   .has_value());
  EXPECT_FALSE(sourcemeta::core::oauth_make_device_authorization_response(
                   "GmRh", "WDJB-MJHT", "", "", std::chrono::seconds{1800},
                   std::chrono::seconds{5})
                   .has_value());
}

TEST(make_device_authorization_response_rejects_a_non_positive_lifetime) {
  EXPECT_FALSE(sourcemeta::core::oauth_make_device_authorization_response(
                   "GmRh", "WDJB-MJHT", "https://example.com/device", "",
                   std::chrono::seconds{0}, std::chrono::seconds{5})
                   .has_value());
  EXPECT_FALSE(sourcemeta::core::oauth_make_device_authorization_response(
                   "GmRh", "WDJB-MJHT", "https://example.com/device", "",
                   std::chrono::seconds{-1}, std::chrono::seconds{5})
                   .has_value());
}

TEST(device_authorization_response_rejects_a_negative_lifetime) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "device_code": "GmRh", "user_code": "WDJB-MJHT",
    "verification_uri": "https://example.com/device", "expires_in": -1
  })JSON")};
  const sourcemeta::core::OAuthDeviceAuthorizationResponse response{document};
  EXPECT_FALSE(response.expires_in().has_value());
}

TEST(device_authorization_response_rejects_a_zero_lifetime) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "device_code": "GmRh", "user_code": "WDJB-MJHT",
    "verification_uri": "https://example.com/device", "expires_in": 0
  })JSON")};
  const sourcemeta::core::OAuthDeviceAuthorizationResponse response{document};
  EXPECT_FALSE(response.expires_in().has_value());
}

TEST(device_authorization_response_accepts_the_largest_representable_lifetime) {
  auto document{sourcemeta::core::parse_json(R"JSON({
    "device_code": "GmRh", "user_code": "WDJB-MJHT",
    "verification_uri": "https://example.com/device"
  })JSON")};
  document.assign("expires_in",
                  sourcemeta::core::JSON{
                      std::numeric_limits<std::chrono::seconds::rep>::max()});
  const sourcemeta::core::OAuthDeviceAuthorizationResponse response{document};
  EXPECT_EQ(response.expires_in().value(), std::chrono::seconds::max());
}

TEST(device_poller_does_not_expire_before_the_start) {
  const sourcemeta::core::OAuthDevicePoller poller{
      std::chrono::seconds{5}, std::chrono::seconds{0},
      std::chrono::steady_clock::time_point{} + std::chrono::seconds{100}};
  EXPECT_FALSE(poller.expired(std::chrono::steady_clock::time_point{} +
                              std::chrono::seconds{50}));
  EXPECT_TRUE(poller.expired(std::chrono::steady_clock::time_point{} +
                             std::chrono::seconds{100}));
}

TEST(device_authorization_response_defaults_a_negative_interval) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "device_code": "GmRh", "user_code": "WDJB-MJHT",
    "verification_uri": "https://example.com/device", "expires_in": 1800,
    "interval": -3
  })JSON")};
  const sourcemeta::core::OAuthDeviceAuthorizationResponse response{document};
  EXPECT_EQ(response.interval(), std::chrono::seconds{5});
}

TEST(device_authorization_response_defaults_a_zero_interval) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "device_code": "GmRh", "user_code": "WDJB-MJHT",
    "verification_uri": "https://example.com/device", "expires_in": 1800,
    "interval": 0
  })JSON")};
  const sourcemeta::core::OAuthDeviceAuthorizationResponse response{document};
  EXPECT_EQ(response.interval(), std::chrono::seconds{5});
}

TEST(device_authorization_response_exposes_the_document) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "device_code": "GmRh", "user_code": "WDJB-MJHT",
    "verification_uri": "https://example.com/device", "expires_in": 1800
  })JSON")};
  const sourcemeta::core::OAuthDeviceAuthorizationResponse response{document};
  EXPECT_EQ(response.data(), document);
}

TEST(device_authorization_response_over_an_array) {
  // Every accessor reads the members out of an object, so a payload that is not
  // an object at all reports each of them as absent rather than throwing
  const auto document{sourcemeta::core::parse_json(R"JSON([ 1, 2 ])JSON")};
  const sourcemeta::core::OAuthDeviceAuthorizationResponse response{document};
  EXPECT_FALSE(response.device_code().has_value());
  EXPECT_FALSE(response.expires_in().has_value());
  EXPECT_EQ(response.interval(), std::chrono::seconds{5});
}

TEST(device_authorization_response_over_a_string) {
  const auto document{sourcemeta::core::parse_json(R"JSON("nonsense")JSON")};
  const sourcemeta::core::OAuthDeviceAuthorizationResponse response{document};
  EXPECT_FALSE(response.user_code().has_value());
  EXPECT_FALSE(response.expires_in().has_value());
}

TEST(device_authorization_response_with_a_non_string_device_code) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "device_code": 42, "user_code": "WDJB-MJHT",
    "verification_uri": "https://example.com/device", "expires_in": 1800
  })JSON")};
  const sourcemeta::core::OAuthDeviceAuthorizationResponse response{document};
  EXPECT_FALSE(response.device_code().has_value());
  EXPECT_EQ(response.user_code().value(), "WDJB-MJHT");
}

TEST(device_authorization_response_with_a_non_integer_expires_in) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "device_code": "GmRh", "user_code": "WDJB-MJHT",
    "verification_uri": "https://example.com/device", "expires_in": "1800"
  })JSON")};
  const sourcemeta::core::OAuthDeviceAuthorizationResponse response{document};
  EXPECT_FALSE(response.expires_in().has_value());
}

// RFC 8707 Section 2 sends one `resource` parameter per target, so a name that
// repeats is kept as it stands rather than folded, and anything else the
// caller names rides along with them
TEST(build_device_authorization_request_carries_extra_parameters) {
  const std::array<sourcemeta::core::OAuthParameter, 3> resources{
      {{.name = "resource", .value = "https://example.com/api"},
       {.name = "resource", .value = "https://example.com/other"},
       {.name = "audience", .value = "https://example.com"}}};
  std::string body;
  sourcemeta::core::oauth_build_device_authorization_request(
      "1406020730", "read", resources, body);
  EXPECT_EQ(body, "client_id=1406020730&scope=read"
                  "&resource=https%3A%2F%2Fexample.com%2Fapi"
                  "&resource=https%3A%2F%2Fexample.com%2Fother"
                  "&audience=https%3A%2F%2Fexample.com");
}

TEST(build_token_request_device_carries_extra_parameters) {
  const std::array<sourcemeta::core::OAuthParameter, 1> resources{
      {{.name = "resource", .value = "https://example.com/api"}}};
  sourcemeta::core::SecureString body;
  sourcemeta::core::oauth_build_token_request_device("GmRhmhcxhwAzkoEqiMEg",
                                                     resources, body);
  EXPECT_EQ(std::string{body},
            "grant_type=urn%3Aietf%3Aparams%3Aoauth%3Agrant-type%3Adevice_code"
            "&device_code=GmRhmhcxhwAzkoEqiMEg"
            "&resource=https%3A%2F%2Fexample.com%2Fapi");
}
