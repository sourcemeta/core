#include <sourcemeta/core/crypto.h>
#include <sourcemeta/core/test.h>
#include <sourcemeta/core/text.h>

#include <algorithm>   // std::ranges::fill
#include <cstdint>     // std::uint8_t
#include <optional>    // std::optional
#include <span>        // std::span
#include <string>      // std::string
#include <string_view> // std::string_view
#include <utility>     // std::move

// The message signed throughout, along with keys and known-answer signatures
// generated with OpenSSL over that message using each scheme
static constexpr std::string_view MESSAGE{"sourcemeta core JWS signing input"};

// A 2048-bit RSA private key in unencrypted PKCS#8, with the deterministic
// RSASSA-PKCS1-v1_5 signatures it produces, one per supported hash function
static constexpr std::string_view RSA_PRIVATE_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MIIEvgIBADANBgkqhkiG9w0BAQEFAASCBKgwggSkAgEAAoIBAQCf6K9Ys3QJNItd
zsY1wcY65kd27pBwZPdKUVNp/ZyTEtUQNwBTh8h7Pusq29loLOkonpxvkpmcNwif
6A4KsTQUjo5l0K+AAY2qgUfoPUAA2TyVZIVzVtai2LnHNeWzYg3h8NENoGhd5cGe
K6s4XzNMyWnIWJfiyCZo+lom4oYf3sDJeQeDgBgAU5TE4w8MzgSCV7GTNZGjTP+r
BF+Piopto2oXY/bh0s5yWeiMSoPWL5kpmfg/MPimXDzkNKNzpKb3Q46kVbnjPGJf
YR9/n17PjqP3X/Z3pKVLMWE3Cu9plgoEmX6816AnPGwdY/CsZw1HfWMRdrqR6mNs
CynQU4EnAgMBAAECggEADdJY8FEijcvNjWAwCw7NXuNEo2e0yGI8awoN1wglc85E
PaXjZf+YjpPo/nKzn1OHxmEJ+ILdZX6Zmj4T6KIEdGUWCIA54ICXNCOp3s2x2IuZ
DE38qEmF59wqbVOf9RoGmn7sMuyog2U2j8C1M1GB56Mz0i4GLYNLU/Y/u0NdKyfn
hYRijuGOIb/TcC0MOy269XhsAVr+Ntat0OzlITbaGKGW0yOr96hUY2Ocax99xbtj
MyiYhB5Hu99yHn7ZPRtfATnmAujjWPV7Knd9n1eO+hC6X8f+eKl9v+iqLuhNnFBG
Hhd3So/FZ0W3qXTXfC0Oq4TUsRjf4k4EtOcGf80SoQKBgQDNgIkLvSpSM0iXFRni
79eYMXwWIiwSjkDT15E1ByEucYKWn+lVD3PvuZKJxazJQk60j1hMpYoLCeI3REg9
kzY7dxXhkLyF1Y/mehPGK2dsth7J+hkOv6Ly4+oce7e9pb5UmEZ4mPnIQsWs7FcC
WKQDZBCR5yf3iGzeJD210UVz7wKBgQDHNAhal2uR5Cc6Tf9ig7tdjxnJGJDC/7yS
pDyhp7c2OjTqgxYLRVtXyjkc+P6kIxYG/AB8x1nOc6EwaNXYCOVr7PYA215Z5sVV
i3XG7ZvGwwMg+ox9dPFZR+0e2YWLo9JL1k3mYjbYBqtHScsO4UevcobeVabXvf5F
+C+Ef9euSQKBgFkln032W7uY/656uuYVgYNGRDwdytyp1TmQ1C8azqwlFa9d44zA
zVx7NjSKCjCskRQG8xkc3st3GCk9d9EuYWJegKF/dijgwjILVzSqc41XW/fmhKQ/
QeL4OADvMoAUvIJaJIgAZKsZPEONqxkbdtr5t65zhoT9K60aL6MGC4kFAoGBAKNP
JQof2TBhu0cxao15McIh7yHN4d/7iL0vqAVfWfQ7A+a+UPQsiBYQ04HNH/WwTf6r
2jpxtE5svVjSmX3izTMNsSBCt7c8Wcsn6gaMBYmNlqMSxNqVZMetD9iau8EfLOi/
aF3XZt7zmLd459/rELnlSmw8C+wS9sKmFU6rAEcBAoGBAKjY106zrDBKimEiTbJO
mdLIwwdsrh0uOwm5FmY4pIOEyEeFpqWFWOxDn4naG6Hp+YxihTLlwCaOKc+iAYEu
Xjersz7376iVIjBnOpRv8wRSrHPlp73lCM2Kqs94DawP4MDfO9qCQs0rBIhcDChZ
LotnyAB/PnO2eU6aOt6q6EcZ
-----END PRIVATE KEY-----
)"};

// The RSA key above whose private key blob was replaced by a private key blob
// too short to hold a tag and a length at all
static constexpr std::string_view DER_TRUNCATED_ELEMENT_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MBUCAQAwDQYJKoZIhvcNAQEBBQAEATA=
-----END PRIVATE KEY-----)"};

// The RSA key above whose private key blob was replaced by the indefinite
// length form, which the distinguished encoding rules forbid
static constexpr std::string_view DER_INDEFINITE_LENGTH_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MBYCAQAwDQYJKoZIhvcNAQEBBQAEAjCA
-----END PRIVATE KEY-----)"};

// The RSA key above whose private key blob was replaced by a long form length
// claiming more octets than a length this reader accepts
static constexpr std::string_view DER_OVER_LONG_LENGTH_COUNT_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MBsCAQAwDQYJKoZIhvcNAQEBBQAEBzCFAQIDBAU=
-----END PRIVATE KEY-----)"};

// The RSA key above whose private key blob was replaced by a long form length
// whose octets run past the end of the input
static constexpr std::string_view DER_LENGTH_COUNT_PAST_INPUT_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MBcCAQAwDQYJKoZIhvcNAQEBBQAEAzCEAQ==
-----END PRIVATE KEY-----)"};

// The RSA key above whose private key blob was replaced by a long form length
// starting with a zero octet, which is not minimal
static constexpr std::string_view DER_LEADING_ZERO_LENGTH_OCTET_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MB0CAQAwDQYJKoZIhvcNAQEBBQAECTCCAAWqu8zd7g==
-----END PRIVATE KEY-----)"};

// The RSA key above whose private key blob was replaced by a long form length
// holding a value that the short form must carry
static constexpr std::string_view DER_LONG_FORM_SHORT_LENGTH_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MBcCAQAwDQYJKoZIhvcNAQEBBQAEAzCBfw==
-----END PRIVATE KEY-----)"};

// The RSA key above whose private key blob was replaced by a length longer than
// the content that follows it
static constexpr std::string_view DER_LENGTH_PAST_CONTENT_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MBgCAQAwDQYJKoZIhvcNAQEBBQAEBDAFqrs=
-----END PRIVATE KEY-----)"};

// A 2048-bit key whose PKCS#8 algorithm is id-RSASSA-PSS rather than
// rsaEncryption, so it is restricted to PSS and must refuse PKCS1v15 signing
static constexpr std::string_view PSS_RESTRICTED_PRIVATE_KEY{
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
-----END PRIVATE KEY-----)"};

// A PKCS1-v1_5 signature over LEADING_ZERO_MESSAGE under the key above whose
// leading octet is zero, which holds for roughly one signature in 256. Signing
// cannot be asked for that property, so a known pair is pinned to keep the
// truncation case deterministic rather than a rare coincidence
static constexpr std::string_view LEADING_ZERO_MESSAGE{"probe-962"};
static constexpr std::string_view LEADING_ZERO_SIGNATURE_HEX{
    "006dd09d02b89420a6485f64197ae248fceb2bfdc83ea36a544c92317c04b64c"
    "304f5d204a8c85f79d78b6a234d1b8e47b1b79331d835862f8096fa2524f0c9a"
    "728d6b0872d04198fed0c2d9790281a018482ff072f7ad4113b5a05fb3d034b6"
    "bfe171f3b8ea32b7debf07607736b49f4de633849835894a34340452b6fa3082"
    "b5990771e168c0606d03f7a4efcf88dd3d92f2a07b9c0127b33c89c21169fbd9"
    "466b5af8a451768a629d42a64fc7283f7682e734da3374a654b6d2c75c0f4867"
    "38b4745418e788ecb037d9ca714b53e546d5dfacfe4a8fcf9af095ae5f581960"
    "bc91c2b308b65aac038b12de9275bad0020e8ea11bf788402c506920c5f4dc60"};

// The RSA key above with its public exponent changed from 65537 to
// 65536, which RFC 8017 Section 3.1 excludes because an even exponent is
// not invertible modulo the totient. Every octet length is unchanged, so
// only the value is unacceptable
static constexpr std::string_view EVEN_EXPONENT_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MIIEvgIBADANBgkqhkiG9w0BAQEFAASCBKgwggSkAgEAAoIBAQCf6K9Ys3QJNItd
zsY1wcY65kd27pBwZPdKUVNp/ZyTEtUQNwBTh8h7Pusq29loLOkonpxvkpmcNwif
6A4KsTQUjo5l0K+AAY2qgUfoPUAA2TyVZIVzVtai2LnHNeWzYg3h8NENoGhd5cGe
K6s4XzNMyWnIWJfiyCZo+lom4oYf3sDJeQeDgBgAU5TE4w8MzgSCV7GTNZGjTP+r
BF+Piopto2oXY/bh0s5yWeiMSoPWL5kpmfg/MPimXDzkNKNzpKb3Q46kVbnjPGJf
YR9/n17PjqP3X/Z3pKVLMWE3Cu9plgoEmX6816AnPGwdY/CsZw1HfWMRdrqR6mNs
CynQU4EnAgMBAAACggEADdJY8FEijcvNjWAwCw7NXuNEo2e0yGI8awoN1wglc85E
PaXjZf+YjpPo/nKzn1OHxmEJ+ILdZX6Zmj4T6KIEdGUWCIA54ICXNCOp3s2x2IuZ
DE38qEmF59wqbVOf9RoGmn7sMuyog2U2j8C1M1GB56Mz0i4GLYNLU/Y/u0NdKyfn
hYRijuGOIb/TcC0MOy269XhsAVr+Ntat0OzlITbaGKGW0yOr96hUY2Ocax99xbtj
MyiYhB5Hu99yHn7ZPRtfATnmAujjWPV7Knd9n1eO+hC6X8f+eKl9v+iqLuhNnFBG
Hhd3So/FZ0W3qXTXfC0Oq4TUsRjf4k4EtOcGf80SoQKBgQDNgIkLvSpSM0iXFRni
79eYMXwWIiwSjkDT15E1ByEucYKWn+lVD3PvuZKJxazJQk60j1hMpYoLCeI3REg9
kzY7dxXhkLyF1Y/mehPGK2dsth7J+hkOv6Ly4+oce7e9pb5UmEZ4mPnIQsWs7FcC
WKQDZBCR5yf3iGzeJD210UVz7wKBgQDHNAhal2uR5Cc6Tf9ig7tdjxnJGJDC/7yS
pDyhp7c2OjTqgxYLRVtXyjkc+P6kIxYG/AB8x1nOc6EwaNXYCOVr7PYA215Z5sVV
i3XG7ZvGwwMg+ox9dPFZR+0e2YWLo9JL1k3mYjbYBqtHScsO4UevcobeVabXvf5F
+C+Ef9euSQKBgFkln032W7uY/656uuYVgYNGRDwdytyp1TmQ1C8azqwlFa9d44zA
zVx7NjSKCjCskRQG8xkc3st3GCk9d9EuYWJegKF/dijgwjILVzSqc41XW/fmhKQ/
QeL4OADvMoAUvIJaJIgAZKsZPEONqxkbdtr5t65zhoT9K60aL6MGC4kFAoGBAKNP
JQof2TBhu0cxao15McIh7yHN4d/7iL0vqAVfWfQ7A+a+UPQsiBYQ04HNH/WwTf6r
2jpxtE5svVjSmX3izTMNsSBCt7c8Wcsn6gaMBYmNlqMSxNqVZMetD9iau8EfLOi/
aF3XZt7zmLd459/rELnlSmw8C+wS9sKmFU6rAEcBAoGBAKjY106zrDBKimEiTbJO
mdLIwwdsrh0uOwm5FmY4pIOEyEeFpqWFWOxDn4naG6Hp+YxihTLlwCaOKc+iAYEu
Xjersz7376iVIjBnOpRv8wRSrHPlp73lCM2Kqs94DawP4MDfO9qCQs0rBIhcDChZ
LotnyAB/PnO2eU6aOt6q6EcZ
-----END PRIVATE KEY-----
)"};

// The same key with its public exponent given a leading zero octet where
// the next octet is already below 0x80, which X.690 Section 8.3 makes a
// non-canonical encoding
static constexpr std::string_view NONCANONICAL_EXPONENT_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MIIEvgIBADANBgkqhkiG9w0BAQEFAASCBKgwggSkAgEAAoIBAQCf6K9Ys3QJNItd
zsY1wcY65kd27pBwZPdKUVNp/ZyTEtUQNwBTh8h7Pusq29loLOkonpxvkpmcNwif
6A4KsTQUjo5l0K+AAY2qgUfoPUAA2TyVZIVzVtai2LnHNeWzYg3h8NENoGhd5cGe
K6s4XzNMyWnIWJfiyCZo+lom4oYf3sDJeQeDgBgAU5TE4w8MzgSCV7GTNZGjTP+r
BF+Piopto2oXY/bh0s5yWeiMSoPWL5kpmfg/MPimXDzkNKNzpKb3Q46kVbnjPGJf
YR9/n17PjqP3X/Z3pKVLMWE3Cu9plgoEmX6816AnPGwdY/CsZw1HfWMRdrqR6mNs
CynQU4EnAgMAAQECggEADdJY8FEijcvNjWAwCw7NXuNEo2e0yGI8awoN1wglc85E
PaXjZf+YjpPo/nKzn1OHxmEJ+ILdZX6Zmj4T6KIEdGUWCIA54ICXNCOp3s2x2IuZ
DE38qEmF59wqbVOf9RoGmn7sMuyog2U2j8C1M1GB56Mz0i4GLYNLU/Y/u0NdKyfn
hYRijuGOIb/TcC0MOy269XhsAVr+Ntat0OzlITbaGKGW0yOr96hUY2Ocax99xbtj
MyiYhB5Hu99yHn7ZPRtfATnmAujjWPV7Knd9n1eO+hC6X8f+eKl9v+iqLuhNnFBG
Hhd3So/FZ0W3qXTXfC0Oq4TUsRjf4k4EtOcGf80SoQKBgQDNgIkLvSpSM0iXFRni
79eYMXwWIiwSjkDT15E1ByEucYKWn+lVD3PvuZKJxazJQk60j1hMpYoLCeI3REg9
kzY7dxXhkLyF1Y/mehPGK2dsth7J+hkOv6Ly4+oce7e9pb5UmEZ4mPnIQsWs7FcC
WKQDZBCR5yf3iGzeJD210UVz7wKBgQDHNAhal2uR5Cc6Tf9ig7tdjxnJGJDC/7yS
pDyhp7c2OjTqgxYLRVtXyjkc+P6kIxYG/AB8x1nOc6EwaNXYCOVr7PYA215Z5sVV
i3XG7ZvGwwMg+ox9dPFZR+0e2YWLo9JL1k3mYjbYBqtHScsO4UevcobeVabXvf5F
+C+Ef9euSQKBgFkln032W7uY/656uuYVgYNGRDwdytyp1TmQ1C8azqwlFa9d44zA
zVx7NjSKCjCskRQG8xkc3st3GCk9d9EuYWJegKF/dijgwjILVzSqc41XW/fmhKQ/
QeL4OADvMoAUvIJaJIgAZKsZPEONqxkbdtr5t65zhoT9K60aL6MGC4kFAoGBAKNP
JQof2TBhu0cxao15McIh7yHN4d/7iL0vqAVfWfQ7A+a+UPQsiBYQ04HNH/WwTf6r
2jpxtE5svVjSmX3izTMNsSBCt7c8Wcsn6gaMBYmNlqMSxNqVZMetD9iau8EfLOi/
aF3XZt7zmLd459/rELnlSmw8C+wS9sKmFU6rAEcBAoGBAKjY106zrDBKimEiTbJO
mdLIwwdsrh0uOwm5FmY4pIOEyEeFpqWFWOxDn4naG6Hp+YxihTLlwCaOKc+iAYEu
Xjersz7376iVIjBnOpRv8wRSrHPlp73lCM2Kqs94DawP4MDfO9qCQs0rBIhcDChZ
LotnyAB/PnO2eU6aOt6q6EcZ
-----END PRIVATE KEY-----
)"};

