#include <sourcemeta/core/crypto.h>
#include <sourcemeta/core/test.h>
#include <sourcemeta/core/text.h>

#include <cstdint>     // std::uint8_t
#include <span>        // std::span
#include <string>      // std::string
#include <string_view> // std::string_view

namespace {
// A generator that refuses to draw, the way the system provider refuses when
// the policy it answers to turns the call away
auto refusing_generator(const std::span<std::uint8_t>) -> void {
  throw sourcemeta::core::CryptoError{"Refusing to draw random bytes"};
}
} // namespace

// A 2048-bit RSA test key in unencrypted PKCS#8, from which the public key is
// derived for the encryption side of each round trip
static constexpr std::string_view PRIVATE_KEY_PEM{
    R"(-----BEGIN PRIVATE KEY-----
MIIEvgIBADANBgkqhkiG9w0BAQEFAASCBKgwggSkAgEAAoIBAQCwidOHq7tHMyQk
rKtggHsdpTNL7fv+Rjlve5AgNGbTDMJCWga7LbOxS1B/iaOVyn7pNX4+XVXgRGYG
qwOOaiKnU0S2aE7TL7aqTwaPLABGS3e0A2yx1vm6sDMi5UpvboEX5Da49xZp5nU3
EFS87UEGStBggySt6L1CFClaYyp7hq7C+/ah3DVQlrLYQzWACIm6U5T3MEMrC3kH
efg0RUPlFUgoBlX6JtA51Z7TB5BDsUGwj9oQhdrSOaMenYtsoVaDqna1SMZcsxJ7
x625rWaSz7F2gHJ+MVxsbFzMnrjF58OirgAO+6ARFkXbi7zzsDWl9eK1VRMe+61I
c4Bc4D2RAgMBAAECggEACUtlXZmOG3Fa6hsk7fiPutOmee08gOJ8vkTJtZdasUqE
/QIxQ+gz424LHb7e8+lIkaHPTOxkM8G4IypcbmJiQw/eUJH48fObdPeiiVXMSScq
pQmv3qRaSzDhDVmX99pQHcRWOPpp1b8kXVb81iJR48lbM5SeARG9iqHF/Fg3na+W
+XIzDS0+gHav7E+rmsKG1fqyyyXiTx+0dfx074/8FM7q8USeXaafeAEWIngXFiro
7xSVs081QOt80XmOtpOwz3yBz/PZX2WRDW2U0bfzWDAb9Fx+8wkL/HX6q/ozj5tH
B+x4ZQCA3+3aN6aYUqDEFk4damboi8C1QDVvnHPGAQKBgQDkN6RREwyP0USnbDGq
nrqKj9VH9Mkw34jl4AmvRqUHg9vX/j5z8SEm7sTrEPM2ZKUQSEvF6ZejBHTmiM1v
+5VE3+awVN1ejRCutZ6J4fXlBv4hqPo2yxZByKdssXwZHeCQXn1sMDhWkZCLsBcW
vV9isLTn7QRoyWU0AsdXkruDkQKBgQDGB54TNztJuR8qYlZtmh7FJp+crBC5AwRw
ibM487c3RWpxYNUcprsBJu3NaTmy3tR3Vdr0GowJagG5frvq0PtYvIRladNUwx+S
ZCL0Twl7BCGkncVGTWaahookxc7oSZiwKStYt4IVtiFm8WY2GTmsc3JUaV6oyskP
O48d3kgaAQKBgC9MtPq0twLLva3xh620LjdvriW2v0go3EfAkmFIhAW1t4fhwvHm
xRc7n4aUwcPBQlDImyPO0UXRM6VgLywJeZuHyFk9jY/+Lrn3HH+5XGx2cY9qZUmb
9+X0f3bQpkbSYWuqmdYlfFe83beF7JMi9rUOqL/06NgK/bW06bnlyIVxAoGBALgz
HbaCCYPpzjN+hSYt1bFM2+q/ok51oAuOCkdPa3zd9MTBbXnZHNlVfJ0045ad7sOR
+LhWeSvIjxIb8G/bM/C2afBrH0gYt6VTv6/AVPE4RpL4ridWl7nkq1rJJEytKHmz
0b4T88x+PVOj948ap6rhN9eMq6AWAC9LFzSRLkABAoGBAMiDTmhfnkMtv3Uh4ruT
vqfGU9UbfEmK5SGb6YTClT9hIZS5erKSwfETRsWqkRLzgFG0BkLQRzfxn/29DMQM
QHq1PUPjkaKpLxvFyUVnuOw0kkO3xTQPStepKrJpdvzzWCxgTa7wkeBagxW+Ibp1
VoqHMouZBlcLfRprpPpQWlay
-----END PRIVATE KEY-----
)"};

