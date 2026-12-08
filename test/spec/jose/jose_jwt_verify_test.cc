#include <sourcemeta/core/jose.h>
#include <sourcemeta/core/json.h>
#include <sourcemeta/core/test.h>

#include <array>       // std::array
#include <chrono>      // std::chrono::system_clock, std::chrono::seconds
#include <optional>    // std::nullopt
#include <string>      // std::string
#include <string_view> // std::string_view

// The signed token is the RS256 worked example from RFC 7515 Appendix A.2. Its
// payload is expired and carries no audience, so the success path can only be
// exercised up to the claim checks. The failure scenarios follow jwt-cpp
// (https://github.com/Thalhammer/jwt-cpp)

namespace {
constexpr std::string_view RS256_TOKEN{
    "eyJhbGciOiJSUzI1NiJ9."
    "eyJpc3MiOiJqb2UiLA0KICJleHAiOjEzMDA4MTkzODAsDQogImh0dHA6Ly9leGFtcGxlLmNvbS"
    "9pc19yb290Ijp0cnVlfQ.cC4hiUPoj9Eetdgtv3hF80EGrhuB__"
    "dzERat0XF9g2VtQgr9PJbu3XOiZj5RZmh7AAuHIm4Bh-0Qc_lF5YKt_"
    "O8W2Fp5jujGbds9uJdbF9CUAr7t1dnZcAcQjbKBYNX4BAynRFdiuB--f_"
    "nZLgrnbyTyWzO75vRK5h6xBArLIARNPvkSjtQBMHlb1L07Qe7K0GarZRmB_eSN9383LcOLn6_"
    "dO--xi12jzDwusC-"
    "eOkHWEsqtFZESc6BfI7noOPqvhJ1phCnvWh6IeYI2w9QOYEUipUTI8np6LbgGY9Fs98rqVt5AX"
    "LIhWkWywlVmtVrBp0igcN_IoypGlUPQGe77Rw"};
constexpr std::string_view RS256_TOKEN_WITH_KEY_ID{
    "eyJhbGciOiJSUzI1NiIsImtpZCI6ImsxIn0."
    "eyJpc3MiOiJqb2UiLA0KICJleHAiOjEzMDA4MTkzODAsDQogImh0dHA6Ly9leGFtcGxlLmNvbS"
    "9pc19yb290Ijp0cnVlfQ.cC4hiUPoj9Eetdgtv3hF80EGrhuB__"
    "dzERat0XF9g2VtQgr9PJbu3XOiZj5RZmh7AAuHIm4Bh-0Qc_lF5YKt_"
    "O8W2Fp5jujGbds9uJdbF9CUAr7t1dnZcAcQjbKBYNX4BAynRFdiuB--f_"
    "nZLgrnbyTyWzO75vRK5h6xBArLIARNPvkSjtQBMHlb1L07Qe7K0GarZRmB_eSN9383LcOLn6_"
    "dO--xi12jzDwusC-"
    "eOkHWEsqtFZESc6BfI7noOPqvhJ1phCnvWh6IeYI2w9QOYEUipUTI8np6LbgGY9Fs98rqVt5AX"
    "LIhWkWywlVmtVrBp0igcN_IoypGlUPQGe77Rw"};
constexpr std::string_view RSA_KEYS{
    R"JSON({ "keys": [ { "kty": "RSA", "n": "ofgWCuLjybRlzo0tZWJjNiuSfb4p4fAkd_wWJcyQoTbji9k0l8W26mPddxHmfHQp-Vaw-4qPCJrcS2mJPMEzP1Pt0Bm4d4QlL-yRT-SFd2lZS-pCgNMsD1W_YpRPEwOWvG6b32690r2jZ47soMZo9wGzjb_7OMg0LOL-bSf63kpaSHSXndS5z5rexMdbBYUsLA9e-KXBdQOS-UTo7WTBEMa2R2CapHg665xsmtdVMTBQY4uDZlxvb3qCo5ZwKh9kG4LT6_I5IhlJH7aGhyxXFvUK-DWNmoudF8NAco9_h9iaGNj8q2ethFkMLs91kzk2PAcDTW9gb54h4FRWyuXpoQ", "e": "AQAB" } ] })JSON"};
constexpr std::string_view RSA_KEYS_KEY_ID_K1{
    R"JSON({ "keys": [ { "kty": "RSA", "n": "ofgWCuLjybRlzo0tZWJjNiuSfb4p4fAkd_wWJcyQoTbji9k0l8W26mPddxHmfHQp-Vaw-4qPCJrcS2mJPMEzP1Pt0Bm4d4QlL-yRT-SFd2lZS-pCgNMsD1W_YpRPEwOWvG6b32690r2jZ47soMZo9wGzjb_7OMg0LOL-bSf63kpaSHSXndS5z5rexMdbBYUsLA9e-KXBdQOS-UTo7WTBEMa2R2CapHg665xsmtdVMTBQY4uDZlxvb3qCo5ZwKh9kG4LT6_I5IhlJH7aGhyxXFvUK-DWNmoudF8NAco9_h9iaGNj8q2ethFkMLs91kzk2PAcDTW9gb54h4FRWyuXpoQ", "e": "AQAB", "kid": "k1" } ] })JSON"};
constexpr std::string_view RSA_KEYS_KEY_ID_OTHER{
    R"JSON({ "keys": [ { "kty": "RSA", "n": "ofgWCuLjybRlzo0tZWJjNiuSfb4p4fAkd_wWJcyQoTbji9k0l8W26mPddxHmfHQp-Vaw-4qPCJrcS2mJPMEzP1Pt0Bm4d4QlL-yRT-SFd2lZS-pCgNMsD1W_YpRPEwOWvG6b32690r2jZ47soMZo9wGzjb_7OMg0LOL-bSf63kpaSHSXndS5z5rexMdbBYUsLA9e-KXBdQOS-UTo7WTBEMa2R2CapHg665xsmtdVMTBQY4uDZlxvb3qCo5ZwKh9kG4LT6_I5IhlJH7aGhyxXFvUK-DWNmoudF8NAco9_h9iaGNj8q2ethFkMLs91kzk2PAcDTW9gb54h4FRWyuXpoQ", "e": "AQAB", "kid": "other" } ] })JSON"};
constexpr std::string_view ELLIPTIC_CURVE_KEYS{
    R"JSON({ "keys": [ { "kty": "EC", "crv": "P-256", "x": "f83OJ3D2xF1Bg8vub9tLe1gHMzV76e8Tus9uPHvRVEU", "y": "x_FEzRu9m36HLN_tue659LNpXW6pCyStikYjKIWI5a0" } ] })JSON"};
constexpr std::string_view SIGNED_TOKEN{
    "eyJhbGciOiJSUzI1NiIsInR5cCI6ImF0K2p3dCJ9."
    "eyJpc3MiOiJhY21lIiwiYXVkIjoiY2xpZW50IiwiZXhwIjoyMDAwMDAwMDAwfQ."
    "U3ZBo7MvSW0U099gJ_"
    "vIA5T8HJ2XnKSzYmqkx7SDxgxQfmxQyu3QZIeKT68AAH7wQjWRvNWQ7f3Es57UUNUQAMs-"
    "z5TWlVBKtYZf5ZcbYqc4KrQ-ApwpjoFGJxurnd1R_"
    "tz02WssnvrZNKnxNPuGoYIkJKNCl59yLFJwRLf3nK_Jcxs-"
    "1m2MvKsm647PuXqhYOKlZkHOvkIV0RV8cLJ56_gDVjj7TlKQgwbTdW_"
    "71QLwLWRFGftU2EAWuqayTSpPeUA6kB4sfn7JNsweqDs7uev30m6y8BE9uzwzHuuovaN1cZz0o"
    "TAGXcx64sfbPs6HEMp5_FoU0SccxArAbnHSjA"};
// The RFC 7515 Appendix A.1 example symmetric key
constexpr std::string_view OCT_JWK{
    R"JSON({"kty":"oct","k":"AyM1SysPpbyDfgZld3umj1qzKObwVMkoqQ-EstJQLr_T-1qS0gZH75aKtMN3Yj0iPS4hcgUuTwjAzZr1Z9CAow"})JSON"};
constexpr std::string_view SIGNED_KEYS{
    R"JSON({ "keys": [ { "kty": "RSA", "n": "oHTpl-jfNfBuXmBp58sW8s_77UP6j2jA0mjjKjhDkxhp7Agk-xLNGgfPCS_bjdZ6YU6FGeab8uVjkSgo9_0OCJUaF4vzEGwXmNuGawANxnZtiYjWvbJlq-2mn_L7rsqGQcSkMmyM0g4aX7dF8wB6DVrXShJ78fcrNtpeoU72YGEdjehA8qVclDFwBdpCGynxxnWJePk72lQb6gkVMqKMc3jBF8GkWf8oP_sjss-fpOjSUMR1c8_0JlTYWO46KWOZa0EO2t8H1V3imMyzbhoxRd_qZHmo46gJkG-ZdebjX0vGQllaCwu0z4kLcXIfAZhqPEkdssDGhC_txwJuhaPDFQ", "e": "AQAB" } ] })JSON"};
} // namespace