// The same key with the modulus sign octet set, making it a negative
// INTEGER that must not be reinterpreted as a large positive one
static constexpr std::string_view NEGATIVE_MODULUS_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MIIEvgIBADANBgkqhkiG9w0BAQEFAASCBKgwggSkAgEAAoIBAYCf6K9Ys3QJNItd
zsY1wcY65kd27pBwZPdKUVNp/ZyTEtUQNwBTh8h7Pusq29loLOkonpxvkpmcNwif
6A4KsTQUjo5l0K+AAY2qgUfoPUAA2TyVZIVzVtai2LnHNeWzYg3h8NENoGhd5cGe
K6s4XzNMyWnIWJfiyCZo+lom4oYf3sDJeQeDgBgAU5TE4w8MzgSCV7GTNZGjTP+r
BF+Piopto2oXY/bh0s5yWeiMSoPWL5kpmfg/MPimXDzkNKNzpKb3Q46kVbnjPGJf
YR9/n17PjqP3X/Z3pKVLMWE3Cu9plgoEmX6816AnPGwdY/CsZw1HfWMRdrqR6mNs
CynQU4EnAgMBAAECggEADdJY8FEijcvNjWAwCw7NXuNEo2e0yGI8awoN1wglc85E
PaXjZf+YjpPo/nKzn1OHxmEJ+ILdZX6Zmj4T6KIEdGUWCIA54ICXNCOp3s2x2IuZ
DE38qEmF59wqbVOf9RoGmn7sMuyog2U2j8C1M1GB56Mz0i4GLYNLU/Y/u0NdKyfn
hYRijuGOIb/TcC0MOy269XhsAVr+Ntat0OzlITbaGKGW0yOr96hUY2Ocax99xbtj
MyiYhB5Hu99yHn7ZPRtfATnmAujjWPV7Knd9n1eO+hC6X8f+eKl9v+iqLuhNnFBG
Hhd3So/FZ0W3qXTXfC0Oq4TUsRjf4k4EtOcGf80SoQKBgQDNgIkLvSpSM0iXFRni
79eYMXwWIiwSjkDT15E1ByEucYKWn+lVD3PvuZKJxazJQk60j1hMpYoLCeI3REg9
kzY7dxXhkLyF1Y/mehPGK2dsth7J+hkOv6Ly4+oce7e9pb5UmEZ4mPnIQsWs7FcC
WKQDZBCR5yf3iGzeJD210UVz7wKBgQDHNAhal2uR5Cc6Tf9ig7tdjxnJGJDC/7yS
pDyhp7c2OjTqgxYLRVtXyjkc+P6kIxYG/AB8x1nOc6EwaNXYCOVr7PYA215Z5sVV
i3XG7ZvGwwMg+ox9dPFZR+0e2YWLo9JL1k3mYjbYBqtHScsO4UevcobeVabXvf5F
+C+Ef9euSQKBgFkln032W7uY/656uuYVgYNGRDwdytyp1TmQ1C8azqwlFa9d44zA
zVx7NjSKCjCskRQG8xkc3st3GCk9d9EuYWJegKF/dijgwjILVzSqc41XW/fmhKQ/
QeL4OADvMoAUvIJaJIgAZKsZPEONqxkbdtr5t65zhoT9K60aL6MGC4kFAoGBAKNP
JQof2TBhu0cxao15McIh7yHN4d/7iL0vqAVfWfQ7A+a+UPQsiBYQ04HNH/WwTf6r
2jpxtE5svVjSmX3izTMNsSBCt7c8Wcsn6gaMBYmNlqMSxNqVZMetD9iau8EfLOi/
aF3XZt7zmLd459/rELnlSmw8C+wS9sKmFU6rAEcBAoGBAKjY106zrDBKimEiTbJO
mdLIwwdsrh0uOwm5FmY4pIOEyEeFpqWFWOxDn4naG6Hp+YxihTLlwCaOKc+iAYEu
Xjersz7376iVIjBnOpRv8wRSrHPlp73lCM2Kqs94DawP4MDfO9qCQs0rBIhcDChZ
LotnyAB/PnO2eU6aOt6q6EcZ
-----END PRIVATE KEY-----
)"};

// The same key with one octet appended inside the privateKey octets, so the
// RSAPrivateKey SEQUENCE no longer fills them. The enclosing lengths are
// widened to match, leaving the outer structure well formed
static constexpr std::string_view TRAILING_BYTES_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MIIEvwIBADANBgkqhkiG9w0BAQEFAASCBKkwggSkAgEAAoIBAQCf6K9Ys3QJNItd
zsY1wcY65kd27pBwZPdKUVNp/ZyTEtUQNwBTh8h7Pusq29loLOkonpxvkpmcNwif
6A4KsTQUjo5l0K+AAY2qgUfoPUAA2TyVZIVzVtai2LnHNeWzYg3h8NENoGhd5cGe
K6s4XzNMyWnIWJfiyCZo+lom4oYf3sDJeQeDgBgAU5TE4w8MzgSCV7GTNZGjTP+r
BF+Piopto2oXY/bh0s5yWeiMSoPWL5kpmfg/MPimXDzkNKNzpKb3Q46kVbnjPGJf
YR9/n17PjqP3X/Z3pKVLMWE3Cu9plgoEmX6816AnPGwdY/CsZw1HfWMRdrqR6mNs
CynQU4EnAgMBAAECggEADdJY8FEijcvNjWAwCw7NXuNEo2e0yGI8awoN1wglc85E
PaXjZf+YjpPo/nKzn1OHxmEJ+ILdZX6Zmj4T6KIEdGUWCIA54ICXNCOp3s2x2IuZ
DE38qEmF59wqbVOf9RoGmn7sMuyog2U2j8C1M1GB56Mz0i4GLYNLU/Y/u0NdKyfn
hYRijuGOIb/TcC0MOy269XhsAVr+Ntat0OzlITbaGKGW0yOr96hUY2Ocax99xbtj
MyiYhB5Hu99yHn7ZPRtfATnmAujjWPV7Knd9n1eO+hC6X8f+eKl9v+iqLuhNnFBG
Hhd3So/FZ0W3qXTXfC0Oq4TUsRjf4k4EtOcGf80SoQKBgQDNgIkLvSpSM0iXFRni
79eYMXwWIiwSjkDT15E1ByEucYKWn+lVD3PvuZKJxazJQk60j1hMpYoLCeI3REg9
kzY7dxXhkLyF1Y/mehPGK2dsth7J+hkOv6Ly4+oce7e9pb5UmEZ4mPnIQsWs7FcC
WKQDZBCR5yf3iGzeJD210UVz7wKBgQDHNAhal2uR5Cc6Tf9ig7tdjxnJGJDC/7yS
pDyhp7c2OjTqgxYLRVtXyjkc+P6kIxYG/AB8x1nOc6EwaNXYCOVr7PYA215Z5sVV
i3XG7ZvGwwMg+ox9dPFZR+0e2YWLo9JL1k3mYjbYBqtHScsO4UevcobeVabXvf5F
+C+Ef9euSQKBgFkln032W7uY/656uuYVgYNGRDwdytyp1TmQ1C8azqwlFa9d44zA
zVx7NjSKCjCskRQG8xkc3st3GCk9d9EuYWJegKF/dijgwjILVzSqc41XW/fmhKQ/
QeL4OADvMoAUvIJaJIgAZKsZPEONqxkbdtr5t65zhoT9K60aL6MGC4kFAoGBAKNP
JQof2TBhu0cxao15McIh7yHN4d/7iL0vqAVfWfQ7A+a+UPQsiBYQ04HNH/WwTf6r
2jpxtE5svVjSmX3izTMNsSBCt7c8Wcsn6gaMBYmNlqMSxNqVZMetD9iau8EfLOi/
aF3XZt7zmLd459/rELnlSmw8C+wS9sKmFU6rAEcBAoGBAKjY106zrDBKimEiTbJO
mdLIwwdsrh0uOwm5FmY4pIOEyEeFpqWFWOxDn4naG6Hp+YxihTLlwCaOKc+iAYEu
Xjersz7376iVIjBnOpRv8wRSrHPlp73lCM2Kqs94DawP4MDfO9qCQs0rBIhcDChZ
LotnyAB/PnO2eU6aOt6q6EcZAA==
-----END PRIVATE KEY-----
)"};

static constexpr std::string_view MODULUS_HEX{
    "9fe8af58b37409348b5dcec635c1c63ae64776ee907064f74a515369fd9c9312"
    "d51037005387c87b3eeb2adbd9682ce9289e9c6f92999c37089fe80e0ab13414"
    "8e8e65d0af80018daa8147e83d4000d93c9564857356d6a2d8b9c735e5b3620d"
    "e1f0d10da0685de5c19e2bab385f334cc969c85897e2c82668fa5a26e2861fde"
    "c0c97907838018005394c4e30f0cce048257b1933591a34cffab045f8f8a8a6d"
    "a36a1763f6e1d2ce7259e88c4a83d62f992999f83f30f8a65c3ce434a373a4a6"
    "f7438ea455b9e33c625f611f7f9f5ecf8ea3f75ff677a4a54b3161370aef6996"
    "0a04997ebcd7a0273c6c1d63f0ac670d477d631176ba91ea636c0b29d0538127"};

static constexpr std::string_view EXPONENT_HEX{"010001"};

static constexpr std::string_view SIGNATURE_SHA256_HEX{
    "935fb06194272d8c59729a4ebc19b1152ed553030ba2175d52d4a65f6577444a"
    "cac9cc65296b85ec76e243a8b71c3ecc8db9d4595b7b7a598fd07fb538854f54"
    "0aaaaf9d7c00697f5e8146d48ef8968daf74c369fd32f51769a8dd53dec10223"
    "0987d7a89435d9868fc9ea0d3f98a62c7fd6d46b44bf4ac4ff4748d4471f620a"
    "cf47c6f6b81d2a5dcc68041f8625b563ffbb12f3e67d787bb0b61674e2b0831c"
    "1440d55c65d0f9be8c9c5d92d26942a5bb9bc16d48fa012a1f3060a1c4e18e00"
    "5f97c76e5e77aac1472365f92d6254d5e77ba1f73879c47b1cccf93dc7780546"
    "25229f7a6b39445d377f10c922399e31447ece1a40587dabd55660bc708bfde5"};

static constexpr std::string_view SIGNATURE_SHA384_HEX{
    "7b23a38a1f9e222ee227c251548ca052ae35f7d748d4394e9b1ea6037d7f10d5"
    "aafc677a3864111e479a4d29937e980b00fcf2a481719dff7e53748eb4be1823"
    "88bd590a78ca5b0cbed432e54ef1dcb5ce00964c59c7eb02bb196f09904944a6"
    "8cbab16a4ee89111ec0bed469041b171b304692699ec0a93a4ef3dfa16612a79"
    "57aa7b9ebd6168af54c51e6b58e3cf2fc321e6d577be2d2f62629c0c0dd1e1b0"
    "9a26324cd64482d7e3ac7923eceb18c66b80fbf9e2c29e662a8c6ddea3057cb7"
    "34b27aa6572ac5dcb4aff40104457d9ec36282f8db2e29a5e78d0c5c055c979d"
    "52cf463962974976cce6c71179b9c95c04e2a3133d6157f911dbce83583a21d4"};

static constexpr std::string_view SIGNATURE_SHA512_HEX{
    "15e37914281fb105f833706b3c1796dd6bbb740873668812df8d68727e0d80b2"
    "befee774d16f97927caa63a86fcb31d2f65c9572ba49750364de26e650899361"
    "746496c692ac9a0e1977b9df286cce35dd3cce2ef16246771fca40362f8aae90"
    "e99a5c4c28b8c5f738d2362bc528e6a5d8d68a79155ccce12e3e6ea10bda296e"
    "eddfe4514f9b84b60aca26cdef4e47d58987ff545de69f99e57d6230c173a309"
    "2ad2f17ce48ea2056603248c9b8bacdfb70ab173c2e7dfee39f421fdb85ac07f"
    "9d5d2685212eb389480adbea706ae807d48cc2d94ba559d4f6ff980df5b6404f"
    "0d30ce586d2f22ca253f74662cd3a366cb589f0d9514fe3d14c54649493f97e6"};

// The private components of the RSA key above, so that the same known-answer
// signatures can be reproduced from the raw integers rather than the document
static constexpr std::string_view PRIVATE_EXPONENT_HEX{
    "0dd258f051228dcbcd8d60300b0ecd5ee344a367b4c8623c6b0a0dd7082573ce"
    "443da5e365ff988e93e8fe72b39f5387c66109f882dd657e999a3e13e8a20474"
    "6516088039e080973423a9decdb1d88b990c4dfca84985e7dc2a6d539ff51a06"
    "9a7eec32eca88365368fc0b5335181e7a333d22e062d834b53f63fbb435d2b27"
    "e78584628ee18e21bfd3702d0c3b2dbaf5786c015afe36d6add0ece52136da18"
    "a196d323abf7a85463639c6b1f7dc5bb63332898841e47bbdf721e7ed93d1b5f"
    "0139e602e8e358f57b2a777d9f578efa10ba5fc7fe78a97dbfe8aa2ee84d9c50"
    "461e17774a8fc56745b7a974d77c2d0eab84d4b118dfe24e04b4e7067fcd12a1"};
static constexpr std::string_view PRIME1_HEX{
    "cd80890bbd2a523348971519e2efd798317c16222c128e40d3d7913507212e71"
    "82969fe9550f73efb99289c5acc9424eb48f584ca58a0b09e23744483d93363b"
    "7715e190bc85d58fe67a13c62b676cb61ec9fa190ebfa2f2e3ea1c7bb7bda5be"
    "5498467898f9c842c5acec570258a403641091e727f7886cde243db5d14573ef"};
static constexpr std::string_view PRIME2_HEX{
    "c734085a976b91e4273a4dff6283bb5d8f19c91890c2ffbc92a43ca1a7b7363a"
    "34ea83160b455b57ca391cf8fea4231606fc007cc759ce73a13068d5d808e56b"
    "ecf600db5e59e6c5558b75c6ed9bc6c30320fa8c7d74f15947ed1ed9858ba3d2"
    "4bd64de66236d806ab4749cb0ee147af7286de55a6d7bdfe45f82f847fd7ae49"};
static constexpr std::string_view EXPONENT1_HEX{
    "59259f4df65bbb98ffae7abae615818346443c1dcadca9d53990d42f1aceac25"
    "15af5de38cc0cd5c7b36348a0a30ac911406f3191cdecb7718293d77d12e6162"
    "5e80a17f7628e0c2320b5734aa738d575bf7e684a43f41e2f83800ef328014bc"
    "825a24880064ab193c438dab191b76daf9b7ae738684fd2bad1a2fa3060b8905"};
static constexpr std::string_view EXPONENT2_HEX{
    "a34f250a1fd93061bb47316a8d7931c221ef21cde1dffb88bd2fa8055f59f43b"
    "03e6be50f42c881610d381cd1ff5b04dfeabda3a71b44e6cbd58d2997de2cd33"
    "0db12042b7b73c59cb27ea068c05898d96a312c4da9564c7ad0fd89abbc11f2c"
    "e8bf685dd766def398b778e7dfeb10b9e54a6c3c0bec12f6c2a6154eab004701"};
static constexpr std::string_view COEFFICIENT_HEX{
    "a8d8d74eb3ac304a8a61224db24e99d2c8c3076cae1d2e3b09b9166638a48384"
    "c84785a6a58558ec439f89da1ba1e9f98c628532e5c0268e29cfa201812e5e37"
    "abb33ef7efa8952230673a946ff30452ac73e5a7bde508cd8aaacf780dac0fe0"
    "c0df3bda8242cd2b04885c0c28592e8b67c8007f3e73b6794e9a3adeaae84719"};

// A modulus one above a power of two, so that every word between its two ends
// is zero. The constant the private operation reduces through comes from
// dividing a power of the word base by the modulus, and that division carries
// a borrow across those zero words, which a key modulus never does
static constexpr std::string_view SPARSE_MODULUS_HEX{
    "8000000000000000000000000000000000000000000000000000000000000000"
    "0000000000000000000000000000000000000000000000000000000000000000"
    "0000000000000000000000000000000000000000000000000000000000000000"
    "0000000000000000000000000000000000000000000000000000000000000000"
    "0000000000000000000000000000000000000000000000000000000000000000"
    "0000000000000000000000000000000000000000000000000000000000000000"
    "0000000000000000000000000000000000000000000000000000000000000000"
    "0000000000000000000000000000000000000000000000000000000000000001"};
// Elliptic curve keys, one per supported curve, as the private scalar and the
// public point coordinates
static constexpr std::string_view P256_D_HEX{
    "b6d7a9c5ca7e3b05c28f8fafe2c19cc51c5045703c0f94afbb4db285c1ef6ddd"};
static constexpr std::string_view P256_QX_HEX{
    "d930111925aaf05f7b8aadcd838f30084376e9cc73cbc382cdb15afba65f9da2"};
static constexpr std::string_view P256_QY_HEX{
    "e6593366a8563a47369b6cc93a8b65e8adffc7af934acf4e9f340ac1bdf90f14"};

static constexpr std::string_view P384_D_HEX{
    "02d5a44b4f3b542bdcfd311b0697d2cc8f593453fce78a65af26fa2d5a2f1534"
    "6880d0904bafd103b1e0e6a0d7e25b50"};
static constexpr std::string_view P384_QX_HEX{
    "9c0c86e4069fbc1334034e6746ba23bce4c280d36bc147245b422f9767ed6bf9"
    "60c1f5e13138dbff9f72d012cedc61ff"};
static constexpr std::string_view P384_QY_HEX{
    "86d66436fd623dfd007354ef241d0b45d1480f5295f56c4e86243411cdf671d6"
    "d359a4aef3e36eb0a5acea677cd15f06"};

static constexpr std::string_view P521_D_HEX{
    "011d9c388a9f757f0b665a7dfc5c877eed242ee30eeee9d4e7fa5bbfeaae19d9"
    "c7bfc093b7004cae81e4448eb7a0929080fff4600bd2493fd87eaf9557fed1aa"
    "45ff"};
static constexpr std::string_view P521_QX_HEX{
    "01471aed01e0ebd9486a5acc37de6e1928e7aa9c4d542e63c4fae50ee9126d17"
    "1cd101e90f38f9d18dd29cc609489a4063e844e6b7246cb48808f910ae389e77"
    "216f"};
static constexpr std::string_view P521_QY_HEX{
    "0144d992633416fec1c5e87e156f4551e26ff34f6a494f7ea9e891c8f41bc6ee"
    "5b08d302f139eda5656c3a139ab71f1db2879170a1a5dedc3214e3e7ce630fef"
    "4300"};

// RFC 6979 Appendix A.2.5: the NIST P-256 example key and the deterministic
// ECDSA signature it produces over the message below with SHA-256, reproduced
// only by a backend that derives the nonce deterministically
static constexpr std::string_view RFC6979_MESSAGE{"sample"};
static constexpr std::string_view RFC6979_P256_D_HEX{
    "c9afa9d845ba75166b5c215767b1d6934e50c3db36e89b127b8a622b120f6721"};
static constexpr std::string_view RFC6979_P256_QX_HEX{
    "60fed4ba255a9d31c961eb74c6356d68c049b8923b61fa6ce669622e60f29fb6"};