// A 512-bit key, too small to hold the two digests and the two padding octets
// the encoding needs, so both directions have to refuse it rather than produce
// a value that does not fit
static constexpr std::string_view SMALL_PRIVATE_KEY_PEM{
    R"(-----BEGIN PRIVATE KEY-----
MIIBVQIBADANBgkqhkiG9w0BAQEFAASCAT8wggE7AgEAAkEA15H1VHHC4bxshQIR
LgtCq2knTKLKnyitHVMrOfKnPdiKc9IKh/owsVwy75++iVlkyr77s6S/+otKO0LQ
GQI1kwIDAQABAkACIM/COKlK3zhXC9EtmjDbTltz9zt23MjwvCx2Ev4xrxfwTOpm
jKIZ5Eu8MLDVDP1zJOSnavs2RqhWkRez1Vf5AiEA/H2SortsjBRawMZEGNgd8O11
XYrmD8ncnyxyJddVZ70CIQDakQNhrhK6KuUa69w7W9ZbrOE9ffVv/UvnHH5COVj/
jwIhANAP1mb9FWy1VTen6fOjG8EunFlyHTUDfic4o/Ok537tAiB/6gyTlz/IiqAo
4E60wquyXXw488W3tAM/D9LoyQ1ICwIhAN0gYVKR3E4hd75QhmaC4MscmWxCvow5
p9j8f3ztFN/3
-----END PRIVATE KEY-----
)"};