TEST(algorithm_not_allowed) {
  const auto token{sourcemeta::core::JWT::from(RS256_TOKEN)};
  EXPECT_TRUE(token.has_value());
  const auto keys{
      sourcemeta::core::JWKS::from(sourcemeta::core::parse_json(RSA_KEYS))};
  EXPECT_TRUE(keys.has_value());
  const std::array<sourcemeta::core::JWSAlgorithm, 1> allowed{
      {sourcemeta::core::JWSAlgorithm::ES256}};
  const auto error{sourcemeta::core::jwt_verify(
      token.value(), keys.value(), allowed, "joe", "client",
      std::chrono::system_clock::from_time_t(1300000000), {}, std::nullopt,
      std::nullopt)};
  EXPECT_TRUE(error.has_value());
  EXPECT_EQ(error.value(),
            sourcemeta::core::JWTVerificationError::AlgorithmNotAllowed);
}

TEST(unknown_key_by_identifier) {
  const auto token{sourcemeta::core::JWT::from(RS256_TOKEN_WITH_KEY_ID)};
  EXPECT_TRUE(token.has_value());
  const auto keys{sourcemeta::core::JWKS::from(
      sourcemeta::core::parse_json(RSA_KEYS_KEY_ID_OTHER))};
  EXPECT_TRUE(keys.has_value());
  const std::array<sourcemeta::core::JWSAlgorithm, 1> allowed{
      {sourcemeta::core::JWSAlgorithm::RS256}};
  const auto error{sourcemeta::core::jwt_verify(
      token.value(), keys.value(), allowed, "joe", "client",
      std::chrono::system_clock::from_time_t(1300000000), {}, std::nullopt,
      std::nullopt)};
  EXPECT_TRUE(error.has_value());
  EXPECT_EQ(error.value(), sourcemeta::core::JWTVerificationError::UnknownKey);
}

