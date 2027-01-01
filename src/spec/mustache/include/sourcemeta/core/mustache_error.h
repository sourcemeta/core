#ifndef SOURCEMETA_CORE_MUSTACHE_ERROR_H_
#define SOURCEMETA_CORE_MUSTACHE_ERROR_H_

#ifndef SOURCEMETA_CORE_MUSTACHE_EXPORT
#include <sourcemeta/core/mustache_export.h>
#endif

#include <sourcemeta/core/error.h>

#include <cstdint>     // std::uint64_t
#include <string>      // std::string
#include <string_view> // std::string_view

namespace sourcemeta::core {

SOURCEMETA_CORE_ERROR_WARNINGS_PUSH

/// @ingroup mustache
/// An error that represents a template parsing failure
class SOURCEMETA_CORE_MUSTACHE_EXPORT MustacheParseError : public Error {
public:
  /// Construct an error given a message and the position where parsing failed
  MustacheParseError(const StaticString message, const std::uint64_t line,
                     const std::uint64_t column) noexcept
      : Error{message}, line_{line}, column_{column} {
  }

  /// Get the line number of the error, starting at one
  [[nodiscard]] auto line() const noexcept -> std::uint64_t {
    return this->line_;
  }

  /// Get the column number of the error in bytes, starting at one
  [[nodiscard]] auto column() const noexcept -> std::uint64_t {
    return this->column_;
  }

private:
  std::uint64_t line_;
  std::uint64_t column_;
};

/// @ingroup mustache
/// An error that represents a template rendering failure
class SOURCEMETA_CORE_MUSTACHE_EXPORT MustacheRenderError : public Error {
public:
  /// Construct an error given a message and the offending name
  MustacheRenderError(const StaticString message, const std::string_view name)
      : Error{message}, name_{name} {
  }

  /// Get the name or the partial that could not be resolved
  [[nodiscard]] auto name() const noexcept -> const std::string & {
    return this->name_;
  }

private:
  std::string name_;
};

SOURCEMETA_CORE_ERROR_WARNINGS_POP

} // namespace sourcemeta::core

#endif
