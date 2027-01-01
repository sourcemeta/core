#ifndef SOURCEMETA_CORE_MUSTACHE_TEMPLATE_H_
#define SOURCEMETA_CORE_MUSTACHE_TEMPLATE_H_

#ifndef SOURCEMETA_CORE_MUSTACHE_EXPORT
#include <sourcemeta/core/mustache_export.h>
#endif

#include <sourcemeta/core/mustache_error.h>
#include <sourcemeta/core/mustache_token.h>

#include <cassert>     // assert
#include <cstddef>     // std::size_t
#include <span>        // std::span
#include <string_view> // std::string_view
#include <vector>      // std::vector

namespace sourcemeta::core {

/// @ingroup mustache
/// A parsed Mustache template, covering the interpolation, section, inverted
/// section, comment, delimiter, and partial modules of the specification.
/// Whitespace and standalone lines are resolved while parsing, so rendering
/// never inspects them. This class behaves like a view. The source string
/// must outlive the template
class SOURCEMETA_CORE_MUSTACHE_EXPORT Mustache {
public:
  /// Parse a template from a string view. For example:
  ///
  /// ```cpp
  /// #include <sourcemeta/core/mustache.h>
  ///
  /// const std::string source{"Hello, {{subject}}!"};
  /// const sourcemeta::core::Mustache mustache{source};
  /// ```
  Mustache(const std::string_view source);

  /// Check whether the given string is a valid template without building the
  /// parsed representation. For example:
  ///
  /// ```cpp
  /// #include <sourcemeta/core/mustache.h>
  ///
  /// #include <cassert>
  ///
  /// assert(sourcemeta::core::Mustache::is_mustache("Hello, {{subject}}!"));
  /// assert(!sourcemeta::core::Mustache::is_mustache("{{#open}}"));
  /// ```
  [[nodiscard]] static auto is_mustache(const std::string_view input) noexcept
      -> bool;

  /// Get the number of tokens in the template. For example:
  ///
  /// ```cpp
  /// #include <sourcemeta/core/mustache.h>
  ///
  /// #include <cassert>
  ///
  /// const sourcemeta::core::Mustache mustache{"Hello, {{subject}}!"};
  /// assert(mustache.size() == 3);
  /// ```
  [[nodiscard]] auto size() const noexcept -> std::size_t {
    return this->tokens_.size();
  }

  /// Check whether the template has no tokens. For example:
  ///
  /// ```cpp
  /// #include <sourcemeta/core/mustache.h>
  ///
  /// #include <cassert>
  ///
  /// const sourcemeta::core::Mustache mustache{""};
  /// assert(mustache.empty());
  /// ```
  [[nodiscard]] auto empty() const noexcept -> bool {
    return this->tokens_.empty();
  }

  /// Get the token at the given position. For example:
  ///
  /// ```cpp
  /// #include <sourcemeta/core/mustache.h>
  ///
  /// #include <cassert>
  ///
  /// const sourcemeta::core::Mustache mustache{"Hello, {{subject}}!"};
  /// assert(mustache.at(1).type ==
  ///        sourcemeta::core::MustacheTokenType::Interpolation);
  /// ```
  [[nodiscard]] auto
  at(const std::size_t index) const & -> const MustacheToken & {
    assert(index < this->tokens_.size());
    return this->tokens_[index];
  }

  /// Iterator to the beginning of the tokens. For example:
  ///
  /// ```cpp
  /// #include <sourcemeta/core/mustache.h>
  ///
  /// #include <cassert>
  ///
  /// const sourcemeta::core::Mustache mustache{"Hello"};
  /// assert(mustache.begin()->type ==
  ///        sourcemeta::core::MustacheTokenType::Literal);
  /// ```
  [[nodiscard]] auto begin() const noexcept
      -> std::vector<MustacheToken>::const_iterator {
    return this->tokens_.cbegin();
  }

  /// Iterator to the end of the tokens. For example:
  ///
  /// ```cpp
  /// #include <sourcemeta/core/mustache.h>
  ///
  /// #include <cassert>
  ///
  /// const sourcemeta::core::Mustache mustache{"Hello"};
  /// assert(mustache.end() - mustache.begin() == 1);
  /// ```
  [[nodiscard]] auto end() const noexcept
      -> std::vector<MustacheToken>::const_iterator {
    return this->tokens_.cend();
  }

  /// Get every token in the template. For example:
  ///
  /// ```cpp
  /// #include <sourcemeta/core/mustache.h>
  ///
  /// #include <cassert>
  ///
  /// const sourcemeta::core::Mustache mustache{"Hello, {{subject}}!"};
  /// assert(mustache.tokens().size() == 3);
  /// ```
  [[nodiscard]] auto tokens() const noexcept -> std::span<const MustacheToken> {
    return this->tokens_;
  }

  /// Get the template source. For example:
  ///
  /// ```cpp
  /// #include <sourcemeta/core/mustache.h>
  ///
  /// #include <cassert>
  ///
  /// const sourcemeta::core::Mustache mustache{"Hello"};
  /// assert(mustache.source() == "Hello");
  /// ```
  [[nodiscard]] auto source() const noexcept -> std::string_view {
    return this->source_;
  }