TEST(unknown_key_no_compatible_key) {
  const auto token{sourcemeta::core::JWT::from(RS256_TOKEN)};
  EXPECT_TRUE(token.has_value());
  const auto keys{sourcemeta::core::JWKS::from(
      sourcemeta::core::parse_json(ELLIPTIC_CURVE_KEYS))};
  EXPECT_TRUE(keys.has_value());
  const std::array<sourcemeta::core::JWSAlgorithm, 1> allowed{
      {sourcemeta::core::JWSAlgorithm::RS256}};
  const auto error{sourcemeta::core::jwt_verify(
      token.value(), keys.value(), allowed, "joe", "client",
      std::chrono::system_clock::from_time_t(1300000000), {}, std::nullopt,
      std::nullopt)};
  EXPECT_TRUE(error.has_value());
  EXPECT_EQ(error.value(), sourcemeta::core::JWTVerificationError::UnknownKey);
}

TEST(signature_failure) {
  const auto token{sourcemeta::core::JWT::from(RS256_TOKEN_WITH_KEY_ID)};
  EXPECT_TRUE(token.has_value());
  const auto keys{sourcemeta::core::JWKS::from(
      sourcemeta::core::parse_json(RSA_KEYS_KEY_ID_K1))};
  EXPECT_TRUE(keys.has_value());
  const std::array<sourcemeta::core::JWSAlgorithm, 1> allowed{
      {sourcemeta::core::JWSAlgorithm::RS256}};
  const auto error{sourcemeta::core::jwt_verify(
      token.value(), keys.value(), allowed, "joe", "client",
      std::chrono::system_clock::from_time_t(1300000000), {}, std::nullopt,
      std::nullopt)};
  EXPECT_TRUE(error.has_value());
  EXPECT_EQ(error.value(), sourcemeta::core::JWTVerificationError::Signature);
}

TEST(valid_signature_reaches_audience_check) {
  const auto token{sourcemeta::core::JWT::from(RS256_TOKEN)};
  EXPECT_TRUE(token.has_value());
  const auto keys{
      sourcemeta::core::JWKS::from(sourcemeta::core::parse_json(RSA_KEYS))};
  EXPECT_TRUE(keys.has_value());
  const std::array<sourcemeta::core::JWSAlgorithm, 1> allowed{
      {sourcemeta::core::JWSAlgorithm::RS256}};
  const auto error{sourcemeta::core::jwt_verify(
      token.value(), keys.value(), allowed, "joe", "client",
      std::chrono::system_clock::from_time_t(1300000000), {}, std::nullopt,
      std::nullopt)};
  EXPECT_TRUE(error.has_value());
  EXPECT_EQ(error.value(), sourcemeta::core::JWTVerificationError::Audience);
}

TEST(issuer_mismatch_after_valid_signature) {
  const auto token{sourcemeta::core::JWT::from(RS256_TOKEN)};
  EXPECT_TRUE(token.has_value());
  const auto keys{
      sourcemeta::core::JWKS::from(sourcemeta::core::parse_json(RSA_KEYS))};
  EXPECT_TRUE(keys.has_value());
  const std::array<sourcemeta::core::JWSAlgorithm, 1> allowed{
      {sourcemeta::core::JWSAlgorithm::RS256}};
  const auto error{sourcemeta::core::jwt_verify(
      token.value(), keys.value(), allowed, "wrong", "client",
      std::chrono::system_clock::from_time_t(1300000000), {}, std::nullopt,
      std::nullopt)};
  EXPECT_TRUE(error.has_value());
  EXPECT_EQ(error.value(), sourcemeta::core::JWTVerificationError::Issuer);
}

TEST(type_required_but_absent) {
  const auto token{sourcemeta::core::JWT::from(RS256_TOKEN)};
  EXPECT_TRUE(token.has_value());
  const auto keys{
      sourcemeta::core::JWKS::from(sourcemeta::core::parse_json(RSA_KEYS))};
  EXPECT_TRUE(keys.has_value());
  const std::array<sourcemeta::core::JWSAlgorithm, 1> allowed{
      {sourcemeta::core::JWSAlgorithm::RS256}};
  const auto error{sourcemeta::core::jwt_verify(
      token.value(), keys.value(), allowed, "joe", "client",
      std::chrono::system_clock::from_time_t(1300000000),
      std::chrono::seconds{0}, std::nullopt, "at+jwt")};
  EXPECT_TRUE(error.has_value());
  EXPECT_EQ(error.value(), sourcemeta::core::JWTVerificationError::Type);
}

// The signed token below is generated locally with OpenSSL (RS256, header
// typ "at+jwt", unexpired issuer and audience claims), since no RFC worked
// example pairs a valid signature with verifiable claims and an explicit type
TEST(valid) {
  const auto token{sourcemeta::core::JWT::from(SIGNED_TOKEN)};
  EXPECT_TRUE(token.has_value());
  const auto keys{
      sourcemeta::core::JWKS::from(sourcemeta::core::parse_json(SIGNED_KEYS))};
  EXPECT_TRUE(keys.has_value());
  const std::array<sourcemeta::core::JWSAlgorithm, 1> allowed{
      {sourcemeta::core::JWSAlgorithm::RS256}};
  const auto error{sourcemeta::core::jwt_verify(
      token.value(), keys.value(), allowed, "acme", "client",
      std::chrono::system_clock::from_time_t(1000000000), {}, std::nullopt,
      std::nullopt)};
  EXPECT_FALSE(error.has_value());
}

TEST(type_compact_form_matches) {
  const auto token{sourcemeta::core::JWT::from(SIGNED_TOKEN)};
  EXPECT_TRUE(token.has_value());
  const auto keys{
      sourcemeta::core::JWKS::from(sourcemeta::core::parse_json(SIGNED_KEYS))};
  EXPECT_TRUE(keys.has_value());
  const std::array<sourcemeta::core::JWSAlgorithm, 1> allowed{
      {sourcemeta::core::JWSAlgorithm::RS256}};
  const auto error{sourcemeta::core::jwt_verify(
      token.value(), keys.value(), allowed, "acme", "client",
      std::chrono::system_clock::from_time_t(1000000000),
      std::chrono::seconds{0}, std::nullopt, "at+jwt")};
  EXPECT_FALSE(error.has_value());
}

