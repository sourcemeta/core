#ifndef SOURCEMETA_CORE_MUSTACHE_RENDER_H_
#define SOURCEMETA_CORE_MUSTACHE_RENDER_H_

#ifndef SOURCEMETA_CORE_MUSTACHE_EXPORT
#include <sourcemeta/core/mustache_export.h>
#endif

#include <sourcemeta/core/mustache_context.h>
#include <sourcemeta/core/mustache_error.h>
#include <sourcemeta/core/mustache_template.h>
#include <sourcemeta/core/mustache_token.h>

#include <algorithm>   // std::max
#include <array>       // std::array
#include <cassert>     // assert
#include <cstddef>     // std::size_t
#include <cstdint>     // std::uint8_t
#include <functional>  // std::function
#include <optional>    // std::optional, std::nullopt
#include <string>      // std::string
#include <string_view> // std::string_view
#include <utility>     // std::unreachable
#include <vector>      // std::vector

namespace sourcemeta::core {

template <MustacheContext Context> class MustacheBinding;

/// @ingroup mustache
/// What rendering does with a name the context does not define
enum class MustacheMissingPolicy : std::uint8_t {
  /// Render the name as empty, which is what the specification requires
  Empty,
  /// Raise an error naming the name, for templates people edit by hand
  Error
};

/// @ingroup mustache
/// The options a template renders with
template <MustacheContext Context> struct MustacheOptions {
  /// What to do with a name or a partial the context does not define
  MustacheMissingPolicy missing{MustacheMissingPolicy::Empty};
  /// Resolve a partial by name to an already bound template. An absent
  /// resolver, or one returning no template, renders the partial as empty,
  /// which the specification permits
  std::function<const MustacheBinding<Context> *(std::string_view)> partials{};
  /// The deepest a chain of partials may include one another
  std::size_t max_depth{64};
};

/// @ingroup mustache
/// A stack that holds its first elements inline and only allocates past them
template <typename T, std::size_t Capacity> class MustacheStack {
public:
  /// Push an element
  auto push(const T &value) -> void {
    if (this->size_ < Capacity) [[likely]] {
      this->inline_[this->size_] = value;
    } else {
      this->overflow_.push_back(value);
    }

    this->size_ += 1;
  }

  /// Remove the last element
  auto pop() noexcept -> void {
    assert(this->size_ > 0);
    this->size_ -= 1;
    if (this->size_ >= Capacity) [[unlikely]] {
      this->overflow_.pop_back();
    }
  }

  /// Remove every element past the given size
  auto truncate(const std::size_t size) noexcept -> void {
    while (this->size_ > size) {
      this->pop();
    }
  }

  /// Get the element at a position
  [[nodiscard]] auto operator[](const std::size_t index) noexcept -> T & {
    assert(index < this->size_);
    if (index < Capacity) [[likely]] {
      return this->inline_[index];
    }

    return this->overflow_[index - Capacity];
  }

  /// Get the last element
  [[nodiscard]] auto back() noexcept -> T & {
    return (*this)[this->size_ - 1];
  }

  /// Get the number of elements
  [[nodiscard]] auto size() const noexcept -> std::size_t {
    return this->size_;
  }

  /// Check whether the stack holds no element
  [[nodiscard]] auto empty() const noexcept -> bool {
    return this->size_ == 0;
  }

private:
  // Left uninitialised, as every element is written before it is read and
  // clearing the inline storage would dominate the cost of a short render
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-member-init)
  std::array<T, Capacity> inline_;
  std::vector<T> overflow_;
  std::size_t size_{0};
};