  /// Get the literal text or the partial indentation a token addresses. For
  /// example:
  ///
  /// ```cpp
  /// #include <sourcemeta/core/mustache.h>
  ///
  /// #include <cassert>
  ///
  /// const sourcemeta::core::Mustache mustache{"Hello, {{subject}}!"};
  /// assert(mustache.text(mustache.at(0)) == "Hello, ");
  /// ```
  [[nodiscard]] auto text(const MustacheToken &token) const noexcept
      -> std::string_view {
    return {this->source_.data() + token.offset, token.length};
  }

  /// Get the specification constructs the template uses. For example:
  ///
  /// ```cpp
  /// #include <sourcemeta/core/mustache.h>
  ///
  /// #include <cassert>
  ///
  /// const sourcemeta::core::Mustache mustache{"{{a.b}}"};
  /// assert(mustache.features().test(static_cast<std::size_t>(
  ///     sourcemeta::core::MustacheFeature::DottedName)));
  /// ```
  [[nodiscard]] auto features() const noexcept -> MustacheFeatures {
    return this->features_;
  }

  /// Get the distinct names the template references, in order of first use.
  /// For example:
  ///
  /// ```cpp
  /// #include <sourcemeta/core/mustache.h>
  ///
  /// #include <cassert>
  ///
  /// const sourcemeta::core::Mustache mustache{"{{a}} {{b}} {{a}}"};
  /// assert(mustache.names().size() == 2);
  /// ```
  [[nodiscard]] auto names() const noexcept -> std::span<const MustacheName> {
    return this->names_;
  }

  /// Get the full text of a name. For example:
  ///
  /// ```cpp
  /// #include <sourcemeta/core/mustache.h>
  ///
  /// #include <cassert>
  ///
  /// const sourcemeta::core::Mustache mustache{"{{a.b}}"};
  /// assert(mustache.name(mustache.names().front()) == "a.b");
  /// ```
  [[nodiscard]] auto name(const MustacheName &entry) const noexcept
      -> std::string_view {
    return {this->source_.data() + entry.offset, entry.length};
  }

  /// Get one dot separated segment of a name. For example:
  ///
  /// ```cpp
  /// #include <sourcemeta/core/mustache.h>
  ///
  /// #include <cassert>
  ///
  /// const sourcemeta::core::Mustache mustache{"{{a.b}}"};
  /// assert(mustache.segment(mustache.names().front(), 1) == "b");
  /// ```
  [[nodiscard]] auto segment(const MustacheName &entry,
                             const std::size_t index) const noexcept
      -> std::string_view {
    assert(index < entry.count);
    const auto &range{this->segments_[entry.first + index]};
    return {this->source_.data() + range.offset, range.length};
  }

  /// Get every segment of every name, in the order names point into. For
  /// example:
  ///
  /// ```cpp
  /// #include <sourcemeta/core/mustache.h>
  ///
  /// #include <cassert>
  ///
  /// const sourcemeta::core::Mustache mustache{"{{a.b}} {{c}}"};
  /// assert(mustache.segments().size() == 3);
  /// ```
  [[nodiscard]] auto segments() const noexcept
      -> std::span<const MustacheSegment> {
    return this->segments_;
  }

  /// Get the distinct partials the template includes, in order of first use.
  /// For example:
  ///
  /// ```cpp
  /// #include <sourcemeta/core/mustache.h>
  ///
  /// #include <cassert>
  ///
  /// const sourcemeta::core::Mustache mustache{"{{>header}}"};
  /// assert(mustache.partials().size() == 1);
  /// ```
  [[nodiscard]] auto partials() const noexcept
      -> std::span<const MustacheSegment> {
    return this->partials_;
  }

  /// Get the name of a partial the template includes. For example:
  ///
  /// ```cpp
  /// #include <sourcemeta/core/mustache.h>
  ///
  /// #include <cassert>
  ///
  /// const sourcemeta::core::Mustache mustache{"{{>header}}"};
  /// assert(mustache.partial(0) == "header");
  /// ```
  [[nodiscard]] auto partial(const std::size_t index) const noexcept
      -> std::string_view {
    assert(index < this->partials_.size());
    const auto &range{this->partials_[index]};
    return {this->source_.data() + range.offset, range.length};
  }

  /// Get the total length of the literal text, which is a lower bound on the
  /// length of any output. For example:
  ///
  /// ```cpp
  /// #include <sourcemeta/core/mustache.h>
  ///
  /// #include <cassert>
  ///
  /// const sourcemeta::core::Mustache mustache{"Hello, {{subject}}!"};
  /// assert(mustache.literal_bytes() == 8);
  /// ```
  [[nodiscard]] auto literal_bytes() const noexcept -> std::size_t {
    return this->literal_bytes_;
  }

private:
  std::string_view source_;
// Exporting symbols that depends on the standard C++ library is considered
// safe.
// https://learn.microsoft.com/en-us/cpp/error-messages/compiler-warnings/compiler-warning-level-2-c4275?view=msvc-170&redirectedfrom=MSDN
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4251)
#endif
  std::vector<MustacheToken> tokens_;
  std::vector<MustacheName> names_;
  std::vector<MustacheSegment> segments_;
  std::vector<MustacheSegment> partials_;
#if defined(_MSC_VER)
#pragma warning(pop)
#endif
  MustacheFeatures features_;
  std::size_t literal_bytes_{0};
};

} // namespace sourcemeta::core

#endif