static constexpr std::string_view RFC6979_P256_QY_HEX{
    "7903fe1008b8bc99a41ae9e95628bc64f2f1b20c2d7e9f5177a3c294d4462299"};
static constexpr std::string_view RFC6979_P256_SIGNATURE_HEX{
    "efd48b2aacb6a8fd1140dd9cd45e81d69d2c877b56aaf991c34d0ea84eaf3716"
    "f7cb1c942d657c41d436c7a1b6e29f65f3e900dbb9aff4064dc4ab2f843acda8"};

// RFC 6979 Appendix A.2.6: the NIST P-384 example key and the deterministic
// ECDSA signature it produces over the same message with SHA-384
static constexpr std::string_view RFC6979_P384_D_HEX{
    "6b9d3dad2e1b8c1c05b19875b6659f4de23c3b667bf297ba9aa47740787137d8"
    "96d5724e4c70a825f872c9ea60d2edf5"};
static constexpr std::string_view RFC6979_P384_QX_HEX{
    "ec3a4e415b4e19a4568618029f427fa5da9a8bc4ae92e02e06aae5286b300c64"
    "def8f0ea9055866064a254515480bc13"};
static constexpr std::string_view RFC6979_P384_QY_HEX{
    "8015d9b72d7d57244ea8ef9ac0c621896708a59367f9dfb9f54ca84b3f1c9db1"
    "288b231c3ae0d4fe7344fd2533264720"};
static constexpr std::string_view RFC6979_P384_SIGNATURE_HEX{
    "94edbb92a5ecb8aad4736e56c691916b3f88140666ce9fa73d64c4ea95ad133c"
    "81a648152e44acf96e36dd1e80fabe46"
    "99ef4aeb15f178cea1fe40db2603138f130e740a19624526203b6351d0a3a94f"
    "a329c145786e679e7b82c71a38628ac8"};

// The same keys signing a second message draw a different deterministic nonce,
// so these exercise the signing scalar multiplication and inverse over another
// secret value (RFC 6979 Appendix A.2.5 and A.2.6, message "test")
static constexpr std::string_view RFC6979_TEST_MESSAGE{"test"};
static constexpr std::string_view RFC6979_P256_TEST_SIGNATURE_HEX{
    "f1abb023518351cd71d881567b1ea663ed3efcf6c5132b354f28d3b0b7d38367"
    "019f4113742a2b14bd25926b49c649155f267e60d3814b4c0cc84250e46f0083"};
static constexpr std::string_view RFC6979_P384_TEST_SIGNATURE_HEX{
    "8203b63d3c853e8d77227fb377bcf7b7b772e97892a80f36ab775d509d7a5feb"
    "0542a7f0812998da8f1dd3ca3cf023db"
    "ddd0760448d42d8a43af45af836fce4de8be06b485e9b61b827c2f13173923e0"
    "6a739f040649a667bf3b828246baa5a5"};

// A message whose first candidate nonce for the P-256 key above comes out at
// ffffffff55081f39... and so falls outside the interval the drawing of RFC 6979
// Section 3.2 step h holds a candidate to, which leaves it rejected and the
// generator advanced for the 2b0643a4... the signature below is built over.
// Found by search over messages, as the P-256 order leaves only the top thirty
// two bits free and a candidate is refused at that rate
static constexpr std::string_view RFC6979_P256_REDRAW_MESSAGE{
    "nonce10838338225"};
static constexpr std::string_view RFC6979_P256_REDRAW_SIGNATURE_HEX{
    "2dd68e8d15fceed77b6a9186f9f2dc711948910c00f681d7901be046b2952338"
    "73b5dd7d87296b1ec44bb0c1e0d1beabd7d55074db2696d6fefbdc4e3783ac7a"};

// Edwards keys as their raw seed, the Ed25519 public key that verifies a
// signature the Apple backend randomizes, and the deterministic Ed448
// signature over the message (RFC 8032 uses no randomization for Ed448)
static constexpr std::string_view ED25519_SEED_HEX{
    "741ec35ce5e07089ca782f88de00d8103a1cd8e8b116acd8afd922c01bee7867"};
static constexpr std::string_view ED25519_PUBLIC_HEX{
    "48539e4fb623b0d221f8cd7e9c20469c1f55598bb5bb236a8a2cc2661c1d743a"};

static constexpr std::string_view ED448_SEED_HEX{
    "7027028140c9eb422935e1d309e01e66670389173da4f66c4016c2492513b4c1"
    "989263ea13250e65a784aa8c01a9960a7416c2e2879b2a2295"};
static constexpr std::string_view ED448_SIGNATURE_HEX{
    "cb5ee48e2aa415ed66c0b0485683af33f66976193425e6306eda272f9258dd0b"
    "d9a14223a295425d21adc4128f326f80805532ac3af546eb806c922e7cfda76a"
    "e959fc284b2c1fe36291845a4ce6133d7a8ca63396cd36e4568628d74c4e583f"
    "47689456454a7561d89194386ca54fc82f00"};

// The Edwards and remaining curve keys again, this time as the unencrypted
// PKCS#8 documents the algorithm identifier path has to recognise, each holding
// the same private key as the hexadecimal constants above so a document that
// parses can be checked against a known signature
static constexpr std::string_view ED25519_PKCS8_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MC4CAQAwBQYDK2VwBCIEIHQew1zl4HCJyngviN4A2BA6HNjosRas2K/ZIsAb7nhn
-----END PRIVATE KEY-----
)"};

static constexpr std::string_view ED448_PKCS8_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MEcCAQAwBQYDK2VxBDsEOXAnAoFAyetCKTXh0wngHmZnA4kXPaT2bEAWwkklE7TB
mJJj6hMlDmWnhKqMAamWCnQWwuKHmyoilQ==
-----END PRIVATE KEY-----
)"};

static constexpr std::string_view P384_PKCS8_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MIG2AgEAMBAGByqGSM49AgEGBSuBBAAiBIGeMIGbAgEBBDAC1aRLTztUK9z9MRsG
l9LMj1k0U/znimWvJvotWi8VNGiA0JBLr9EDseDmoNfiW1ChZANiAAScDIbkBp+8
EzQDTmdGuiO85MKA02vBRyRbQi+XZ+1r+WDB9eExONv/n3LQEs7cYf+G1mQ2/WI9
/QBzVO8kHQtF0UgPUpX1bE6GJDQRzfZx1tNZpK7z426wpazqZ3zRXwY=
-----END PRIVATE KEY-----
)"};

static constexpr std::string_view P521_PKCS8_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MIHuAgEAMBAGByqGSM49AgEGBSuBBAAjBIHWMIHTAgEBBEIBHZw4ip91fwtmWn38
XId+7SQu4w7u6dTn+lu/6q4Z2ce/wJO3AEyugeREjregkpCA//RgC9JJP9h+r5VX
/tGqRf+hgYkDgYYABAFHGu0B4OvZSGpazDfebhko56qcTVQuY8T65Q7pEm0XHNEB
6Q84+dGN0pzGCUiaQGPoROa3JGy0iAj5EK44nnchbwFE2ZJjNBb+wcXofhVvRVHi
b/NPaklPfqnokcj0G8buWwjTAvE57aVlbDoTmrcfHbKHkXChpd7cMhTj585jD+9D
AA==
-----END PRIVATE KEY-----
)"};

// A private key whose version is the value one past the highest the standard
// defines, so no reader that follows it can know what the document holds
static constexpr std::string_view PKCS8_VERSION_TOO_HIGH_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MBYCAQIwDQYJKoZIhvcNAQEBBQAEAjAA
-----END PRIVATE KEY-----
)"};

// The algorithm identifier written as a bare object identifier rather than the
// sequence that has to enclose it
static constexpr std::string_view PKCS8_ALGORITHM_NOT_A_SEQUENCE_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MBICAQAGCSqGSIb3DQEBAQQCMAA=
-----END PRIVATE KEY-----
)"};

// The private key written as a sequence rather than the octet string the
// standard requires, so its bytes are not where a reader looks for them
static constexpr std::string_view PKCS8_PRIVATE_KEY_NOT_AN_OCTET_STRING_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MBYCAQAwDQYJKoZIhvcNAQEBBQAwAjAA
-----END PRIVATE KEY-----
)"};

// An algorithm identifier holding only its parameters, with the object
// identifier that names the algorithm left out
static constexpr std::string_view PKCS8_ALGORITHM_WITHOUT_AN_IDENTIFIER_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MAsCAQAwAgUABAIwAA==
-----END PRIVATE KEY-----
)"};

// A well formed document naming the digital signature algorithm, which this
// library does not implement
static constexpr std::string_view PKCS8_UNKNOWN_ALGORITHM_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MBICAQAwCQYHKoZIzjgEAQQCMAA=
-----END PRIVATE KEY-----
)"};

// An elliptic curve key whose algorithm identifier omits the parameters that
// say which curve the private key belongs to
static constexpr std::string_view PKCS8_EC_WITHOUT_CURVE_PARAMETERS_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MBICAQAwCQYHKoZIzj0CAQQCMAA=
-----END PRIVATE KEY-----
)"};

// An elliptic curve key on the Koblitz curve over a 256-bit prime field, which
// is a real curve this library does not support
static constexpr std::string_view PKCS8_UNKNOWN_CURVE_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MBkCAQAwEAYHKoZIzj0CAQYFK4EEAAoEAjAA
-----END PRIVATE KEY-----
)"};

// The four documents below each drop one of the leading components the standard
// requires of an RSA private key, in the order a reader meets them
static constexpr std::string_view RSA_WITHOUT_A_VERSION_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MBkCAQAwDQYJKoZIhvcNAQEBBQAEBTADBAEA
-----END PRIVATE KEY-----
)"};

static constexpr std::string_view RSA_WITHOUT_A_MODULUS_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MBkCAQAwDQYJKoZIhvcNAQEBBQAEBTADAgEB
-----END PRIVATE KEY-----
)"};

static constexpr std::string_view RSA_WITHOUT_A_PUBLIC_EXPONENT_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MIGfAgEAMA0GCSqGSIb3DQEBAQUABIGKMIGHAgEBAoGBAMzMzMzMzMzMzMzMzMzM
zMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzM
zMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzM
zMzMzMzMzMzMzMzMzMzMzMzM
-----END PRIVATE KEY-----
)"};

static constexpr std::string_view RSA_WITHOUT_A_PRIVATE_EXPONENT_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MIGkAgEAMA0GCSqGSIb3DQEBAQUABIGPMIGMAgEBAoGBAMzMzMzMzMzMzMzMzMzM
zMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzM
zMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzM
zMzMzMzMzMzMzMzMzMzMzMzMAgMBAAE=
-----END PRIVATE KEY-----
)"};

// A 512-bit RSA key, small enough that the padded encoding of a wide digest no
// longer fits inside the modulus, which the standards require a signer to
// refuse rather than truncate
static constexpr std::string_view RSA_512_PRIVATE_KEY{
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

// A modulus written as an integer with no content octets at all, which encodes
// no value and so cannot be read as one
static constexpr std::string_view RSA_EMPTY_MODULUS_INTEGER_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MGMCAQAwDQYJKoZIhvcNAQEBBQAETzBNAgEAAgACAwEAAQJBAMzMzMzMzMzMzMzM
zMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzMzM
zMzMzMw=
-----END PRIVATE KEY-----
)"};

// The three documents below carry a well formed algorithm identifier naming
// the curve over a 256-bit prime field, and an inner private key that is wrong
// in one way each, so the curve is recognised before the key is refused
static constexpr std::string_view EC_KEY_NOT_A_SEQUENCE_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MDwCAQAwEwYHKoZIzj0CAQYIKoZIzj0DAQcEIgQgttepxcp+OwXCj4+v4sGcxRxQ
RXA8D5Svu02yhcHvbd0=
-----END PRIVATE KEY-----
)"};

static constexpr std::string_view EC_KEY_WITHOUT_A_VERSION_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MD4CAQAwEwYHKoZIzj0CAQYIKoZIzj0DAQcEJDAiBCC216nFyn47BcKPj6/iwZzF
HFBFcDwPlK+7TbKFwe9t3Q==
-----END PRIVATE KEY-----
)"};

static constexpr std::string_view EC_SCALAR_NOT_AN_OCTET_STRING_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MEECAQAwEwYHKoZIzj0CAQYIKoZIzj0DAQcEJzAlAgEBAiC216nFyn47BcKPj6/i
wZzFHFBFcDwPlK+7TbKFwe9t3Q==
-----END PRIVATE KEY-----
)"};

// An Edwards seed written as an integer rather than as the octet string that
// has to carry it, and one an octet short of the length the curve fixes
static constexpr std::string_view EDWARDS_SEED_NOT_AN_OCTET_STRING_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MC4CAQAwBQYDK2VwBCICIHQew1zl4HCJyngviN4A2BA6HNjosRas2K/ZIsAb7nhn
-----END PRIVATE KEY-----
)"};

static constexpr std::string_view EDWARDS_SHORT_SEED_KEY{
    R"(-----BEGIN PRIVATE KEY-----
MC0CAQAwBQYDK2VwBCEEH3Qew1zl4HCJyngviN4A2BA6HNjosRas2K/ZIsAb7ng=
-----END PRIVATE KEY-----
)"};