TEST(type_application_prefix_matches) {
  const auto token{sourcemeta::core::JWT::from(SIGNED_TOKEN)};
  EXPECT_TRUE(token.has_value());
  const auto keys{
      sourcemeta::core::JWKS::from(sourcemeta::core::parse_json(SIGNED_KEYS))};
  EXPECT_TRUE(keys.has_value());
  const std::array<sourcemeta::core::JWSAlgorithm, 1> allowed{
      {sourcemeta::core::JWSAlgorithm::RS256}};
  const auto error{sourcemeta::core::jwt_verify(
      token.value(), keys.value(), allowed, "acme", "client",
      std::chrono::system_clock::from_time_t(1000000000),
      std::chrono::seconds{0}, std::nullopt, "application/at+jwt")};
  EXPECT_FALSE(error.has_value());
}

TEST(type_mismatch) {
  const auto token{sourcemeta::core::JWT::from(SIGNED_TOKEN)};
  EXPECT_TRUE(token.has_value());
  const auto keys{
      sourcemeta::core::JWKS::from(sourcemeta::core::parse_json(SIGNED_KEYS))};
  EXPECT_TRUE(keys.has_value());
  const std::array<sourcemeta::core::JWSAlgorithm, 1> allowed{
      {sourcemeta::core::JWSAlgorithm::RS256}};
  const auto error{sourcemeta::core::jwt_verify(
      token.value(), keys.value(), allowed, "acme", "client",
      std::chrono::system_clock::from_time_t(1000000000),
      std::chrono::seconds{0}, std::nullopt, "application/example")};
  EXPECT_TRUE(error.has_value());
  EXPECT_EQ(error.value(), sourcemeta::core::JWTVerificationError::Type);
}

TEST(jwt_verify_hs256_full_round_trip) {
  const auto key{sourcemeta::core::JWKPrivate::from(
      sourcemeta::core::parse_json(OCT_JWK))};
  EXPECT_TRUE(key.has_value());
  const auto token_string{sourcemeta::core::jwt_sign(
      sourcemeta::core::parse_json(R"({ "alg": "HS256" })"),
      sourcemeta::core::parse_json(
          R"({ "iss": "acme", "aud": "client", "exp": 2000000000 })"),
      key.value())};
  EXPECT_TRUE(token_string.has_value());
  const auto token{sourcemeta::core::JWT::from(token_string.value())};
  EXPECT_TRUE(token.has_value());
  const auto keys{sourcemeta::core::JWKS::from(sourcemeta::core::parse_json(
      R"({ "keys": [ {"kty":"oct","k":"AyM1SysPpbyDfgZld3umj1qzKObwVMkoqQ)"
      R"(-EstJQLr_T-1qS0gZH75aKtMN3Yj0iPS4hcgUuTwjAzZr1Z9CAow"} ] })"))};
  EXPECT_TRUE(keys.has_value());
  const std::array<sourcemeta::core::JWSAlgorithm, 1> allowed{
      {sourcemeta::core::JWSAlgorithm::HS256}};
  const auto error{sourcemeta::core::jwt_verify(
      token.value(), keys.value(), allowed, "acme", "client",
      std::chrono::system_clock::from_time_t(1500000000), {}, std::nullopt,
      std::nullopt)};
  EXPECT_FALSE(error.has_value());
}

TEST(jwt_verify_rejects_non_string_audience_after_match) {
  const auto jwk{sourcemeta::core::parse_json(OCT_JWK)};
  const auto key{sourcemeta::core::JWKPrivate::from(jwk)};
  EXPECT_TRUE(key.has_value());
  const auto token_string{sourcemeta::core::jwt_sign(
      sourcemeta::core::parse_json(R"({ "alg": "HS256" })"),
      sourcemeta::core::parse_json(
          R"({ "iss": "acme", "aud": [ "client", 42 ], "exp": 2000 })"),
      key.value())};
  EXPECT_TRUE(token_string.has_value());
  const auto token{sourcemeta::core::JWT::from(token_string.value())};
  EXPECT_TRUE(token.has_value());
  const auto keys{sourcemeta::core::JWKS::from(sourcemeta::core::parse_json(
      std::string{R"({ "keys": [)"}.append(OCT_JWK).append("]}")))};
  EXPECT_TRUE(keys.has_value());
  const std::array<sourcemeta::core::JWSAlgorithm, 1> allowed{
      {sourcemeta::core::JWSAlgorithm::HS256}};
  const auto error{sourcemeta::core::jwt_verify(
      token.value(), keys.value(), allowed, "acme", "client",
      std::chrono::system_clock::from_time_t(1000), {}, std::nullopt,
      std::nullopt)};
  EXPECT_TRUE(error.has_value());
  EXPECT_EQ(error.value(), sourcemeta::core::JWTVerificationError::Audience);
}

TEST(jwt_verify_rejects_non_string_audience_before_match) {
  const auto jwk{sourcemeta::core::parse_json(OCT_JWK)};
  const auto key{sourcemeta::core::JWKPrivate::from(jwk)};
  EXPECT_TRUE(key.has_value());
  const auto token_string{sourcemeta::core::jwt_sign(
      sourcemeta::core::parse_json(R"({ "alg": "HS256" })"),
      sourcemeta::core::parse_json(
          R"({ "iss": "acme", "aud": [ 42, "client" ], "exp": 2000 })"),
      key.value())};
  EXPECT_TRUE(token_string.has_value());
  const auto token{sourcemeta::core::JWT::from(token_string.value())};
  EXPECT_TRUE(token.has_value());
  const auto keys{sourcemeta::core::JWKS::from(sourcemeta::core::parse_json(
      std::string{R"({ "keys": [)"}.append(OCT_JWK).append("]}")))};
  EXPECT_TRUE(keys.has_value());
  const std::array<sourcemeta::core::JWSAlgorithm, 1> allowed{
      {sourcemeta::core::JWSAlgorithm::HS256}};
  const auto error{sourcemeta::core::jwt_verify(
      token.value(), keys.value(), allowed, "acme", "client",
      std::chrono::system_clock::from_time_t(1000), {}, std::nullopt,
      std::nullopt)};
  EXPECT_TRUE(error.has_value());
  EXPECT_EQ(error.value(), sourcemeta::core::JWTVerificationError::Audience);
}

