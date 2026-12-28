#include <sourcemeta/core/crypto.h>
#include <sourcemeta/core/jose.h>
#include <sourcemeta/core/json.h>
#include <sourcemeta/core/oidc.h>
#include <sourcemeta/core/test.h>

#include <array>       // std::array
#include <chrono>      // std::chrono
#include <cstdint>     // std::int64_t
#include <optional>    // std::optional, std::nullopt
#include <string>      // std::string
#include <string_view> // std::string_view
#include <utility>     // std::move

static constexpr std::string_view OCT_JWK{R"JSON({
  "kty": "oct",
  "k": "AyM1SysPpbyDfgZld3umj1qzKObwVMkoqQ-EstJQLr_T-1qS0gZH75aKtMN3Yj0iPS4hcgUuTwjAzZr1Z9CAow"
})JSON"};

static auto oct_private_key() -> sourcemeta::core::JWKPrivate {
  return sourcemeta::core::JWKPrivate::from(
             sourcemeta::core::parse_json(OCT_JWK))
      .value();
}

static auto oct_key_set() -> sourcemeta::core::JWKS {
  auto keys{sourcemeta::core::JSON::make_array()};
  keys.push_back(sourcemeta::core::parse_json(OCT_JWK));
  auto document{sourcemeta::core::JSON::make_object()};
  document.assign("keys", std::move(keys));
  return sourcemeta::core::JWKS::from(std::move(document)).value();
}

static auto oct_key_set_document() -> std::string {
  std::string result{R"JSON({ "keys": [ )JSON"};
  result.append(OCT_JWK);
  result.append(" ] }");
  return result;
}

static auto sign_id_token(const sourcemeta::core::JSON &payload)
    -> std::string {
  return sourcemeta::core::jwt_sign(
             sourcemeta::core::parse_json(R"JSON({ "alg": "HS256" })JSON"),
             payload, oct_private_key())
      .value();
}

static auto sign_id_token(const std::string_view payload) -> std::string {
  return sign_id_token(sourcemeta::core::parse_json(payload));
}

static constexpr std::array<sourcemeta::core::JWSAlgorithm, 1> ALLOWED_HS256{
    {sourcemeta::core::JWSAlgorithm::HS256}};

static constexpr std::array<sourcemeta::core::JWSAlgorithm, 1> ALLOWED_HS512{
    {sourcemeta::core::JWSAlgorithm::HS512}};

// A fixed reference time, 2023-11-14T22:13:20Z
static const auto REFERENCE_NOW{
    std::chrono::system_clock::from_time_t(1700000000)};

// The oldest whole second the clock can represent and a conversion still
// admits. The tick period differs across standard libraries, so the bound is
// derived rather than written out
static auto lowest_representable_second() -> std::int64_t {
  return std::chrono::duration_cast<std::chrono::seconds>(
             std::chrono::system_clock::duration::min())
             .count() +
         2;
}

static auto id_token_claims() -> sourcemeta::core::JSON {
  auto payload{sourcemeta::core::JSON::make_object()};
  payload.assign("iss", sourcemeta::core::JSON{"https://issuer.example"});
  payload.assign("sub", sourcemeta::core::JSON{"user-1"});
  payload.assign("aud", sourcemeta::core::JSON{"client-id"});
  payload.assign("exp", sourcemeta::core::JSON{std::int64_t{2000000000}});
  return payload;
}

static auto id_token_issued_at(const std::int64_t issued_at)
    -> sourcemeta::core::JSON {
  auto payload{id_token_claims()};
  payload.assign("iat", sourcemeta::core::JSON{issued_at});
  return payload;
}

static auto id_token_authenticated_at(const std::int64_t authenticated_at)
    -> sourcemeta::core::JSON {
  auto payload{id_token_claims()};
  payload.assign("iat", sourcemeta::core::JSON{std::int64_t{1699996400}});
  payload.assign("auth_time", sourcemeta::core::JSON{authenticated_at});
  return payload;
}

TEST(mint_and_validate_round_trip) {
  sourcemeta::core::OIDCIdTokenClaims claims;
  claims.issuer = "https://issuer.example";
  claims.subject = "user-1";
  claims.audience = "client-id";
  claims.issued_at = REFERENCE_NOW;
  claims.expiration = REFERENCE_NOW + std::chrono::hours{1};
  claims.nonce = "n-abc";
  claims.access_token = "the-access-token";
  const auto compact{sourcemeta::core::oidc_mint_id_token(
      claims, oct_private_key(), sourcemeta::core::JWSAlgorithm::HS256)};
  EXPECT_TRUE(compact.has_value());

  const auto token{sourcemeta::core::JWT::from(compact.value())};
  EXPECT_TRUE(token.has_value());
  EXPECT_EQ(token.value().payload(), sourcemeta::core::parse_json(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "iat": 1700000000,
    "exp": 1700003600,
    "nonce": "n-abc",
    "at_hash": "uby9Z8Gb_H_x4fPjwNzguw"
  })JSON"));

  sourcemeta::core::OIDCValidationOptions options;
  options.nonce = "n-abc";
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_TRUE(identity.has_value());
  EXPECT_EQ(identity.value().subject, "user-1");
  EXPECT_EQ(identity.value().issuer, "https://issuer.example");
}

TEST(mint_rejects_a_code_binding_under_eddsa) {
  sourcemeta::core::OIDCIdTokenClaims claims;
  claims.issuer = "https://issuer.example";
  claims.subject = "user-1";
  claims.audience = "client-id";
  claims.issued_at = REFERENCE_NOW;
  claims.expiration = REFERENCE_NOW + std::chrono::hours{1};
  claims.nonce = "n-abc";
  claims.code = "the-authorization-code";
  // EdDSA has no defined c_hash digest, so minting fails rather than emitting a
  // token missing the REQUIRED binding
  const auto compact{sourcemeta::core::oidc_mint_id_token(
      claims, oct_private_key(), sourcemeta::core::JWSAlgorithm::EdDSA)};
  EXPECT_FALSE(compact.has_value());
}

TEST(mint_rejects_an_access_token_binding_under_eddsa) {
  sourcemeta::core::OIDCIdTokenClaims claims;
  claims.issuer = "https://issuer.example";
  claims.subject = "user-1";
  claims.audience = "client-id";
  claims.issued_at = REFERENCE_NOW;
  claims.expiration = REFERENCE_NOW + std::chrono::hours{1};
  claims.nonce = "n-abc";
  claims.access_token = "the-access-token";
  const auto compact{sourcemeta::core::oidc_mint_id_token(
      claims, oct_private_key(), sourcemeta::core::JWSAlgorithm::EdDSA)};
  EXPECT_FALSE(compact.has_value());
}

