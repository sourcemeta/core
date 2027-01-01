#ifndef SOURCEMETA_CORE_MUSTACHE_TOKEN_H_
#define SOURCEMETA_CORE_MUSTACHE_TOKEN_H_

#ifndef SOURCEMETA_CORE_MUSTACHE_EXPORT
#include <sourcemeta/core/mustache_export.h>
#endif

#include <bitset>  // std::bitset
#include <cstddef> // std::size_t
#include <cstdint> // std::uint8_t, std::uint16_t, std::uint32_t
#include <limits>  // std::numeric_limits

namespace sourcemeta::core {

/// @ingroup mustache
/// The most template bytes accepted, which is what the offsets that tokens
/// address their template through can reach
inline constexpr std::size_t MUSTACHE_MAXIMUM_INPUT_BYTES{
    std::numeric_limits<std::uint32_t>::max()};

/// @ingroup mustache
/// The most distinct names a single template may reference
inline constexpr std::size_t MUSTACHE_MAXIMUM_NAMES{
    std::numeric_limits<std::uint16_t>::max()};

/// @ingroup mustache
/// The kind of a parsed template token
enum class MustacheTokenType : std::uint8_t {
  /// Literal text, copied to the output as it is
  Literal,
  /// A variable whose value is HTML escaped, written as `{{name}}`
  Interpolation,
  /// A variable whose value is not escaped, written as `{{{name}}}` or as
  /// `{{&name}}`
  InterpolationUnescaped,
  /// The opening of a section, written as `{{#name}}`
  SectionBegin,
  /// The opening of an inverted section, written as `{{^name}}`
  InvertedBegin,
  /// The closing of a section or of an inverted section, written as
  /// `{{/name}}`
  SectionEnd,
  /// The inclusion of another template, written as `{{>name}}`
  Partial
};

/// @ingroup mustache
/// A token in a parsed template. Tokens address the template through offsets,
/// so the template source must outlive them
struct MustacheToken {
  /// The kind of the token
  MustacheTokenType type{MustacheTokenType::Literal};
  /// Whether the tag stood alone on its line, in which case the line was
  /// removed from the output
  bool standalone{false};
  /// Position in the template name table for variables and sections, or in
  /// the template partial table for partials. Unused by literal text
  std::uint16_t name{0};
  /// The literal text, or the indentation a standalone partial reproduces
  std::uint32_t offset{0};
  /// The length of the literal text, or of the indentation a standalone
  /// partial reproduces
  std::uint32_t length{0};
  /// One past the matching closing token for a section opening, or the
  /// position of the matching opening token for a section closing
  std::uint32_t jump{0};
};

/// @ingroup mustache
/// A name a template references, split into the dot separated segments the
/// specification requires it to be read as
struct MustacheName {
  /// Position of the name in the template
  std::uint32_t offset{0};
  /// Length of the name in the template
  std::uint32_t length{0};
  /// Position of the first segment in the template segment pool
  std::uint32_t first{0};
  /// How many segments the name has, which is zero for the implicit iterator
  std::uint16_t count{0};
  /// Whether the name is the implicit iterator, which resolves to the current
  /// context rather than to a lookup
  bool implicit{false};
};

/// @ingroup mustache
/// A range of the template source
struct MustacheSegment {
  /// Position of the range in the template
  std::uint32_t offset{0};
  /// Length of the range
  std::uint32_t length{0};
};

/// @ingroup mustache
/// A construct of the specification that a template may use
enum class MustacheFeature : std::uint8_t {
  /// Literal text
  Literal,
  /// An HTML escaped variable, written as `{{name}}`
  Interpolation,
  /// A variable that is not escaped, written as `{{{name}}}` or `{{&name}}`
  InterpolationUnescaped,
  /// A name with more than one dot separated segment
  DottedName,
  /// The implicit iterator, written as a single period
  ImplicitIterator,
  /// A section, written as `{{#name}}`. Whether it renders as a boolean, as
  /// an object, or as a list depends on the data rather than on the template
  Section,
  /// An inverted section, written as `{{^name}}`
  InvertedSection,
  /// A comment, written as `{{!comment}}`
  Comment,
  /// A change of delimiters, written as `{{=<% %>=}}`
  Delimiters,
  /// A partial, written as `{{>name}}`
  Partial
};

/// @ingroup mustache
/// The set of constructs a template uses, indexed by feature
using MustacheFeatures = std::bitset<16>;

} // namespace sourcemeta::core

#endif