TEST(jwt_verify_hs256_rejected_when_not_allowed) {
  const auto key{sourcemeta::core::JWKPrivate::from(
      sourcemeta::core::parse_json(OCT_JWK))};
  EXPECT_TRUE(key.has_value());
  const auto token_string{sourcemeta::core::jwt_sign(
      sourcemeta::core::parse_json(R"({ "alg": "HS256" })"),
      sourcemeta::core::parse_json(
          R"({ "iss": "acme", "aud": "client", "exp": 2000000000 })"),
      key.value())};
  EXPECT_TRUE(token_string.has_value());
  const auto token{sourcemeta::core::JWT::from(token_string.value())};
  EXPECT_TRUE(token.has_value());
  const auto keys{sourcemeta::core::JWKS::from(sourcemeta::core::parse_json(
      R"({ "keys": [ {"kty":"oct","k":"AyM1SysPpbyDfgZld3umj1qzKObwVMkoqQ)"
      R"(-EstJQLr_T-1qS0gZH75aKtMN3Yj0iPS4hcgUuTwjAzZr1Z9CAow"} ] })"))};
  EXPECT_TRUE(keys.has_value());
  const std::array<sourcemeta::core::JWSAlgorithm, 1> allowed{
      {sourcemeta::core::JWSAlgorithm::RS256}};
  const auto error{sourcemeta::core::jwt_verify(
      token.value(), keys.value(), allowed, "acme", "client",
      std::chrono::system_clock::from_time_t(1500000000), {}, std::nullopt,
      std::nullopt)};
  EXPECT_TRUE(error.has_value());
  EXPECT_EQ(error.value(),
            sourcemeta::core::JWTVerificationError::AlgorithmNotAllowed);
}

// A token naming its key by identifier takes the direct lookup rather than
// trying each key in turn, and a signature that verifies there carries on into
// the claim checks
TEST(key_identifier_with_a_valid_signature) {
  const auto key{sourcemeta::core::JWKPrivate::from(
      sourcemeta::core::parse_json(OCT_JWK))};
  EXPECT_TRUE(key.has_value());
  const auto token_string{sourcemeta::core::jwt_sign(
      sourcemeta::core::parse_json(R"({ "alg": "HS256", "kid": "k1" })"),
      sourcemeta::core::parse_json(
          R"({ "iss": "acme", "aud": "client", "exp": 2000000000 })"),
      key.value())};
  EXPECT_TRUE(token_string.has_value());
  const auto token{sourcemeta::core::JWT::from(token_string.value())};
  EXPECT_TRUE(token.has_value());
  const auto keys{sourcemeta::core::JWKS::from(sourcemeta::core::parse_json(
      R"({ "keys": [ {"kty":"oct","kid":"k1","k":"AyM1SysPpbyDfgZld3umj1qz)"
      R"(KObwVMkoqQ-EstJQLr_T-1qS0gZH75aKtMN3Yj0iPS4hcgUuTwjAzZr1Z9CAow"} ] })"))};
  EXPECT_TRUE(keys.has_value());
  const std::array<sourcemeta::core::JWSAlgorithm, 1> allowed{
      {sourcemeta::core::JWSAlgorithm::HS256}};
  const auto error{sourcemeta::core::jwt_verify(
      token.value(), keys.value(), allowed, "acme", "client",
      std::chrono::system_clock::from_time_t(1500000000), {}, std::nullopt,
      std::nullopt)};
  EXPECT_FALSE(error.has_value());
}

TEST(signed_hs256_accepts_valid_claims) {
  const std::string secret(32, 'k');
  const auto key{sourcemeta::core::JWKPrivate::from_octets(secret)};
  auto key_document{sourcemeta::core::parse_json(
      R"({"keys":[{"kty":"oct","kid":"matrix"}]})")};
  key_document.at("keys").at(0).assign(
      "k", sourcemeta::core::JSON{sourcemeta::core::base64url_encode(secret)});
  const auto keys{sourcemeta::core::JWKS::from(key_document)};
  EXPECT_TRUE(keys.has_value());
  const auto header{sourcemeta::core::parse_json(
      R"({"alg":"HS256","kid":"matrix","typ":"at+jwt"})")};
  const auto valid{sourcemeta::core::parse_json(
      R"({"iss":"issuer","sub":"user","aud":"api","iat":900,"exp":1100})")};
  const std::array<sourcemeta::core::JWSAlgorithm, 1> allowed{
      {sourcemeta::core::JWSAlgorithm::HS256}};
  const auto now{std::chrono::system_clock::from_time_t(1000)};
  const auto control{sourcemeta::core::jwt_sign(header, valid, key)};
  EXPECT_TRUE(control.has_value());
  EXPECT_FALSE(sourcemeta::core::jwt_verify(
                   sourcemeta::core::JWT{control.value()}, keys.value(),
                   allowed, "issuer", "api", now, {}, "user", "at+jwt",
                   std::chrono::seconds{200})
                   .has_value());
}

