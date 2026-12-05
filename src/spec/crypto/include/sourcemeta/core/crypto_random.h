#ifndef SOURCEMETA_CORE_CRYPTO_RANDOM_H_
#define SOURCEMETA_CORE_CRYPTO_RANDOM_H_

#ifndef SOURCEMETA_CORE_CRYPTO_EXPORT
#include <sourcemeta/core/crypto_export.h>
#endif

#include <sourcemeta/core/crypto_error.h>

#include <sourcemeta/core/text.h>

#include <cstddef>     // std::size_t
#include <cstdint>     // std::uint8_t
#include <functional>  // std::function
#include <limits>      // std::numeric_limits
#include <span>        // std::span
#include <string>      // std::string
#include <type_traits> // std::is_invocable_r_v, std::is_same_v
#include <utility>     // std::move

namespace sourcemeta::core {

/// @ingroup crypto
/// Whether a draw leaves the type of its buffer to be deduced, which is the
/// case where asking for the address of its call operator names no signature
/// to ask after.
template <typename Draw>
concept RandomDrawDeducesItsBuffer = !requires { &Draw::operator(); };

/// @ingroup crypto
/// What a random source draws with: anything callable that takes a writable
/// buffer and answers with whether it filled it. A draw that declares its
/// buffer read-only is refused, as it could only ever leave those bytes as it
/// found them while answering that it had filled them.
template <typename Draw>
concept RandomDraw =
    std::is_invocable_r_v<bool, Draw, std::span<std::uint8_t>> &&
    !std::is_same_v<Draw, bool (*)(std::span<const std::uint8_t>)> &&
    // A draw that deduces its buffer is left alone, as probing it with a
    // read-only one would instantiate a body that cannot compile against it.
    // Reaching the probe through a disjunction of two named constraints is
    // what stops it where the first one already answers
    (RandomDrawDeducesItsBuffer<Draw> || !requires {
      static_cast<bool (Draw::*)(std::span<const std::uint8_t>) const>(
          &Draw::operator());
    });

/// @ingroup crypto
/// A source of random bytes, holding the draw itself, the most it will take in
/// one call, and what it says where it refuses. Every function that needs
/// random bytes is handed one rather than reaching for a source of its own,
/// which lets a caller draw from somewhere else and lets a test watch what
/// happens where the drawing refuses. Key generation and RSA-OAEP encryption
/// are the exception on a build with a system provider, as the provider draws
/// those bytes itself and cannot be pointed elsewhere, which is what the
/// fallback naming on those parameters marks. For example:
///
/// ```cpp
/// #include <sourcemeta/core/crypto.h>
/// #include <algorithm>
/// #include <cassert>
/// #include <cstdint>
///
/// const sourcemeta::core::RandomSource source{
///     [](const std::span<std::uint8_t> buffer) {
///       std::ranges::fill(buffer, std::uint8_t{0x2a});
///       return true;
///     }};
/// assert(sourcemeta::core::random_bytes(4, source).size() == 4);
/// ```
// The members below are standard library types that carry no dll-interface of
// their own, which MSVC warns about for an exported class on a shared build
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4251)
#endif
class SOURCEMETA_CORE_CRYPTO_EXPORT RandomSource {
public:
  /// A source over the given draw, which fills the whole of the buffer it is
  /// handed and answers with whether it managed. A source that will only take
  /// so many octets per call says so, and the loop that fills a larger buffer
  /// hands it one chunk at a time. The message is what a refusal raises. For
  /// example:
  ///
  /// ```cpp
  /// #include <sourcemeta/core/crypto.h>
  /// #include <algorithm>
  /// #include <cstdint>
  ///
  /// const sourcemeta::core::RandomSource source{
  ///     [](const std::span<std::uint8_t> chunk) {
  ///       std::ranges::fill(chunk, std::uint8_t{0x2a});
  ///       return true;
  ///     },
  ///     64, "Could not draw from the device"};
  /// ```
  // Taking the draw as its own type rather than as the stored function is what
  // lets a plain function or a lambda reach this without the caller naming the
  // source, as a conversion to the stored function and then to a source would
  // be two of them where the language allows one
  template <RandomDraw Draw>
  // NOLINTNEXTLINE(google-explicit-constructor,hicpp-explicit-conversions)
  RandomSource(Draw draw,
               const std::size_t maximum_per_call =
                   std::numeric_limits<std::size_t>::max(),
               const StaticString message = "Could not generate random bytes")
      : draw_{std::move(draw)}, maximum_per_call_{maximum_per_call},
        message_{message} {
    // A source that takes nothing per call could never fill a buffer, and the
    // loop that hands out the chunks would sit on one that never advances, so
    // it is refused where it is built rather than where it is first drawn from
    if (maximum_per_call == 0) {
      throw CryptoError{
          "A random source must take at least one octet per call"};
    }
  }

  /// Fill the whole of the given buffer, in the chunks this source takes,
  /// raising where a draw refuses. For example:
  ///
  /// ```cpp
  /// #include <sourcemeta/core/crypto.h>
  /// #include <array>
  /// #include <cstdint>
  ///
  /// std::array<std::uint8_t, 16> buffer{};
  /// sourcemeta::core::system_random_source().fill(buffer);
  /// ```
  auto fill(std::span<std::uint8_t> buffer) const -> void;

private:
  std::function<bool(std::span<std::uint8_t>)> draw_;
  std::size_t maximum_per_call_;
  StaticString message_;
};
#if defined(_MSC_VER)
#pragma warning(pop)
#endif

/// @ingroup crypto
/// The operating system's cryptographic provider, which is the source to pass
/// where a caller has no reason to supply its own. Every build draws from the
/// kernel provider, which fails closed rather than ever handing back bytes of
/// lower quality. For example:
///
/// ```cpp
/// #include <sourcemeta/core/crypto.h>
/// #include <cassert>
///
/// const auto bytes{sourcemeta::core::random_bytes(
///     32, sourcemeta::core::system_random_source())};
/// assert(bytes.size() == 32);
/// ```
auto SOURCEMETA_CORE_CRYPTO_EXPORT system_random_source()
    -> const RandomSource &;

/// @ingroup crypto
/// Fill a buffer with random bytes from the given source. For example:
///
/// ```cpp
/// #include <sourcemeta/core/crypto.h>
/// #include <array>
/// #include <cstdint>
///
/// std::array<std::uint8_t, 16> buffer{};
/// sourcemeta::core::random_bytes(buffer,
///                                sourcemeta::core::system_random_source());
/// ```
auto SOURCEMETA_CORE_CRYPTO_EXPORT random_bytes(std::span<std::uint8_t> buffer,
                                                const RandomSource &source)
    -> void;

/// @ingroup crypto
/// Return the given number of random bytes as a string, drawn from the given
/// source. For example:
///
/// ```cpp
/// #include <sourcemeta/core/crypto.h>
/// #include <cassert>
///
/// const auto bytes{sourcemeta::core::random_bytes(
///     32, sourcemeta::core::system_random_source())};
/// assert(bytes.size() == 32);
/// ```
auto SOURCEMETA_CORE_CRYPTO_EXPORT random_bytes(const std::size_t length,
                                                const RandomSource &source)
    -> std::string;

} // namespace sourcemeta::core

#endif