namespace {

// Signing over the two elliptic curve schemes uses a random nonce, so the
// output is not a fixed known answer, and the aspect under test is that a fresh
// signature verifies for its message
auto ecdsa_signature_verifies(
    const sourcemeta::core::EllipticCurve curve,
    const sourcemeta::core::SignatureHashFunction hash,
    const std::string_view scalar_hex, const std::string_view coordinate_x_hex,
    const std::string_view coordinate_y_hex) -> bool {
  const auto coordinate_x{sourcemeta::core::hex_to_bytes(coordinate_x_hex)};
  const auto coordinate_y{sourcemeta::core::hex_to_bytes(coordinate_y_hex)};
  const auto key{sourcemeta::core::make_ec_private_key(
      curve, sourcemeta::core::hex_to_bytes(scalar_hex).value(),
      coordinate_x.value(), coordinate_y.value())};
  if (!key.has_value()) {
    return false;
  }

  const auto signature{
      sourcemeta::core::ecdsa_sign(key.value(), hash, MESSAGE)};
  const auto public_key{sourcemeta::core::make_ec_public_key(
      curve, coordinate_x.value(), coordinate_y.value())};
  return signature.has_value() && public_key.has_value() &&
         sourcemeta::core::ecdsa_verify(public_key.value(), hash, MESSAGE,
                                        signature.value());
}

// A generated key must be internally consistent: the public key derived from
// it verifies a signature the private key produces
auto generated_key_signs_and_verifies(
    const sourcemeta::core::EllipticCurve curve,
    const sourcemeta::core::SignatureHashFunction hash) -> bool {
  const auto key{sourcemeta::core::generate_ec_private_key(
      curve, sourcemeta::core::system_random_source())};
  if (!key.has_value()) {
    return false;
  }

  const auto public_key{sourcemeta::core::derive_public_key(key.value())};
  const auto signature{
      sourcemeta::core::ecdsa_sign(key.value(), hash, MESSAGE)};
  return public_key.has_value() && signature.has_value() &&
         sourcemeta::core::ecdsa_verify(public_key.value(), hash, MESSAGE,
                                        signature.value());
}

// The DER a PKCS#8 PEM carries, with the encoded body joined back together
auto pem_body_der(const std::string_view pem) -> std::string {
  const auto body_begin{pem.find('\n')};
  const auto body_end{pem.rfind("-----END")};
  std::string body{pem.substr(body_begin + 1, body_end - body_begin - 1)};
  std::erase(body, '\n');
  return sourcemeta::core::base64_decode(body).value();
}

// Re-wrap a PKCS#8 PEM with a single extra byte appended to its DER, producing
// an otherwise valid document that is no longer canonical
auto with_trailing_der_byte(const std::string_view pem) -> std::string {
  auto der{pem_body_der(pem)};
  der.push_back('\x00');
  return "-----BEGIN PRIVATE KEY-----\n" +
         sourcemeta::core::base64_encode(der) + "\n-----END PRIVATE KEY-----\n";
}

// The same consistency check as above, driven from a PKCS#8 document rather
// than from the private components, so that a curve the document names is shown
// to reach the signing path carrying the right private key
auto parsed_key_signature_verifies(
    const std::string_view pem, const sourcemeta::core::EllipticCurve curve,
    const sourcemeta::core::SignatureHashFunction hash,
    const std::string_view coordinate_x_hex,
    const std::string_view coordinate_y_hex) -> bool {
  const auto key{sourcemeta::core::make_private_key(pem)};
  if (!key.has_value()) {
    return false;
  }

  const auto signature{
      sourcemeta::core::ecdsa_sign(key.value(), hash, MESSAGE)};
  const auto public_key{sourcemeta::core::make_ec_public_key(
      curve, sourcemeta::core::hex_to_bytes(coordinate_x_hex).value(),
      sourcemeta::core::hex_to_bytes(coordinate_y_hex).value())};
  return signature.has_value() && public_key.has_value() &&
         sourcemeta::core::ecdsa_verify(public_key.value(), hash, MESSAGE,
                                        signature.value());
}

// The tests below build PKCS#8 documents element by element, so that each one
// names the single thing wrong with it rather than hiding it in a blob of
// base64. Only the encoding rules these tests need are covered here: one tag
// octet, a length in its shortest form, and the content
auto der_element(const unsigned char tag, const std::string_view content)
    -> std::string {
  std::string element;
  element.push_back(static_cast<char>(tag));
  if (content.size() < 0x80) {
    element.push_back(static_cast<char>(content.size()));
  } else {
    std::string length;
    for (auto remaining{content.size()}; remaining > 0; remaining /= 0x100) {
      length.insert(length.begin(), static_cast<char>(remaining % 0x100));
    }

    element.push_back(static_cast<char>(0x80 + length.size()));
    element.append(length);
  }

  element.append(content);
  return element;
}

auto pem_document(const std::string_view der) -> std::string {
  return "-----BEGIN PRIVATE KEY-----\n" +
         sourcemeta::core::base64_encode(der) + "\n-----END PRIVATE KEY-----\n";
}

// The same document written with carriage returns and an indented body, which
// a reader has to look past rather than feed to the decoder
auto pem_document_with_whitespace(const std::string_view der) -> std::string {
  return "-----BEGIN PRIVATE KEY-----\r\n \t" +
         sourcemeta::core::base64_encode(der) +
         " \t\r\n-----END PRIVATE KEY-----\r\n";
}

// How long an element declares itself and where its content begins, read the
// way the writer above spells it
auto der_header(const std::string_view der, const std::size_t offset,
                std::size_t &content_begin) -> std::size_t {
  const auto first{static_cast<unsigned char>(der[offset + 1])};
  if (first < 0x80) {
    content_begin = offset + 2;
    return first;
  }

  const std::size_t octets{first - 0x80U};
  std::size_t length{0};
  for (std::size_t index = 0; index < octets; index++) {
    length =
        (length * 0x100) + static_cast<unsigned char>(der[offset + 2 + index]);
  }

  content_begin = offset + 2 + octets;
  return length;
}

// Re-wrap a PKCS#8 PEM with a single extra byte appended inside the octets
// carrying the private key, past the structure they hold but still within
// them, which is a different place from the one the helper above reaches
auto with_trailing_private_key_byte(const std::string_view pem) -> std::string {
  const auto der{pem_body_der(pem)};
  std::size_t outer{0};
  der_header(der, 0, outer);

  std::size_t version_content{0};
  const auto version_length{der_header(der, outer, version_content)};
  const auto algorithm{version_content + version_length};

  std::size_t algorithm_content{0};
  const auto algorithm_length{der_header(der, algorithm, algorithm_content)};
  const auto octets{algorithm_content + algorithm_length};

  std::size_t key_content{0};
  const auto key_length{der_header(der, octets, key_content)};

  return pem_document(der_element(
      0x30, der.substr(outer, octets - outer) +
                der_element(0x04, der.substr(key_content, key_length) +
                                      std::string{'\x00'})));
}

// The algorithm identifier naming unrestricted RSA, with its absent parameters
auto rsa_algorithm() -> std::string {
  return der_element(0x30, der_element(0x06, "\x2a\x86\x48\x86\xf7\x0d\x01"
                                             "\x01\x01") +
                               std::string{"\x05\x00", 2});
}

// A private key document around an algorithm identifier and the key octets it
// describes, at the first of the two versions the standard defines
auto pkcs8_document(const std::string_view algorithm,
                    const std::string_view private_key) -> std::string {
  return pem_document(der_element(0x30, der_element(0x02, std::string{'\x00'}) +
                                            std::string{algorithm} +
                                            der_element(0x04, private_key)));
}

auto rsa_version() -> std::string {
  return der_element(0x02, std::string{'\x00'});
}

auto rsa_multi_prime_version() -> std::string {
  return der_element(0x02, std::string{'\x01'});
}

// A magnitude as a DER INTEGER, with the leading zero X.690 Section 8.3.2 asks
// for where the top octet would otherwise read as a negative number
auto der_integer(const std::string_view magnitude) -> std::string {
  if (!magnitude.empty() &&
      static_cast<unsigned char>(magnitude.front()) >= 0x80) {
    return der_element(0x02, std::string{'\x00'} + std::string{magnitude});
  }

  return der_element(0x02, magnitude);
}

// These are the components of the key at the top of this file, rather than
// well-formed numbers that are no key, so that the document they build is one a
// provider can load. A provider that checks the key material turns the latter
// away whatever is wrong with it, which leaves a test that varies one element
// passing without ever reaching the element it names
auto rsa_modulus() -> std::string {
  return der_integer(sourcemeta::core::hex_to_bytes(MODULUS_HEX).value());
}

auto rsa_public_exponent() -> std::string {
  return der_integer(sourcemeta::core::hex_to_bytes(EXPONENT_HEX).value());
}

auto rsa_private_exponent() -> std::string {
  return der_integer(
      sourcemeta::core::hex_to_bytes(PRIVATE_EXPONENT_HEX).value());
}

// RFC 8017 Appendix A.1.2 has five components follow the private exponent, and
// makes none of them optional, so a document gets past no check without them.
// The first is given here because reading stops there, which leaves one
// malformed component the only thing wrong with the document
auto rsa_crt_tail_with_first(const std::string_view first) -> std::string {
  return std::string{first} +
         der_integer(sourcemeta::core::hex_to_bytes(PRIME2_HEX).value()) +
         der_integer(sourcemeta::core::hex_to_bytes(EXPONENT1_HEX).value()) +
         der_integer(sourcemeta::core::hex_to_bytes(EXPONENT2_HEX).value()) +
         der_integer(sourcemeta::core::hex_to_bytes(COEFFICIENT_HEX).value());
}

auto rsa_crt_tail() -> std::string {
  return rsa_crt_tail_with_first(
      der_integer(sourcemeta::core::hex_to_bytes(PRIME1_HEX).value()));
}

// RFC 8017 Appendix A.1.2 writes each further prime as a SEQUENCE of three
// magnitudes, inside one SEQUENCE carrying at least one of them. The first
// magnitude is given here because reading stops there, which leaves one
// malformed magnitude the only thing wrong with the further prime
auto rsa_other_prime_info_with_first(const std::string_view first)
    -> std::string {
  return der_element(
      0x30,
      std::string{first} +
          der_integer(sourcemeta::core::hex_to_bytes(EXPONENT2_HEX).value()) +
          der_integer(sourcemeta::core::hex_to_bytes(COEFFICIENT_HEX).value()));
}

auto rsa_other_prime_info() -> std::string {
  return rsa_other_prime_info_with_first(
      der_integer(sourcemeta::core::hex_to_bytes(PRIME2_HEX).value()));
}

auto rsa_other_prime_infos() -> std::string {
  return der_element(0x30, rsa_other_prime_info());
}

// An RSA private key whose elements are given already encoded, so that any one
// of them can be malformed while the rest stay well formed
auto rsa_document_with_tail(const std::string_view version,
                            const std::string_view modulus,
                            const std::string_view public_exponent,
                            const std::string_view private_exponent,
                            const std::string_view tail) -> std::string {
  return pkcs8_document(
      rsa_algorithm(),
      der_element(0x30, std::string{version} + std::string{modulus} +
                            std::string{public_exponent} +
                            std::string{private_exponent} + std::string{tail}));
}

// A private key whose remaining components belong to another modulus cannot
// take its private operation through the primes, so it falls back to the
// private exponent and what comes out is a signature no verification accepts.
// The reference backend takes the components as written, while the platform
// backends import the key and turn it away, so this answers false either way
auto rsa_signature_verifies(const std::string_view modulus_hex,
                            const std::string_view exponent_hex) -> bool {
  const auto modulus{sourcemeta::core::hex_to_bytes(modulus_hex)};
  const auto exponent{sourcemeta::core::hex_to_bytes(exponent_hex)};
  const auto private_key{sourcemeta::core::make_rsa_private_key(
      modulus.value(), exponent.value(),
      sourcemeta::core::hex_to_bytes(PRIVATE_EXPONENT_HEX).value(),
      sourcemeta::core::hex_to_bytes(PRIME1_HEX).value(),
      sourcemeta::core::hex_to_bytes(PRIME2_HEX).value(),
      sourcemeta::core::hex_to_bytes(EXPONENT1_HEX).value(),
      sourcemeta::core::hex_to_bytes(EXPONENT2_HEX).value(),
      sourcemeta::core::hex_to_bytes(COEFFICIENT_HEX).value())};
  if (!private_key.has_value()) {
    return false;
  }

  const auto signature{sourcemeta::core::rsassa_pkcs1_v15_sign(
      private_key.value(), sourcemeta::core::SignatureHashFunction::SHA256,
      MESSAGE)};
  const auto public_key{
      sourcemeta::core::make_rsa_public_key(modulus.value(), exponent.value())};
  return signature.has_value() && public_key.has_value() &&
         sourcemeta::core::rsassa_pkcs1_v15_verify(
             public_key.value(),
             sourcemeta::core::SignatureHashFunction::SHA256, MESSAGE,
             signature.value());
}

auto rsa_document(const std::string_view version,
                  const std::string_view modulus,
                  const std::string_view public_exponent,
                  const std::string_view private_exponent) -> std::string {
  return rsa_document_with_tail(version, modulus, public_exponent,
                                private_exponent, rsa_crt_tail());
}

} // namespace

TEST(make_private_key_parses_rsa) {
  const auto key{sourcemeta::core::make_private_key(RSA_PRIVATE_KEY)};
  EXPECT_TRUE(key.has_value());
  EXPECT_EQ(key.value().type(), sourcemeta::core::PrivateKey::Type::RSA);
}

TEST(make_private_key_parses_rsa_pss_restricted) {
  const auto key{
      sourcemeta::core::make_private_key(PSS_RESTRICTED_PRIVATE_KEY)};
  EXPECT_TRUE(key.has_value());
  EXPECT_EQ(key.value().type(), sourcemeta::core::PrivateKey::Type::RSA);
}

TEST(rsassa_pkcs1_v15_sign_refuses_pss_restricted_key) {
  const auto key{
      sourcemeta::core::make_private_key(PSS_RESTRICTED_PRIVATE_KEY)};
  EXPECT_TRUE(key.has_value());
  const auto signature{sourcemeta::core::rsassa_pkcs1_v15_sign(
      key.value(), sourcemeta::core::SignatureHashFunction::SHA256, MESSAGE)};
  EXPECT_FALSE(signature.has_value());
}

TEST(rsassa_pss_sign_accepts_pss_restricted_key) {
  const auto key{
      sourcemeta::core::make_private_key(PSS_RESTRICTED_PRIVATE_KEY)};
  EXPECT_TRUE(key.has_value());
  const auto signature{sourcemeta::core::rsassa_pss_sign(
      key.value(), sourcemeta::core::SignatureHashFunction::SHA256, MESSAGE,
      sourcemeta::core::system_random_source())};
  EXPECT_TRUE(signature.has_value());
}

TEST(make_rsa_private_key_parses_rsa) {
  const auto key{sourcemeta::core::make_rsa_private_key(
      sourcemeta::core::hex_to_bytes(MODULUS_HEX).value(),
      sourcemeta::core::hex_to_bytes(EXPONENT_HEX).value(),
      sourcemeta::core::hex_to_bytes(PRIVATE_EXPONENT_HEX).value(),
      sourcemeta::core::hex_to_bytes(PRIME1_HEX).value(),
      sourcemeta::core::hex_to_bytes(PRIME2_HEX).value(),
      sourcemeta::core::hex_to_bytes(EXPONENT1_HEX).value(),
      sourcemeta::core::hex_to_bytes(EXPONENT2_HEX).value(),
      sourcemeta::core::hex_to_bytes(COEFFICIENT_HEX).value())};
  EXPECT_TRUE(key.has_value());
  EXPECT_EQ(key.value().type(), sourcemeta::core::PrivateKey::Type::RSA);
}

TEST(make_rsa_private_key_from_components_matches_known_answer) {
  const auto key{sourcemeta::core::make_rsa_private_key(
      sourcemeta::core::hex_to_bytes(MODULUS_HEX).value(),
      sourcemeta::core::hex_to_bytes(EXPONENT_HEX).value(),
      sourcemeta::core::hex_to_bytes(PRIVATE_EXPONENT_HEX).value(),
      sourcemeta::core::hex_to_bytes(PRIME1_HEX).value(),
      sourcemeta::core::hex_to_bytes(PRIME2_HEX).value(),
      sourcemeta::core::hex_to_bytes(EXPONENT1_HEX).value(),
      sourcemeta::core::hex_to_bytes(EXPONENT2_HEX).value(),
      sourcemeta::core::hex_to_bytes(COEFFICIENT_HEX).value())};
  EXPECT_TRUE(key.has_value());
  const auto signature{sourcemeta::core::rsassa_pkcs1_v15_sign(
      key.value(), sourcemeta::core::SignatureHashFunction::SHA256, MESSAGE)};
  EXPECT_TRUE(signature.has_value());
  EXPECT_EQ(sourcemeta::core::bytes_to_hex(signature.value()),
            SIGNATURE_SHA256_HEX);
}

TEST(make_rsa_private_key_rejects_missing_component) {
  // Every two-prime component is required
  EXPECT_FALSE(sourcemeta::core::make_rsa_private_key(
                   sourcemeta::core::hex_to_bytes(MODULUS_HEX).value(),
                   sourcemeta::core::hex_to_bytes(EXPONENT_HEX).value(),
                   std::string{},
                   sourcemeta::core::hex_to_bytes(PRIME1_HEX).value(),
                   sourcemeta::core::hex_to_bytes(PRIME2_HEX).value(),
                   sourcemeta::core::hex_to_bytes(EXPONENT1_HEX).value(),
                   sourcemeta::core::hex_to_bytes(EXPONENT2_HEX).value(),
                   sourcemeta::core::hex_to_bytes(COEFFICIENT_HEX).value())
                   .has_value());
}

TEST(make_ec_private_key_parses_elliptic_curve) {
  const auto key{sourcemeta::core::make_ec_private_key(
      sourcemeta::core::EllipticCurve::P256,
      sourcemeta::core::hex_to_bytes(P256_D_HEX).value(),
      sourcemeta::core::hex_to_bytes(P256_QX_HEX).value(),
      sourcemeta::core::hex_to_bytes(P256_QY_HEX).value())};
  EXPECT_TRUE(key.has_value());
  EXPECT_EQ(key.value().type(),
            sourcemeta::core::PrivateKey::Type::EllipticCurve);
}

TEST(make_edwards_private_key_parses_edwards) {
  const auto key{sourcemeta::core::make_edwards_private_key(
      sourcemeta::core::EdwardsCurve::Ed25519,
      sourcemeta::core::hex_to_bytes(ED25519_SEED_HEX).value())};
  EXPECT_TRUE(key.has_value());
  EXPECT_EQ(key.value().type(), sourcemeta::core::PrivateKey::Type::Edwards);
}

TEST(rsassa_pkcs1_v15_sha256_matches_known_answer) {
  const auto key{sourcemeta::core::make_private_key(RSA_PRIVATE_KEY)};
  const auto signature{sourcemeta::core::rsassa_pkcs1_v15_sign(
      key.value(), sourcemeta::core::SignatureHashFunction::SHA256, MESSAGE)};
  EXPECT_TRUE(signature.has_value());
  EXPECT_EQ(sourcemeta::core::bytes_to_hex(signature.value()),
            SIGNATURE_SHA256_HEX);
}

TEST(rsassa_pkcs1_v15_sha384_matches_known_answer) {
  const auto key{sourcemeta::core::make_private_key(RSA_PRIVATE_KEY)};
  const auto signature{sourcemeta::core::rsassa_pkcs1_v15_sign(
      key.value(), sourcemeta::core::SignatureHashFunction::SHA384, MESSAGE)};
  EXPECT_TRUE(signature.has_value());
  EXPECT_EQ(sourcemeta::core::bytes_to_hex(signature.value()),
            SIGNATURE_SHA384_HEX);
}

TEST(rsassa_pkcs1_v15_sha512_matches_known_answer) {
  const auto key{sourcemeta::core::make_private_key(RSA_PRIVATE_KEY)};
  const auto signature{sourcemeta::core::rsassa_pkcs1_v15_sign(
      key.value(), sourcemeta::core::SignatureHashFunction::SHA512, MESSAGE)};
  EXPECT_TRUE(signature.has_value());
  EXPECT_EQ(sourcemeta::core::bytes_to_hex(signature.value()),
            SIGNATURE_SHA512_HEX);
}

TEST(rsassa_pss_sha256_signature_verifies) {
  const auto key{sourcemeta::core::make_private_key(RSA_PRIVATE_KEY)};
  // The salt is random, so the signature is not a fixed known answer
  const auto signature{sourcemeta::core::rsassa_pss_sign(
      key.value(), sourcemeta::core::SignatureHashFunction::SHA256, MESSAGE,
      sourcemeta::core::system_random_source())};
  EXPECT_TRUE(signature.has_value());
  const auto public_key{sourcemeta::core::make_rsa_public_key(
      sourcemeta::core::hex_to_bytes(MODULUS_HEX).value(),
      sourcemeta::core::hex_to_bytes(EXPONENT_HEX).value())};
  EXPECT_TRUE(sourcemeta::core::rsassa_pss_verify(
      public_key.value(), sourcemeta::core::SignatureHashFunction::SHA256,
      MESSAGE, signature.value()));
}

TEST(ecdsa_p256_sha256_signature_verifies) {
  EXPECT_TRUE(
      ecdsa_signature_verifies(sourcemeta::core::EllipticCurve::P256,
                               sourcemeta::core::SignatureHashFunction::SHA256,
                               P256_D_HEX, P256_QX_HEX, P256_QY_HEX));
}

TEST(ecdsa_p384_sha384_signature_verifies) {
  EXPECT_TRUE(
      ecdsa_signature_verifies(sourcemeta::core::EllipticCurve::P384,
                               sourcemeta::core::SignatureHashFunction::SHA384,
                               P384_D_HEX, P384_QX_HEX, P384_QY_HEX));
}

TEST(ecdsa_p521_sha512_signature_verifies) {
  EXPECT_TRUE(
      ecdsa_signature_verifies(sourcemeta::core::EllipticCurve::P521,
                               sourcemeta::core::SignatureHashFunction::SHA512,
                               P521_D_HEX, P521_QX_HEX, P521_QY_HEX));
}

TEST(generate_ec_private_key_produces_a_functional_p256_key) {
  EXPECT_TRUE(generated_key_signs_and_verifies(
      sourcemeta::core::EllipticCurve::P256,
      sourcemeta::core::SignatureHashFunction::SHA256));
}

TEST(generate_ec_private_key_produces_a_functional_p384_key) {
  EXPECT_TRUE(generated_key_signs_and_verifies(
      sourcemeta::core::EllipticCurve::P384,
      sourcemeta::core::SignatureHashFunction::SHA384));
}