/// @ingroup mustache
/// A parsed template bound to a data model, holding the lookup key of every
/// name segment so that a template rendered many times over different data
/// computes them once. The template must outlive the binding. For example:
///
/// ```cpp
/// #include <sourcemeta/core/json.h>
/// #include <sourcemeta/core/mustache.h>
///
/// #include <cassert>
/// #include <string>
///
/// const sourcemeta::core::Mustache mustache{"Hello, {{subject}}!"};
/// const sourcemeta::core::MustacheBinding<
///     sourcemeta::core::MustacheJSONContext> binding{mustache};
/// const auto document{sourcemeta::core::parse_json(R"({"subject":"world"})")};
/// std::string output;
/// binding.render(sourcemeta::core::MustacheJSONContext{document}, output);
/// assert(output == "Hello, world!");
/// ```
template <MustacheContext Context> class MustacheBinding {
public:
  /// Bind a parsed template to the data model of the context
  explicit MustacheBinding(const Mustache &source) : source_{&source} {
    const auto text{source.source()};
    const auto segments{source.segments()};
    this->keys_.reserve(segments.size());
    for (const auto &segment : segments) {
      this->keys_.push_back(
          Context::key(text.substr(segment.offset, segment.length)));
    }
  }

  /// Get the template this binding renders
  [[nodiscard]] auto source() const noexcept -> const Mustache & {
    return *this->source_;
  }

  /// Render by appending to an existing output
  auto render(const Context &context, std::string &output,
              const MustacheOptions<Context> &options = {}) const -> void {
    const auto reserve{this->source_->literal_bytes()};
    if (output.capacity() - output.size() < reserve) {
      output.reserve(std::max(output.size() + reserve, output.capacity() * 2));
    }

    MustacheStack<Section, 16> sections;
    sections.push({.context = context.root(),
                   .list = context.root(),
                   .index = 0,
                   .size = 1});
    MustacheStack<Call, 8> calls;
    MustacheStack<std::string_view, 8> indentation;

    const MustacheBinding *binding{this};
    const auto *tokens{this->source_->tokens().data()};
    auto end{this->source_->size()};
    std::size_t index{0};
    std::size_t indentation_begin{0};
    std::size_t indentation_bytes{0};
    bool line_start{false};

    while (true) {
      if (index == end) [[unlikely]] {
        if (calls.empty()) {
          return;
        }

        const auto &call{calls.back()};
        binding = call.binding;
        tokens = binding->source_->tokens().data();
        end = binding->source_->size();
        index = call.index;
        indentation.truncate(call.indentation_size);
        indentation_begin = call.indentation_begin;
        indentation_bytes = call.indentation_bytes;
        line_start = call.standalone;
        calls.pop();
        continue;
      }

      const auto &token{tokens[index]};
      switch (token.type) {
        case MustacheTokenType::Literal: {
          const auto text{binding->source_->text(token)};
          if (indentation_bytes == 0) [[likely]] {
            output.append(text);
          } else {
            append_indented(output, text, indentation, indentation_begin,
                            line_start);
          }

          index += 1;
          break;
        }

        case MustacheTokenType::Interpolation:
        case MustacheTokenType::InterpolationUnescaped: {
          if (indentation_bytes > 0 && line_start) {
            append_indentation(output, indentation, indentation_begin);
            line_start = false;
          }

          const auto node{
              binding->resolve(context, sections, token.name, options)};
          if (node.has_value()) {
            context.write(node.value(), output,
                          token.type == MustacheTokenType::Interpolation
                              ? MustacheEscape::HTML
                              : MustacheEscape::None);
          }

          index += 1;
          break;
        }

        case MustacheTokenType::SectionBegin: {
          if (indentation_bytes > 0 && line_start && !token.standalone) {
            append_indentation(output, indentation, indentation_begin);
            line_start = false;
          }

          const auto node{
              binding->resolve(context, sections, token.name, options)};
          if (!node.has_value()) {
            index = token.jump;
            break;
          }

          switch (context.kind(node.value())) {
            case MustacheKind::Null:
            case MustacheKind::False:
              index = token.jump;
              break;
            case MustacheKind::List: {
              const auto size{context.size(node.value())};
              if (size == 0) {
                index = token.jump;
              } else {
                sections.push({.context = context.at(node.value(), 0),
                               .list = node.value(),
                               .index = 0,
                               .size = size});
                index += 1;
              }

              break;
            }

            case MustacheKind::True:
            case MustacheKind::Number:
            case MustacheKind::String:
            case MustacheKind::Object:
              sections.push({.context = node.value(),
                             .list = node.value(),
                             .index = 0,
                             .size = 1});
              index += 1;
              break;
          }

          break;
        }

        case MustacheTokenType::InvertedBegin: {
          if (indentation_bytes > 0 && line_start && !token.standalone) {
            append_indentation(output, indentation, indentation_begin);
            line_start = false;
          }

          const auto node{
              binding->resolve(context, sections, token.name, options)};
          if (node.has_value() && is_truthy(context, node.value())) {
            index = token.jump;
          } else {
            index += 1;
          }

          break;
        }

        case MustacheTokenType::SectionEnd: {
          if (indentation_bytes > 0 && line_start && !token.standalone) {
            append_indentation(output, indentation, indentation_begin);
            line_start = false;
          }

          if (tokens[token.jump].type == MustacheTokenType::InvertedBegin) {
            index += 1;
            break;
          }

          auto &section{sections.back()};
          section.index += 1;
          if (section.index < section.size) {
            section.context = context.at(section.list, section.index);
            index = token.jump + 1;
          } else {
            sections.pop();
            index += 1;
          }

          break;
        }

        case MustacheTokenType::Partial: {
          if (indentation_bytes > 0 && line_start && !token.standalone) {
            append_indentation(output, indentation, indentation_begin);
            line_start = false;
          }

          const auto name{binding->source_->partial(token.name)};
          const MustacheBinding *partial{nullptr};
          if (options.partials) {
            partial = options.partials(name);
          }

          if (partial == nullptr) {
            if (options.missing == MustacheMissingPolicy::Error) {
              throw MustacheRenderError{
                  "The template includes a partial that does not exist", name};
            }

            index += 1;
            break;
          }

          if (calls.size() >= options.max_depth) {
            throw MustacheRenderError{
                "The partials include one another past the maximum depth",
                name};
          }

          calls.push({.binding = binding,
                      .index = index + 1,
                      .indentation_begin = indentation_begin,
                      .indentation_size = indentation.size(),
                      .indentation_bytes = indentation_bytes,
                      .standalone = token.standalone});
          if (token.standalone) {
            const auto text{binding->source_->text(token)};
            indentation.push(text);
            indentation_bytes += text.size();
            line_start = true;
          } else {
            indentation_begin = indentation.size();
            indentation_bytes = 0;
            line_start = false;
          }

          binding = partial;
          tokens = binding->source_->tokens().data();
          end = binding->source_->size();
          index = 0;
          break;
        }
      }
    }
  }

  /// Render to a new string
  [[nodiscard]] auto render(const Context &context,
                            const MustacheOptions<Context> &options = {}) const
      -> std::string {
    std::string output;
    this->render(context, output, options);
    return output;
  }

private:
  using Node = Context::Node;

  struct Section {
    Node context;
    Node list;
    std::size_t index;
    std::size_t size;
  };

  struct Call {
    const MustacheBinding *binding;
    std::size_t index;
    std::size_t indentation_begin;
    std::size_t indentation_size;
    std::size_t indentation_bytes;
    bool standalone;
  };

  static auto is_truthy(const Context &context, const Node node) -> bool {
    switch (context.kind(node)) {
      case MustacheKind::Null:
      case MustacheKind::False:
        return false;
      case MustacheKind::List:
        return context.size(node) > 0;
      case MustacheKind::True:
      case MustacheKind::Number:
      case MustacheKind::String:
      case MustacheKind::Object:
        return true;
    }

    std::unreachable();
  }

  static auto append_indentation(std::string &output,
                                 MustacheStack<std::string_view, 8> &stack,
                                 const std::size_t begin) -> void {
    const auto size{stack.size()};
    for (auto position{begin}; position < size; position++) {
      output.append(stack[position]);
    }
  }

  // A standalone partial prepends its indentation to every line of its own
  // text, so the indentation goes before each line the partial literals begin,
  // except for empty lines, and never after a line break that arrives from an
  // interpolated value, as the Standalone Indentation test of the partials
  // specification requires
  static auto append_indented(std::string &output, std::string_view text,
                              MustacheStack<std::string_view, 8> &stack,
                              const std::size_t begin, bool &line_start)
      -> void {
    while (!text.empty()) {
      if (line_start && text.front() != '\n' && !text.starts_with("\r\n")) {
        append_indentation(output, stack, begin);
      }

      const auto newline{text.find('\n')};
      if (newline == std::string_view::npos) {
        output.append(text);
        line_start = false;
        return;
      }

      output.append(text.substr(0, newline + 1));
      text.remove_prefix(newline + 1);
      line_start = true;
    }
  }

  auto resolve(const Context &context, MustacheStack<Section, 16> &sections,
               const std::size_t name_index,
               const MustacheOptions<Context> &options) const
      -> std::optional<Node> {
    const auto &name{this->source_->names()[name_index]};
    if (name.implicit) {
      return sections.back().context;
    }

    const auto &first{this->keys_[name.first]};
    std::optional<Node> result;
    for (auto position{sections.size()}; position > 0; position--) {
      const auto node{sections[position - 1].context};
      if (context.kind(node) == MustacheKind::Object) {
        result = context.lookup(node, first);
        if (result.has_value()) {
          break;
        }
      }
    }

    // Every segment past the first resolves strictly inward and a miss is
    // final, as the Dotted Names - Context Precedence test of the
    // interpolation specification requires
    for (std::size_t segment = 1; result.has_value() && segment < name.count;
         segment++) {
      if (context.kind(result.value()) != MustacheKind::Object) {
        result = std::nullopt;
        break;
      }

      result =
          context.lookup(result.value(), this->keys_[name.first + segment]);
    }

    if (!result.has_value() && options.missing == MustacheMissingPolicy::Error)
        [[unlikely]] {
      throw MustacheRenderError{
          "The template references a name the context does not define",
          this->source_->name(name)};
    }

    return result;
  }

  const Mustache *source_;
  std::vector<typename Context::Key> keys_;
};

/// @ingroup mustache
/// Render a template once, binding it on the fly. Callers that render the same
/// template many times should hold a binding instead. For example:
///
/// ```cpp
/// #include <sourcemeta/core/json.h>
/// #include <sourcemeta/core/mustache.h>
///
/// #include <cassert>
///
/// const sourcemeta::core::Mustache mustache{"Hello, {{subject}}!"};
/// const auto document{sourcemeta::core::parse_json(R"({"subject":"world"})")};
/// assert(sourcemeta::core::mustache_render(
///            mustache, sourcemeta::core::MustacheJSONContext{document}) ==
///        "Hello, world!");
/// ```
template <MustacheContext Context>
auto mustache_render(const Mustache &mustache, const Context &context,
                     const MustacheOptions<Context> &options = {})
    -> std::string {
  const MustacheBinding<Context> binding{mustache};
  return binding.render(context, options);
}

} // namespace sourcemeta::core

#endif