// A 2048-bit key whose PKCS#8 algorithm is id-RSASSA-PSS rather than
// rsaEncryption, so it is restricted to PSS and must refuse OAEP decryption
static constexpr std::string_view PSS_RESTRICTED_PRIVATE_KEY_PEM{
    R"(-----BEGIN PRIVATE KEY-----
MIIEugIBADALBgkqhkiG9w0BAQoEggSmMIIEogIBAAKCAQEAmLPlf54G5cTEBgZs
sMSaCFtdTcy0Yjv6HAHK0BLYqdsnff6WMGmuSDdNZ/Oh++a3hTGV6ZdpvNFEo1MD
Te9CrIL9RwdrY+q9g4KsJhrmBdJPEfg0yIzJwTexQYiovy26X8KFQ3QJ3I6M3evZ
bjvskmIMbpvtbucT5JVRaQ1RwlxSzZj0EsY6ur5UVwgYYotsfmmqurzyyfqUrq6O
tifWiCDSpXk/0d920NikHFyR7xbRGVTXyL+iiCDHI7EO91NnA7RzIoFWRhAedkRQ
7Kt9qj4PdRwMc/bXeihq+7cb+zM17N1jcbLynu+39cPiq1YKqULCY3WiWDmjaq5U
XsONjQIDAQABAoIBAB0yHhG7ktmI+KqnPU5B1Kp+33TBzAZRLdV/gTmttMerC16z
V59bgVM04aObqQ+a0eFRNPazuKd9gmhQtZvHwGFv7QGQ2VdB+SiFCimB8JNR3cTT
hjIG+wcqgQVE3fCpi04GSMj4DW+iQKwojQqewfFN9k8KmIeg/kRwyR8zCPwGM36Y
OUPZmlhWTBYX3J/Qju2KQU+bvarJ+LWRifFl7CgTSFeIjOzFJfWf5yasP/U3CdEB
9qP+UhCswg2x2y+V0BeBM9KaEX5OOl/yAUggMYkQ5uq8ZOKpuCP4yS5yhd3Fvo1I
XIMCFBzfrzOyGKasSgQITo2Pltk0pOQUShyE+rECgYEA1wOh9AdvbQH3Qf19cvKZ
pGFs8zhoVEGJ2xz04wT78cfjZJE1Yd/WYN6GacN5dbYt/Psoc62v5l/xDB4MZXYh
B8noyAiYitIBkQ5P75ycrhjk+fqU/uhJvHNOb6tnu3XL4phJl2NmfYcnpMtjxVGT
fJdhfTGM6MScjYrxG711nf0CgYEAtc+O8KNdlSKufsrUgNzsJJxOgi2MOxDxu9Il
4YHoegl9Z6W1FCLVFyLcpkfCFjDewXQfyEhgkojwYDbbbwyHMOCugysnrEYWs1JX
btxRulHdzRhvIFHz3u51ewvAS6FDdpfM/dUcl1sdVcwRJ1c872zTOkcL9EMxqNto
xx8vetECgYBAWzX+dLtFRXFcryL9ZN/X89FIe3m+vl8k1mX2DWfb1piZYV05DmZ8
WB6jSX7xXLYnIoXZGgOsUMs1dUkAlXsNecHTHb+KzZDqef4zGg1Ljuf6aqZuJdjs
LxcrFYLW+UstZ6efSIFE0U9sY/RY+zHJ+QWVE1+5zB+PviasxuiNgQKBgGLutOuB
GhVjL+zS1lvg26b4X0g7HMmvaLs5mV9i32w46cKSyzxP0ACs+cCJ37VPlodSd1D3
AYX7ekIA19tPx+jy+kNqIkZ+RTADKIys2tQ2ZCmMmDvQHJI81DTGqjb9Y8aOx/+A
DfTWodnkF5l+wSvP3gkiTAD453bpHdTsxVthAoGAB3Um+ocT8vaeV1PaS90Ztll1
+mIMYna3Slag9HTvUJEDxndXDezR+vJPmX6bNgGyoSYu9mQ7yu9n/QlWl/eR2ilB
8xn3yBD8MzAdeRaWKQOrsg+2UIWW+I2H90xdyp57V15Hw0XTDZ05jAuflOFj+cPK
zz/p2wIRJlfNHxRap+Q=
-----END PRIVATE KEY-----
)"};

// A ciphertext of "hello" under the test key above whose leading octet is zero,
// which holds for roughly one ciphertext in 256. Encrypting cannot be asked for
// that property, so a known one is pinned to keep the truncation case
// deterministic rather than a rare coincidence
static constexpr std::string_view LEADING_ZERO_CIPHERTEXT_HEX{
    "00baf76551170422f767d2e90f80eb09304e0424030106bca40fc766c8b7adc200373"
    "59ef47ba652354d47719619db6a9243732c3c13fd4122b9f961fe4c9a3bcbb82d72a1"
    "64e91a718a35dc0124e6a1ee83a50ca22588e30a5291a8f2c4a374744bad2849f9e88"
    "bb542a9447f7763e4688009a6a5565a3cc3adcdd39cb73cc9c50dbe91cdf7a9b618b9"
    "b8d3496c73d0f9a984d41684d6b4c41152dd9a14e76c888d513e1e724339628e3b226"
    "07899a7ab76125f7504c2848e7c2bb61353bce525512c5060244e79a174b200392453"
    "5456091a4e873dbf8060a52422a3b8a777e1c99c1af2670e93757692440bdd17a765c"
    "4356aa111d21eca7e241151bd1601"};

// A NIST P-256 public point, for showing that the scheme turns down a key of a
// type it is not defined over
static constexpr std::string_view OTHER_TYPE_QX{
    "60fed4ba255a9d31c961eb74c6356d68c049b8923b61fa6ce669622e60f29fb6"};