TEST(generate_ec_private_key_produces_a_functional_p521_key) {
  EXPECT_TRUE(generated_key_signs_and_verifies(
      sourcemeta::core::EllipticCurve::P521,
      sourcemeta::core::SignatureHashFunction::SHA512));
}

TEST(generate_ec_private_key_is_randomized) {
  const auto first{sourcemeta::core::generate_ec_private_key(
      sourcemeta::core::EllipticCurve::P256,
      sourcemeta::core::system_random_source())};
  const auto second{sourcemeta::core::generate_ec_private_key(
      sourcemeta::core::EllipticCurve::P256,
      sourcemeta::core::system_random_source())};
  EXPECT_TRUE(first.has_value());
  EXPECT_TRUE(second.has_value());
  const auto first_public{sourcemeta::core::derive_public_key(first.value())};
  const auto second_public{sourcemeta::core::derive_public_key(second.value())};
  EXPECT_TRUE(first_public.has_value());
  EXPECT_TRUE(second_public.has_value());
  const auto first_components{
      sourcemeta::core::ec_public_components(first_public.value())};
  const auto second_components{
      sourcemeta::core::ec_public_components(second_public.value())};
  EXPECT_TRUE(first_components.has_value());
  EXPECT_TRUE(second_components.has_value());
  EXPECT_NE(first_components.value().x, second_components.value().x);
}

TEST(ecdsa_deterministic_nonce_matches_rfc6979_known_answer) {
  const auto key{sourcemeta::core::make_ec_private_key(
      sourcemeta::core::EllipticCurve::P256,
      sourcemeta::core::hex_to_bytes(RFC6979_P256_D_HEX).value(),
      sourcemeta::core::hex_to_bytes(RFC6979_P256_QX_HEX).value(),
      sourcemeta::core::hex_to_bytes(RFC6979_P256_QY_HEX).value())};
  EXPECT_TRUE(key.has_value());
  const auto first{sourcemeta::core::ecdsa_sign(
      key.value(), sourcemeta::core::SignatureHashFunction::SHA256,
      RFC6979_MESSAGE)};
  const auto second{sourcemeta::core::ecdsa_sign(
      key.value(), sourcemeta::core::SignatureHashFunction::SHA256,
      RFC6979_MESSAGE)};
  EXPECT_TRUE(first.has_value());
  // A backend that derives the nonce deterministically (RFC 6979) produces the
  // same signature twice, and only then is the published known answer
  // reproducible. Randomized backends are covered by the round-trip tests
  if (first.has_value() && first == second) {
    EXPECT_EQ(sourcemeta::core::bytes_to_hex(first.value()),
              RFC6979_P256_SIGNATURE_HEX);
  }
}

TEST(ecdsa_p384_deterministic_nonce_matches_rfc6979_known_answer) {
  const auto key{sourcemeta::core::make_ec_private_key(
      sourcemeta::core::EllipticCurve::P384,
      sourcemeta::core::hex_to_bytes(RFC6979_P384_D_HEX).value(),
      sourcemeta::core::hex_to_bytes(RFC6979_P384_QX_HEX).value(),
      sourcemeta::core::hex_to_bytes(RFC6979_P384_QY_HEX).value())};
  EXPECT_TRUE(key.has_value());
  const auto first{sourcemeta::core::ecdsa_sign(
      key.value(), sourcemeta::core::SignatureHashFunction::SHA384,
      RFC6979_MESSAGE)};
  const auto second{sourcemeta::core::ecdsa_sign(
      key.value(), sourcemeta::core::SignatureHashFunction::SHA384,
      RFC6979_MESSAGE)};
  EXPECT_TRUE(first.has_value());
  // A backend that derives the nonce deterministically (RFC 6979) produces the
  // same signature twice, and only then is the published known answer
  // reproducible. Randomized backends are covered by the round-trip tests
  if (first.has_value() && first == second) {
    EXPECT_EQ(sourcemeta::core::bytes_to_hex(first.value()),
              RFC6979_P384_SIGNATURE_HEX);
  }
}

TEST(ecdsa_p256_deterministic_nonce_matches_rfc6979_second_message) {
  const auto key{sourcemeta::core::make_ec_private_key(
      sourcemeta::core::EllipticCurve::P256,
      sourcemeta::core::hex_to_bytes(RFC6979_P256_D_HEX).value(),
      sourcemeta::core::hex_to_bytes(RFC6979_P256_QX_HEX).value(),
      sourcemeta::core::hex_to_bytes(RFC6979_P256_QY_HEX).value())};
  EXPECT_TRUE(key.has_value());
  const auto first{sourcemeta::core::ecdsa_sign(
      key.value(), sourcemeta::core::SignatureHashFunction::SHA256,
      RFC6979_TEST_MESSAGE)};
  const auto second{sourcemeta::core::ecdsa_sign(
      key.value(), sourcemeta::core::SignatureHashFunction::SHA256,
      RFC6979_TEST_MESSAGE)};
  EXPECT_TRUE(first.has_value());
  if (first.has_value() && first == second) {
    EXPECT_EQ(sourcemeta::core::bytes_to_hex(first.value()),
              RFC6979_P256_TEST_SIGNATURE_HEX);
  }
}

TEST(ecdsa_p256_redraws_a_nonce_the_order_leaves_no_room_for) {
  const auto key{sourcemeta::core::make_ec_private_key(
      sourcemeta::core::EllipticCurve::P256,
      sourcemeta::core::hex_to_bytes(RFC6979_P256_D_HEX).value(),
      sourcemeta::core::hex_to_bytes(RFC6979_P256_QX_HEX).value(),
      sourcemeta::core::hex_to_bytes(RFC6979_P256_QY_HEX).value())};
  EXPECT_TRUE(key.has_value());
  const auto public_key{sourcemeta::core::make_ec_public_key(
      sourcemeta::core::EllipticCurve::P256,
      sourcemeta::core::hex_to_bytes(RFC6979_P256_QX_HEX).value(),
      sourcemeta::core::hex_to_bytes(RFC6979_P256_QY_HEX).value())};
  EXPECT_TRUE(public_key.has_value());
  const auto first{sourcemeta::core::ecdsa_sign(
      key.value(), sourcemeta::core::SignatureHashFunction::SHA256,
      RFC6979_P256_REDRAW_MESSAGE)};
  const auto second{sourcemeta::core::ecdsa_sign(
      key.value(), sourcemeta::core::SignatureHashFunction::SHA256,
      RFC6979_P256_REDRAW_MESSAGE)};
  EXPECT_TRUE(first.has_value());
  EXPECT_TRUE(sourcemeta::core::ecdsa_verify(
      public_key.value(), sourcemeta::core::SignatureHashFunction::SHA256,
      RFC6979_P256_REDRAW_MESSAGE, first.value()));
  if (first.has_value() && first == second) {
    EXPECT_EQ(sourcemeta::core::bytes_to_hex(first.value()),
              RFC6979_P256_REDRAW_SIGNATURE_HEX);
  }
}

TEST(ecdsa_p384_deterministic_nonce_matches_rfc6979_second_message) {
  const auto key{sourcemeta::core::make_ec_private_key(
      sourcemeta::core::EllipticCurve::P384,
      sourcemeta::core::hex_to_bytes(RFC6979_P384_D_HEX).value(),
      sourcemeta::core::hex_to_bytes(RFC6979_P384_QX_HEX).value(),
      sourcemeta::core::hex_to_bytes(RFC6979_P384_QY_HEX).value())};
  EXPECT_TRUE(key.has_value());
  const auto first{sourcemeta::core::ecdsa_sign(
      key.value(), sourcemeta::core::SignatureHashFunction::SHA384,
      RFC6979_TEST_MESSAGE)};
  const auto second{sourcemeta::core::ecdsa_sign(
      key.value(), sourcemeta::core::SignatureHashFunction::SHA384,
      RFC6979_TEST_MESSAGE)};
  EXPECT_TRUE(first.has_value());
  if (first.has_value() && first == second) {
    EXPECT_EQ(sourcemeta::core::bytes_to_hex(first.value()),
              RFC6979_P384_TEST_SIGNATURE_HEX);
  }
}

TEST(ed25519_signature_verifies) {
  const auto key{sourcemeta::core::make_edwards_private_key(
      sourcemeta::core::EdwardsCurve::Ed25519,
      sourcemeta::core::hex_to_bytes(ED25519_SEED_HEX).value())};
  // The Apple backend produces valid but non-deterministic Ed25519 signatures,
  // so the signature is verified rather than compared to a known answer
  const auto signature{sourcemeta::core::eddsa_sign(key.value(), MESSAGE)};
  EXPECT_TRUE(signature.has_value());
  const auto public_key{sourcemeta::core::make_eddsa_public_key(
      sourcemeta::core::EdwardsCurve::Ed25519,
      sourcemeta::core::hex_to_bytes(ED25519_PUBLIC_HEX).value())};
  EXPECT_TRUE(sourcemeta::core::eddsa_verify(public_key.value(), MESSAGE,
                                             signature.value()));
}

TEST(ed448_matches_known_answer) {
  const auto key{sourcemeta::core::make_edwards_private_key(
      sourcemeta::core::EdwardsCurve::Ed448,
      sourcemeta::core::hex_to_bytes(ED448_SEED_HEX).value())};
  const auto signature{sourcemeta::core::eddsa_sign(key.value(), MESSAGE)};
  EXPECT_TRUE(signature.has_value());
  EXPECT_EQ(sourcemeta::core::bytes_to_hex(signature.value()),
            ED448_SIGNATURE_HEX);
}

TEST(ecdsa_sign_rejects_rsa_key) {
  const auto key{sourcemeta::core::make_private_key(RSA_PRIVATE_KEY)};
  EXPECT_FALSE(
      sourcemeta::core::ecdsa_sign(
          key.value(), sourcemeta::core::SignatureHashFunction::SHA256, MESSAGE)
          .has_value());
}

TEST(eddsa_sign_rejects_rsa_key) {
  const auto key{sourcemeta::core::make_private_key(RSA_PRIVATE_KEY)};
  EXPECT_FALSE(sourcemeta::core::eddsa_sign(key.value(), MESSAGE).has_value());
}

TEST(make_private_key_rejects_garbage) {
  EXPECT_FALSE(sourcemeta::core::make_private_key("not a pem").has_value());
}

TEST(make_private_key_rejects_trailing_data) {
  // The same key with one byte appended past the outer SEQUENCE is not
  // canonical DER and must be rejected (X.690 Section 10.1)
  EXPECT_TRUE(sourcemeta::core::make_private_key(RSA_PRIVATE_KEY).has_value());
  EXPECT_FALSE(sourcemeta::core::make_private_key(
                   with_trailing_der_byte(RSA_PRIVATE_KEY))
                   .has_value());
}

TEST(make_edwards_private_key_rejects_short_ed25519_seed) {
  // Ed25519 requires a 32 byte seed
  EXPECT_FALSE(
      sourcemeta::core::make_edwards_private_key(
          sourcemeta::core::EdwardsCurve::Ed25519, std::string(31, '\x00'))
          .has_value());
}

TEST(make_edwards_private_key_rejects_short_ed448_seed) {
  // Ed448 requires a 57 byte seed
  EXPECT_FALSE(
      sourcemeta::core::make_edwards_private_key(
          sourcemeta::core::EdwardsCurve::Ed448, std::string(56, '\x00'))
          .has_value());
}

TEST(make_ec_private_key_rejects_empty_scalar) {
  EXPECT_FALSE(sourcemeta::core::make_ec_private_key(
                   sourcemeta::core::EllipticCurve::P256, std::string{},
                   sourcemeta::core::hex_to_bytes(P256_QX_HEX).value(),
                   sourcemeta::core::hex_to_bytes(P256_QY_HEX).value())
                   .has_value());
}

TEST(make_ec_private_key_rejects_oversized_scalar) {
  // A P-256 scalar cannot exceed the 32 byte field width
  EXPECT_FALSE(sourcemeta::core::make_ec_private_key(
                   sourcemeta::core::EllipticCurve::P256,
                   std::string(33, '\xff'),
                   sourcemeta::core::hex_to_bytes(P256_QX_HEX).value(),
                   sourcemeta::core::hex_to_bytes(P256_QY_HEX).value())
                   .has_value());
}

TEST(make_ec_private_key_rejects_scalar_at_or_above_order) {
  // A 32 byte scalar of all ones exceeds the P-256 group order, so it is not a
  // valid private key in the range [1, n) (SEC 1 Section 3.2.1)
  EXPECT_FALSE(sourcemeta::core::make_ec_private_key(
                   sourcemeta::core::EllipticCurve::P256,
                   std::string(32, '\xff'),
                   sourcemeta::core::hex_to_bytes(P256_QX_HEX).value(),
                   sourcemeta::core::hex_to_bytes(P256_QY_HEX).value())
                   .has_value());
}

TEST(make_rsa_public_key_rejects_unit_exponent) {
  // e = 1 leaves the signature equal to the padded message (RFC 8017
  // Section 3.1)
  EXPECT_FALSE(sourcemeta::core::make_rsa_public_key(
                   sourcemeta::core::hex_to_bytes(MODULUS_HEX).value(),
                   std::string{'\x01'})
                   .has_value());
}

TEST(make_rsa_public_key_rejects_even_exponent) {
  // An even public exponent is not invertible modulo the totient
  EXPECT_FALSE(sourcemeta::core::make_rsa_public_key(
                   sourcemeta::core::hex_to_bytes(MODULUS_HEX).value(),
                   std::string{'\x02'})
                   .has_value());
}

TEST(make_rsa_public_key_rejects_exponent_at_or_above_modulus) {
  // The public exponent must satisfy e < n (RFC 8017 Section 3.1)
  EXPECT_FALSE(sourcemeta::core::make_rsa_public_key(std::string{'\x05'},
                                                     std::string{'\x07'})
                   .has_value());
}

TEST(verify_rejects_a_signature_missing_a_leading_zero) {
  // A signature is a big-endian integer, so dropping a leading zero octet
  // leaves the same value and a range check that strips leading zeros accepts
  // it. RFC 8017 Section 8.2.2 step 1 requires the length to be exactly the
  // modulus size, which is what refuses the second encoding
  const auto key{sourcemeta::core::make_rsa_public_key(
      sourcemeta::core::hex_to_bytes(MODULUS_HEX).value(),
      sourcemeta::core::hex_to_bytes(EXPONENT_HEX).value())};
  EXPECT_TRUE(key.has_value());
  const auto signature{
      sourcemeta::core::hex_to_bytes(LEADING_ZERO_SIGNATURE_HEX).value()};
  EXPECT_EQ(signature.size(), std::string::size_type{256});
  EXPECT_EQ(signature.front(), '\x00');

  // The pinned signature is genuinely valid at its full length
  EXPECT_TRUE(sourcemeta::core::rsassa_pkcs1_v15_verify(
      key.value(), sourcemeta::core::SignatureHashFunction::SHA256,
      LEADING_ZERO_MESSAGE, signature));

  EXPECT_FALSE(sourcemeta::core::rsassa_pkcs1_v15_verify(
      key.value(), sourcemeta::core::SignatureHashFunction::SHA256,
      LEADING_ZERO_MESSAGE, signature.substr(1)));
}

TEST(verify_rejects_a_zero_padded_signature) {
  const auto key{sourcemeta::core::make_rsa_public_key(
      sourcemeta::core::hex_to_bytes(MODULUS_HEX).value(),
      sourcemeta::core::hex_to_bytes(EXPONENT_HEX).value())};
  EXPECT_TRUE(key.has_value());
  EXPECT_FALSE(sourcemeta::core::rsassa_pkcs1_v15_verify(
      key.value(), sourcemeta::core::SignatureHashFunction::SHA256,
      LEADING_ZERO_MESSAGE,
      sourcemeta::core::hex_to_bytes(
          std::string{"00"}.append(LEADING_ZERO_SIGNATURE_HEX))
          .value()));
}

TEST(make_private_key_rejects_an_even_public_exponent) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(EVEN_EXPONENT_KEY).has_value());
}

TEST(make_private_key_rejects_a_noncanonical_public_exponent) {
  EXPECT_FALSE(sourcemeta::core::make_private_key(NONCANONICAL_EXPONENT_KEY)
                   .has_value());
}

TEST(make_private_key_rejects_a_negative_modulus) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(NEGATIVE_MODULUS_KEY).has_value());
}

TEST(make_private_key_rejects_trailing_bytes_after_the_private_key) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(TRAILING_BYTES_KEY).has_value());
}

TEST(private_key_move_assignment_takes_the_other_key) {
  auto key{sourcemeta::core::make_private_key(RSA_PRIVATE_KEY).value()};
  auto other{sourcemeta::core::make_edwards_private_key(
                 sourcemeta::core::EdwardsCurve::Ed25519,
                 sourcemeta::core::hex_to_bytes(ED25519_SEED_HEX).value())
                 .value()};
  key = std::move(other);
  EXPECT_EQ(key.type(), sourcemeta::core::PrivateKey::Type::Edwards);
}

TEST(private_key_move_assignment_onto_itself_keeps_the_key) {
  auto key{sourcemeta::core::make_private_key(RSA_PRIVATE_KEY).value()};
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wself-move"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wself-move"
#endif
  key = std::move(key);
#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
  EXPECT_EQ(key.type(), sourcemeta::core::PrivateKey::Type::RSA);
  const auto signature{sourcemeta::core::rsassa_pkcs1_v15_sign(
      key, sourcemeta::core::SignatureHashFunction::SHA256, MESSAGE)};
  EXPECT_TRUE(signature.has_value());
  EXPECT_EQ(sourcemeta::core::bytes_to_hex(signature.value()),
            SIGNATURE_SHA256_HEX);
}