TEST(validate_rejects_an_expired_token) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "iat": 1699996400,
    "exp": 1700000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW + std::chrono::hours{2})};
  EXPECT_FALSE(identity.has_value());
}

TEST(validate_rejects_a_wrong_issuer) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://attacker.example",
      "client-id", REFERENCE_NOW)};
  EXPECT_FALSE(identity.has_value());
}

TEST(validate_rejects_a_wrong_audience) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "other-client", REFERENCE_NOW)};
  EXPECT_FALSE(identity.has_value());
}

TEST(validate_rejects_a_missing_subject) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "aud": "client-id",
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW)};
  EXPECT_FALSE(identity.has_value());
}

TEST(validate_rejects_a_missing_iat) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW)};
  EXPECT_FALSE(identity.has_value());
}

TEST(validate_rejects_a_malformed_audience_array) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": [ "client-id", 123 ],
    "azp": "client-id",
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW)};
  EXPECT_FALSE(identity.has_value());
}

TEST(validate_rejects_a_mismatched_nonce) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "iat": 1699996400,
    "exp": 2000000000,
    "nonce": "n-abc"
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::OIDCValidationOptions options;
  options.nonce = "n-wrong";
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(identity.has_value());
}

TEST(validate_rejects_a_missing_nonce_when_one_was_sent) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::OIDCValidationOptions options;
  options.nonce = "n-abc";
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(identity.has_value());
}

TEST(validate_echoes_a_matching_nonce) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "iat": 1699996400,
    "exp": 2000000000,
    "nonce": "n-abc"
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::OIDCValidationOptions options;
  options.nonce = "n-abc";
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_TRUE(identity.has_value());
  EXPECT_EQ(identity.value().subject, "user-1");
}

TEST(validate_rejects_an_untrusted_additional_audience) {
  // With the default empty trusted set every audience beyond the client is
  // untrusted, so a multi-audience token is rejected even with a matching azp
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": [ "client-id", "other" ],
    "azp": "client-id",
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW)};
  EXPECT_FALSE(identity.has_value());
}

TEST(validate_accepts_a_trusted_additional_audience_with_matching_azp) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": [ "client-id", "other" ],
    "azp": "client-id",
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const std::array<std::string_view, 1> trusted{{"other"}};
  sourcemeta::core::OIDCValidationOptions options;
  options.trusted_audiences = trusted;
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_TRUE(identity.has_value());
  EXPECT_EQ(identity.value().subject, "user-1");
}

TEST(validate_rejects_a_trusted_additional_audience_without_azp) {
  // The azp requirement for multi-audience tokens is retained even when every
  // additional audience is trusted
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": [ "client-id", "other" ],
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const std::array<std::string_view, 1> trusted{{"other"}};
  sourcemeta::core::OIDCValidationOptions options;
  options.trusted_audiences = trusted;
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(identity.has_value());
}

TEST(validate_accepts_a_single_audience_under_an_empty_trusted_set) {
  // A single-string audience carries no additional audience, so the strict
  // default trusted set does not affect it
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW)};
  EXPECT_TRUE(identity.has_value());
  EXPECT_EQ(identity.value().subject, "user-1");
}

TEST(validate_rejects_a_multi_audience_token_without_azp) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": [ "client-id", "other" ],
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW)};
  EXPECT_FALSE(identity.has_value());
}

TEST(validate_rejects_a_mismatched_azp) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "azp": "other",
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW)};
  EXPECT_FALSE(identity.has_value());
}