TEST(signed_hs256_rejects_subject_after_valid_signature) {
  const std::string secret(32, 'k');
  const auto key{sourcemeta::core::JWKPrivate::from_octets(secret)};
  auto key_document{sourcemeta::core::parse_json(
      R"({"keys":[{"kty":"oct","kid":"matrix"}]})")};
  key_document.at("keys").at(0).assign(
      "k", sourcemeta::core::JSON{sourcemeta::core::base64url_encode(secret)});
  const auto keys{sourcemeta::core::JWKS::from(key_document)};
  EXPECT_TRUE(keys.has_value());
  const auto header{sourcemeta::core::parse_json(
      R"({"alg":"HS256","kid":"matrix","typ":"at+jwt"})")};
  const auto valid{sourcemeta::core::parse_json(
      R"({"iss":"issuer","sub":"user","aud":"api","iat":900,"exp":1100})")};
  const std::array<sourcemeta::core::JWSAlgorithm, 1> allowed{
      {sourcemeta::core::JWSAlgorithm::HS256}};
  const auto now{std::chrono::system_clock::from_time_t(1000)};
  const auto control{sourcemeta::core::jwt_sign(header, valid, key)};
  EXPECT_TRUE(control.has_value());
  EXPECT_FALSE(sourcemeta::core::jwt_verify(
                   sourcemeta::core::JWT{control.value()}, keys.value(),
                   allowed, "issuer", "api", now, {}, "user", "at+jwt",
                   std::chrono::seconds{200})
                   .has_value());

  auto payload{valid};
  payload.assign("sub", sourcemeta::core::parse_json(R"JSON("other")JSON"));
  const auto encoded{sourcemeta::core::jwt_sign(header, payload, key)};
  EXPECT_TRUE(encoded.has_value());
  const sourcemeta::core::JWT token{encoded.value()};
  EXPECT_TRUE(sourcemeta::core::jwt_verify_signature(
      token, sourcemeta::core::JWK::from_octets(secret)));
  const auto error{sourcemeta::core::jwt_verify(
      token, keys.value(), allowed, "issuer", "api", now, {}, "user", "at+jwt",
      std::chrono::seconds{200})};
  EXPECT_TRUE(error.has_value());
  EXPECT_EQ(error.value(), sourcemeta::core::JWTVerificationError::Subject);
}

TEST(signed_hs256_rejects_expiration_boundary_after_valid_signature) {
  const std::string secret(32, 'k');
  const auto key{sourcemeta::core::JWKPrivate::from_octets(secret)};
  auto key_document{sourcemeta::core::parse_json(
      R"({"keys":[{"kty":"oct","kid":"matrix"}]})")};
  key_document.at("keys").at(0).assign(
      "k", sourcemeta::core::JSON{sourcemeta::core::base64url_encode(secret)});
  const auto keys{sourcemeta::core::JWKS::from(key_document)};
  EXPECT_TRUE(keys.has_value());
  const auto header{sourcemeta::core::parse_json(
      R"({"alg":"HS256","kid":"matrix","typ":"at+jwt"})")};
  const auto valid{sourcemeta::core::parse_json(
      R"({"iss":"issuer","sub":"user","aud":"api","iat":900,"exp":1100})")};
  const std::array<sourcemeta::core::JWSAlgorithm, 1> allowed{
      {sourcemeta::core::JWSAlgorithm::HS256}};
  const auto now{std::chrono::system_clock::from_time_t(1000)};
  const auto control{sourcemeta::core::jwt_sign(header, valid, key)};
  EXPECT_TRUE(control.has_value());
  EXPECT_FALSE(sourcemeta::core::jwt_verify(
                   sourcemeta::core::JWT{control.value()}, keys.value(),
                   allowed, "issuer", "api", now, {}, "user", "at+jwt",
                   std::chrono::seconds{200})
                   .has_value());

  auto payload{valid};
  payload.assign("exp", sourcemeta::core::parse_json(R"JSON(1000)JSON"));
  const auto encoded{sourcemeta::core::jwt_sign(header, payload, key)};
  EXPECT_TRUE(encoded.has_value());
  const sourcemeta::core::JWT token{encoded.value()};
  EXPECT_TRUE(sourcemeta::core::jwt_verify_signature(
      token, sourcemeta::core::JWK::from_octets(secret)));
  const auto error{sourcemeta::core::jwt_verify(
      token, keys.value(), allowed, "issuer", "api", now, {}, "user", "at+jwt",
      std::chrono::seconds{200})};
  EXPECT_TRUE(error.has_value());
  EXPECT_EQ(error.value(), sourcemeta::core::JWTVerificationError::Expiration);
}

TEST(signed_hs256_rejects_future_not_before_after_valid_signature) {
  const std::string secret(32, 'k');
  const auto key{sourcemeta::core::JWKPrivate::from_octets(secret)};
  auto key_document{sourcemeta::core::parse_json(
      R"({"keys":[{"kty":"oct","kid":"matrix"}]})")};
  key_document.at("keys").at(0).assign(
      "k", sourcemeta::core::JSON{sourcemeta::core::base64url_encode(secret)});
  const auto keys{sourcemeta::core::JWKS::from(key_document)};
  EXPECT_TRUE(keys.has_value());
  const auto header{sourcemeta::core::parse_json(
      R"({"alg":"HS256","kid":"matrix","typ":"at+jwt"})")};
  const auto valid{sourcemeta::core::parse_json(
      R"({"iss":"issuer","sub":"user","aud":"api","iat":900,"exp":1100})")};
  const std::array<sourcemeta::core::JWSAlgorithm, 1> allowed{
      {sourcemeta::core::JWSAlgorithm::HS256}};
  const auto now{std::chrono::system_clock::from_time_t(1000)};
  const auto control{sourcemeta::core::jwt_sign(header, valid, key)};
  EXPECT_TRUE(control.has_value());
  EXPECT_FALSE(sourcemeta::core::jwt_verify(
                   sourcemeta::core::JWT{control.value()}, keys.value(),
                   allowed, "issuer", "api", now, {}, "user", "at+jwt",
                   std::chrono::seconds{200})
                   .has_value());

  auto payload{valid};
  payload.assign("nbf", sourcemeta::core::parse_json(R"JSON(1001)JSON"));
  const auto encoded{sourcemeta::core::jwt_sign(header, payload, key)};
  EXPECT_TRUE(encoded.has_value());
  const sourcemeta::core::JWT token{encoded.value()};
  EXPECT_TRUE(sourcemeta::core::jwt_verify_signature(
      token, sourcemeta::core::JWK::from_octets(secret)));
  const auto error{sourcemeta::core::jwt_verify(
      token, keys.value(), allowed, "issuer", "api", now, {}, "user", "at+jwt",
      std::chrono::seconds{200})};
  EXPECT_TRUE(error.has_value());
  EXPECT_EQ(error.value(), sourcemeta::core::JWTVerificationError::NotBefore);
}