TEST(public_key_move_assignment_takes_the_other_key) {
  const auto rsa{sourcemeta::core::make_private_key(RSA_PRIVATE_KEY)};
  EXPECT_TRUE(rsa.has_value());
  const auto edwards{sourcemeta::core::make_edwards_private_key(
      sourcemeta::core::EdwardsCurve::Ed25519,
      sourcemeta::core::hex_to_bytes(ED25519_SEED_HEX).value())};
  EXPECT_TRUE(edwards.has_value());
  auto key{sourcemeta::core::derive_public_key(rsa.value()).value()};
  auto other{sourcemeta::core::derive_public_key(edwards.value()).value()};
  key = std::move(other);
  EXPECT_EQ(key.type(), sourcemeta::core::PublicKey::Type::Edwards);
}

TEST(make_private_key_rejects_a_truncated_private_key_element) {
  EXPECT_FALSE(sourcemeta::core::make_private_key(DER_TRUNCATED_ELEMENT_KEY)
                   .has_value());
}

TEST(make_private_key_rejects_an_indefinite_length) {
  EXPECT_FALSE(sourcemeta::core::make_private_key(DER_INDEFINITE_LENGTH_KEY)
                   .has_value());
}

TEST(make_private_key_rejects_an_over_long_length_octet_count) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(DER_OVER_LONG_LENGTH_COUNT_KEY)
          .has_value());
}

TEST(make_private_key_rejects_length_octets_past_the_input) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(DER_LENGTH_COUNT_PAST_INPUT_KEY)
          .has_value());
}

TEST(make_private_key_rejects_a_leading_zero_length_octet) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(DER_LEADING_ZERO_LENGTH_OCTET_KEY)
          .has_value());
}

TEST(make_private_key_rejects_a_long_form_length_below_the_short_form_limit) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(DER_LONG_FORM_SHORT_LENGTH_KEY)
          .has_value());
}

TEST(make_private_key_rejects_a_length_past_the_content) {
  EXPECT_FALSE(sourcemeta::core::make_private_key(DER_LENGTH_PAST_CONTENT_KEY)
                   .has_value());
}

TEST(make_private_key_parses_an_ed25519_pkcs8_key) {
  const auto key{sourcemeta::core::make_private_key(ED25519_PKCS8_KEY)};
  EXPECT_TRUE(key.has_value());
  EXPECT_EQ(key.value().type(), sourcemeta::core::PrivateKey::Type::Edwards);
  const auto signature{sourcemeta::core::eddsa_sign(key.value(), MESSAGE)};
  EXPECT_TRUE(signature.has_value());
  const auto public_key{sourcemeta::core::make_eddsa_public_key(
      sourcemeta::core::EdwardsCurve::Ed25519,
      sourcemeta::core::hex_to_bytes(ED25519_PUBLIC_HEX).value())};
  EXPECT_TRUE(sourcemeta::core::eddsa_verify(public_key.value(), MESSAGE,
                                             signature.value()));
}

TEST(make_private_key_parses_an_ed448_pkcs8_key) {
  const auto key{sourcemeta::core::make_private_key(ED448_PKCS8_KEY)};
  EXPECT_TRUE(key.has_value());
  EXPECT_EQ(key.value().type(), sourcemeta::core::PrivateKey::Type::Edwards);
  const auto signature{sourcemeta::core::eddsa_sign(key.value(), MESSAGE)};
  EXPECT_TRUE(signature.has_value());
  EXPECT_EQ(sourcemeta::core::bytes_to_hex(signature.value()),
            ED448_SIGNATURE_HEX);
}

TEST(make_private_key_derives_the_public_key_of_an_ed25519_pkcs8_key) {
  const auto key{sourcemeta::core::make_private_key(ED25519_PKCS8_KEY)};
  EXPECT_TRUE(key.has_value());
  const auto public_key{sourcemeta::core::derive_public_key(key.value())};
  EXPECT_TRUE(public_key.has_value());
  EXPECT_TRUE(sourcemeta::core::eddsa_verify(
      public_key.value(), MESSAGE,
      sourcemeta::core::eddsa_sign(key.value(), MESSAGE).value()));
}

TEST(make_private_key_parses_a_p384_pkcs8_key) {
  const auto key{sourcemeta::core::make_private_key(P384_PKCS8_KEY)};
  EXPECT_TRUE(key.has_value());
  EXPECT_EQ(key.value().type(),
            sourcemeta::core::PrivateKey::Type::EllipticCurve);
  EXPECT_TRUE(parsed_key_signature_verifies(
      P384_PKCS8_KEY, sourcemeta::core::EllipticCurve::P384,
      sourcemeta::core::SignatureHashFunction::SHA384, P384_QX_HEX,
      P384_QY_HEX));
}

TEST(make_private_key_parses_a_p521_pkcs8_key) {
  const auto key{sourcemeta::core::make_private_key(P521_PKCS8_KEY)};
  EXPECT_TRUE(key.has_value());
  EXPECT_EQ(key.value().type(),
            sourcemeta::core::PrivateKey::Type::EllipticCurve);
  EXPECT_TRUE(parsed_key_signature_verifies(
      P521_PKCS8_KEY, sourcemeta::core::EllipticCurve::P521,
      sourcemeta::core::SignatureHashFunction::SHA512, P521_QX_HEX,
      P521_QY_HEX));
}

TEST(make_private_key_rejects_a_pem_without_a_line_after_its_header) {
  EXPECT_FALSE(sourcemeta::core::make_private_key("-----BEGIN PRIVATE KEY-----")
                   .has_value());
}

TEST(make_private_key_rejects_a_pem_without_a_footer) {
  EXPECT_FALSE(sourcemeta::core::make_private_key(
                   "-----BEGIN PRIVATE KEY-----\nMBUCAQAwDQ==\n")
                   .has_value());
}

TEST(make_private_key_rejects_an_unsupported_version) {
  EXPECT_FALSE(sourcemeta::core::make_private_key(PKCS8_VERSION_TOO_HIGH_KEY)
                   .has_value());
}

TEST(make_private_key_rejects_an_algorithm_that_is_not_a_sequence) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(PKCS8_ALGORITHM_NOT_A_SEQUENCE_KEY)
          .has_value());
}

TEST(make_private_key_rejects_a_private_key_that_is_not_an_octet_string) {
  EXPECT_FALSE(sourcemeta::core::make_private_key(
                   PKCS8_PRIVATE_KEY_NOT_AN_OCTET_STRING_KEY)
                   .has_value());
}

TEST(make_private_key_rejects_an_algorithm_without_an_identifier) {
  EXPECT_FALSE(sourcemeta::core::make_private_key(
                   PKCS8_ALGORITHM_WITHOUT_AN_IDENTIFIER_KEY)
                   .has_value());
}

TEST(make_private_key_rejects_an_unsupported_algorithm) {
  EXPECT_FALSE(sourcemeta::core::make_private_key(PKCS8_UNKNOWN_ALGORITHM_KEY)
                   .has_value());
}

TEST(make_private_key_rejects_an_elliptic_curve_key_without_parameters) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(PKCS8_EC_WITHOUT_CURVE_PARAMETERS_KEY)
          .has_value());
}

TEST(make_private_key_rejects_an_unsupported_curve) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(PKCS8_UNKNOWN_CURVE_KEY).has_value());
}

TEST(make_private_key_rejects_an_rsa_key_without_a_version) {
  EXPECT_FALSE(sourcemeta::core::make_private_key(RSA_WITHOUT_A_VERSION_KEY)
                   .has_value());
}

TEST(make_private_key_rejects_an_rsa_key_without_a_modulus) {
  EXPECT_FALSE(sourcemeta::core::make_private_key(RSA_WITHOUT_A_MODULUS_KEY)
                   .has_value());
}

TEST(make_private_key_rejects_an_rsa_key_without_a_public_exponent) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(RSA_WITHOUT_A_PUBLIC_EXPONENT_KEY)
          .has_value());
}

TEST(make_private_key_rejects_an_rsa_key_without_a_private_exponent) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(RSA_WITHOUT_A_PRIVATE_EXPONENT_KEY)
          .has_value());
}

TEST(rsassa_pkcs1_v15_sign_refuses_a_digest_wider_than_the_modulus) {
  const auto key{sourcemeta::core::make_private_key(RSA_512_PRIVATE_KEY)};
  EXPECT_TRUE(key.has_value());
  EXPECT_FALSE(
      sourcemeta::core::rsassa_pkcs1_v15_sign(
          key.value(), sourcemeta::core::SignatureHashFunction::SHA384, MESSAGE)
          .has_value());
}

TEST(rsassa_pkcs1_v15_sign_accepts_a_digest_the_modulus_still_holds) {
  const auto key{sourcemeta::core::make_private_key(RSA_512_PRIVATE_KEY)};
  EXPECT_TRUE(key.has_value());
  const auto signature{sourcemeta::core::rsassa_pkcs1_v15_sign(
      key.value(), sourcemeta::core::SignatureHashFunction::SHA256, MESSAGE)};
  EXPECT_TRUE(signature.has_value());
  const auto public_key{sourcemeta::core::derive_public_key(key.value())};
  EXPECT_TRUE(sourcemeta::core::rsassa_pkcs1_v15_verify(
      public_key.value(), sourcemeta::core::SignatureHashFunction::SHA256,
      MESSAGE, signature.value()));
}

TEST(rsassa_pss_sign_refuses_a_salted_digest_wider_than_the_modulus) {
  const auto key{sourcemeta::core::make_private_key(RSA_512_PRIVATE_KEY)};
  EXPECT_TRUE(key.has_value());
  EXPECT_FALSE(sourcemeta::core::rsassa_pss_sign(
                   key.value(), sourcemeta::core::SignatureHashFunction::SHA256,
                   MESSAGE, sourcemeta::core::system_random_source())
                   .has_value());
}

TEST(rsassa_pkcs1_v15_sign_rejects_an_elliptic_curve_key) {
  const auto key{sourcemeta::core::make_private_key(P384_PKCS8_KEY)};
  EXPECT_TRUE(key.has_value());
  EXPECT_FALSE(
      sourcemeta::core::rsassa_pkcs1_v15_sign(
          key.value(), sourcemeta::core::SignatureHashFunction::SHA256, MESSAGE)
          .has_value());
}

TEST(rsassa_pss_sign_rejects_an_elliptic_curve_key) {
  const auto key{sourcemeta::core::make_private_key(P384_PKCS8_KEY)};
  EXPECT_TRUE(key.has_value());
  EXPECT_FALSE(sourcemeta::core::rsassa_pss_sign(
                   key.value(), sourcemeta::core::SignatureHashFunction::SHA256,
                   MESSAGE, sourcemeta::core::system_random_source())
                   .has_value());
}

TEST(make_private_key_rejects_an_elliptic_curve_key_that_is_not_a_sequence) {
  EXPECT_FALSE(sourcemeta::core::make_private_key(EC_KEY_NOT_A_SEQUENCE_KEY)
                   .has_value());
}

TEST(make_private_key_rejects_an_elliptic_curve_key_without_a_version) {
  EXPECT_FALSE(sourcemeta::core::make_private_key(EC_KEY_WITHOUT_A_VERSION_KEY)
                   .has_value());
}

TEST(make_private_key_rejects_a_scalar_that_is_not_an_octet_string) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(EC_SCALAR_NOT_AN_OCTET_STRING_KEY)
          .has_value());
}

TEST(make_private_key_rejects_an_edwards_seed_that_is_not_an_octet_string) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(EDWARDS_SEED_NOT_AN_OCTET_STRING_KEY)
          .has_value());
}

TEST(make_private_key_rejects_an_edwards_seed_of_the_wrong_length) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(EDWARDS_SHORT_SEED_KEY).has_value());
}

TEST(make_ec_private_key_rejects_a_public_point_that_is_not_the_scalars) {
  // A supplied point that does not match the one the scalar produces has to be
  // refused rather than trusted, since a deterministic backend would otherwise
  // let a crafted point verify a signature chosen in advance
  const auto key{sourcemeta::core::make_ec_private_key(
      sourcemeta::core::EllipticCurve::P256,
      sourcemeta::core::hex_to_bytes(P256_D_HEX).value(),
      sourcemeta::core::hex_to_bytes(P256_QY_HEX).value(),
      sourcemeta::core::hex_to_bytes(P256_QX_HEX).value())};
  EXPECT_FALSE(key.has_value());
}

TEST(derive_public_key_rejects_a_key_that_holds_nothing) {
  const sourcemeta::core::PrivateKey key{nullptr};
  EXPECT_FALSE(sourcemeta::core::derive_public_key(key).has_value());
}

TEST(rsassa_pkcs1_v15_sign_rejects_a_key_that_holds_nothing) {
  const sourcemeta::core::PrivateKey key{nullptr};
  EXPECT_FALSE(
      sourcemeta::core::rsassa_pkcs1_v15_sign(
          key, sourcemeta::core::SignatureHashFunction::SHA256, MESSAGE)
          .has_value());
}

TEST(rsassa_pss_sign_rejects_a_key_that_holds_nothing) {
  const sourcemeta::core::PrivateKey key{nullptr};
  EXPECT_FALSE(sourcemeta::core::rsassa_pss_sign(
                   key, sourcemeta::core::SignatureHashFunction::SHA256,
                   MESSAGE, sourcemeta::core::system_random_source())
                   .has_value());
}

TEST(make_private_key_rejects_a_modulus_with_no_content_octets) {
  EXPECT_FALSE(sourcemeta::core::make_private_key(RSA_EMPTY_MODULUS_INTEGER_KEY)
                   .has_value());
}

TEST(rsassa_pkcs1_v15_sign_never_returns_a_faulted_shortcut_result) {
  // The two primes are given the other's place, which leaves the modulus intact
  // but makes the shortcut path produce a value that is not the signature.
  // Returning that value would hand over the factors of the modulus, which is
  // what a fault injected into the shortcut computation aims for, so a backend
  // either recomputes the signature over the modulus or refuses the key. What
  // none of them may do is answer with the faulted value
  const auto key{sourcemeta::core::make_rsa_private_key(
      sourcemeta::core::hex_to_bytes(MODULUS_HEX).value(),
      sourcemeta::core::hex_to_bytes(EXPONENT_HEX).value(),
      sourcemeta::core::hex_to_bytes(PRIVATE_EXPONENT_HEX).value(),
      sourcemeta::core::hex_to_bytes(PRIME2_HEX).value(),
      sourcemeta::core::hex_to_bytes(PRIME1_HEX).value(),
      sourcemeta::core::hex_to_bytes(EXPONENT1_HEX).value(),
      sourcemeta::core::hex_to_bytes(EXPONENT2_HEX).value(),
      sourcemeta::core::hex_to_bytes(COEFFICIENT_HEX).value())};
  EXPECT_TRUE(key.has_value());
  const auto signature{sourcemeta::core::rsassa_pkcs1_v15_sign(
      key.value(), sourcemeta::core::SignatureHashFunction::SHA256, MESSAGE)};
  EXPECT_TRUE(!signature.has_value() ||
              sourcemeta::core::bytes_to_hex(signature.value()) ==
                  SIGNATURE_SHA256_HEX);
}

TEST(rsassa_pkcs1_v15_verify_refuses_a_digest_wider_than_the_modulus) {
  const auto key{sourcemeta::core::make_private_key(RSA_512_PRIVATE_KEY)};
  EXPECT_TRUE(key.has_value());
  const auto public_key{sourcemeta::core::derive_public_key(key.value())};
  EXPECT_TRUE(public_key.has_value());
  EXPECT_FALSE(sourcemeta::core::rsassa_pkcs1_v15_verify(
      public_key.value(), sourcemeta::core::SignatureHashFunction::SHA384,
      MESSAGE, std::string(64, '\x00')));
}

TEST(make_ec_public_key_rejects_a_coordinate_wider_than_the_field) {
  const auto coordinate_y{sourcemeta::core::hex_to_bytes(P256_QY_HEX).value()};
  EXPECT_FALSE(sourcemeta::core::make_ec_public_key(
                   sourcemeta::core::EllipticCurve::P256,
                   "\x01" + sourcemeta::core::hex_to_bytes(P256_QX_HEX).value(),
                   coordinate_y)
                   .has_value());
}

TEST(eddsa_verify_rejects_a_key_that_holds_nothing) {
  const sourcemeta::core::PublicKey key{nullptr};
  EXPECT_FALSE(
      sourcemeta::core::eddsa_verify(key, MESSAGE, std::string(64, '\x00')));
}

TEST(eddsa_verify_rejects_an_rsa_public_key) {
  const auto key{sourcemeta::core::make_private_key(RSA_PRIVATE_KEY)};
  EXPECT_TRUE(key.has_value());
  const auto public_key{sourcemeta::core::derive_public_key(key.value())};
  EXPECT_TRUE(public_key.has_value());
  EXPECT_FALSE(sourcemeta::core::eddsa_verify(public_key.value(), MESSAGE,
                                              std::string(64, '\x00')));
}

TEST(edwards_public_components_rejects_an_rsa_public_key) {
  const auto key{sourcemeta::core::make_private_key(RSA_PRIVATE_KEY)};
  EXPECT_TRUE(key.has_value());
  const auto public_key{sourcemeta::core::derive_public_key(key.value())};
  EXPECT_TRUE(public_key.has_value());
  EXPECT_FALSE(sourcemeta::core::edwards_public_components(public_key.value())
                   .has_value());
}

TEST(eddsa_verify_rejects_an_ed25519_key_beyond_the_field_prime) {
  // Every octet set with the sign bit cleared names a coordinate above the
  // field prime, which is not a canonical encoding of any point
  const auto public_key{sourcemeta::core::make_eddsa_public_key(
      sourcemeta::core::EdwardsCurve::Ed25519,
      std::string(31, '\xff') + '\x7f')};
  EXPECT_TRUE(public_key.has_value());
  EXPECT_FALSE(sourcemeta::core::eddsa_verify(public_key.value(), MESSAGE,
                                              std::string(64, '\x00')));
}

TEST(eddsa_verify_rejects_an_ed25519_key_with_a_signed_zero_coordinate) {
  // The coordinate one leaves the other coordinate at zero, and a zero with the
  // sign bit set is the non-canonical encoding RFC 8032 Section 5.1.3 refuses
  const auto public_key{sourcemeta::core::make_eddsa_public_key(
      sourcemeta::core::EdwardsCurve::Ed25519,
      '\x01' + std::string(30, '\x00') + '\x80')};
  EXPECT_TRUE(public_key.has_value());
  EXPECT_FALSE(sourcemeta::core::eddsa_verify(public_key.value(), MESSAGE,
                                              std::string(64, '\x00')));
}