TEST(validate_enforces_an_acceptable_acr) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "acr": "silver",
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const std::array<std::string_view, 1> acceptable{{"gold"}};
  sourcemeta::core::OIDCValidationOptions options;
  options.acceptable_authentication_context_classes = acceptable;
  const auto rejected{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(rejected.has_value());

  const std::array<std::string_view, 2> allowed_classes{{"silver", "gold"}};
  options.acceptable_authentication_context_classes = allowed_classes;
  const auto accepted{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_TRUE(accepted.has_value());
  EXPECT_EQ(accepted.value().authentication_context_class.value(), "silver");
}

TEST(validate_enforces_the_maximum_authentication_age) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "auth_time": 1699996400,
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::OIDCValidationOptions options;
  options.maximum_authentication_age = std::chrono::minutes{5};
  const auto rejected{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(rejected.has_value());

  options.maximum_authentication_age = std::chrono::hours{2};
  const auto accepted{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_TRUE(accepted.has_value());
  EXPECT_EQ(accepted.value().subject, "user-1");
  EXPECT_EQ(accepted.value().issuer, "https://issuer.example");
}

TEST(validate_accepts_a_fractional_auth_time) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "auth_time": 1699996400.5,
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::OIDCValidationOptions options;
  options.maximum_authentication_age = std::chrono::hours{2};
  const auto accepted{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_TRUE(accepted.has_value());
  EXPECT_EQ(accepted.value().subject, "user-1");
  EXPECT_EQ(accepted.value().issuer, "https://issuer.example");
}

TEST(validate_rejects_a_future_auth_time) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "auth_time": 1900000000,
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::OIDCValidationOptions options;
  options.maximum_authentication_age = std::chrono::hours{2};
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(identity.has_value());
}

TEST(validate_enforces_the_maximum_issued_at_age) {
  const auto compact{sign_id_token(id_token_issued_at(1699996400))};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::OIDCValidationOptions options;
  options.maximum_issued_at_age = std::chrono::minutes{5};
  const auto rejected{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(rejected.has_value());

  options.maximum_issued_at_age = std::chrono::hours{2};
  const auto accepted{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_TRUE(accepted.has_value());
  EXPECT_EQ(accepted.value().subject, "user-1");
  EXPECT_EQ(accepted.value().issuer, "https://issuer.example");
}

TEST(validate_accepts_an_issued_at_exactly_at_the_age_boundary) {
  const auto compact{sign_id_token(id_token_issued_at(1699996400))};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::OIDCValidationOptions options;
  options.maximum_issued_at_age = std::chrono::seconds{3600};
  const auto accepted{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_TRUE(accepted.has_value());
  EXPECT_EQ(accepted.value().subject, "user-1");
  EXPECT_EQ(accepted.value().issuer, "https://issuer.example");

  options.maximum_issued_at_age = std::chrono::seconds{3599};
  const auto rejected{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(rejected.has_value());
}

TEST(validate_rejects_an_issued_at_near_the_representable_bound) {
  // Subtracting a claim this far in the past from the server clock
  // overflows the tick type, so the window is applied to the clock instead
  // and the stale token is still refused
  const auto compact{
      sign_id_token(id_token_issued_at(lowest_representable_second()))};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::OIDCValidationOptions options;
  options.maximum_issued_at_age = std::chrono::minutes{5};
  const auto rejected{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(rejected.has_value());
}

TEST(validate_rejects_an_auth_time_near_the_representable_bound) {
  const auto compact{
      sign_id_token(id_token_authenticated_at(lowest_representable_second()))};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::OIDCValidationOptions options;
  options.maximum_authentication_age = std::chrono::minutes{5};
  const auto rejected{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(rejected.has_value());
}

TEST(validate_accepts_a_recent_issued_at_under_an_unbounded_age) {
  // A window wider than the clock saturates to the oldest representable
  // instant rather than wrapping, so nothing is rejected for being too old
  const auto compact{sign_id_token(id_token_issued_at(1699996400))};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::OIDCValidationOptions options;
  options.maximum_issued_at_age = std::chrono::seconds::max();
  const auto accepted{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_TRUE(accepted.has_value());
  EXPECT_EQ(accepted.value().subject, "user-1");
  EXPECT_EQ(accepted.value().issuer, "https://issuer.example");
}

TEST(validate_accepts_an_ancient_issued_at_under_an_unbounded_age) {
  // OpenID Connect Core 1.0 Section 3.1.3.7 step 10 leaves the acceptable age
  // to the client, and the widest one reaches past the oldest instant the clock
  // can represent, so even a claim at that floor is within it
  const auto compact{
      sign_id_token(id_token_issued_at(lowest_representable_second()))};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::OIDCValidationOptions options;
  options.maximum_issued_at_age = std::chrono::seconds::max();
  const auto accepted{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_TRUE(accepted.has_value());
  EXPECT_EQ(accepted.value().subject, "user-1");
  EXPECT_EQ(accepted.value().issuer, "https://issuer.example");
}

TEST(validate_rejects_a_stale_issued_at_under_a_negative_age) {
  // A window that runs backwards cannot admit anything issued before now,
  // so it fails closed rather than wrapping into an unbounded window
  const auto compact{sign_id_token(id_token_issued_at(1699996400))};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::OIDCValidationOptions options;
  options.maximum_issued_at_age = std::chrono::seconds::min();
  const auto rejected{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(rejected.has_value());
}

TEST(validate_rejects_an_algorithm_outside_the_allow_list) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const std::array<sourcemeta::core::JWSAlgorithm, 1> only_rs256{
      {sourcemeta::core::JWSAlgorithm::RS256}};
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), only_rs256, "https://issuer.example",
      "client-id", REFERENCE_NOW)};
  EXPECT_FALSE(identity.has_value());
}

TEST(validate_enforces_the_access_token_hash) {
  sourcemeta::core::OIDCIdTokenClaims claims;
  claims.issuer = "https://issuer.example";
  claims.subject = "user-1";
  claims.audience = "client-id";
  claims.issued_at = REFERENCE_NOW;
  claims.expiration = REFERENCE_NOW + std::chrono::hours{1};
  claims.access_token = "the-access-token";
  const auto compact{sourcemeta::core::oidc_mint_id_token(
      claims, oct_private_key(), sourcemeta::core::JWSAlgorithm::HS256)};
  const auto token{sourcemeta::core::JWT::from(compact.value())};
  EXPECT_TRUE(token.has_value());

  sourcemeta::core::OIDCValidationOptions matching;
  matching.access_token = "the-access-token";
  const auto accepted{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, matching)};
  EXPECT_TRUE(accepted.has_value());
  EXPECT_EQ(accepted.value().subject, "user-1");
  EXPECT_EQ(accepted.value().issuer, "https://issuer.example");

  sourcemeta::core::OIDCValidationOptions mismatched;
  mismatched.access_token = "the-wrong-access-token";
  const auto rejected{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, mismatched)};
  EXPECT_FALSE(rejected.has_value());
}

// OpenID Connect Core 1.0 Section 3.3.2.11: both hashes use the hash
// algorithm of the token's own alg header, here the SHA-512 of HS512
TEST(validate_enforces_both_hashes_under_the_token_algorithm) {
  sourcemeta::core::OIDCIdTokenClaims claims;
  claims.issuer = "https://issuer.example";
  claims.subject = "user-1";
  claims.audience = "client-id";
  claims.issued_at = REFERENCE_NOW;
  claims.expiration = REFERENCE_NOW + std::chrono::hours{1};
  claims.access_token = "the-access-token";
  claims.code = "the-code";
  const auto compact{sourcemeta::core::oidc_mint_id_token(
      claims, oct_private_key(), sourcemeta::core::JWSAlgorithm::HS512)};
  const auto token{sourcemeta::core::JWT::from(compact.value())};
  EXPECT_TRUE(token.has_value());

  sourcemeta::core::OIDCValidationOptions matching;
  matching.access_token = "the-access-token";
  matching.code = "the-code";
  matching.require_access_token_hash = true;
  matching.require_code_hash = true;
  EXPECT_TRUE(sourcemeta::core::oidc_validate_id_token(
                  token.value(), oct_key_set(), ALLOWED_HS512,
                  "https://issuer.example", "client-id", REFERENCE_NOW,
                  matching)
                  .has_value());

  auto wrong_access_token{matching};
  wrong_access_token.access_token = "the-wrong-access-token";
  EXPECT_FALSE(sourcemeta::core::oidc_validate_id_token(
                   token.value(), oct_key_set(), ALLOWED_HS512,
                   "https://issuer.example", "client-id", REFERENCE_NOW,
                   wrong_access_token)
                   .has_value());

  auto wrong_code{matching};
  wrong_code.code = "the-wrong-code";
  EXPECT_FALSE(sourcemeta::core::oidc_validate_id_token(
                   token.value(), oct_key_set(), ALLOWED_HS512,
                   "https://issuer.example", "client-id", REFERENCE_NOW,
                   wrong_code)
                   .has_value());
}

TEST(validate_requires_the_access_token_hash_when_configured) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::OIDCValidationOptions options;
  options.access_token = "the-access-token";
  options.require_access_token_hash = true;
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(identity.has_value());
}

TEST(validate_accepts_a_required_access_token_hash_when_present) {
  sourcemeta::core::OIDCIdTokenClaims claims;
  claims.issuer = "https://issuer.example";
  claims.subject = "user-1";
  claims.audience = "client-id";
  claims.issued_at = REFERENCE_NOW;
  claims.expiration = REFERENCE_NOW + std::chrono::hours{1};
  claims.access_token = "the-access-token";
  const auto compact{sourcemeta::core::oidc_mint_id_token(
      claims, oct_private_key(), sourcemeta::core::JWSAlgorithm::HS256)};
  const auto token{sourcemeta::core::JWT::from(compact.value())};
  EXPECT_TRUE(token.has_value());

  sourcemeta::core::OIDCValidationOptions options;
  options.access_token = "the-access-token";
  options.require_access_token_hash = true;
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_TRUE(identity.has_value());
  EXPECT_EQ(identity.value().subject, "user-1");
  EXPECT_EQ(identity.value().issuer, "https://issuer.example");
}

TEST(validate_rejects_a_required_access_token_hash_without_the_token) {
  sourcemeta::core::OIDCIdTokenClaims claims;
  claims.issuer = "https://issuer.example";
  claims.subject = "user-1";
  claims.audience = "client-id";
  claims.issued_at = REFERENCE_NOW;
  claims.expiration = REFERENCE_NOW + std::chrono::hours{1};
  claims.access_token = "the-access-token";
  const auto compact{sourcemeta::core::oidc_mint_id_token(
      claims, oct_private_key(), sourcemeta::core::JWSAlgorithm::HS256)};
  const auto token{sourcemeta::core::JWT::from(compact.value())};
  EXPECT_TRUE(token.has_value());
  EXPECT_TRUE(token.value().payload().defines("at_hash"));

  // The claim is present, but with no access token to verify it against a
  // required binding cannot be accepted unverified
  sourcemeta::core::OIDCValidationOptions options;
  options.require_access_token_hash = true;
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(identity.has_value());
}

TEST(validate_enforces_the_code_hash) {
  sourcemeta::core::OIDCIdTokenClaims claims;
  claims.issuer = "https://issuer.example";
  claims.subject = "user-1";
  claims.audience = "client-id";
  claims.issued_at = REFERENCE_NOW;
  claims.expiration = REFERENCE_NOW + std::chrono::hours{1};
  claims.code = "the-authorization-code";
  const auto compact{sourcemeta::core::oidc_mint_id_token(
      claims, oct_private_key(), sourcemeta::core::JWSAlgorithm::HS256)};
  const auto token{sourcemeta::core::JWT::from(compact.value())};
  EXPECT_TRUE(token.has_value());

  sourcemeta::core::OIDCValidationOptions mismatched;
  mismatched.code = "the-wrong-code";
  const auto rejected{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, mismatched)};
  EXPECT_FALSE(rejected.has_value());
}

TEST(validate_requires_the_code_hash_when_configured) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::OIDCValidationOptions options;
  options.code = "the-authorization-code";
  options.require_code_hash = true;
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(identity.has_value());
}

TEST(validate_rejects_a_required_code_hash_without_the_code) {
  sourcemeta::core::OIDCIdTokenClaims claims;
  claims.issuer = "https://issuer.example";
  claims.subject = "user-1";
  claims.audience = "client-id";
  claims.issued_at = REFERENCE_NOW;
  claims.expiration = REFERENCE_NOW + std::chrono::hours{1};
  claims.code = "the-authorization-code";
  const auto compact{sourcemeta::core::oidc_mint_id_token(
      claims, oct_private_key(), sourcemeta::core::JWSAlgorithm::HS256)};
  const auto token{sourcemeta::core::JWT::from(compact.value())};
  EXPECT_TRUE(token.has_value());
  EXPECT_TRUE(token.value().payload().defines("c_hash"));

  // The claim is present, but with no code to verify it against a required
  // binding cannot be accepted unverified
  sourcemeta::core::OIDCValidationOptions options;
  options.require_code_hash = true;
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(identity.has_value());
}

// OpenID Connect Core 1.0 Section 3.3.2.11 makes the code hash REQUIRED where
// an identity token is issued from the authorization endpoint alongside a code,
// so the binding has to be acceptable and not only refusable
TEST(validate_accepts_a_required_code_hash) {
  sourcemeta::core::OIDCIdTokenClaims claims;
  claims.issuer = "https://issuer.example";
  claims.subject = "user-1";
  claims.audience = "client-id";
  claims.issued_at = REFERENCE_NOW;
  claims.expiration = REFERENCE_NOW + std::chrono::hours{1};
  claims.code = "the-authorization-code";
  const auto compact{sourcemeta::core::oidc_mint_id_token(
      claims, oct_private_key(), sourcemeta::core::JWSAlgorithm::HS256)};
  const auto token{sourcemeta::core::JWT::from(compact.value())};
  EXPECT_TRUE(token.has_value());
  EXPECT_TRUE(token.value().payload().defines("c_hash"));

  sourcemeta::core::OIDCValidationOptions options;
  options.code = "the-authorization-code";
  options.require_code_hash = true;
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_TRUE(identity.has_value());
  EXPECT_EQ(identity.value().subject, "user-1");
  EXPECT_EQ(identity.value().issuer, "https://issuer.example");
  EXPECT_FALSE(identity.value().authentication_context_class.has_value());
  EXPECT_FALSE(identity.value().authentication_time.has_value());
}

TEST(validate_accepts_a_required_access_token_hash) {
  sourcemeta::core::OIDCIdTokenClaims claims;
  claims.issuer = "https://issuer.example";
  claims.subject = "user-1";
  claims.audience = "client-id";
  claims.issued_at = REFERENCE_NOW;
  claims.expiration = REFERENCE_NOW + std::chrono::hours{1};
  claims.access_token = "the-access-token";
  const auto compact{sourcemeta::core::oidc_mint_id_token(
      claims, oct_private_key(), sourcemeta::core::JWSAlgorithm::HS256)};
  const auto token{sourcemeta::core::JWT::from(compact.value())};
  EXPECT_TRUE(token.has_value());
  EXPECT_TRUE(token.value().payload().defines("at_hash"));

  sourcemeta::core::OIDCValidationOptions options;
  options.access_token = "the-access-token";
  options.require_access_token_hash = true;
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_TRUE(identity.has_value());
  EXPECT_EQ(identity.value().subject, "user-1");
  EXPECT_EQ(identity.value().issuer, "https://issuer.example");
  EXPECT_FALSE(identity.value().authentication_context_class.has_value());
  EXPECT_FALSE(identity.value().authentication_time.has_value());
}

// OpenID Connect Core 1.0 Section 2 gives the authorized party as a
// StringOrURI, so one that is no string carries no client identifier
TEST(validate_rejects_an_authorized_party_that_is_not_a_string) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "iat": 1699996400,
    "exp": 2000000000,
    "aud": [ "client-id", "other" ],
    "azp": 123
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  // The second audience is trusted here, so the refusal can only come from the
  // authorized party and not from the audience list
  const std::array<std::string_view, 1> trusted{{"other"}};
  sourcemeta::core::OIDCValidationOptions options;
  options.trusted_audiences = trusted;
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(identity.has_value());
}