TEST(signed_hs256_rejects_null_not_before_after_valid_signature) {
  const std::string secret(32, 'k');
  const auto key{sourcemeta::core::JWKPrivate::from_octets(secret)};
  auto key_document{sourcemeta::core::parse_json(
      R"({"keys":[{"kty":"oct","kid":"matrix"}]})")};
  key_document.at("keys").at(0).assign(
      "k", sourcemeta::core::JSON{sourcemeta::core::base64url_encode(secret)});
  const auto keys{sourcemeta::core::JWKS::from(key_document)};
  EXPECT_TRUE(keys.has_value());
  const auto header{sourcemeta::core::parse_json(
      R"({"alg":"HS256","kid":"matrix","typ":"at+jwt"})")};
  const auto valid{sourcemeta::core::parse_json(
      R"({"iss":"issuer","sub":"user","aud":"api","iat":900,"exp":1100})")};
  const std::array<sourcemeta::core::JWSAlgorithm, 1> allowed{
      {sourcemeta::core::JWSAlgorithm::HS256}};
  const auto now{std::chrono::system_clock::from_time_t(1000)};
  const auto control{sourcemeta::core::jwt_sign(header, valid, key)};
  EXPECT_TRUE(control.has_value());
  EXPECT_FALSE(sourcemeta::core::jwt_verify(
                   sourcemeta::core::JWT{control.value()}, keys.value(),
                   allowed, "issuer", "api", now, {}, "user", "at+jwt",
                   std::chrono::seconds{200})
                   .has_value());

  auto payload{valid};
  payload.assign("nbf", sourcemeta::core::parse_json(R"JSON(null)JSON"));
  const auto encoded{sourcemeta::core::jwt_sign(header, payload, key)};
  EXPECT_TRUE(encoded.has_value());
  const sourcemeta::core::JWT token{encoded.value()};
  EXPECT_TRUE(sourcemeta::core::jwt_verify_signature(
      token, sourcemeta::core::JWK::from_octets(secret)));
  const auto error{sourcemeta::core::jwt_verify(
      token, keys.value(), allowed, "issuer", "api", now, {}, "user", "at+jwt",
      std::chrono::seconds{200})};
  EXPECT_TRUE(error.has_value());
  EXPECT_EQ(error.value(), sourcemeta::core::JWTVerificationError::NotBefore);
}

TEST(signed_hs256_rejects_future_issued_at_after_valid_signature) {
  const std::string secret(32, 'k');
  const auto key{sourcemeta::core::JWKPrivate::from_octets(secret)};
  auto key_document{sourcemeta::core::parse_json(
      R"({"keys":[{"kty":"oct","kid":"matrix"}]})")};
  key_document.at("keys").at(0).assign(
      "k", sourcemeta::core::JSON{sourcemeta::core::base64url_encode(secret)});
  const auto keys{sourcemeta::core::JWKS::from(key_document)};
  EXPECT_TRUE(keys.has_value());
  const auto header{sourcemeta::core::parse_json(
      R"({"alg":"HS256","kid":"matrix","typ":"at+jwt"})")};
  const auto valid{sourcemeta::core::parse_json(
      R"({"iss":"issuer","sub":"user","aud":"api","iat":900,"exp":1100})")};
  const std::array<sourcemeta::core::JWSAlgorithm, 1> allowed{
      {sourcemeta::core::JWSAlgorithm::HS256}};
  const auto now{std::chrono::system_clock::from_time_t(1000)};
  const auto control{sourcemeta::core::jwt_sign(header, valid, key)};
  EXPECT_TRUE(control.has_value());
  EXPECT_FALSE(sourcemeta::core::jwt_verify(
                   sourcemeta::core::JWT{control.value()}, keys.value(),
                   allowed, "issuer", "api", now, {}, "user", "at+jwt",
                   std::chrono::seconds{200})
                   .has_value());

  auto payload{valid};
  payload.assign("iat", sourcemeta::core::parse_json(R"JSON(1001)JSON"));
  const auto encoded{sourcemeta::core::jwt_sign(header, payload, key)};
  EXPECT_TRUE(encoded.has_value());
  const sourcemeta::core::JWT token{encoded.value()};
  EXPECT_TRUE(sourcemeta::core::jwt_verify_signature(
      token, sourcemeta::core::JWK::from_octets(secret)));
  const auto error{sourcemeta::core::jwt_verify(
      token, keys.value(), allowed, "issuer", "api", now, {}, "user", "at+jwt",
      std::chrono::seconds{200})};
  EXPECT_TRUE(error.has_value());
  EXPECT_EQ(error.value(), sourcemeta::core::JWTVerificationError::IssuedAt);
}