TEST(eddsa_verify_rejects_an_ed448_key_beyond_the_field_prime) {
  const auto public_key{sourcemeta::core::make_eddsa_public_key(
      sourcemeta::core::EdwardsCurve::Ed448, std::string(56, '\xff') + '\x00')};
  EXPECT_TRUE(public_key.has_value());
  EXPECT_FALSE(sourcemeta::core::eddsa_verify(public_key.value(), MESSAGE,
                                              std::string(114, '\x00')));
}

TEST(eddsa_verify_rejects_an_ed448_key_with_a_signed_zero_coordinate) {
  const auto public_key{sourcemeta::core::make_eddsa_public_key(
      sourcemeta::core::EdwardsCurve::Ed448,
      '\x01' + std::string(55, '\x00') + '\x80')};
  EXPECT_TRUE(public_key.has_value());
  EXPECT_FALSE(sourcemeta::core::eddsa_verify(public_key.value(), MESSAGE,
                                              std::string(114, '\x00')));
}

TEST(make_private_key_looks_past_carriage_returns_spaces_and_tabs) {
  // A document written on a system that ends its lines with a carriage return,
  // or whose body is indented, still names the same key
  const auto padded{
      pem_document_with_whitespace(pem_body_der(RSA_PRIVATE_KEY))};
  const auto key{sourcemeta::core::make_private_key(padded)};
  EXPECT_TRUE(key.has_value());
  EXPECT_EQ(key.value().type(), sourcemeta::core::PrivateKey::Type::RSA);
}

TEST(make_private_key_rejects_a_document_that_is_not_a_sequence) {
  EXPECT_FALSE(sourcemeta::core::make_private_key(
                   pem_document(der_element(0x04, std::string{'\x00'})))
                   .has_value());
}

TEST(make_private_key_rejects_an_empty_document) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(pem_document("")).has_value());
}

TEST(make_private_key_rejects_a_document_without_a_version) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(pem_document(der_element(0x30, "")))
          .has_value());
}

TEST(make_private_key_rejects_a_version_that_is_not_an_integer) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(
          pem_document(der_element(
              0x30, der_element(0x04, std::string{'\x00'}) + rsa_algorithm())))
          .has_value());
}

TEST(make_private_key_rejects_a_version_wider_than_one_octet) {
  EXPECT_FALSE(sourcemeta::core::make_private_key(
                   pem_document(der_element(
                       0x30, der_element(0x02, std::string{"\x00\x00", 2}) +
                                 rsa_algorithm())))
                   .has_value());
}

TEST(make_private_key_rejects_a_document_without_an_algorithm) {
  EXPECT_FALSE(sourcemeta::core::make_private_key(
                   pem_document(der_element(
                       0x30, der_element(0x02, std::string{'\x00'}))))
                   .has_value());
}

TEST(make_private_key_rejects_a_document_without_a_private_key) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(
          pem_document(der_element(
              0x30, der_element(0x02, std::string{'\x00'}) + rsa_algorithm())))
          .has_value());
}

TEST(make_private_key_rejects_an_empty_algorithm_identifier) {
  EXPECT_FALSE(sourcemeta::core::make_private_key(
                   pkcs8_document(der_element(0x30, ""), std::string{'\x00'}))
                   .has_value());
}

TEST(make_private_key_rejects_a_curve_parameter_that_is_not_an_identifier) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(
          pkcs8_document(
              der_element(0x30, der_element(0x06, "\x2a\x86\x48\xce\x3d\x02"
                                                  "\x01") +
                                    der_element(0x02, std::string{'\x01'})),
              std::string{'\x00'}))
          .has_value());
}

TEST(make_private_key_rejects_an_rsa_key_that_is_not_a_sequence) {
  EXPECT_FALSE(sourcemeta::core::make_private_key(
                   pkcs8_document(rsa_algorithm(),
                                  der_element(0x04, std::string{'\x00'})))
                   .has_value());
}

TEST(make_private_key_rejects_an_rsa_key_with_no_elements) {
  EXPECT_FALSE(sourcemeta::core::make_private_key(
                   pkcs8_document(rsa_algorithm(), der_element(0x30, "")))
                   .has_value());
}

// X.690 Section 10.1 makes a canonical key exactly one SEQUENCE, so bytes
// trailing it mark a malformed encoding. This is the one check that reading the
// key apart a second time never made, which is why it is the only one of these
// that the shared gate alone ever turned away. The same key is read first so
// that what the extra byte changes is the only thing being shown.
TEST(make_private_key_rejects_trailing_data_within_the_private_key) {
  EXPECT_TRUE(sourcemeta::core::make_private_key(RSA_PRIVATE_KEY).has_value());
  EXPECT_FALSE(sourcemeta::core::make_private_key(
                   with_trailing_private_key_byte(RSA_PRIVATE_KEY))
                   .has_value());
}

// The control every test below varies one element of, so that each of them is
// known to turn its document away for the element it names and not for the
// shape they share
TEST(make_private_key_reads_an_rsa_key_of_well_formed_elements) {
  EXPECT_TRUE(sourcemeta::core::make_private_key(
                  rsa_document(rsa_version(), rsa_modulus(),
                               rsa_public_exponent(), rsa_private_exponent()))
                  .has_value());
}

TEST(make_private_key_rejects_an_rsa_modulus_that_is_not_an_integer) {
  EXPECT_FALSE(sourcemeta::core::make_private_key(
                   rsa_document(rsa_version(),
                                der_element(0x04, std::string(128, '\xcc')),
                                rsa_public_exponent(), rsa_private_exponent()))
                   .has_value());
}

TEST(make_private_key_rejects_an_rsa_public_exponent_that_is_not_an_integer) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(
          rsa_document(rsa_version(), rsa_modulus(),
                       der_element(0x04, std::string{"\x01\x00\x01", 3}),
                       rsa_private_exponent()))
          .has_value());
}

TEST(make_private_key_rejects_an_rsa_private_exponent_that_is_not_an_integer) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(
          rsa_document(rsa_version(), rsa_modulus(), rsa_public_exponent(),
                       der_element(0x04, std::string(128, '\xdd'))))
          .has_value());
}

TEST(make_private_key_rejects_a_negative_rsa_private_exponent) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(
          rsa_document(rsa_version(), rsa_modulus(), rsa_public_exponent(),
                       der_element(0x02, std::string(128, '\x80'))))
          .has_value());
}

TEST(make_private_key_rejects_a_zero_rsa_modulus) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(
          rsa_document(rsa_version(), der_element(0x02, std::string{'\x00'}),
                       rsa_public_exponent(), rsa_private_exponent()))
          .has_value());
}

TEST(make_private_key_rejects_a_zero_rsa_private_exponent) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(
          rsa_document(rsa_version(), rsa_modulus(), rsa_public_exponent(),
                       der_element(0x02, std::string{'\x00'})))
          .has_value());
}

TEST(make_private_key_rejects_an_rsa_modulus_past_the_size_limit) {
  EXPECT_FALSE(sourcemeta::core::make_private_key(
                   rsa_document(rsa_version(),
                                der_element(0x02, std::string(513, '\x01')),
                                rsa_public_exponent(), rsa_private_exponent()))
                   .has_value());
}

TEST(make_private_key_rejects_an_rsa_private_exponent_past_the_size_limit) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(
          rsa_document(rsa_version(), rsa_modulus(), rsa_public_exponent(),
                       der_element(0x02, std::string(513, '\x01'))))
          .has_value());
}

TEST(make_private_key_rejects_an_rsa_key_without_crt_components) {
  EXPECT_FALSE(sourcemeta::core::make_private_key(
                   rsa_document_with_tail(rsa_version(), rsa_modulus(),
                                          rsa_public_exponent(),
                                          rsa_private_exponent(), ""))
                   .has_value());
}

TEST(make_private_key_rejects_an_rsa_crt_tail_that_runs_out) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(
          rsa_document_with_tail(
              rsa_version(), rsa_modulus(), rsa_public_exponent(),
              rsa_private_exponent(),
              der_integer(sourcemeta::core::hex_to_bytes(PRIME1_HEX).value())))
          .has_value());
}

TEST(make_private_key_rejects_an_rsa_crt_component_that_is_not_an_integer) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(
          rsa_document_with_tail(
              rsa_version(), rsa_modulus(), rsa_public_exponent(),
              rsa_private_exponent(),
              rsa_crt_tail_with_first(der_element(
                  0x04, sourcemeta::core::hex_to_bytes(PRIME1_HEX).value()))))
          .has_value());
}

TEST(make_private_key_rejects_a_zero_rsa_crt_component) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(
          rsa_document_with_tail(
              rsa_version(), rsa_modulus(), rsa_public_exponent(),
              rsa_private_exponent(),
              rsa_crt_tail_with_first(der_element(0x02, std::string{'\x00'}))))
          .has_value());
}

TEST(make_private_key_rejects_a_negative_rsa_crt_component) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(
          rsa_document_with_tail(
              rsa_version(), rsa_modulus(), rsa_public_exponent(),
              rsa_private_exponent(),
              rsa_crt_tail_with_first(der_element(0x02, std::string{'\xff'}))))
          .has_value());
}

TEST(make_private_key_rejects_an_rsa_crt_component_past_the_size_limit) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(
          rsa_document_with_tail(
              rsa_version(), rsa_modulus(), rsa_public_exponent(),
              rsa_private_exponent(),
              rsa_crt_tail_with_first(der_element(
                  0x02, std::string{'\x01'} + std::string(512, '\xa1')))))
          .has_value());
}

// X.690 Section 8.3.2 writes an INTEGER in as few octets as it takes, so a
// version padded out to more of them names neither of the two forms
TEST(make_private_key_rejects_an_rsa_version_wider_than_one_octet) {
  EXPECT_FALSE(sourcemeta::core::make_private_key(
                   rsa_document(der_element(0x02, std::string{"\x00\x00", 2}),
                                rsa_modulus(), rsa_public_exponent(),
                                rsa_private_exponent()))
                   .has_value());
}

// RFC 8017 Appendix A.1.2 has the version be zero or one and nothing else
TEST(make_private_key_rejects_an_rsa_version_that_names_no_form) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(
          rsa_document(der_element(0x02, std::string{'\x02'}), rsa_modulus(),
                       rsa_public_exponent(), rsa_private_exponent()))
          .has_value());
}

TEST(make_private_key_rejects_a_two_prime_rsa_key_with_further_primes) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(
          rsa_document_with_tail(rsa_version(), rsa_modulus(),
                                 rsa_public_exponent(), rsa_private_exponent(),
                                 rsa_crt_tail() + rsa_other_prime_infos()))
          .has_value());
}

TEST(make_private_key_rejects_a_multi_prime_rsa_key_without_further_primes) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(
          rsa_document_with_tail(rsa_multi_prime_version(), rsa_modulus(),
                                 rsa_public_exponent(), rsa_private_exponent(),
                                 rsa_crt_tail()))
          .has_value());
}

TEST(make_private_key_rejects_further_rsa_primes_that_are_not_a_sequence) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(
          rsa_document_with_tail(rsa_multi_prime_version(), rsa_modulus(),
                                 rsa_public_exponent(), rsa_private_exponent(),
                                 rsa_crt_tail() + rsa_other_prime_info()))
          .has_value());
}

TEST(make_private_key_rejects_an_empty_further_rsa_prime_sequence) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(
          rsa_document_with_tail(rsa_multi_prime_version(), rsa_modulus(),
                                 rsa_public_exponent(), rsa_private_exponent(),
                                 rsa_crt_tail() + der_element(0x30, "")))
          .has_value());
}

TEST(make_private_key_rejects_a_further_rsa_prime_missing_a_field) {
  const auto incomplete{der_element(
      0x30,
      der_element(
          0x30,
          der_integer(sourcemeta::core::hex_to_bytes(PRIME2_HEX).value()) +
              der_integer(
                  sourcemeta::core::hex_to_bytes(EXPONENT2_HEX).value())))};
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(
          rsa_document_with_tail(rsa_multi_prime_version(), rsa_modulus(),
                                 rsa_public_exponent(), rsa_private_exponent(),
                                 rsa_crt_tail() + incomplete))
          .has_value());
}

TEST(make_private_key_rejects_data_after_the_further_rsa_primes) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(
          rsa_document_with_tail(
              rsa_multi_prime_version(), rsa_modulus(), rsa_public_exponent(),
              rsa_private_exponent(),
              rsa_crt_tail() + rsa_other_prime_infos() +
                  der_integer(
                      sourcemeta::core::hex_to_bytes(PRIME1_HEX).value())))
          .has_value());
}

// RFC 8017 Appendix A.1.2 has the multi-prime form carry its further primes
// after the five components, so a document that does is one the gate lets
// through. The backend that reads the key apart in process has no use for the
// five on their own there, which leaves the signature to the private exponent
// over the same modulus, where a provider handed the whole private structure
// turns a multi-prime key away instead
TEST(make_private_key_reads_a_multi_prime_rsa_key) {
  const auto key{sourcemeta::core::make_private_key(rsa_document_with_tail(
      rsa_multi_prime_version(), rsa_modulus(), rsa_public_exponent(),
      rsa_private_exponent(), rsa_crt_tail() + rsa_other_prime_infos()))};
  const auto signature{
      key.has_value()
          ? sourcemeta::core::rsassa_pkcs1_v15_sign(
                key.value(), sourcemeta::core::SignatureHashFunction::SHA256,
                MESSAGE)
          : std::optional<std::string>{}};
  EXPECT_EQ(signature.has_value(), key.has_value());
  EXPECT_TRUE(!signature.has_value() ||
              sourcemeta::core::bytes_to_hex(signature.value()) ==
                  SIGNATURE_SHA256_HEX);
}

// The further primes are carried together in a SEQUENCE, so an element written
// under another tag carries none of them
TEST(make_private_key_rejects_further_rsa_primes_under_another_tag) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(
          rsa_document_with_tail(
              rsa_multi_prime_version(), rsa_modulus(), rsa_public_exponent(),
              rsa_private_exponent(),
              rsa_crt_tail() +
                  der_integer(
                      sourcemeta::core::hex_to_bytes(PRIME2_HEX).value())))
          .has_value());
}

// X.690 Section 10.1 writes a header before the content, so a tag standing on
// its own names a further prime that cannot be read at all
TEST(make_private_key_rejects_a_further_rsa_prime_without_a_length) {
  const auto headerless{der_element(0x30, std::string{'\x30'})};
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(
          rsa_document_with_tail(rsa_multi_prime_version(), rsa_modulus(),
                                 rsa_public_exponent(), rsa_private_exponent(),
                                 rsa_crt_tail() + headerless))
          .has_value());
}

// Each of the three fields of a further prime is an INTEGER, so one written
// under any other tag names no magnitude
TEST(
    make_private_key_rejects_a_further_rsa_prime_field_that_is_not_an_integer) {
  EXPECT_FALSE(sourcemeta::core::make_private_key(
                   rsa_document_with_tail(
                       rsa_multi_prime_version(), rsa_modulus(),
                       rsa_public_exponent(), rsa_private_exponent(),
                       rsa_crt_tail() +
                           der_element(0x30, rsa_other_prime_info_with_first(
                                                 der_element(0x04, "\x01")))))
                   .has_value());
}

// X.690 Section 8.3.2 pads an INTEGER with a leading zero only where the octet
// below it would otherwise read as a negative number
TEST(make_private_key_rejects_a_further_rsa_prime_field_that_is_padded) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(
          rsa_document_with_tail(
              rsa_multi_prime_version(), rsa_modulus(), rsa_public_exponent(),
              rsa_private_exponent(),
              rsa_crt_tail() +
                  der_element(0x30, rsa_other_prime_info_with_first(der_element(
                                        0x02, std::string{'\x00', '\x01'})))))
          .has_value());
}

// None of the three fields of a further prime names zero, as the first is a
// prime factor and the other two are taken over it
TEST(make_private_key_rejects_a_further_rsa_prime_field_of_zero) {
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(
          rsa_document_with_tail(
              rsa_multi_prime_version(), rsa_modulus(), rsa_public_exponent(),
              rsa_private_exponent(),
              rsa_crt_tail() +
                  der_element(0x30, rsa_other_prime_info_with_first(der_element(
                                        0x02, std::string{'\x00'})))))
          .has_value());
}

TEST(make_private_key_rejects_an_oversized_further_rsa_prime_field) {
  const std::string oversized(513, '\x01');
  EXPECT_FALSE(sourcemeta::core::make_private_key(
                   rsa_document_with_tail(
                       rsa_multi_prime_version(), rsa_modulus(),
                       rsa_public_exponent(), rsa_private_exponent(),
                       rsa_crt_tail() +
                           der_element(0x30, rsa_other_prime_info_with_first(
                                                 der_integer(oversized)))))
                   .has_value());
}

// A further prime is three magnitudes and ends there, so a fourth is as much a
// break from the structure as a missing one
TEST(make_private_key_rejects_a_further_rsa_prime_with_a_fourth_field) {
  const auto overlong{der_element(
      0x30,
      der_element(
          0x30,
          der_integer(sourcemeta::core::hex_to_bytes(PRIME2_HEX).value()) +
              der_integer(
                  sourcemeta::core::hex_to_bytes(EXPONENT2_HEX).value()) +
              der_integer(
                  sourcemeta::core::hex_to_bytes(COEFFICIENT_HEX).value()) +
              der_integer(
                  sourcemeta::core::hex_to_bytes(PRIME1_HEX).value())))};
  EXPECT_FALSE(
      sourcemeta::core::make_private_key(
          rsa_document_with_tail(rsa_multi_prime_version(), rsa_modulus(),
                                 rsa_public_exponent(), rsa_private_exponent(),
                                 rsa_crt_tail() + overlong))
          .has_value());
}

