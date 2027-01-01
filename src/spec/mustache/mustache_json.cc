#include <sourcemeta/core/mustache.h>

#include <array>        // std::array
#include <cassert>      // assert
#include <charconv>     // std::to_chars
#include <string>       // std::string
#include <system_error> // std::errc

namespace sourcemeta::core {

auto mustache_write_number(const JSON &value, std::string &output) -> void {
  assert(value.is_number());
  if (value.is_integer()) {
    std::array<char, 24> buffer{};
    const auto result{std::to_chars(
        buffer.data(), buffer.data() + buffer.size(), value.to_integer())};
    assert(result.ec == std::errc{});
    output.append(buffer.data(), result.ptr);
  } else if (value.is_real()) {
    // The shortest representation that reads back as the same number, so
    // that 1.21 interpolates as 1.21, as the Basic Decimal Interpolation test
    // of the interpolation specification requires
    std::array<char, 64> buffer{};
    const auto result{std::to_chars(
        buffer.data(), buffer.data() + buffer.size(), value.to_real())};
    assert(result.ec == std::errc{});
    output.append(buffer.data(), result.ptr);
  } else {
    output.append(value.to_decimal().to_string());
  }
}

} // namespace sourcemeta::core