TEST(signed_hs256_rejects_null_issued_at_after_valid_signature) {
  const std::string secret(32, 'k');
  const auto key{sourcemeta::core::JWKPrivate::from_octets(secret)};
  auto key_document{sourcemeta::core::parse_json(
      R"({"keys":[{"kty":"oct","kid":"matrix"}]})")};
  key_document.at("keys").at(0).assign(
      "k", sourcemeta::core::JSON{sourcemeta::core::base64url_encode(secret)});
  const auto keys{sourcemeta::core::JWKS::from(key_document)};
  EXPECT_TRUE(keys.has_value());
  const auto header{sourcemeta::core::parse_json(
      R"({"alg":"HS256","kid":"matrix","typ":"at+jwt"})")};
  const auto valid{sourcemeta::core::parse_json(
      R"({"iss":"issuer","sub":"user","aud":"api","iat":900,"exp":1100})")};
  const std::array<sourcemeta::core::JWSAlgorithm, 1> allowed{
      {sourcemeta::core::JWSAlgorithm::HS256}};
  const auto now{std::chrono::system_clock::from_time_t(1000)};
  const auto control{sourcemeta::core::jwt_sign(header, valid, key)};
  EXPECT_TRUE(control.has_value());
  EXPECT_FALSE(sourcemeta::core::jwt_verify(
                   sourcemeta::core::JWT{control.value()}, keys.value(),
                   allowed, "issuer", "api", now, {}, "user", "at+jwt",
                   std::chrono::seconds{200})
                   .has_value());

  auto payload{valid};
  payload.assign("iat", sourcemeta::core::parse_json(R"JSON(null)JSON"));
  const auto encoded{sourcemeta::core::jwt_sign(header, payload, key)};
  EXPECT_TRUE(encoded.has_value());
  const sourcemeta::core::JWT token{encoded.value()};
  EXPECT_TRUE(sourcemeta::core::jwt_verify_signature(
      token, sourcemeta::core::JWK::from_octets(secret)));
  const auto error{sourcemeta::core::jwt_verify(
      token, keys.value(), allowed, "issuer", "api", now, {}, "user", "at+jwt",
      std::chrono::seconds{200})};
  EXPECT_TRUE(error.has_value());
  EXPECT_EQ(error.value(), sourcemeta::core::JWTVerificationError::IssuedAt);
}

TEST(signed_hs256_rejects_excessive_lifetime_after_valid_signature) {
  const std::string secret(32, 'k');
  const auto key{sourcemeta::core::JWKPrivate::from_octets(secret)};
  auto key_document{sourcemeta::core::parse_json(
      R"({"keys":[{"kty":"oct","kid":"matrix"}]})")};
  key_document.at("keys").at(0).assign(
      "k", sourcemeta::core::JSON{sourcemeta::core::base64url_encode(secret)});
  const auto keys{sourcemeta::core::JWKS::from(key_document)};
  EXPECT_TRUE(keys.has_value());
  const auto header{sourcemeta::core::parse_json(
      R"({"alg":"HS256","kid":"matrix","typ":"at+jwt"})")};
  const auto valid{sourcemeta::core::parse_json(
      R"({"iss":"issuer","sub":"user","aud":"api","iat":900,"exp":1100})")};
  const std::array<sourcemeta::core::JWSAlgorithm, 1> allowed{
      {sourcemeta::core::JWSAlgorithm::HS256}};
  const auto now{std::chrono::system_clock::from_time_t(1000)};
  const auto control{sourcemeta::core::jwt_sign(header, valid, key)};
  EXPECT_TRUE(control.has_value());
  EXPECT_FALSE(sourcemeta::core::jwt_verify(
                   sourcemeta::core::JWT{control.value()}, keys.value(),
                   allowed, "issuer", "api", now, {}, "user", "at+jwt",
                   std::chrono::seconds{200})
                   .has_value());

  auto payload{valid};
  payload.assign("exp", sourcemeta::core::parse_json(R"JSON(1101)JSON"));
  const auto encoded{sourcemeta::core::jwt_sign(header, payload, key)};
  EXPECT_TRUE(encoded.has_value());
  const sourcemeta::core::JWT token{encoded.value()};
  EXPECT_TRUE(sourcemeta::core::jwt_verify_signature(
      token, sourcemeta::core::JWK::from_octets(secret)));
  const auto error{sourcemeta::core::jwt_verify(
      token, keys.value(), allowed, "issuer", "api", now, {}, "user", "at+jwt",
      std::chrono::seconds{200})};
  EXPECT_TRUE(error.has_value());
  EXPECT_EQ(error.value(), sourcemeta::core::JWTVerificationError::Lifetime);
}

TEST(jwt_rejects_an_unrecognized_algorithm_before_key_selection) {
  const auto compact{sourcemeta::core::base64url_encode(R"({"alg":"none"})") +
                     "." +
                     sourcemeta::core::base64url_encode(
                         R"({"iss":"issuer","aud":"api","exp":1100})") +
                     "."};
  const auto token{sourcemeta::core::JWT::from(compact)};
  EXPECT_TRUE(token.has_value());
  const auto keys{sourcemeta::core::JWKS::from(
      sourcemeta::core::parse_json(R"({"keys":[]})"))};
  EXPECT_TRUE(keys.has_value());
  const std::array<sourcemeta::core::JWSAlgorithm, 1> allowed{
      {sourcemeta::core::JWSAlgorithm::HS256}};
  const auto error{sourcemeta::core::jwt_verify(
      token.value(), keys.value(), allowed, "issuer", "api",
      std::chrono::system_clock::from_time_t(1000), {}, std::nullopt,
      std::nullopt)};
  EXPECT_TRUE(error.has_value());
  EXPECT_EQ(error.value(),
            sourcemeta::core::JWTVerificationError::AlgorithmNotAllowed);
}