// Both forms the version names are written in a single octet, so a number that
// needs more of them names neither, however canonical the encoding is
TEST(make_private_key_rejects_an_rsa_version_that_needs_two_octets) {
  EXPECT_FALSE(sourcemeta::core::make_private_key(
                   rsa_document(der_element(0x02, std::string{'\x01', '\x00'}),
                                rsa_modulus(), rsa_public_exponent(),
                                rsa_private_exponent()))
                   .has_value());
}

// A component wider than the key size the parsing paths admit is turned away
// before it drives the document allocation
TEST(make_rsa_private_key_refuses_an_oversized_component) {
  const std::string oversized(513, '\x01');
  EXPECT_FALSE(sourcemeta::core::make_rsa_private_key(
                   oversized,
                   sourcemeta::core::hex_to_bytes(EXPONENT_HEX).value(),
                   sourcemeta::core::hex_to_bytes(PRIVATE_EXPONENT_HEX).value(),
                   sourcemeta::core::hex_to_bytes(PRIME1_HEX).value(),
                   sourcemeta::core::hex_to_bytes(PRIME2_HEX).value(),
                   sourcemeta::core::hex_to_bytes(EXPONENT1_HEX).value(),
                   sourcemeta::core::hex_to_bytes(EXPONENT2_HEX).value(),
                   sourcemeta::core::hex_to_bytes(COEFFICIENT_HEX).value())
                   .has_value());
}

// RFC 8017 Appendix A.1.2 writes each component as a DER INTEGER, whose
// encoding carries no leading zero octet of its own, so a component handed
// over with one is the same key
TEST(make_rsa_private_key_from_components_with_a_leading_zero_octet) {
  const auto key{sourcemeta::core::make_rsa_private_key(
      sourcemeta::core::hex_to_bytes(std::string{"00"}.append(MODULUS_HEX))
          .value(),
      sourcemeta::core::hex_to_bytes(EXPONENT_HEX).value(),
      sourcemeta::core::hex_to_bytes(PRIVATE_EXPONENT_HEX).value(),
      sourcemeta::core::hex_to_bytes(PRIME1_HEX).value(),
      sourcemeta::core::hex_to_bytes(PRIME2_HEX).value(),
      sourcemeta::core::hex_to_bytes(EXPONENT1_HEX).value(),
      sourcemeta::core::hex_to_bytes(EXPONENT2_HEX).value(),
      sourcemeta::core::hex_to_bytes(COEFFICIENT_HEX).value())};
  EXPECT_TRUE(key.has_value());
  EXPECT_EQ(key.value().type(), sourcemeta::core::PrivateKey::Type::RSA);
}

// RFC 8017 Appendix A.1.2 has the two-prime form carry the Chinese remainder
// components after the private exponent, and the multi-prime form carry the
// further primes instead. Which of the two a backend accepts is left to the
// platform it hands the document to, so each test below allows a refusal. What
// none of them may do is answer with a signature of its own: a backend that
// reads the components itself has to fall back to the private exponent, over
// the same modulus, and so reach the answer the key at the top of this file
// reaches

// RFC 5915 Section 3 writes an ECPrivateKey as a SEQUENCE of a version fixed
// at one and the private scalar as an OCTET STRING. Here the inner key is a
// single octet, too short to be read as an element at all
TEST(make_private_key_rejects_an_ec_key_too_short_to_read) {
  static constexpr std::string_view KEY{
      R"(-----BEGIN PRIVATE KEY-----
MBsCAQAwEwYHKoZIzj0CAQYIKoZIzj0DAQcEATA=
-----END PRIVATE KEY-----
)"};
  EXPECT_FALSE(sourcemeta::core::make_private_key(KEY).has_value());
}

// A sequence whose content is too short to hold a version
TEST(make_private_key_rejects_an_ec_version_too_short_to_read) {
  static constexpr std::string_view KEY{
      R"(-----BEGIN PRIVATE KEY-----
MB0CAQAwEwYHKoZIzj0CAQYIKoZIzj0DAQcEAzABAg==
-----END PRIVATE KEY-----
)"};
  EXPECT_FALSE(sourcemeta::core::make_private_key(KEY).has_value());
}

// A version of two octets, where RFC 5915 Section 3 fixes it at the value one
TEST(make_private_key_rejects_an_ec_version_wider_than_one_octet) {
  static constexpr std::string_view KEY{
      R"(-----BEGIN PRIVATE KEY-----
MEICAQAwEwYHKoZIzj0CAQYIKoZIzj0DAQcEKDAmAgIAAQQgttepxcp+OwXCj4+v
4sGcxRxQRXA8D5Svu02yhcHvbd0=
-----END PRIVATE KEY-----
)"};
  EXPECT_FALSE(sourcemeta::core::make_private_key(KEY).has_value());
}

// A scalar too short to be read as an element
TEST(make_private_key_rejects_an_ec_scalar_too_short_to_read) {
  static constexpr std::string_view KEY{
      R"(-----BEGIN PRIVATE KEY-----
MCACAQAwEwYHKoZIzj0CAQYIKoZIzj0DAQcEBjAEAgEBBA==
-----END PRIVATE KEY-----
)"};
  EXPECT_FALSE(sourcemeta::core::make_private_key(KEY).has_value());
}

// RFC 8410 Section 7 writes the Edwards seed as an OCTET STRING of the length
// the curve fixes, so octets too short to read as one name no key
TEST(make_private_key_rejects_an_edwards_seed_too_short_to_read) {
  static constexpr std::string_view KEY{
      R"(-----BEGIN PRIVATE KEY-----
MA0CAQAwBQYDK2VwBAEE
-----END PRIVATE KEY-----
)"};
  EXPECT_FALSE(sourcemeta::core::make_private_key(KEY).has_value());
}

// A key that was moved from holds nothing, and every signing entry point has to
// answer for one rather than read through it
TEST(ecdsa_sign_rejects_a_key_that_holds_nothing) {
  const sourcemeta::core::PrivateKey key{nullptr};
  EXPECT_FALSE(
      sourcemeta::core::ecdsa_sign(
          key, sourcemeta::core::SignatureHashFunction::SHA256, MESSAGE)
          .has_value());
}

TEST(eddsa_sign_rejects_a_key_that_holds_nothing) {
  const sourcemeta::core::PrivateKey key{nullptr};
  EXPECT_FALSE(sourcemeta::core::eddsa_sign(key, MESSAGE).has_value());
}

// The width of the field bounds both coordinates, so an oversized y names no
// key just as an oversized x does
TEST(make_ec_public_key_rejects_a_y_coordinate_wider_than_the_field) {
  const auto coordinate_x{sourcemeta::core::hex_to_bytes(P256_QX_HEX).value()};
  EXPECT_FALSE(sourcemeta::core::make_ec_public_key(
                   sourcemeta::core::EllipticCurve::P256, coordinate_x,
                   "\x01" + sourcemeta::core::hex_to_bytes(P256_QY_HEX).value())
                   .has_value());
}

// RFC 8017 Section 5.1.2 step 2.b takes the shortcut over the two prime
// factors, which needs each to be about half the modulus. Components that are
// nowhere near it name no usable shortcut, so the signature has to come from
// the private exponent over the same modulus instead, which is the answer the
// key at the top of this file reaches. A provider handed the whole private
// structure turns such a key away before any of that, so what none of them may
// do is answer with other bytes
TEST(rsassa_pkcs1_v15_sign_falls_back_from_primes_too_small_for_the_modulus) {
  const auto key{sourcemeta::core::make_rsa_private_key(
      sourcemeta::core::hex_to_bytes(MODULUS_HEX).value(),
      sourcemeta::core::hex_to_bytes(EXPONENT_HEX).value(),
      sourcemeta::core::hex_to_bytes(PRIVATE_EXPONENT_HEX).value(), "\x01",
      "\x01", "\x01", "\x01", "\x01")};
  const auto signature{
      key.has_value()
          ? sourcemeta::core::rsassa_pkcs1_v15_sign(
                key.value(), sourcemeta::core::SignatureHashFunction::SHA256,
                MESSAGE)
          : std::optional<std::string>{}};
  EXPECT_EQ(signature.has_value(), key.has_value());
  EXPECT_TRUE(!signature.has_value() ||
              sourcemeta::core::bytes_to_hex(signature.value()) ==
                  SIGNATURE_SHA256_HEX);
}

// SEC 1 Section 3.2 draws the scalar from [1, n), and the draw is repeated
// until one lands there. Only a build without a system provider draws from the
// source at all, so each test below allows a key: what it may not be is the one
// the source named, which is no key on the backend that listens to it and a
// usable key on the backends that draw their own
TEST(generate_ec_private_key_never_answers_with_a_scalar_of_zeroes) {
  const auto key{sourcemeta::core::generate_ec_private_key(
      sourcemeta::core::EllipticCurve::P256,
      [](const std::span<std::uint8_t> buffer) {
        std::ranges::fill(buffer, std::uint8_t{0x00});
        return true;
      })};
  const auto signature{
      key.has_value()
          ? sourcemeta::core::ecdsa_sign(
                key.value(), sourcemeta::core::SignatureHashFunction::SHA256,
                MESSAGE)
          : std::optional<std::string>{}};
  EXPECT_EQ(signature.has_value(), key.has_value());
  const auto public_key{key.has_value()
                            ? sourcemeta::core::derive_public_key(key.value())
                            : std::optional<sourcemeta::core::PublicKey>{}};
  EXPECT_EQ(public_key.has_value(), key.has_value());
  EXPECT_TRUE(!key.has_value() ||
              sourcemeta::core::ecdsa_verify(
                  public_key.value(),
                  sourcemeta::core::SignatureHashFunction::SHA256, MESSAGE,
                  signature.value()));
}

TEST(generate_ec_private_key_never_answers_with_a_scalar_of_ones) {
  const auto key{sourcemeta::core::generate_ec_private_key(
      sourcemeta::core::EllipticCurve::P256,
      [](const std::span<std::uint8_t> buffer) {
        std::ranges::fill(buffer, std::uint8_t{0xff});
        return true;
      })};
  const auto signature{
      key.has_value()
          ? sourcemeta::core::ecdsa_sign(
                key.value(), sourcemeta::core::SignatureHashFunction::SHA256,
                MESSAGE)
          : std::optional<std::string>{}};
  EXPECT_EQ(signature.has_value(), key.has_value());
  const auto public_key{key.has_value()
                            ? sourcemeta::core::derive_public_key(key.value())
                            : std::optional<sourcemeta::core::PublicKey>{}};
  EXPECT_EQ(public_key.has_value(), key.has_value());
  EXPECT_TRUE(!key.has_value() ||
              sourcemeta::core::ecdsa_verify(
                  public_key.value(),
                  sourcemeta::core::SignatureHashFunction::SHA256, MESSAGE,
                  signature.value()));
}

TEST(generate_ec_private_key_never_answers_with_a_refused_scalar) {
  const auto key{sourcemeta::core::generate_ec_private_key(
      sourcemeta::core::EllipticCurve::P256,
      [](const std::span<std::uint8_t>) { return false; })};
  const auto signature{
      key.has_value()
          ? sourcemeta::core::ecdsa_sign(
                key.value(), sourcemeta::core::SignatureHashFunction::SHA256,
                MESSAGE)
          : std::optional<std::string>{}};
  EXPECT_EQ(signature.has_value(), key.has_value());
  const auto public_key{key.has_value()
                            ? sourcemeta::core::derive_public_key(key.value())
                            : std::optional<sourcemeta::core::PublicKey>{}};
  EXPECT_EQ(public_key.has_value(), key.has_value());
  EXPECT_TRUE(!key.has_value() ||
              sourcemeta::core::ecdsa_verify(
                  public_key.value(),
                  sourcemeta::core::SignatureHashFunction::SHA256, MESSAGE,
                  signature.value()));
}

// SEC 1 Section 3.2 holds both coordinates to the width of the field, the same
// as the scalar
TEST(make_ec_private_key_rejects_an_x_coordinate_wider_than_the_field) {
  EXPECT_FALSE(sourcemeta::core::make_ec_private_key(
                   sourcemeta::core::EllipticCurve::P256,
                   sourcemeta::core::hex_to_bytes(P256_D_HEX).value(),
                   "\x01" + sourcemeta::core::hex_to_bytes(P256_QX_HEX).value(),
                   sourcemeta::core::hex_to_bytes(P256_QY_HEX).value())
                   .has_value());
}

TEST(make_ec_private_key_rejects_a_y_coordinate_wider_than_the_field) {
  EXPECT_FALSE(sourcemeta::core::make_ec_private_key(
                   sourcemeta::core::EllipticCurve::P256,
                   sourcemeta::core::hex_to_bytes(P256_D_HEX).value(),
                   sourcemeta::core::hex_to_bytes(P256_QX_HEX).value(),
                   "\x01" + sourcemeta::core::hex_to_bytes(P256_QY_HEX).value())
                   .has_value());
}

// The stored point is recomputed from the scalar and compared coordinate by
// coordinate, so a y that does not belong to the x is caught as well
TEST(make_ec_private_key_rejects_a_y_coordinate_the_scalar_does_not_generate) {
  auto coordinate_y{sourcemeta::core::hex_to_bytes(P256_QY_HEX).value()};
  coordinate_y.back() = static_cast<char>(coordinate_y.back() ^ 0x01);
  EXPECT_FALSE(sourcemeta::core::make_ec_private_key(
                   sourcemeta::core::EllipticCurve::P256,
                   sourcemeta::core::hex_to_bytes(P256_D_HEX).value(),
                   sourcemeta::core::hex_to_bytes(P256_QX_HEX).value(),
                   coordinate_y)
                   .has_value());
}

// Moving into a key that holds nothing has nothing to wipe first, which is the
// other side of the move assignment from one that does
TEST(private_key_move_assignment_into_a_key_that_holds_nothing) {
  auto source{sourcemeta::core::make_private_key(RSA_PRIVATE_KEY)};
  EXPECT_TRUE(source.has_value());
  sourcemeta::core::PrivateKey target{nullptr};
  target = std::move(source).value();
  EXPECT_EQ(target.type(), sourcemeta::core::PrivateKey::Type::RSA);
}

// The shortcut needs both primes to be about half the modulus, so a second
// prime nowhere near it turns it away just as the first does, and the signature
// comes from the private exponent over the same modulus instead, where a
// provider handed the whole private structure turns the key away instead
TEST(rsassa_pkcs1_v15_sign_falls_back_from_a_second_prime_too_small) {
  const auto key{sourcemeta::core::make_rsa_private_key(
      sourcemeta::core::hex_to_bytes(MODULUS_HEX).value(),
      sourcemeta::core::hex_to_bytes(EXPONENT_HEX).value(),
      sourcemeta::core::hex_to_bytes(PRIVATE_EXPONENT_HEX).value(),
      sourcemeta::core::hex_to_bytes(PRIME1_HEX).value(), "\x01",
      sourcemeta::core::hex_to_bytes(EXPONENT1_HEX).value(),
      sourcemeta::core::hex_to_bytes(EXPONENT2_HEX).value(),
      sourcemeta::core::hex_to_bytes(COEFFICIENT_HEX).value())};
  const auto signature{
      key.has_value()
          ? sourcemeta::core::rsassa_pkcs1_v15_sign(
                key.value(), sourcemeta::core::SignatureHashFunction::SHA256,
                MESSAGE)
          : std::optional<std::string>{}};
  EXPECT_EQ(signature.has_value(), key.has_value());
  EXPECT_TRUE(!signature.has_value() ||
              sourcemeta::core::bytes_to_hex(signature.value()) ==
                  SIGNATURE_SHA256_HEX);
}

// FIPS 186-5 Section 6.4.2 step 5 sums the two scalar multiplications, and a
// signature can be built whose sum is the point at infinity: anyone holding the
// private key can solve the congruence for r and take any s, which is why the
// verification has to answer for a point with no affine form rather than read
// one out of it
TEST(ecdsa_verify_rejects_a_signature_summing_to_the_point_at_infinity) {
  // That solution over the key below and this message, with s at one
  static constexpr std::string_view SIGNATURE{
      "4ad8bab4b008efd36a492d549e0a159b988b7abf761ce977ffd41ec459c3c29e"
      "0000000000000000000000000000000000000000000000000000000000000001"};
  const auto key{sourcemeta::core::make_ec_public_key(
      sourcemeta::core::EllipticCurve::P256,
      sourcemeta::core::hex_to_bytes(P256_QX_HEX).value(),
      sourcemeta::core::hex_to_bytes(P256_QY_HEX).value())};
  EXPECT_TRUE(key.has_value());
  EXPECT_FALSE(sourcemeta::core::ecdsa_verify(
      key.value(), sourcemeta::core::SignatureHashFunction::SHA256, MESSAGE,
      sourcemeta::core::hex_to_bytes(SIGNATURE).value()));
}

// The verification compares the combined point to the one the signature names,
// one coordinate at a time, and a forgery can make the first comparison hold
// while the second fails: naming the two torsion point (0, -1) as R and solving
// S = k * a leaves the combination at the identity (0, 1), which shares its
// abscissa with R and differs in its ordinate. RFC 8032 Section 5.1.7 is
// satisfied only by both, so this has to be refused
TEST(eddsa_verify_rejects_a_forgery_matching_only_the_abscissa) {
  static constexpr std::string_view SIGNATURE{
      "ecffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff7f"
      "c84fc30a01f4b5c30a68c94ce7db1e1a0540c2ffe33b4c4a0738426d7f2cfc08"};
  const auto key{sourcemeta::core::make_eddsa_public_key(
      sourcemeta::core::EdwardsCurve::Ed25519,
      sourcemeta::core::hex_to_bytes(ED25519_PUBLIC_HEX).value())};
  EXPECT_TRUE(key.has_value());
  EXPECT_FALSE(sourcemeta::core::eddsa_verify(
      key.value(), MESSAGE, sourcemeta::core::hex_to_bytes(SIGNATURE).value()));
}

TEST(rsassa_pkcs1_v15_sign_with_a_modulus_one_above_a_power_of_two) {
  EXPECT_FALSE(rsa_signature_verifies(SPARSE_MODULUS_HEX, "03"));
}
