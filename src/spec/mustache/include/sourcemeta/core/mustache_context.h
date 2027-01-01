#ifndef SOURCEMETA_CORE_MUSTACHE_CONTEXT_H_
#define SOURCEMETA_CORE_MUSTACHE_CONTEXT_H_

#ifndef SOURCEMETA_CORE_MUSTACHE_EXPORT
#include <sourcemeta/core/mustache_export.h>
#endif

#include <sourcemeta/core/html.h>

#include <cassert>  // assert
#include <concepts> // std::same_as, std::copyable, std::default_initializable
#include <cstddef>  // std::size_t
#include <cstdint>  // std::uint8_t, std::uint32_t
#include <cstring>  // std::memcmp
#include <limits>   // std::numeric_limits
#include <optional> // std::optional, std::nullopt
#include <span>     // std::span
#include <string>   // std::string
#include <string_view> // std::string_view

namespace sourcemeta::core {

/// @ingroup mustache
/// What a value of the caller data is, as far as rendering is concerned
enum class MustacheKind : std::uint8_t {
  /// A null value, which is falsey and interpolates as empty
  Null,
  /// A false boolean, which is falsey
  False,
  /// A true boolean
  True,
  /// A number
  Number,
  /// A string
  String,
  /// A list, which is falsey when empty and is iterated by sections
  List,
  /// An object, the only kind names are looked up in
  Object
};

/// @ingroup mustache
/// Whether a value is written through HTML escaping or as it is
enum class MustacheEscape : std::uint8_t {
  /// Write the value as it is
  None,
  /// Write the value through HTML escaping
  HTML
};

/// @ingroup mustache
/// A data model a template renders against. The renderer holds opaque node
/// handles, asks the context to look up one key within one node, and asks it
/// to write a node. Keys are computed once per template name segment, when
/// binding a template, so a context can precompute whatever lookup key its
/// data model wants
template <typename T>
concept MustacheContext =
    std::copyable<typename T::Node> &&
    std::default_initializable<typename T::Node> &&
    requires(const T &context, T::Node node, const T::Key &key,
             std::string &output, std::size_t index) {
      { T::key(std::string_view{}) } -> std::same_as<typename T::Key>;
      { context.root() } -> std::same_as<typename T::Node>;
      { context.kind(node) } -> std::same_as<MustacheKind>;
      {
        context.lookup(node, key)
      } -> std::same_as<std::optional<typename T::Node>>;
      {
        context.write(node, output, MustacheEscape::None)
      } -> std::same_as<void>;
      { context.size(node) } -> std::same_as<std::size_t>;
      { context.at(node, index) } -> std::same_as<typename T::Node>;
    };

/// @ingroup mustache
/// A context over a flat set of named strings, which looks names up by
/// linear scan and so neither hashes nor allocates. A dotted name resolves
/// its first segment and then finds no object to descend into, so it renders
/// empty. An empty value is falsey, which is how a flat set of strings
/// expresses a boolean for a section. For example:
///
/// ```cpp
/// #include <sourcemeta/core/mustache.h>
///
/// #include <array>
/// #include <cassert>
/// #include <string_view>
///
/// const std::array<std::string_view, 1> names{"subject"};
/// const std::array<std::string_view, 1> values{"world"};
/// const sourcemeta::core::MustacheFlatContext context{names, values};
/// const sourcemeta::core::Mustache mustache{"Hello, {{subject}}!"};
/// assert(sourcemeta::core::mustache_render(mustache, context) ==
///        "Hello, world!");
/// ```
class MustacheFlatContext {
public:
  /// A position in the values, or the root
  using Node = std::uint32_t;
  /// A name segment, compared as it is
  using Key = std::string_view;

  /// Construct a context given parallel sequences of names and values. Both
  /// sequences must outlive the context
  MustacheFlatContext(const std::span<const std::string_view> names,
                      const std::span<const std::string_view> values) noexcept
      : names_{names}, values_{values} {
    assert(names.size() == values.size());
    assert(names.size() < ROOT);
  }

  /// Compute the lookup key of a name segment
  [[nodiscard]] static auto key(const std::string_view name) noexcept -> Key {
    return name;
  }

  /// Get the node every lookup starts from
  [[nodiscard]] auto root() const noexcept -> Node {
    return ROOT;
  }

  /// Get what a node is
  [[nodiscard]] auto kind(const Node node) const noexcept -> MustacheKind {
    if (node == ROOT) {
      return MustacheKind::Object;
    }

    return this->values_[node].empty() ? MustacheKind::False
                                       : MustacheKind::String;
  }

  /// Look a key up within a node
  [[nodiscard]] auto lookup([[maybe_unused]] const Node node,
                            const Key &key) const noexcept
      -> std::optional<Node> {
    assert(node == ROOT);
    const auto size{this->names_.size()};
    for (std::size_t index = 0; index < size; index++) {
      const auto &name{this->names_[index]};
      if (name.size() == key.size() &&
          std::memcmp(name.data(), key.data(), key.size()) == 0) {
        return static_cast<Node>(index);
      }
    }

    return std::nullopt;
  }

  /// Write a node to the output, where the root writes nothing
  auto write(const Node node, std::string &output,
             const MustacheEscape escape) const -> void {
    if (node == ROOT) {
      return;
    }

    if (escape == MustacheEscape::HTML) {
      html_escape_append(output, this->values_[node]);
    } else {
      output.append(this->values_[node]);
    }
  }

  /// Get the size of a list node, which this context never has
  [[nodiscard]] auto size(const Node) const noexcept -> std::size_t {
    return 0;
  }

  /// Get an element of a list node, which this context never has
  [[nodiscard]] auto at(const Node node, const std::size_t) const noexcept
      -> Node {
    return node;
  }

private:
  static constexpr Node ROOT{std::numeric_limits<Node>::max()};
  std::span<const std::string_view> names_;
  std::span<const std::string_view> values_;
};

} // namespace sourcemeta::core

#endif
