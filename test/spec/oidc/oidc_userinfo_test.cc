#include <sourcemeta/core/crypto.h>
#include <sourcemeta/core/jose.h>
#include <sourcemeta/core/json.h>
#include <sourcemeta/core/oidc.h>
#include <sourcemeta/core/test.h>

#include <array>       // std::array
#include <string>      // std::string
#include <string_view> // std::string_view
#include <utility>     // std::move

static constexpr std::string_view OCT_JWK{R"JSON({
  "kty": "oct",
  "k": "AyM1SysPpbyDfgZld3umj1qzKObwVMkoqQ-EstJQLr_T-1qS0gZH75aKtMN3Yj0iPS4hcgUuTwjAzZr1Z9CAow"
})JSON"};

static auto oct_key_set() -> sourcemeta::core::JWKS {
  auto keys{sourcemeta::core::JSON::make_array()};
  keys.push_back(sourcemeta::core::parse_json(OCT_JWK));
  auto document{sourcemeta::core::JSON::make_object()};
  document.assign("keys", std::move(keys));
  return sourcemeta::core::JWKS::from(std::move(document)).value();
}

static auto sign_userinfo(const std::string_view payload) -> std::string {
  return sourcemeta::core::jwt_sign(
             sourcemeta::core::parse_json(R"JSON({ "alg": "HS256" })JSON"),
             sourcemeta::core::parse_json(payload),
             sourcemeta::core::JWKPrivate::from(
                 sourcemeta::core::parse_json(OCT_JWK))
                 .value())
      .value();
}

static constexpr std::array<sourcemeta::core::JWSAlgorithm, 1> ALLOWED_HS256{
    {sourcemeta::core::JWSAlgorithm::HS256}};

TEST(build_userinfo_ensures_the_subject) {
  const auto claims{
      sourcemeta::core::parse_json(R"JSON({ "email": "a@b.example" })JSON")};
  const auto document{sourcemeta::core::oidc_build_userinfo("user-1", claims)};
  EXPECT_EQ(document, sourcemeta::core::parse_json(R"JSON({
    "sub": "user-1",
    "email": "a@b.example"
  })JSON"));
}

TEST(build_userinfo_overrides_a_conflicting_subject) {
  const auto claims{
      sourcemeta::core::parse_json(R"JSON({ "sub": "attacker" })JSON")};
  const auto document{sourcemeta::core::oidc_build_userinfo("user-1", claims)};
  EXPECT_EQ(document.at("sub").to_string(), "user-1");
}

TEST(matches_subject_accepts_a_matching_response) {
  const auto userinfo{sourcemeta::core::parse_json(
      R"JSON({ "sub": "user-1", "email": "a@b.example" })JSON")};
  EXPECT_TRUE(
      sourcemeta::core::oidc_userinfo_matches_subject(userinfo, "user-1"));
}

TEST(matches_subject_rejects_a_substituted_response) {
  const auto userinfo{
      sourcemeta::core::parse_json(R"JSON({ "sub": "attacker" })JSON")};
  EXPECT_FALSE(
      sourcemeta::core::oidc_userinfo_matches_subject(userinfo, "user-1"));
}

TEST(matches_subject_rejects_a_missing_subject) {
  const auto userinfo{
      sourcemeta::core::parse_json(R"JSON({ "email": "a@b.example" })JSON")};
  EXPECT_FALSE(
      sourcemeta::core::oidc_userinfo_matches_subject(userinfo, "user-1"));
}