// Section 2 says the authorized party carries the client identifier of
// the party the token was issued to, so another one is not this client
TEST(validate_rejects_an_authorized_party_naming_another_client) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "iat": 1699996400,
    "exp": 2000000000,
    "aud": [ "client-id", "other" ],
    "azp": "other"
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  // The second audience is trusted here, so the refusal can only come from the
  // authorized party and not from the audience list
  const std::array<std::string_view, 1> trusted{{"other"}};
  sourcemeta::core::OIDCValidationOptions options;
  options.trusted_audiences = trusted;
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(identity.has_value());
}

// The same shape with one audience, where the party is optional but is
// still read when it is written
TEST(validate_rejects_a_single_audience_authorized_party_that_is_not_a_string) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "iat": 1699996400,
    "exp": 2000000000,
    "aud": "client-id",
    "azp": 123
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW)};
  EXPECT_FALSE(identity.has_value());
}

// Section 3.1.3.7 step 11 compares the nonce to the one sent, which a
// value that is no string cannot be
TEST(validate_rejects_a_nonce_that_is_not_a_string) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "iat": 1699996400,
    "exp": 2000000000,
    "aud": "client-id",
    "nonce": 123
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::OIDCValidationOptions options;
  options.nonce = "n-0S6_WzA2Mj";

  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(identity.has_value());
}

