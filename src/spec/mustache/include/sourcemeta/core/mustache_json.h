#ifndef SOURCEMETA_CORE_MUSTACHE_JSON_H_
#define SOURCEMETA_CORE_MUSTACHE_JSON_H_

#ifndef SOURCEMETA_CORE_MUSTACHE_EXPORT
#include <sourcemeta/core/mustache_export.h>
#endif

#include <sourcemeta/core/html.h>
#include <sourcemeta/core/json.h>
#include <sourcemeta/core/mustache_context.h>

#include <cassert>     // assert
#include <cstddef>     // std::size_t
#include <optional>    // std::optional, std::nullopt
#include <string>      // std::string
#include <string_view> // std::string_view
#include <utility>     // std::unreachable

namespace sourcemeta::core {

/// @ingroup mustache
/// Write a JSON number the way a template interpolates it, which is the
/// shortest form that reads back as the same number. For example:
///
/// ```cpp
/// #include <sourcemeta/core/json.h>
/// #include <sourcemeta/core/mustache.h>
///
/// #include <cassert>
/// #include <string>
///
/// std::string output;
/// sourcemeta::core::mustache_write_number(
///     sourcemeta::core::JSON{1.21}, output);
/// assert(output == "1.21");
/// ```
SOURCEMETA_CORE_MUSTACHE_EXPORT
auto mustache_write_number(const JSON &value, std::string &output) -> void;

/// @ingroup mustache
/// A context over a JSON document, which looks names up by their precomputed
/// property hash. Booleans interpolate as `true` and `false`, null
/// interpolates as empty, and arrays and objects interpolate as empty, as the
/// specification gives them no textual form. The document must outlive the
/// context. For example:
///
/// ```cpp
/// #include <sourcemeta/core/json.h>
/// #include <sourcemeta/core/mustache.h>
///
/// #include <cassert>
///
/// const sourcemeta::core::Mustache mustache{"Hello, {{subject}}!"};
/// const auto document{sourcemeta::core::parse_json(R"({"subject":"world"})")};
/// const sourcemeta::core::MustacheJSONContext context{document};
/// assert(sourcemeta::core::mustache_render(mustache, context) ==
///        "Hello, world!");
/// ```
class MustacheJSONContext {
public:
  /// A value within the document
  using Node = const JSON *;

  /// A name segment and its precomputed property hash
  struct Key {
    /// The name segment
    JSON::StringView name;
    /// The property hash of the name segment
    JSON::Object::hash_type hash;
  };

  /// Construct a context over a document
  explicit MustacheJSONContext(const JSON &document) noexcept
      : document_{&document} {
  }

  /// Compute the lookup key of a name segment
  [[nodiscard]] static auto key(const std::string_view name) noexcept -> Key {
    return {.name = name, .hash = JSON::Object::hash(name.data(), name.size())};
  }

  /// Get the node every lookup starts from
  [[nodiscard]] auto root() const noexcept -> Node {
    return this->document_;
  }

  /// Get what a node is
  [[nodiscard]] static auto kind(const Node node) noexcept -> MustacheKind {
    switch (node->type()) {
      case JSON::Type::Null:
        return MustacheKind::Null;
      case JSON::Type::Boolean:
        return node->to_boolean() ? MustacheKind::True : MustacheKind::False;
      case JSON::Type::Integer:
      case JSON::Type::Real:
      case JSON::Type::Decimal:
        return MustacheKind::Number;
      case JSON::Type::String:
        return MustacheKind::String;
      case JSON::Type::Array:
        return MustacheKind::List;
      case JSON::Type::Object:
        return MustacheKind::Object;
    }

    std::unreachable();
  }

  /// Look a key up within an object node
  [[nodiscard]] static auto lookup(const Node node, const Key &key)
      -> std::optional<Node> {
    assert(node->is_object());
    const auto *result{node->try_at(key.name, key.hash)};
    if (result == nullptr) {
      return std::nullopt;
    }

    return result;
  }

  /// Write a node to the output
  static auto write(const Node node, std::string &output,
                    const MustacheEscape escape) -> void {
    switch (node->type()) {
      case JSON::Type::String:
        if (escape == MustacheEscape::HTML) {
          html_escape_append(output, node->to_string());
        } else {
          output.append(node->to_string());
        }

        break;
      case JSON::Type::Integer:
      case JSON::Type::Real:
      case JSON::Type::Decimal:
        mustache_write_number(*node, output);
        break;
      case JSON::Type::Boolean:
        output.append(node->to_boolean() ? "true" : "false");
        break;
      case JSON::Type::Null:
      case JSON::Type::Array:
      case JSON::Type::Object:
        break;
    }
  }

  /// Get the size of an array node
  [[nodiscard]] static auto size(const Node node) noexcept -> std::size_t {
    assert(node->is_array());
    return node->size();
  }

  /// Get an element of an array node
  [[nodiscard]] static auto at(const Node node, const std::size_t index)
      -> Node {
    assert(node->is_array());
    return &node->at(index);
  }

private:
  const JSON *document_;
};

} // namespace sourcemeta::core

#endif