TEST(verify_userinfo_accepts_a_valid_signed_response) {
  const auto compact{sign_userinfo(R"JSON({
    "sub": "user-1",
    "iss": "https://issuer.example",
    "aud": "client-id",
    "email": "a@b.example"
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto claims{sourcemeta::core::oidc_verify_userinfo(
      token.value(), oct_key_set(), ALLOWED_HS256, "user-1",
      "https://issuer.example", "client-id")};
  EXPECT_TRUE(claims.has_value());
  EXPECT_EQ(claims.value(), sourcemeta::core::parse_json(R"JSON({
    "sub": "user-1",
    "iss": "https://issuer.example",
    "aud": "client-id",
    "email": "a@b.example"
  })JSON"));
}

TEST(verify_userinfo_rejects_a_missing_issuer) {
  const auto compact{sign_userinfo(R"JSON({
    "sub": "user-1",
    "aud": "client-id"
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto claims{sourcemeta::core::oidc_verify_userinfo(
      token.value(), oct_key_set(), ALLOWED_HS256, "user-1",
      "https://issuer.example", "client-id")};
  EXPECT_FALSE(claims.has_value());
}

TEST(verify_userinfo_rejects_a_missing_audience) {
  const auto compact{sign_userinfo(R"JSON({
    "sub": "user-1",
    "iss": "https://issuer.example"
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto claims{sourcemeta::core::oidc_verify_userinfo(
      token.value(), oct_key_set(), ALLOWED_HS256, "user-1",
      "https://issuer.example", "client-id")};
  EXPECT_FALSE(claims.has_value());
}

TEST(verify_userinfo_rejects_a_missing_issuer_and_audience) {
  const auto compact{
      sign_userinfo(R"JSON({ "sub": "user-1", "email": "a@b.example" })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto claims{sourcemeta::core::oidc_verify_userinfo(
      token.value(), oct_key_set(), ALLOWED_HS256, "user-1",
      "https://issuer.example", "client-id")};
  EXPECT_FALSE(claims.has_value());
}

TEST(verify_userinfo_rejects_a_substituted_subject) {
  const auto compact{sign_userinfo(R"JSON({ "sub": "attacker" })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto claims{sourcemeta::core::oidc_verify_userinfo(
      token.value(), oct_key_set(), ALLOWED_HS256, "user-1",
      "https://issuer.example", "client-id")};
  EXPECT_FALSE(claims.has_value());
}

// A header naming a key the set carries by that identifier is verified
// against that key and returns the claims
TEST(verify_userinfo_accepts_a_kid_naming_a_key_in_the_set) {
  const auto compact{sourcemeta::core::jwt_sign(
      sourcemeta::core::parse_json(
          R"JSON({ "alg": "HS256", "kid": "k1" })JSON"),
      sourcemeta::core::parse_json(R"JSON({
        "sub": "user-1",
        "iss": "https://issuer.example",
        "aud": "client-id",
        "email": "a@b.example"
      })JSON"),
      sourcemeta::core::JWKPrivate::from(sourcemeta::core::parse_json(OCT_JWK))
          .value())};
  const auto token{sourcemeta::core::JWT::from(compact.value())};
  EXPECT_TRUE(token.has_value());

  auto keys{sourcemeta::core::JSON::make_array()};
  auto key{sourcemeta::core::parse_json(OCT_JWK)};
  key.assign("kid", sourcemeta::core::JSON{"k1"});
  keys.push_back(std::move(key));
  auto document{sourcemeta::core::JSON::make_object()};
  document.assign("keys", std::move(keys));
  const auto key_set{sourcemeta::core::JWKS::from(std::move(document))};
  EXPECT_TRUE(key_set.has_value());

  const auto claims{sourcemeta::core::oidc_verify_userinfo(
      token.value(), key_set.value(), ALLOWED_HS256, "user-1",
      "https://issuer.example", "client-id")};
  EXPECT_TRUE(claims.has_value());
  EXPECT_EQ(claims.value(), sourcemeta::core::parse_json(R"JSON({
    "sub": "user-1",
    "iss": "https://issuer.example",
    "aud": "client-id",
    "email": "a@b.example"
  })JSON"));
}

// Without a key identifier every key in the set is tried, so a response
// signed by a key that follows a non-matching one is still verified
TEST(verify_userinfo_tries_every_key_without_a_key_identifier) {
  const auto compact{sign_userinfo(R"JSON({
    "sub": "user-1",
    "iss": "https://issuer.example",
    "aud": "client-id"
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());

  auto keys{sourcemeta::core::JSON::make_array()};
  keys.push_back(sourcemeta::core::parse_json(R"JSON({
    "kty": "oct",
    "k": "b3RoZXItc2VjcmV0LXZhbHVlLXRoYXQtaXMtbG9uZy1lbm91Z2gtMzI"
  })JSON"));
  keys.push_back(sourcemeta::core::parse_json(OCT_JWK));
  auto document{sourcemeta::core::JSON::make_object()};
  document.assign("keys", std::move(keys));
  const auto key_set{sourcemeta::core::JWKS::from(std::move(document))};
  EXPECT_TRUE(key_set.has_value());

  const auto claims{sourcemeta::core::oidc_verify_userinfo(
      token.value(), key_set.value(), ALLOWED_HS256, "user-1",
      "https://issuer.example", "client-id")};
  EXPECT_TRUE(claims.has_value());
  EXPECT_EQ(claims.value(), sourcemeta::core::parse_json(R"JSON({
    "sub": "user-1",
    "iss": "https://issuer.example",
    "aud": "client-id"
  })JSON"));
}

TEST(verify_userinfo_rejects_an_unknown_kid) {
  // The key set carries no key identifier, so a response naming one is not
  // accepted on the strength of another key verifying its signature
  const auto compact{sourcemeta::core::jwt_sign(
      sourcemeta::core::parse_json(
          R"JSON({ "alg": "HS256", "kid": "unknown" })JSON"),
      sourcemeta::core::parse_json(R"JSON({
        "sub": "user-1",
        "iss": "https://issuer.example",
        "aud": "client-id"
      })JSON"),
      sourcemeta::core::JWKPrivate::from(sourcemeta::core::parse_json(OCT_JWK))
          .value())};
  const auto token{sourcemeta::core::JWT::from(compact.value())};
  EXPECT_TRUE(token.has_value());
  const auto claims{sourcemeta::core::oidc_verify_userinfo(
      token.value(), oct_key_set(), ALLOWED_HS256, "user-1",
      "https://issuer.example", "client-id")};
  EXPECT_FALSE(claims.has_value());
}

TEST(verify_userinfo_rejects_an_algorithm_outside_the_allow_list) {
  const auto compact{sign_userinfo(R"JSON({
    "sub": "user-1",
    "iss": "https://issuer.example",
    "aud": "client-id"
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const std::array<sourcemeta::core::JWSAlgorithm, 1> only_rs256{
      {sourcemeta::core::JWSAlgorithm::RS256}};
  const auto claims{sourcemeta::core::oidc_verify_userinfo(
      token.value(), oct_key_set(), only_rs256, "user-1",
      "https://issuer.example", "client-id")};
  EXPECT_FALSE(claims.has_value());
}

// An empty allow-list admits no algorithm, so even a response that verifies
// under the file's key set is refused
TEST(verify_userinfo_rejects_every_algorithm_with_an_empty_allow_list) {
  const auto compact{sign_userinfo(R"JSON({
    "sub": "user-1",
    "iss": "https://issuer.example",
    "aud": "client-id"
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto claims{sourcemeta::core::oidc_verify_userinfo(
      token.value(), oct_key_set(), {}, "user-1", "https://issuer.example",
      "client-id")};
  EXPECT_FALSE(claims.has_value());
}

TEST(verify_userinfo_accepts_a_matching_issuer_and_audience) {
  const auto compact{sign_userinfo(R"JSON({
    "sub": "user-1",
    "iss": "https://issuer.example",
    "aud": "client-id"
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto claims{sourcemeta::core::oidc_verify_userinfo(
      token.value(), oct_key_set(), ALLOWED_HS256, "user-1",
      "https://issuer.example", "client-id")};
  EXPECT_TRUE(claims.has_value());
}

TEST(verify_userinfo_accepts_an_audience_array_containing_the_client) {
  const auto compact{sign_userinfo(R"JSON({
    "sub": "user-1",
    "iss": "https://issuer.example",
    "aud": [ "other-client", "client-id" ]
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto claims{sourcemeta::core::oidc_verify_userinfo(
      token.value(), oct_key_set(), ALLOWED_HS256, "user-1",
      "https://issuer.example", "client-id")};
  EXPECT_TRUE(claims.has_value());
}

TEST(verify_userinfo_rejects_a_wrong_issuer) {
  const auto compact{sign_userinfo(R"JSON({
    "sub": "user-1",
    "iss": "https://attacker.example",
    "aud": "client-id"
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto claims{sourcemeta::core::oidc_verify_userinfo(
      token.value(), oct_key_set(), ALLOWED_HS256, "user-1",
      "https://issuer.example", "client-id")};
  EXPECT_FALSE(claims.has_value());
}

TEST(verify_userinfo_rejects_a_non_string_issuer) {
  const auto compact{sign_userinfo(R"JSON({
    "sub": "user-1",
    "iss": 42,
    "aud": "client-id"
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto claims{sourcemeta::core::oidc_verify_userinfo(
      token.value(), oct_key_set(), ALLOWED_HS256, "user-1",
      "https://issuer.example", "client-id")};
  EXPECT_FALSE(claims.has_value());
}

TEST(verify_userinfo_rejects_an_audience_for_another_client) {
  const auto compact{sign_userinfo(R"JSON({
    "sub": "user-1",
    "iss": "https://issuer.example",
    "aud": "other-client"
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto claims{sourcemeta::core::oidc_verify_userinfo(
      token.value(), oct_key_set(), ALLOWED_HS256, "user-1",
      "https://issuer.example", "client-id")};
  EXPECT_FALSE(claims.has_value());
}

TEST(build_userinfo_from_non_object_additional_claims) {
  const sourcemeta::core::JSON additional{nullptr};
  const auto result{sourcemeta::core::oidc_build_userinfo("alice", additional)};
  auto expected{sourcemeta::core::JSON::make_object()};
  expected.assign("sub", sourcemeta::core::JSON{"alice"});
  EXPECT_EQ(result, expected);
}

TEST(userinfo_matches_subject_from_a_non_object) {
  const sourcemeta::core::JSON userinfo{nullptr};
  EXPECT_FALSE(
      sourcemeta::core::oidc_userinfo_matches_subject(userinfo, "alice"));
}

// OpenID Connect Core 1.0 Section 2 requires the subject to be a string, on
// both sides of the comparison of Section 5.3.2
TEST(matches_subject_rejects_a_subject_of_another_type) {
  const auto userinfo{sourcemeta::core::parse_json(R"JSON({ "sub": 1 })JSON")};
  EXPECT_FALSE(
      sourcemeta::core::oidc_userinfo_matches_subject(userinfo, "user-1"));
}

TEST(merge_claims_rejects_an_id_token_subject_of_another_type) {
  const auto id_token{sourcemeta::core::parse_json(R"JSON({ "sub": 1 })JSON")};
  const auto userinfo{
      sourcemeta::core::parse_json(R"JSON({ "sub": "user-1" })JSON")};
  EXPECT_FALSE(
      sourcemeta::core::oidc_merge_claims(id_token, userinfo).has_value());
}

TEST(merge_claims_keeps_aggregated_claims_of_the_id_token) {
  const auto id_token{sourcemeta::core::parse_json(R"JSON({
    "sub": "user-1",
    "_claim_sources": { "src1": { "JWT": "eyJ.aaa.bbb" } }
  })JSON")};
  const auto userinfo{sourcemeta::core::parse_json(R"JSON({
    "sub": "user-1",
    "_claim_names": { "email": "src2" },
    "_claim_sources": { "src2": { "JWT": "eyJ.ccc.ddd" } }
  })JSON")};
  const auto claims{sourcemeta::core::oidc_merge_claims(id_token, userinfo)};
  EXPECT_TRUE(claims.has_value());
  EXPECT_EQ(claims.value(), id_token);
}

TEST(merge_claims_refuses_half_of_an_aggregated_pair) {
  const auto id_token{
      sourcemeta::core::parse_json(R"JSON({ "sub": "user-1" })JSON")};
  const auto userinfo{sourcemeta::core::parse_json(R"JSON({
    "sub": "user-1",
    "_claim_names": { "email": "src1" }
  })JSON")};
  const auto claims{sourcemeta::core::oidc_merge_claims(id_token, userinfo)};
  EXPECT_TRUE(claims.has_value());
  EXPECT_EQ(claims.value(), id_token);
}

// RFC 8725 Section 3.1: the algorithm is taken from the allow-list rather than
// from the header, so an unsecured response whose claims are otherwise in order
// is turned away before any of them is used
TEST(verify_userinfo_rejects_an_unsecured_response) {
  const std::string_view payload{R"JSON({
    "sub": "user-1",
    "iss": "https://issuer.example",
    "aud": "client-id",
    "email": "a@b.example"
  })JSON"};
  const auto compact{
      sourcemeta::core::base64url_encode(R"JSON({ "alg": "none" })JSON") + "." +
      sourcemeta::core::base64url_encode(payload) + "."};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  EXPECT_FALSE(token.value().algorithm().has_value());
  const auto claims{sourcemeta::core::oidc_verify_userinfo(
      token.value(), oct_key_set(), ALLOWED_HS256, "user-1",
      "https://issuer.example", "client-id")};
  EXPECT_FALSE(claims.has_value());
}

// The same holds for a header naming an algorithm this library has no
// implementation of, which reads as no algorithm at all
TEST(verify_userinfo_rejects_an_unrecognized_algorithm) {
  const std::string_view payload{R"JSON({
    "sub": "user-1",
    "iss": "https://issuer.example",
    "aud": "client-id",
    "email": "a@b.example"
  })JSON"};
  const auto compact{
      sourcemeta::core::base64url_encode(R"JSON({ "alg": "XS256" })JSON") +
      "." + sourcemeta::core::base64url_encode(payload) + "." +
      sourcemeta::core::base64url_encode("signature")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  EXPECT_FALSE(token.value().algorithm().has_value());
  const auto claims{sourcemeta::core::oidc_verify_userinfo(
      token.value(), oct_key_set(), ALLOWED_HS256, "user-1",
      "https://issuer.example", "client-id")};
  EXPECT_FALSE(claims.has_value());
}

// OpenID Connect Core 1.0 Section 5.3.2: the sub must match the ID Token sub,
// which a response that is otherwise in order still fails on its own
TEST(
    verify_userinfo_rejects_a_substituted_subject_beside_a_valid_issuer_and_audience) {
  const auto compact{sign_userinfo(R"JSON({
    "sub": "attacker",
    "iss": "https://issuer.example",
    "aud": "client-id",
    "email": "a@b.example"
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto claims{sourcemeta::core::oidc_verify_userinfo(
      token.value(), oct_key_set(), ALLOWED_HS256, "user-1",
      "https://issuer.example", "client-id")};
  EXPECT_FALSE(claims.has_value());
}

// The same holds for a response that carries no sub at all
TEST(
    verify_userinfo_rejects_a_missing_subject_beside_a_valid_issuer_and_audience) {
  const auto compact{sign_userinfo(R"JSON({
    "iss": "https://issuer.example",
    "aud": "client-id",
    "email": "a@b.example"
  })JSON")};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto claims{sourcemeta::core::oidc_verify_userinfo(
      token.value(), oct_key_set(), ALLOWED_HS256, "user-1",
      "https://issuer.example", "client-id")};
  EXPECT_FALSE(claims.has_value());
}