// Section 2 gives the authentication context class reference as a
// String, so one that is no string is not a reference
TEST(validate_rejects_an_authentication_context_class_that_is_not_a_string) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "iat": 1699996400,
    "exp": 2000000000,
    "aud": "client-id",
    "acr": 123
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const std::array<std::string_view, 1> acceptable{
      {"urn:mace:incommon:iap:silver"}};
  sourcemeta::core::OIDCValidationOptions options;
  options.acceptable_authentication_context_classes = acceptable;

  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(identity.has_value());
}

// Section 3.3.2.11 gives the access token hash as the base64url of a
// digest, so a value that is no string is no hash
TEST(validate_rejects_an_access_token_hash_that_is_not_a_string) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "iat": 1699996400,
    "exp": 2000000000,
    "aud": "client-id",
    "at_hash": 123
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::OIDCValidationOptions options;
  options.access_token = "the-access-token";
  options.require_access_token_hash = true;

  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(identity.has_value());
}

TEST(parse_id_token_extracts_the_member) {
  const auto response{sourcemeta::core::parse_json(R"JSON({
    "access_token": "at",
    "token_type": "Bearer",
    "id_token": "eyJ.aaa.bbb"
  })JSON")};
  const auto id_token{sourcemeta::core::oidc_parse_id_token(response)};
  EXPECT_TRUE(id_token.has_value());
  EXPECT_EQ(id_token.value(), "eyJ.aaa.bbb");
}

TEST(parse_id_token_rejects_an_absent_member) {
  const auto response{sourcemeta::core::parse_json(R"JSON({
    "access_token": "at",
    "token_type": "Bearer"
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::oidc_parse_id_token(response).has_value());
}

TEST(parse_id_token_rejects_a_non_string_member) {
  const auto response{sourcemeta::core::parse_json(R"JSON({
    "id_token": 123
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::oidc_parse_id_token(response).has_value());
}

TEST(mint_embeds_a_code_hash) {
  sourcemeta::core::OIDCIdTokenClaims claims;
  claims.issuer = "https://issuer.example";
  claims.subject = "user-1";
  claims.audience = "client-id";
  claims.issued_at = REFERENCE_NOW;
  claims.expiration = REFERENCE_NOW + std::chrono::hours{1};
  claims.code = "the-authorization-code";
  const auto compact{sourcemeta::core::oidc_mint_id_token(
      claims, oct_private_key(), sourcemeta::core::JWSAlgorithm::HS256)};
  EXPECT_TRUE(compact.has_value());
  const auto token{sourcemeta::core::JWT::from(compact.value())};
  EXPECT_TRUE(token.has_value());
  EXPECT_EQ(token.value().payload(), sourcemeta::core::parse_json(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "iat": 1700000000,
    "exp": 1700003600,
    "c_hash": "-g-VLvioVgAH6fH6YzcqJQ"
  })JSON"));
  EXPECT_TRUE(sourcemeta::core::oidc_verify_token_hash(
      "the-authorization-code", sourcemeta::core::JWSAlgorithm::HS256,
      token.value().payload().at("c_hash").to_string()));
}

TEST(parse_id_token_rejects_a_non_object) {
  const sourcemeta::core::JSON response{"not an object"};
  EXPECT_FALSE(sourcemeta::core::oidc_parse_id_token(response).has_value());
}

TEST(parse_id_token_rejects_a_missing_member) {
  const auto response{sourcemeta::core::parse_json(R"JSON({
    "access_token": "abc"
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::oidc_parse_id_token(response).has_value());
}

TEST(mint_emits_optional_claims) {
  sourcemeta::core::OIDCIdTokenClaims claims;
  claims.issuer = "https://issuer.example";
  claims.subject = "user-1";
  claims.audience = "client-id";
  claims.issued_at = REFERENCE_NOW;
  claims.expiration = REFERENCE_NOW + std::chrono::hours{1};
  claims.authorized_party = "client-id";
  claims.authentication_context_class = "urn:mace:incommon:iap:silver";
  claims.authentication_time = REFERENCE_NOW - std::chrono::minutes{5};
  const auto compact{sourcemeta::core::oidc_mint_id_token(
      claims, oct_private_key(), sourcemeta::core::JWSAlgorithm::HS256)};
  EXPECT_TRUE(compact.has_value());

  const auto token{sourcemeta::core::JWT::from(compact.value())};
  EXPECT_TRUE(token.has_value());
  EXPECT_EQ(token.value().payload(), sourcemeta::core::parse_json(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "iat": 1700000000,
    "exp": 1700003600,
    "azp": "client-id",
    "acr": "urn:mace:incommon:iap:silver",
    "auth_time": 1699999700
  })JSON"));
}

TEST(validate_rejects_a_missing_acr_when_a_set_was_requested) {
  const auto compact{sign_id_token(id_token_issued_at(1699996400))};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::OIDCValidationOptions options;
  const std::array<std::string_view, 1> classes{{"urn:example:gold"}};
  options.acceptable_authentication_context_classes = classes;
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(identity.has_value());
}

TEST(validate_treats_an_overflowing_auth_time_as_absent) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "iat": 1699996400,
    "exp": 2000000000,
    "auth_time": 1e300
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::OIDCValidationOptions options;
  options.maximum_authentication_age = std::chrono::seconds{60};
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(identity.has_value());
}

TEST(validate_through_a_provider_accepts_a_valid_token) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::JWKSProvider provider{
      "https://issuer.example/jwks",
      [](const std::string_view)
          -> std::optional<sourcemeta::core::JWKSProvider::FetchResult> {
        return sourcemeta::core::JWKSProvider::FetchResult{
            .body = oct_key_set_document(), .max_age = std::nullopt};
      },
      sourcemeta::core::JWKSProvider::Options{}, [] { return REFERENCE_NOW; }};
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      provider, token.value(), ALLOWED_HS256, "https://issuer.example",
      "client-id")};
  EXPECT_TRUE(identity.has_value());
  EXPECT_EQ(identity.value().subject, "user-1");
  EXPECT_EQ(identity.value().issuer, "https://issuer.example");
}