static constexpr std::string_view OTHER_TYPE_QY{
    "7903fe1008b8bc99a41ae9e95628bc64f2f1b20c2d7e9f5177a3c294d4462299"};

TEST(rsa_oaep_round_trips_with_sha256) {
  const std::string_view plaintext{"a content encryption key"};
  const auto private_key{sourcemeta::core::make_private_key(PRIVATE_KEY_PEM)};
  EXPECT_TRUE(private_key.has_value());
  const auto public_key{
      sourcemeta::core::derive_public_key(private_key.value())};
  EXPECT_TRUE(public_key.has_value());
  const auto wrapped{sourcemeta::core::rsa_oaep_encrypt(
      public_key.value(), sourcemeta::core::RSAOAEPHash::SHA256, plaintext,
      sourcemeta::core::system_random_generator)};
  EXPECT_TRUE(wrapped.has_value());
  const auto unwrapped{sourcemeta::core::rsa_oaep_decrypt(
      private_key.value(), sourcemeta::core::RSAOAEPHash::SHA256,
      wrapped.value())};
  EXPECT_TRUE(unwrapped.has_value());
  EXPECT_EQ(unwrapped.value(), plaintext);
}

TEST(rsa_oaep_round_trips_with_sha1) {
  const std::string_view plaintext{"a content encryption key"};
  const auto private_key{sourcemeta::core::make_private_key(PRIVATE_KEY_PEM)};
  EXPECT_TRUE(private_key.has_value());
  const auto public_key{
      sourcemeta::core::derive_public_key(private_key.value())};
  EXPECT_TRUE(public_key.has_value());
  const auto wrapped{sourcemeta::core::rsa_oaep_encrypt(
      public_key.value(), sourcemeta::core::RSAOAEPHash::SHA1, plaintext,
      sourcemeta::core::system_random_generator)};
  EXPECT_TRUE(wrapped.has_value());
  const auto unwrapped{sourcemeta::core::rsa_oaep_decrypt(
      private_key.value(), sourcemeta::core::RSAOAEPHash::SHA1,
      wrapped.value())};
  EXPECT_TRUE(unwrapped.has_value());
  EXPECT_EQ(unwrapped.value(), plaintext);
}

TEST(rsa_oaep_ciphertext_matches_the_modulus_size) {
  const auto private_key{sourcemeta::core::make_private_key(PRIVATE_KEY_PEM)};
  const auto public_key{
      sourcemeta::core::derive_public_key(private_key.value())};
  const auto wrapped{sourcemeta::core::rsa_oaep_encrypt(
      public_key.value(), sourcemeta::core::RSAOAEPHash::SHA256, "short",
      sourcemeta::core::system_random_generator)};
  EXPECT_TRUE(wrapped.has_value());
  EXPECT_EQ(wrapped.value().size(), std::string::size_type{256});
}

TEST(rsa_oaep_encrypt_is_randomized) {
  const auto private_key{sourcemeta::core::make_private_key(PRIVATE_KEY_PEM)};
  const auto public_key{
      sourcemeta::core::derive_public_key(private_key.value())};
  const auto first{sourcemeta::core::rsa_oaep_encrypt(
      public_key.value(), sourcemeta::core::RSAOAEPHash::SHA256, "identical",
      sourcemeta::core::system_random_generator)};
  const auto second{sourcemeta::core::rsa_oaep_encrypt(
      public_key.value(), sourcemeta::core::RSAOAEPHash::SHA256, "identical",
      sourcemeta::core::system_random_generator)};
  EXPECT_TRUE(first.has_value());
  EXPECT_TRUE(second.has_value());
  EXPECT_NE(first.value(), second.value());
}

