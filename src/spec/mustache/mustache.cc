#include <sourcemeta/core/mustache.h>

#include <algorithm>     // std::ranges::count
#include <cassert>       // assert
#include <cstddef>       // std::size_t
#include <cstdint>       // std::uint16_t, std::uint32_t, std::uint64_t
#include <limits>        // std::numeric_limits
#include <optional>      // std::optional, std::nullopt
#include <string_view>   // std::string_view
#include <unordered_map> // std::unordered_map
#include <utility>       // std::unreachable
#include <vector>        // std::vector

namespace {

using sourcemeta::core::MustacheFeature;
using sourcemeta::core::MustacheFeatures;
using sourcemeta::core::MustacheName;
using sourcemeta::core::MustacheParseError;
using sourcemeta::core::MustacheSegment;
using sourcemeta::core::MustacheToken;
using sourcemeta::core::MustacheTokenType;
using sourcemeta::core::StaticString;

constexpr std::string_view DEFAULT_OPEN{"{{"};
constexpr std::string_view DEFAULT_CLOSE{"}}"};

using NameIndex = std::unordered_map<std::string_view, std::uint16_t>;

// Below this many entries a linear scan beats hashing, and most templates
// never reach it
constexpr std::size_t LINEAR_SCAN_LIMIT{16};

struct ParseTarget {
  std::vector<MustacheToken> *tokens;
  std::vector<MustacheName> *names;
  std::vector<MustacheSegment> *segments;
  std::vector<MustacheSegment> *partials;
  MustacheFeatures *features;
  std::size_t *literal_bytes;
  NameIndex *name_index;
  NameIndex *partial_index;
};

struct OpenSection {
  std::string_view name;
  std::size_t tag;
  std::size_t token;
};

enum class TagKind : std::uint8_t {
  Interpolation,
  InterpolationUnescaped,
  Section,
  Inverted,
  End,
  Comment,
  Delimiters,
  Partial
};

[[noreturn]] auto fail(const StaticString message,
                       const std::string_view source, const std::size_t offset)
    -> void {
  assert(offset <= source.size());
  const auto prefix{source.substr(0, offset)};
  const auto newlines{std::ranges::count(prefix, '\n')};
  const auto last_newline{prefix.rfind('\n')};
  const auto column{last_newline == std::string_view::npos
                        ? offset + 1
                        : offset - last_newline};
  throw MustacheParseError{message, static_cast<std::uint64_t>(newlines) + 1,
                           static_cast<std::uint64_t>(column)};
}

// The specification treats spaces and tabs as the whitespace around a
// standalone tag, as its Standalone Lines tests show
auto is_inline_whitespace(const char character) -> bool {
  return character == ' ' || character == '\t';
}

constexpr std::string_view WHITESPACE{" \t\n\r\f\v"};

auto is_whitespace(const char character) -> bool {
  return WHITESPACE.contains(character);
}

auto trim(std::string_view input, std::size_t &offset) -> std::string_view {
  while (!input.empty() && is_whitespace(input.front())) {
    input.remove_prefix(1);
    offset += 1;
  }

  while (!input.empty() && is_whitespace(input.back())) {
    input.remove_suffix(1);
  }

  return input;
}

auto has_whitespace(const std::string_view input) -> bool {
  return input.find_first_of(WHITESPACE) != std::string_view::npos;
}

// Find a closing delimiter that a given character immediately precedes, which
// is how both the triple mustache and the set delimiter tag end
auto find_prefixed(const std::string_view source, const std::string_view close,
                   const char prefix, const std::size_t from) -> std::size_t {
  auto position{source.find(close, from)};
  while (position != std::string_view::npos) {
    if (position > from && source[position - 1] == prefix) {
      return position - 1;
    }

    position = source.find(close, position + 1);
  }

  return std::string_view::npos;
}

auto tag_kind(const char sigil) -> TagKind {
  switch (sigil) {
    case '{':
    case '&':
      return TagKind::InterpolationUnescaped;
    case '#':
      return TagKind::Section;
    case '^':
      return TagKind::Inverted;
    case '/':
      return TagKind::End;
    case '!':
      return TagKind::Comment;
    case '=':
      return TagKind::Delimiters;
    case '>':
      return TagKind::Partial;
    default:
      return TagKind::Interpolation;
  }
}

auto set_feature(const ParseTarget &target, const MustacheFeature feature)
    -> void {
  target.features->set(static_cast<std::size_t>(feature));
}

// Find a previously interned name, scanning linearly while the table is small
// and through a hash index once it grows
template <typename Entry>
auto find_interned(const std::string_view source,
                   const std::vector<Entry> &entries, NameIndex &index,
                   const std::string_view name)
    -> std::optional<std::uint16_t> {
  const auto size{entries.size()};
  if (size <= LINEAR_SCAN_LIMIT) {
    for (std::size_t position = 0; position < size; position++) {
      const auto &entry{entries[position]};
      if (source.substr(entry.offset, entry.length) == name) {
        return static_cast<std::uint16_t>(position);
      }
    }

    return std::nullopt;
  }

  if (index.empty()) {
    for (std::size_t position = 0; position < size; position++) {
      const auto &entry{entries[position]};
      index.emplace(source.substr(entry.offset, entry.length),
                    static_cast<std::uint16_t>(position));
    }
  }

  const auto match{index.find(name)};
  if (match == index.cend()) {
    return std::nullopt;
  }

  return match->second;
}

auto remember_interned(NameIndex &index, const std::string_view name,
                       const std::size_t position) -> void {
  if (!index.empty()) {
    index.emplace(name, static_cast<std::uint16_t>(position));
  }
}

// Validate a name and intern it in the name table, returning its position
template <bool CheckOnly>
auto intern_name(const std::string_view source, const std::string_view name,
                 const std::size_t offset, const ParseTarget &target)
    -> std::uint16_t {
  if (name.empty()) {
    fail("The tag has no name", source, offset);
  }

  if (has_whitespace(name)) {
    fail("The name contains whitespace", source, offset);
  }

  // The interpolation specification reads a single period as the implicit
  // iterator rather than as a name with two empty segments
  const bool implicit{name == "."};
  if (!implicit) {
    std::size_t segment_start{0};
    while (true) {
      const auto separator{name.find('.', segment_start)};
      const auto segment_end{separator == std::string_view::npos ? name.size()
                                                                 : separator};
      if (segment_end == segment_start) {
        fail("The name has an empty segment", source, offset + segment_start);
      }

      if (separator == std::string_view::npos) {
        break;
      }

      segment_start = separator + 1;
    }
  }

  if constexpr (CheckOnly) {
    return 0;
  } else {
    auto &names{*target.names};
    const auto existing{find_interned(source, names, *target.name_index, name)};
    if (existing.has_value()) {
      return existing.value();
    }

    const auto size{names.size()};
    if (size >= sourcemeta::core::MUSTACHE_MAXIMUM_NAMES) {
      fail("The template references too many names", source, offset);
    }

    MustacheName entry{.offset = static_cast<std::uint32_t>(offset),
                       .length = static_cast<std::uint32_t>(name.size()),
                       .first =
                           static_cast<std::uint32_t>(target.segments->size()),
                       .count = 0,
                       .implicit = implicit};
    if (implicit) {
      set_feature(target, MustacheFeature::ImplicitIterator);
    } else {
      std::size_t segment_start{0};
      std::size_t count{0};
      while (true) {
        const auto separator{name.find('.', segment_start)};
        const auto segment_end{separator == std::string_view::npos ? name.size()
                                                                   : separator};
        target.segments->push_back(
            {.offset = static_cast<std::uint32_t>(offset + segment_start),
             .length =
                 static_cast<std::uint32_t>(segment_end - segment_start)});
        count += 1;
        if (separator == std::string_view::npos) {
          break;
        }

        segment_start = separator + 1;
      }

      if (count > std::numeric_limits<std::uint16_t>::max()) {
        fail("The name has too many segments", source, offset);
      }

      entry.count = static_cast<std::uint16_t>(count);
      if (count > 1) {
        set_feature(target, MustacheFeature::DottedName);
      }
    }

    names.push_back(entry);
    remember_interned(*target.name_index, name, size);
    return static_cast<std::uint16_t>(size);
  }
}

template <bool CheckOnly>
auto intern_partial(const std::string_view source, const std::string_view name,
                    const std::size_t offset, const ParseTarget &target)
    -> std::uint16_t {
  if (name.empty()) {
    fail("The tag has no name", source, offset);
  }

  if (has_whitespace(name)) {
    fail("The name contains whitespace", source, offset);
  }

  if constexpr (CheckOnly) {
    return 0;
  } else {
    auto &partials{*target.partials};
    const auto existing{
        find_interned(source, partials, *target.partial_index, name)};
    if (existing.has_value()) {
      return existing.value();
    }

    const auto size{partials.size()};
    if (size >= sourcemeta::core::MUSTACHE_MAXIMUM_NAMES) {
      fail("The template references too many partials", source, offset);
    }

    partials.push_back({.offset = static_cast<std::uint32_t>(offset),
                        .length = static_cast<std::uint32_t>(name.size())});
    remember_interned(*target.partial_index, name, size);
    return static_cast<std::uint16_t>(size);
  }
}

template <bool CheckOnly>
auto emit(const ParseTarget &target, const MustacheToken &token) -> void {
  if constexpr (!CheckOnly) {
    target.tokens->push_back(token);
  }
}

template <bool CheckOnly>
auto emit_literal(const ParseTarget &target, const std::size_t begin,
                  const std::size_t end) -> void {
  if constexpr (!CheckOnly) {
    if (end > begin) {
      target.tokens->push_back(
          {.type = MustacheTokenType::Literal,
           .offset = static_cast<std::uint32_t>(begin),
           .length = static_cast<std::uint32_t>(end - begin)});
      *target.literal_bytes += end - begin;
      set_feature(target, MustacheFeature::Literal);
    }
  }
}

auto token_type(const TagKind kind) -> MustacheTokenType {
  switch (kind) {
    case TagKind::Interpolation:
      return MustacheTokenType::Interpolation;
    case TagKind::InterpolationUnescaped:
      return MustacheTokenType::InterpolationUnescaped;
    case TagKind::Section:
      return MustacheTokenType::SectionBegin;
    case TagKind::Inverted:
      return MustacheTokenType::InvertedBegin;
    case TagKind::End:
      return MustacheTokenType::SectionEnd;
    case TagKind::Partial:
      return MustacheTokenType::Partial;
    case TagKind::Comment:
    case TagKind::Delimiters:
      break;
  }

  std::unreachable();
}

template <bool CheckOnly>
auto parse(const std::string_view source, const ParseTarget &target) -> void {
  if (source.size() > sourcemeta::core::MUSTACHE_MAXIMUM_INPUT_BYTES) {
    fail("The template is too large", source, 0);
  }

  std::string_view open{DEFAULT_OPEN};
  std::string_view close{DEFAULT_CLOSE};
  std::vector<OpenSection> sections;
  std::size_t position{0};
  const auto size{source.size()};

  while (true) {
    const auto tag_start{source.find(open, position)};
    if (tag_start == std::string_view::npos) {
      emit_literal<CheckOnly>(target, position, size);
      break;
    }

    auto cursor{tag_start + open.size()};
    if (cursor >= size) {
      fail("The tag is not closed", source, tag_start);
    }

    const auto sigil{source[cursor]};
    const auto kind{tag_kind(sigil)};
    if (kind != TagKind::Interpolation) {
      cursor += 1;
    }

    std::size_t content_end{0};
    std::size_t tag_end{0};
    if (sigil == '{') {
      content_end = find_prefixed(source, close, '}', cursor);
      tag_end = content_end + 1 + close.size();
    } else if (kind == TagKind::Delimiters) {
      content_end = find_prefixed(source, close, '=', cursor);
      tag_end = content_end + 1 + close.size();
    } else {
      content_end = source.find(close, cursor);
      tag_end = content_end + close.size();
    }

    if (content_end == std::string_view::npos) {
      fail("The tag is not closed", source, tag_start);
    }

    auto content_offset{cursor};
    const auto content{
        trim(source.substr(cursor, content_end - cursor), content_offset)};

    // A tag other than an interpolation is standalone when only spaces and
    // tabs share its line, in which case the whole line is removed
    bool standalone{false};
    std::size_t line_start{tag_start};
    std::size_t next{tag_end};
    if (kind != TagKind::Interpolation &&
        kind != TagKind::InterpolationUnescaped) {
      while (line_start > position &&
             is_inline_whitespace(source[line_start - 1])) {
        line_start -= 1;
      }

      if (line_start == 0 || source[line_start - 1] == '\n') {
        auto after{tag_end};
        while (after < size && is_inline_whitespace(source[after])) {
          after += 1;
        }

        if (after == size) {
          standalone = true;
          next = size;
        } else if (source[after] == '\n') {
          standalone = true;
          next = after + 1;
        } else if (source[after] == '\r' && after + 1 < size &&
                   source[after + 1] == '\n') {
          standalone = true;
          next = after + 2;
        }
      }
    }

    emit_literal<CheckOnly>(target, position,
                            standalone ? line_start : tag_start);

    switch (kind) {
      case TagKind::Interpolation:
      case TagKind::InterpolationUnescaped: {
        const auto name{
            intern_name<CheckOnly>(source, content, content_offset, target)};
        emit<CheckOnly>(target, {.type = token_type(kind), .name = name});
        if constexpr (!CheckOnly) {
          set_feature(target, kind == TagKind::Interpolation
                                  ? MustacheFeature::Interpolation
                                  : MustacheFeature::InterpolationUnescaped);
        }

        break;
      }

      case TagKind::Section:
      case TagKind::Inverted: {
        const auto name{
            intern_name<CheckOnly>(source, content, content_offset, target)};
        std::size_t token_index{0};
        if constexpr (!CheckOnly) {
          token_index = target.tokens->size();
          set_feature(target, kind == TagKind::Section
                                  ? MustacheFeature::Section
                                  : MustacheFeature::InvertedSection);
        }

        emit<CheckOnly>(
            target,
            {.type = token_type(kind), .standalone = standalone, .name = name});
        sections.push_back(
            {.name = content, .tag = tag_start, .token = token_index});
        break;
      }

      case TagKind::End: {
        const auto name{
            intern_name<CheckOnly>(source, content, content_offset, target)};
        if (sections.empty()) {
          fail("The closing tag has no matching section", source, tag_start);
        }

        const auto &opener{sections.back()};
        if (opener.name != content) {
          fail("The closing tag does not match the open section", source,
               tag_start);
        }

        if constexpr (!CheckOnly) {
          auto &tokens{*target.tokens};
          tokens[opener.token].jump =
              static_cast<std::uint32_t>(tokens.size() + 1);
        }

        emit<CheckOnly>(target,
                        {.type = MustacheTokenType::SectionEnd,
                         .standalone = standalone,
                         .name = name,
                         .jump = static_cast<std::uint32_t>(opener.token)});
        sections.pop_back();
        break;
      }

      case TagKind::Comment:
        if constexpr (!CheckOnly) {
          set_feature(target, MustacheFeature::Comment);
        }

        break;

      case TagKind::Partial: {
        // Names reserved by the optional dynamic names module, which this
        // implementation does not cover, are refused rather than read as
        // ordinary partial names
        if (content.starts_with('*')) {
          fail("Dynamic names are not supported", source, content_offset);
        }

        const auto name{
            intern_partial<CheckOnly>(source, content, content_offset, target)};
        emit<CheckOnly>(target, {.type = MustacheTokenType::Partial,
                                 .standalone = standalone,
                                 .name = name,
                                 .offset = static_cast<std::uint32_t>(
                                     standalone ? line_start : 0),
                                 .length = static_cast<std::uint32_t>(
                                     standalone ? tag_start - line_start : 0)});
        if constexpr (!CheckOnly) {
          set_feature(target, MustacheFeature::Partial);
        }

        break;
      }

      case TagKind::Delimiters: {
        // The delimiters specification requires two whitespace separated
        // sequences, neither of which may contain an equals sign
        const auto open_length{content.find_first_of(WHITESPACE)};
        if (open_length == std::string_view::npos) {
          fail("The delimiters are not two whitespace separated sequences",
               source, content_offset);
        }

        auto close_offset{content_offset + open_length};
        const auto new_close{trim(content.substr(open_length), close_offset)};
        const auto new_open{content.substr(0, open_length)};
        if (new_close.empty() || has_whitespace(new_close)) {
          fail("The delimiters are not two whitespace separated sequences",
               source, content_offset);
        }

        if (new_open.contains('=') || new_close.contains('=')) {
          fail("The delimiters contain an equals sign", source, content_offset);
        }

        open = new_open;
        close = new_close;
        if constexpr (!CheckOnly) {
          set_feature(target, MustacheFeature::Delimiters);
        }

        break;
      }
    }

    position = next;
  }

  if (!sections.empty()) {
    fail("The section is not closed", source, sections.back().tag);
  }
}

} // namespace

namespace sourcemeta::core {

Mustache::Mustache(const std::string_view source) : source_{source} {
  NameIndex name_index;
  NameIndex partial_index;
  parse<false>(source, {.tokens = &this->tokens_,
                        .names = &this->names_,
                        .segments = &this->segments_,
                        .partials = &this->partials_,
                        .features = &this->features_,
                        .literal_bytes = &this->literal_bytes_,
                        .name_index = &name_index,
                        .partial_index = &partial_index});
}

auto Mustache::is_mustache(const std::string_view input) noexcept -> bool {
  try {
    parse<true>(input, {.tokens = nullptr,
                        .names = nullptr,
                        .segments = nullptr,
                        .partials = nullptr,
                        .features = nullptr,
                        .literal_bytes = nullptr,
                        .name_index = nullptr,
                        .partial_index = nullptr});
    return true;
  } catch (const MustacheParseError &) {
    return false;
  }
}

} // namespace sourcemeta::core