TEST(validate_through_a_provider_rejects_a_wrong_issuer) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::JWKSProvider provider{
      "https://issuer.example/jwks",
      [](const std::string_view)
          -> std::optional<sourcemeta::core::JWKSProvider::FetchResult> {
        return sourcemeta::core::JWKSProvider::FetchResult{
            .body = oct_key_set_document(), .max_age = std::nullopt};
      },
      sourcemeta::core::JWKSProvider::Options{}, [] { return REFERENCE_NOW; }};
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      provider, token.value(), ALLOWED_HS256, "https://attacker.example",
      "client-id")};
  EXPECT_FALSE(identity.has_value());
}

// A trusted audience is looked for across the whole set, not only its first
// member
TEST(validate_accepts_an_audience_trusted_later_in_the_set) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": [ "client-id", "second" ],
    "azp": "client-id",
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const std::array<std::string_view, 2> trusted{{"other", "second"}};
  sourcemeta::core::OIDCValidationOptions options;
  options.trusted_audiences = trusted;
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_TRUE(identity.has_value());
  EXPECT_EQ(identity.value().subject, "user-1");
  EXPECT_EQ(identity.value().issuer, "https://issuer.example");
}

// OpenID Connect Core 1.0 Section 2 asks for an authorized party only where
// there is more than one audience, so an array naming the client alone needs
// none
TEST(validate_accepts_an_audience_array_of_one_without_an_authorized_party) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": [ "client-id" ],
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW)};
  EXPECT_TRUE(identity.has_value());
  EXPECT_EQ(identity.value().subject, "user-1");
  EXPECT_EQ(identity.value().issuer, "https://issuer.example");
}

TEST(validate_accepts_an_authorized_party_naming_the_client) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": [ "client-id", "other" ],
    "azp": "client-id",
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const std::array<std::string_view, 1> trusted{{"other"}};
  sourcemeta::core::OIDCValidationOptions options;
  options.trusted_audiences = trusted;
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_TRUE(identity.has_value());
  EXPECT_EQ(identity.value().subject, "user-1");
  EXPECT_EQ(identity.value().issuer, "https://issuer.example");
}

// RFC 7519 Section 2 gives a NumericDate as a number, so a claim of another
// type carries no time and is read as absent
TEST(validate_reads_a_non_numeric_authentication_time_as_absent) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "auth_time": "soon",
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW)};
  EXPECT_TRUE(identity.has_value());
  EXPECT_FALSE(identity.value().authentication_time.has_value());
}

// OpenID Connect Core 1.0 Section 3.3.2.11 binds the hash to the access token
// it was taken from, so there is nothing to check against without one
TEST(validate_rejects_a_required_access_token_hash_with_no_access_token) {
  sourcemeta::core::OIDCIdTokenClaims claims;
  claims.issuer = "https://issuer.example";
  claims.subject = "user-1";
  claims.audience = "client-id";
  claims.issued_at = REFERENCE_NOW;
  claims.expiration = REFERENCE_NOW + std::chrono::hours{1};
  claims.access_token = "the-access-token";
  const auto compact{sourcemeta::core::oidc_mint_id_token(
      claims, oct_private_key(), sourcemeta::core::JWSAlgorithm::HS256)};
  const auto token{sourcemeta::core::JWT::from(compact.value())};
  EXPECT_TRUE(token.has_value());

  sourcemeta::core::OIDCValidationOptions options;
  options.require_access_token_hash = true;
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(identity.has_value());
}

TEST(validate_rejects_an_unrequired_access_token_hash_that_is_not_a_string) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "at_hash": 1,
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::OIDCValidationOptions options;
  options.access_token = "the-access-token";
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(identity.has_value());
}

TEST(validate_rejects_a_required_code_hash_that_is_not_a_string) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "c_hash": 1,
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::OIDCValidationOptions options;
  options.code = "the-code";
  options.require_code_hash = true;
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(identity.has_value());
}

// Without a code to hash there is nothing the claim can be held against, so a
// present one is left alone
TEST(validate_leaves_a_code_hash_alone_when_no_code_is_given) {
  sourcemeta::core::OIDCIdTokenClaims claims;
  claims.issuer = "https://issuer.example";
  claims.subject = "user-1";
  claims.audience = "client-id";
  claims.issued_at = REFERENCE_NOW;
  claims.expiration = REFERENCE_NOW + std::chrono::hours{1};
  claims.code = "the-code";
  const auto compact{sourcemeta::core::oidc_mint_id_token(
      claims, oct_private_key(), sourcemeta::core::JWSAlgorithm::HS256)};
  const auto token{sourcemeta::core::JWT::from(compact.value())};
  EXPECT_TRUE(token.has_value());

  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW)};
  EXPECT_TRUE(identity.has_value());
  EXPECT_EQ(identity.value().subject, "user-1");
  EXPECT_EQ(identity.value().issuer, "https://issuer.example");
}

TEST(validate_rejects_a_code_hash_that_is_not_a_string_when_a_code_is_given) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "c_hash": 1,
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::OIDCValidationOptions options;
  options.code = "the-code";
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(identity.has_value());
}