TEST(rsa_oaep_decrypt_rejects_a_tampered_ciphertext) {
  const auto private_key{sourcemeta::core::make_private_key(PRIVATE_KEY_PEM)};
  const auto public_key{
      sourcemeta::core::derive_public_key(private_key.value())};
  auto wrapped{sourcemeta::core::rsa_oaep_encrypt(
                   public_key.value(), sourcemeta::core::RSAOAEPHash::SHA256,
                   "hello", sourcemeta::core::system_random_generator)
                   .value()};
  wrapped.back() = static_cast<char>(wrapped.back() ^ 0x01);
  EXPECT_FALSE(
      sourcemeta::core::rsa_oaep_decrypt(
          private_key.value(), sourcemeta::core::RSAOAEPHash::SHA256, wrapped)
          .has_value());
}

TEST(rsa_oaep_decrypt_rejects_the_wrong_hash) {
  const auto private_key{sourcemeta::core::make_private_key(PRIVATE_KEY_PEM)};
  const auto public_key{
      sourcemeta::core::derive_public_key(private_key.value())};
  const auto wrapped{sourcemeta::core::rsa_oaep_encrypt(
      public_key.value(), sourcemeta::core::RSAOAEPHash::SHA256, "hello",
      sourcemeta::core::system_random_generator)};
  EXPECT_FALSE(sourcemeta::core::rsa_oaep_decrypt(
                   private_key.value(), sourcemeta::core::RSAOAEPHash::SHA1,
                   wrapped.value())
                   .has_value());
}

TEST(rsa_oaep_encrypt_rejects_a_too_long_plaintext) {
  const auto private_key{sourcemeta::core::make_private_key(PRIVATE_KEY_PEM)};
  const auto public_key{
      sourcemeta::core::derive_public_key(private_key.value())};
  // The limit for SHA-256 over a 2048-bit modulus is 190 bytes
  const std::string plaintext(200, 'x');
  EXPECT_FALSE(sourcemeta::core::rsa_oaep_encrypt(
                   public_key.value(), sourcemeta::core::RSAOAEPHash::SHA256,
                   plaintext, sourcemeta::core::system_random_generator)
                   .has_value());
}

TEST(rsa_oaep_decrypt_rejects_a_ciphertext_of_the_wrong_length) {
  const auto private_key{sourcemeta::core::make_private_key(PRIVATE_KEY_PEM)};
  EXPECT_TRUE(private_key.has_value());
  const auto public_key{
      sourcemeta::core::derive_public_key(private_key.value())};
  EXPECT_TRUE(public_key.has_value());
  const auto wrapped{sourcemeta::core::rsa_oaep_encrypt(
      public_key.value(), sourcemeta::core::RSAOAEPHash::SHA256, "hello",
      sourcemeta::core::system_random_generator)};
  EXPECT_TRUE(wrapped.has_value());

  const std::string appended{wrapped.value() + '\x00'};
  EXPECT_FALSE(
      sourcemeta::core::rsa_oaep_decrypt(
          private_key.value(), sourcemeta::core::RSAOAEPHash::SHA256, appended)
          .has_value());

  const std::string truncated{wrapped.value().substr(1)};
  EXPECT_FALSE(
      sourcemeta::core::rsa_oaep_decrypt(
          private_key.value(), sourcemeta::core::RSAOAEPHash::SHA256, truncated)
          .has_value());
}

TEST(rsa_oaep_decrypt_rejects_a_ciphertext_missing_a_leading_zero) {
  // A ciphertext is a big-endian integer, so dropping a leading zero octet
  // leaves the same value and a backend that reads it as a bare number decrypts
  // it happily. RFC 8017 Section 7.1.2 requires the length to be exactly the
  // modulus size, which is what refuses it
  const auto private_key{sourcemeta::core::make_private_key(PRIVATE_KEY_PEM)};
  EXPECT_TRUE(private_key.has_value());
  const auto ciphertext{
      sourcemeta::core::hex_to_bytes(LEADING_ZERO_CIPHERTEXT_HEX)};
  EXPECT_TRUE(ciphertext.has_value());
  EXPECT_EQ(ciphertext.value().size(), std::string::size_type{256});
  EXPECT_EQ(ciphertext.value().front(), '\x00');

  // The pinned ciphertext is genuinely valid at its full length
  const auto whole{sourcemeta::core::rsa_oaep_decrypt(
      private_key.value(), sourcemeta::core::RSAOAEPHash::SHA256,
      ciphertext.value())};
  EXPECT_TRUE(whole.has_value());
  EXPECT_EQ(whole.value(), "hello");

  const std::string truncated{ciphertext.value().substr(1)};
  EXPECT_EQ(truncated.size(), std::string::size_type{255});
  EXPECT_FALSE(
      sourcemeta::core::rsa_oaep_decrypt(
          private_key.value(), sourcemeta::core::RSAOAEPHash::SHA256, truncated)
          .has_value());
}

TEST(rsa_oaep_decrypt_rejects_a_zero_padded_ciphertext) {
  // The same rule in the other direction, where a leading zero octet is added
  // rather than removed
  const auto private_key{sourcemeta::core::make_private_key(PRIVATE_KEY_PEM)};
  EXPECT_TRUE(private_key.has_value());
  const auto public_key{
      sourcemeta::core::derive_public_key(private_key.value())};
  EXPECT_TRUE(public_key.has_value());
  const auto wrapped{sourcemeta::core::rsa_oaep_encrypt(
      public_key.value(), sourcemeta::core::RSAOAEPHash::SHA256, "hello",
      sourcemeta::core::system_random_generator)};
  EXPECT_TRUE(wrapped.has_value());

  const std::string padded{std::string(1, '\x00') + wrapped.value()};
  EXPECT_EQ(padded.size(), wrapped.value().size() + 1);
  EXPECT_FALSE(
      sourcemeta::core::rsa_oaep_decrypt(
          private_key.value(), sourcemeta::core::RSAOAEPHash::SHA256, padded)
          .has_value());
}

TEST(rsa_oaep_decrypt_rejects_an_empty_ciphertext) {
  const auto private_key{sourcemeta::core::make_private_key(PRIVATE_KEY_PEM)};
  EXPECT_TRUE(private_key.has_value());
  EXPECT_FALSE(
      sourcemeta::core::rsa_oaep_decrypt(
          private_key.value(), sourcemeta::core::RSAOAEPHash::SHA256, "")
          .has_value());
}

TEST(rsa_oaep_decrypt_refuses_a_pss_restricted_key) {
  const auto private_key{
      sourcemeta::core::make_private_key(PSS_RESTRICTED_PRIVATE_KEY_PEM)};
  EXPECT_TRUE(private_key.has_value());
  const auto public_key{
      sourcemeta::core::derive_public_key(private_key.value())};
  EXPECT_TRUE(public_key.has_value());
  const auto wrapped{sourcemeta::core::rsa_oaep_encrypt(
      public_key.value(), sourcemeta::core::RSAOAEPHash::SHA256, "hello",
      sourcemeta::core::system_random_generator)};
  EXPECT_TRUE(wrapped.has_value());
  EXPECT_FALSE(sourcemeta::core::rsa_oaep_decrypt(
                   private_key.value(), sourcemeta::core::RSAOAEPHash::SHA256,
                   wrapped.value())
                   .has_value());
}

TEST(rsa_oaep_encrypt_rejects_a_key_that_holds_nothing) {
  const sourcemeta::core::PublicKey key{nullptr};
  EXPECT_FALSE(sourcemeta::core::rsa_oaep_encrypt(
                   key, sourcemeta::core::RSAOAEPHash::SHA256, "secret",
                   sourcemeta::core::system_random_generator)
                   .has_value());
}

TEST(rsa_oaep_decrypt_rejects_a_key_that_holds_nothing) {
  const sourcemeta::core::PrivateKey key{nullptr};
  EXPECT_FALSE(sourcemeta::core::rsa_oaep_decrypt(
                   key, sourcemeta::core::RSAOAEPHash::SHA256, "secret")
                   .has_value());
}