TEST(validate_accepts_a_matching_code_hash_that_was_not_required) {
  sourcemeta::core::OIDCIdTokenClaims claims;
  claims.issuer = "https://issuer.example";
  claims.subject = "user-1";
  claims.audience = "client-id";
  claims.issued_at = REFERENCE_NOW;
  claims.expiration = REFERENCE_NOW + std::chrono::hours{1};
  claims.code = "the-code";
  const auto compact{sourcemeta::core::oidc_mint_id_token(
      claims, oct_private_key(), sourcemeta::core::JWSAlgorithm::HS256)};
  const auto token{sourcemeta::core::JWT::from(compact.value())};
  EXPECT_TRUE(token.has_value());

  sourcemeta::core::OIDCValidationOptions options;
  options.code = "the-code";
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_TRUE(identity.has_value());
  EXPECT_EQ(identity.value().subject, "user-1");
  EXPECT_EQ(identity.value().issuer, "https://issuer.example");
}

// The authentication context class is reported only where the claim carries a
// string, so one of another type leaves it unset
TEST(validate_leaves_a_non_string_context_class_unreported) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "acr": 1,
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW)};
  EXPECT_TRUE(identity.has_value());
  EXPECT_FALSE(identity.value().authentication_context_class.has_value());
}

// A single audience needs no authorized party, but one that is given is still
// held to naming the client
TEST(validate_accepts_a_single_audience_authorized_party_naming_the_client) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "azp": "client-id",
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW)};
  EXPECT_TRUE(identity.has_value());
  EXPECT_EQ(identity.value().subject, "user-1");
  EXPECT_EQ(identity.value().issuer, "https://issuer.example");
}

// A required binding has to match, not merely be present
TEST(validate_rejects_a_required_access_token_hash_that_does_not_match) {
  sourcemeta::core::OIDCIdTokenClaims claims;
  claims.issuer = "https://issuer.example";
  claims.subject = "user-1";
  claims.audience = "client-id";
  claims.issued_at = REFERENCE_NOW;
  claims.expiration = REFERENCE_NOW + std::chrono::hours{1};
  claims.access_token = "the-access-token";
  const auto compact{sourcemeta::core::oidc_mint_id_token(
      claims, oct_private_key(), sourcemeta::core::JWSAlgorithm::HS256)};
  const auto token{sourcemeta::core::JWT::from(compact.value())};
  EXPECT_TRUE(token.has_value());

  sourcemeta::core::OIDCValidationOptions options;
  options.access_token = "the-wrong-access-token";
  options.require_access_token_hash = true;
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(identity.has_value());
}

TEST(validate_rejects_a_required_code_hash_that_does_not_match) {
  sourcemeta::core::OIDCIdTokenClaims claims;
  claims.issuer = "https://issuer.example";
  claims.subject = "user-1";
  claims.audience = "client-id";
  claims.issued_at = REFERENCE_NOW;
  claims.expiration = REFERENCE_NOW + std::chrono::hours{1};
  claims.code = "the-code";
  const auto compact{sourcemeta::core::oidc_mint_id_token(
      claims, oct_private_key(), sourcemeta::core::JWSAlgorithm::HS256)};
  const auto token{sourcemeta::core::JWT::from(compact.value())};
  EXPECT_TRUE(token.has_value());

  sourcemeta::core::OIDCValidationOptions options;
  options.code = "the-wrong-code";
  options.require_code_hash = true;
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(identity.has_value());
}

// A value past what a double stands for cannot be read as one in the first
// place, which is a different refusal from a value that reads but names a time
// the clock cannot hold
TEST(validate_treats_an_auth_time_past_the_double_range_as_absent) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "auth_time": 1e400,
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::OIDCValidationOptions options;
  options.maximum_authentication_age = std::chrono::hours{2};
  const auto rejected{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(rejected.has_value());
}

// OpenID Connect Core 1.0 Section 2 makes the audience REQUIRED, so a token
// that names no audience at all is turned away rather than read as addressed
// to any client
TEST(validate_rejects_a_token_without_an_audience) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW)};
  EXPECT_FALSE(identity.has_value());
}

// RFC 8725 Section 3.1: the algorithm is taken from the allow-list rather than
// from the header, so an unsecured token whose claims are otherwise in order is
// turned away before any of them is trusted
TEST(validate_rejects_an_unsecured_token) {
  const std::string_view payload{R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "iat": 1699996400,
    "exp": 2000000000
  })JSON"};
  const auto compact{
      sourcemeta::core::base64url_encode(R"JSON({ "alg": "none" })JSON") + "." +
      sourcemeta::core::base64url_encode(payload) + "."};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  EXPECT_FALSE(token.value().algorithm().has_value());
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW)};
  EXPECT_FALSE(identity.has_value());
}

// An audience array carrying a member that is not a string is malformed
// whichever overload reads it, including the one that takes its keys from a
// provider
TEST(validate_through_a_provider_rejects_a_malformed_audience_array) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": [ "client-id", 123 ],
    "azp": "client-id",
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::JWKSProvider provider{
      "https://issuer.example/jwks",
      [](const std::string_view)
          -> std::optional<sourcemeta::core::JWKSProvider::FetchResult> {
        return sourcemeta::core::JWKSProvider::FetchResult{
            .body = oct_key_set_document(), .max_age = std::nullopt};
      },
      sourcemeta::core::JWKSProvider::Options{}, [] { return REFERENCE_NOW; }};
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      provider, token.value(), ALLOWED_HS256, "https://issuer.example",
      "client-id")};
  EXPECT_FALSE(identity.has_value());
}

// The audience stays REQUIRED whichever overload reads the token, including
// the one that takes its keys from a provider
TEST(validate_through_a_provider_rejects_a_token_without_an_audience) {
  const auto compact{sign_id_token(R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "iat": 1699996400,
    "exp": 2000000000
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::JWKSProvider provider{
      "https://issuer.example/jwks",
      [](const std::string_view)
          -> std::optional<sourcemeta::core::JWKSProvider::FetchResult> {
        return sourcemeta::core::JWKSProvider::FetchResult{
            .body = oct_key_set_document(), .max_age = std::nullopt};
      },
      sourcemeta::core::JWKSProvider::Options{}, [] { return REFERENCE_NOW; }};
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      provider, token.value(), ALLOWED_HS256, "https://issuer.example",
      "client-id")};
  EXPECT_FALSE(identity.has_value());
}

// An unsecured token is turned away through a provider too
TEST(validate_through_a_provider_rejects_an_unsecured_token) {
  const std::string_view payload{R"JSON({
    "iss": "https://issuer.example",
    "sub": "user-1",
    "aud": "client-id",
    "iat": 1699996400,
    "exp": 2000000000
  })JSON"};
  const auto compact{
      sourcemeta::core::base64url_encode(R"JSON({ "alg": "none" })JSON") + "." +
      sourcemeta::core::base64url_encode(payload) + "."};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  EXPECT_FALSE(token.value().algorithm().has_value());
  sourcemeta::core::JWKSProvider provider{
      "https://issuer.example/jwks",
      [](const std::string_view)
          -> std::optional<sourcemeta::core::JWKSProvider::FetchResult> {
        return sourcemeta::core::JWKSProvider::FetchResult{
            .body = oct_key_set_document(), .max_age = std::nullopt};
      },
      sourcemeta::core::JWKSProvider::Options{}, [] { return REFERENCE_NOW; }};
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      provider, token.value(), ALLOWED_HS256, "https://issuer.example",
      "client-id")};
  EXPECT_FALSE(identity.has_value());
}

// The validation options reach the checks through a provider, so the access
// token binding is enforced there as well
TEST(validate_through_a_provider_enforces_the_access_token_hash) {
  sourcemeta::core::OIDCIdTokenClaims claims;
  claims.issuer = "https://issuer.example";
  claims.subject = "user-1";
  claims.audience = "client-id";
  claims.issued_at = REFERENCE_NOW;
  claims.expiration = REFERENCE_NOW + std::chrono::hours{1};
  claims.access_token = "the-access-token";
  const auto compact{sourcemeta::core::oidc_mint_id_token(
      claims, oct_private_key(), sourcemeta::core::JWSAlgorithm::HS256)};
  const auto token{sourcemeta::core::JWT::from(compact.value())};
  EXPECT_TRUE(token.has_value());
  sourcemeta::core::JWKSProvider provider{
      "https://issuer.example/jwks",
      [](const std::string_view)
          -> std::optional<sourcemeta::core::JWKSProvider::FetchResult> {
        return sourcemeta::core::JWKSProvider::FetchResult{
            .body = oct_key_set_document(), .max_age = std::nullopt};
      },
      sourcemeta::core::JWKSProvider::Options{}, [] { return REFERENCE_NOW; }};

  sourcemeta::core::OIDCValidationOptions matching;
  matching.access_token = "the-access-token";
  const auto accepted{sourcemeta::core::oidc_validate_id_token(
      provider, token.value(), ALLOWED_HS256, "https://issuer.example",
      "client-id", matching)};
  EXPECT_TRUE(accepted.has_value());
  EXPECT_EQ(accepted.value().subject, "user-1");

  sourcemeta::core::OIDCValidationOptions mismatched;
  mismatched.access_token = "the-wrong-access-token";
  const auto rejected{sourcemeta::core::oidc_validate_id_token(
      provider, token.value(), ALLOWED_HS256, "https://issuer.example",
      "client-id", mismatched)};
  EXPECT_FALSE(rejected.has_value());
}

// An identity token can bind both an access token and a code, and with both
// bindings required each one is checked against what the caller holds
TEST(validate_accepts_both_required_bindings_when_both_match) {
  sourcemeta::core::OIDCIdTokenClaims claims;
  claims.issuer = "https://issuer.example";
  claims.subject = "user-1";
  claims.audience = "client-id";
  claims.issued_at = REFERENCE_NOW;
  claims.expiration = REFERENCE_NOW + std::chrono::hours{1};
  claims.access_token = "the-access-token";
  claims.code = "the-authorization-code";
  const auto compact{sourcemeta::core::oidc_mint_id_token(
      claims, oct_private_key(), sourcemeta::core::JWSAlgorithm::HS256)};
  const auto token{sourcemeta::core::JWT::from(compact.value())};
  EXPECT_TRUE(token.has_value());

  sourcemeta::core::OIDCValidationOptions options;
  options.access_token = "the-access-token";
  options.require_access_token_hash = true;
  options.code = "the-authorization-code";
  options.require_code_hash = true;
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_TRUE(identity.has_value());
  EXPECT_EQ(identity.value().subject, "user-1");
  EXPECT_EQ(identity.value().issuer, "https://issuer.example");
}

// Either binding failing refuses the token, even with the other one matching
TEST(validate_rejects_both_required_bindings_when_the_access_token_differs) {
  sourcemeta::core::OIDCIdTokenClaims claims;
  claims.issuer = "https://issuer.example";
  claims.subject = "user-1";
  claims.audience = "client-id";
  claims.issued_at = REFERENCE_NOW;
  claims.expiration = REFERENCE_NOW + std::chrono::hours{1};
  claims.access_token = "the-access-token";
  claims.code = "the-authorization-code";
  const auto compact{sourcemeta::core::oidc_mint_id_token(
      claims, oct_private_key(), sourcemeta::core::JWSAlgorithm::HS256)};
  const auto token{sourcemeta::core::JWT::from(compact.value())};
  EXPECT_TRUE(token.has_value());

  sourcemeta::core::OIDCValidationOptions options;
  options.access_token = "the-wrong-access-token";
  options.require_access_token_hash = true;
  options.code = "the-authorization-code";
  options.require_code_hash = true;
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(identity.has_value());
}

// The same holds when the code is the one that differs
TEST(validate_rejects_both_required_bindings_when_the_code_differs) {
  sourcemeta::core::OIDCIdTokenClaims claims;
  claims.issuer = "https://issuer.example";
  claims.subject = "user-1";
  claims.audience = "client-id";
  claims.issued_at = REFERENCE_NOW;
  claims.expiration = REFERENCE_NOW + std::chrono::hours{1};
  claims.access_token = "the-access-token";
  claims.code = "the-authorization-code";
  const auto compact{sourcemeta::core::oidc_mint_id_token(
      claims, oct_private_key(), sourcemeta::core::JWSAlgorithm::HS256)};
  const auto token{sourcemeta::core::JWT::from(compact.value())};
  EXPECT_TRUE(token.has_value());

  sourcemeta::core::OIDCValidationOptions options;
  options.access_token = "the-access-token";
  options.require_access_token_hash = true;
  options.code = "the-wrong-authorization-code";
  options.require_code_hash = true;
  const auto identity{sourcemeta::core::oidc_validate_id_token(
      token.value(), oct_key_set(), ALLOWED_HS256, "https://issuer.example",
      "client-id", REFERENCE_NOW, options)};
  EXPECT_FALSE(identity.has_value());
}