TEST(rsa_oaep_encrypt_rejects_a_modulus_too_small_for_two_digests) {
  const auto private_key{
      sourcemeta::core::make_private_key(SMALL_PRIVATE_KEY_PEM)};
  EXPECT_TRUE(private_key.has_value());
  const auto public_key{
      sourcemeta::core::derive_public_key(private_key.value())};
  EXPECT_TRUE(public_key.has_value());
  EXPECT_FALSE(sourcemeta::core::rsa_oaep_encrypt(
                   public_key.value(), sourcemeta::core::RSAOAEPHash::SHA256,
                   "secret", sourcemeta::core::system_random_generator)
                   .has_value());
}

TEST(rsa_oaep_decrypt_rejects_a_modulus_too_small_for_two_digests) {
  const auto private_key{
      sourcemeta::core::make_private_key(SMALL_PRIVATE_KEY_PEM)};
  EXPECT_TRUE(private_key.has_value());
  EXPECT_FALSE(sourcemeta::core::rsa_oaep_decrypt(
                   private_key.value(), sourcemeta::core::RSAOAEPHash::SHA256,
                   std::string(64, '\x00'))
                   .has_value());
}

// RFC 8017 defines this scheme over RSA keys alone
TEST(rsa_oaep_encrypt_rejects_an_elliptic_curve_key) {
  const auto key{sourcemeta::core::make_ec_public_key(
      sourcemeta::core::EllipticCurve::P256,
      sourcemeta::core::hex_to_bytes(OTHER_TYPE_QX).value(),
      sourcemeta::core::hex_to_bytes(OTHER_TYPE_QY).value())};
  EXPECT_TRUE(key.has_value());
  EXPECT_FALSE(sourcemeta::core::rsa_oaep_encrypt(
                   key.value(), sourcemeta::core::RSAOAEPHash::SHA256,
                   "a content encryption key",
                   sourcemeta::core::system_random_generator)
                   .has_value());
}

TEST(rsa_oaep_decrypt_rejects_an_elliptic_curve_key) {
  // The NIST P-256 private scalar of RFC 6979 Appendix A.2.5
  const auto key{sourcemeta::core::make_ec_private_key(
      sourcemeta::core::EllipticCurve::P256,
      sourcemeta::core::hex_to_bytes(
          "c9afa9d845ba75166b5c215767b1d6934e50c3db36e89b127b8a622b120f6721")
          .value(),
      sourcemeta::core::hex_to_bytes(OTHER_TYPE_QX).value(),
      sourcemeta::core::hex_to_bytes(OTHER_TYPE_QY).value())};
  EXPECT_TRUE(key.has_value());
  EXPECT_FALSE(sourcemeta::core::rsa_oaep_decrypt(
                   key.value(), sourcemeta::core::RSAOAEPHash::SHA256, "secret")
                   .has_value());
}

// The seed comes from the caller's generator on a build without a system
// provider, so a refusal to draw one leaves nothing to encrypt under. A
// provider-backed build draws its own and still round trips, which is what the
// generator being a fallback means
TEST(rsa_oaep_encrypt_answers_for_a_generator_that_refuses) {
  const std::string_view plaintext{"a content encryption key"};
  const auto private_key{sourcemeta::core::make_private_key(PRIVATE_KEY_PEM)};
  EXPECT_TRUE(private_key.has_value());
  const auto public_key{
      sourcemeta::core::derive_public_key(private_key.value())};
  EXPECT_TRUE(public_key.has_value());
  const auto wrapped{sourcemeta::core::rsa_oaep_encrypt(
      public_key.value(), sourcemeta::core::RSAOAEPHash::SHA256, plaintext,
      refusing_generator)};
  if (!wrapped.has_value()) {
    return;
  }

  const auto unwrapped{sourcemeta::core::rsa_oaep_decrypt(
      private_key.value(), sourcemeta::core::RSAOAEPHash::SHA256,
      wrapped.value())};
  EXPECT_TRUE(unwrapped.has_value());
  EXPECT_EQ(unwrapped.value(), plaintext);
}
