#include <sourcemeta/core/regex.h>
#include <sourcemeta/core/test.h>

#include <cstddef>     // std::size_t
#include <string>      // std::string
#include <string_view> // std::string_view

static auto repeat(const std::string_view unit, const std::size_t times)
    -> std::string {
  std::string result;
  result.reserve(unit.size() * times);
  for (std::size_t index = 0; index < times; index++) {
    result.append(unit);
  }

  return result;
}

TEST(ecma262_anchor_start) {
  const auto regex{sourcemeta::core::to_regex(
      "^foo", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^foo"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foo"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foobar"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "barfoo"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_anchor_end) {
  const auto regex{sourcemeta::core::to_regex(
      "foo$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("foo$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foo"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "barfoo"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foobar"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_anchor_both) {
  const auto regex{sourcemeta::core::to_regex(
      "^foo$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^foo$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foo"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foobar"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "barfoo"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_anchor_start_with_alternation) {
  const auto regex{sourcemeta::core::to_regex(
      "^(foo|bar)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^(foo|bar)"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foo"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "bar"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "baz"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_digit_escape) {
  const auto regex{sourcemeta::core::to_regex(
      "\\d+", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\d+"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "123"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "9"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_non_digit_escape) {
  const auto regex{sourcemeta::core::to_regex(
      "\\D+", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\D+"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foo"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "123"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_word_escape) {
  const auto regex{sourcemeta::core::to_regex(
      "\\w+", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\w+"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ABC"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "123"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a_b_c"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!!!"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_non_word_escape) {
  const auto regex{sourcemeta::core::to_regex(
      "\\W+", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\W+"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!!!"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "   "),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_whitespace_escape) {
  const auto regex{sourcemeta::core::to_regex(
      "\\s+", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\s+"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " "),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\t"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\r"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_non_whitespace_escape) {
  const auto regex{sourcemeta::core::to_regex(
      "\\S+", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\S+"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "123"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "   "),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_word_boundary_start) {
  const auto regex{sourcemeta::core::to_regex(
      "\\bfoo", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\bfoo"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foo"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foo bar"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " foo"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "xfoo"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_word_boundary_end) {
  const auto regex{sourcemeta::core::to_regex(
      "foo\\b", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("foo\\b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foo"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foo "),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "bar foo"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foox"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_word_boundary_both) {
  const auto regex{sourcemeta::core::to_regex(
      "\\bfoo\\b", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\bfoo\\b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foo"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foo bar"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "bar foo baz"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foobar"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_non_word_boundary) {
  const auto regex{sourcemeta::core::to_regex(
      "\\Boo", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\Boo"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foo"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "oo"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_hex_escape_2digit) {
  const auto regex{sourcemeta::core::to_regex(
      "\\x41", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\x41"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "B"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_hex_escape_in_pattern) {
  const auto regex{sourcemeta::core::to_regex(
      "a\\x20b", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a\\x20b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unicode_escape_4digit) {
  const auto regex{sourcemeta::core::to_regex(
      "\\u0041", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\u0041"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "B"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unicode_escape_brace) {
  const auto regex{sourcemeta::core::to_regex(
      "\\u{1F600}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\u{1F600}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "😀"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_null_escape) {
  const auto regex{sourcemeta::core::to_regex(
      "a\\0b", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a\\0b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string("a\0b", 3)),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_non_capturing_group) {
  const auto regex{sourcemeta::core::to_regex(
      "(?:abc)+", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("(?:abc)+"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abcabc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_lookahead_positive) {
  const auto regex{sourcemeta::core::to_regex(
      "foo(?=bar)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("foo(?=bar)"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foobar"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foobaz"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_lookahead_negative) {
  const auto regex{sourcemeta::core::to_regex(
      "foo(?!bar)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("foo(?!bar)"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foobaz"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foobar"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_lookbehind_positive) {
  const auto regex{sourcemeta::core::to_regex(
      "(?<=foo)bar", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("(?<=foo)bar"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foobar"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "bazbar"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_lookbehind_negative) {
  const auto regex{sourcemeta::core::to_regex(
      "(?<!foo)bar", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("(?<!foo)bar"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "bazbar"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foobar"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_combined_digit_word_anchors) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^\w+@\w+\.\w+$)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\w+@\\w+\\.\\w+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "user@example.com"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "invalid"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_digit_range_pattern) {
  const auto regex{sourcemeta::core::to_regex(
      R"(\d{3}-\d{2}-\d{4})", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\d{3}-\\d{2}-\\d{4}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "123-45-6789"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc-de-fghi"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_mixed_escapes) {
  const auto regex{sourcemeta::core::to_regex(
      R"(\w+\s+\d+)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\w+\\s+\\d+"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "hello 123"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "test  456"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "hello"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_anchor_with_digit) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\d+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\d+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "123"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "123abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_word_boundary_with_digit) {
  const auto regex{sourcemeta::core::to_regex(
      R"(\b\d{3}\b)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\b\\d{3}\\b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "123"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc 123 def"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "1234"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_whitespace_variants) {
  const auto regex{sourcemeta::core::to_regex(
      "a\\sb", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a\\sb"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a\tb"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a\nb"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a\rb"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_complex_email_pattern) {
  const auto regex{
      sourcemeta::core::to_regex(R"(^[\w.+-]+@[\w.-]+\.[a-zA-Z]{2,}$)",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(
      sourcemeta::core::is_regex_ecma("^[\\w.+-]+@[\\w.-]+\\.[a-zA-Z]{2,}$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "user@example.com"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(
      sourcemeta::core::matches(regex.value(), "test.user+tag@sub.example.org"),
      sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "@example.com"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_complex_url_pattern) {
  const auto regex{
      sourcemeta::core::to_regex("^https?://[\\w.-]+\\.[a-z]{2,}",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(
      sourcemeta::core::is_regex_ecma("^https?://[\\w.-]+\\.[a-z]{2,}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "http://example.com"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "https://sub.example.org"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ftp://example.com"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_phone_number_pattern) {
  const auto regex{
      sourcemeta::core::to_regex(R"(^\(\d{3}\)\s*\d{3}-\d{4}$)",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(
      sourcemeta::core::is_regex_ecma("^\\(\\d{3}\\)\\s*\\d{3}-\\d{4}$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "(123) 456-7890"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "(123)456-7890"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "123-456-7890"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_hex_color_with_anchor) {
  const auto regex{sourcemeta::core::to_regex(
      "^#[0-9a-fA-F]{6}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^#[0-9a-fA-F]{6}$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "#FF5733"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "#000000"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "#FF57"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_non_capturing_with_alternation) {
  const auto regex{sourcemeta::core::to_regex(
      "(?:red|green|blue)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("(?:red|green|blue)"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "red"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "green"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "blue"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "yellow"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_lookahead_with_quantifier) {
  const auto regex{sourcemeta::core::to_regex(
      "\\d+(?=px)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\d+(?=px)"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "100px"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "50px"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "100em"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_multiple_word_boundaries) {
  const auto regex{sourcemeta::core::to_regex(
      R"(\btest\b.*\bcase\b)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\btest\\b.*\\bcase\\b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "test case"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "test this case"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "testing cases"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unicode_with_anchors) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\u{1F600}+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\u{1F600}+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "😀"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "😀😀"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A😀"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_word_ascii_only_in_charclass) {
  const auto regex{sourcemeta::core::to_regex(
      "^[\\w.-]+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^[\\w.-]+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "hello-world"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "test.file"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "café"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_digit_ascii_only_in_charclass) {
  const auto regex{sourcemeta::core::to_regex(
      "^[\\d.-]+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^[\\d.-]+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "123-456"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u07C0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_whitespace_in_charclass) {
  const auto regex{sourcemeta::core::to_regex(
      "^[\\s]+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^[\\s]+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " \t\n"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_dollar_anchor_no_trailing_newline) {
  const auto regex{sourcemeta::core::to_regex(
      "^abc$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^abc$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc\n"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_tab_escape) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\t$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\t$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\t"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\t"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_control_escape_upper) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\cC$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\cC$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u0003"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\cC"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_control_escape_lower) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\cc$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\cc$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u0003"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\cc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_whitespace_unicode_nbsp) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\s$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\s$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " "),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\t"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u000b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u000c"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u00a0"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\ufeff"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u000a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u2029"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u2003"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u0001"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u2013"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_non_whitespace_unicode) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\S$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\S$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " "),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\t"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u000b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u000c"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u00a0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\ufeff"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u000a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u2029"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u2003"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u0001"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u2013"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_digit_not_bengali) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\d+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\d+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "42"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "-%#"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "৪২"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unicode_digit_property) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\p{Nd}+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\p{Nd}+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "42"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "-%#"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "৪২"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_unicode_digit_property_lowercase) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\p{digit}+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\p{digit}+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "42"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "-%#"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "৪২"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_unicode_space_property_lowercase) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\p{space}+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\p{space}+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " \t"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unicode_ASCII_property) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\p{ASCII}+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\p{ASCII}+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc123"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "café"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unicode_Hex_Digit_property) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\p{Hex_Digit}+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\p{Hex_Digit}+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0123456789abcdefABCDEF"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "xyz"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unicode_Alphabetic_property) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\p{Alphabetic}+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\p{Alphabetic}+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ABC"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "123"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unicode_White_Space_property) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\p{White_Space}+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\p{White_Space}+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " \t\n"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_escaped_backslash_before_charclass) {
  const auto regex{sourcemeta::core::to_regex(
      "\\\\[abc]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\\\[abc]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\c"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\d"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "[abc]"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_escaped_backslash_before_digit_class) {
  const auto regex{sourcemeta::core::to_regex(
      "\\\\d", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\\\d"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\d"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_digit_hyphen_in_charclass) {
  const auto regex{sourcemeta::core::to_regex(
      "^[\\d-]+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^[\\d-]+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "123"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "1-2-3"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "---"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ":"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_word_boundary_ascii_only) {
  const auto regex{sourcemeta::core::to_regex(
      "\\bcafé\\b", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\bcafé\\b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "café"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "bon café"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "café123"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_non_greedy_quantifiers) {
  const auto regex{sourcemeta::core::to_regex(
      "^a+?b", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^a+?b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aaab"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_quantifier_exact) {
  const auto regex{sourcemeta::core::to_regex(
      "^a{3}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^a{3}$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aaa"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aa"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aaaa"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_quantifier_range) {
  const auto regex{sourcemeta::core::to_regex(
      "^a{2,4}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^a{2,4}$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aa"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aaa"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aaaa"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aaaaa"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_quantifier_min_only) {
  const auto regex{sourcemeta::core::to_regex(
      "^a{2,}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^a{2,}$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aa"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aaaaaa"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_negated_charclass) {
  const auto regex{sourcemeta::core::to_regex(
      "^[^abc]+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^[^abc]+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "xyz"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "123"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "xaz"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_escaped_metacharacters) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^\.\.\.$)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\.\\.\\.$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "..."),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_hex_escape_hi) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\x48\\x69$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\x48\\x69$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "Hi"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\x48\\x69"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unicode_property_letter_all) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\p{L}+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\p{L}+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ABC"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "café"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "中文"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "123"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unicode_property_letter_uppercase) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\p{Lu}+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\p{Lu}+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ABC"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "Abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unicode_property_general_category) {
  const auto regex{
      sourcemeta::core::to_regex("^\\p{General_Category=Lu}+$",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\p{General_Category=Lu}+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ABC"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unicode_property_general_category_alias) {
  const auto regex{
      sourcemeta::core::to_regex("^\\p{gc=Uppercase_Letter}+$",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\p{gc=Uppercase_Letter}+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ABC"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unicode_property_general_category_negated) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\P{gc=Lu}+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\P{gc=Lu}+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ABC"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unicode_property_cased_letter) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\p{Cased_Letter}+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\p{Cased_Letter}+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aBc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "123"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unicode_property_punctuation_lowercase) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\p{punct}+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\p{punct}+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ".,;"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unicode_property_letter_lowercase) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\p{Ll}+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\p{Ll}+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ABC"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unicode_property_mark) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{M}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{M}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a\u0301"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "é"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unicode_property_number) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\p{N}+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\p{N}+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "123"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "৪২"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unicode_property_punctuation) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\p{P}+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\p{P}+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!.,;"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unicode_property_symbol) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{S}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{S}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "$"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "+"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "€"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_unicode_property_separator) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Z}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Z}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " "),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u00A0"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_unicode_property_other) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{C}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{C}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(1, '\0')),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u0001"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_unicode_property_negated_letter) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\P{L}+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\P{L}+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "123"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!@#"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unicode_property_negated_number) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\P{N}+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\P{N}+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "123"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "৪২"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_quantifier_star_any_string) {
  const auto regex{sourcemeta::core::to_regex(
      ".*", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(".*"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foobar"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_quantifier_plus_non_empty) {
  const auto regex{sourcemeta::core::to_regex(
      ".+", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(".+"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foobar"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_dot_does_not_match_newline) {
  const auto regex{sourcemeta::core::to_regex(
      ".", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("."));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_dot_does_not_match_carriage_return) {
  const auto regex{sourcemeta::core::to_regex(
      ".", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("."));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\r"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unicode_range_4byte_deseret) {
  const auto regex{sourcemeta::core::to_regex(
      "[\\u{10400}-\\u{1044F}]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[\\u{10400}-\\u{1044F}]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\U00010400"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\U0001044F"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_anchor_start_prefix_match) {
  const auto regex{sourcemeta::core::to_regex(
      "^foo", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^foo"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foobar"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "bar"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_anchor_both_full_match) {
  const auto regex{sourcemeta::core::to_regex(
      "^.*$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^.*$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foobar"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_anchor_both_with_group) {
  const auto regex{sourcemeta::core::to_regex(
      "^(.*)$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^(.*)$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foobar"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_anchor_start_slash_path) {
  const auto regex{sourcemeta::core::to_regex(
      "^/.*", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^/.*"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "/foo/bar"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "/"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foo/bar"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_anchor_both_length_range) {
  const auto regex{sourcemeta::core::to_regex(
      "^.{1,256}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^.{1,256}$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foo"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "f"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(256, 'x')),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(257, 'x')),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_anchor_start_at_sign) {
  const auto regex{sourcemeta::core::to_regex(
      "^@", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^@"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "@foo"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foo"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_anchor_end_letter_o) {
  const auto regex{sourcemeta::core::to_regex(
      "o$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("o$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foo"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "bar"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_anchor_both_identifier_pattern) {
  const auto regex{sourcemeta::core::to_regex(
      "^[a-z][a-z0-9-_]{1,63}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^[a-z][a-z0-9-_]{1,63}$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abcd"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_anchor_both_package_name) {
  const auto regex{
      sourcemeta::core::to_regex("^(?:@[0-9a-z-_.]+\\/)?[a-z][0-9a-z-_.]*$",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(
      "^(?:@[0-9a-z-_.]+\\/)?[a-z][0-9a-z-_.]*$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "@namespace/mypackage"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_anchor_both_multiline_string) {
  const auto regex{sourcemeta::core::to_regex(
      "^.+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^.+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foo\nbar\r"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unicode_escape_4digit_arabic_digit_range) {
  const auto regex{sourcemeta::core::to_regex(
      "[\\u0660-\\u0669]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[\\u0660-\\u0669]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u0660"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u0669"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unicode_property_letter_identifier) {
  const auto regex{
      sourcemeta::core::to_regex(R"(^\p{Letter}[\p{Letter}\p{Number}]*$)",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(
      "^\\p{Letter}[\\p{Letter}\\p{Number}]*$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "hello"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "hello123"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "Àlement"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "中文"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\U00010400test"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "123hello"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unicode_property_negative_lookahead_identifier) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^(?!\p{Number})\p{Letter}[\p{Letter}\p{Number}\-_.]*$)",
      sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(
      "^(?!\\p{Number})\\p{Letter}[\\p{Letter}\\p{Number}\\-_.]*$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "element123"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "element٠"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "٠element"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0element"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unicode_dot_single_codepoint) {
  const auto regex{sourcemeta::core::to_regex(
      "^.$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^.$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "À"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "中"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\U00010400"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_unicode_quantifier_three_codepoints) {
  const auto regex{sourcemeta::core::to_regex(
      "^.{3}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^.{3}$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ABC"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ÀÁÂ"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "中文字"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(),
                                      "\U00010400\U00010401\U00010402"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_digit_class_ascii_only) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\d$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\d$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u07C0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_word_class_ascii_only) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\w$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\w$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "é"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_nonbmp_emoji_quantifier_codepoint) {
  const auto regex{sourcemeta::core::to_regex(
      "^\U0001F432*$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\U0001F432*$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\U0001F432"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\U0001F432\U0001F432"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\U0001F409"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "D"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_nonbmp_literal_exact_match) {
  const auto regex{sourcemeta::core::to_regex(
      "^\U0001F432$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\U0001F432$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\U0001F432"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\U0001F409"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\U0001F432\U0001F432"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_xml_ncname_unicode_identifier) {
  const auto regex{sourcemeta::core::to_regex(
      "^(?![:\\p{Nd}])[\\p{L}_][\\p{L}\\p{Nd}\\-._·]*$",
      sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(
      "^(?![:\\p{Nd}])[\\p{L}_][\\p{L}\\p{Nd}\\-._·]*$"));

  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "element"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "_element"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "element123"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "élément"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "element٠"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\U00010400element"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ":element"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0element"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "٠element"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\U000104A0element"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_escaped_backslash_before_bracket) {
  const auto regex{sourcemeta::core::to_regex(
      "\\\\[abc]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\\\[abc]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\c"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\d"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_triple_backslash_before_bracket) {
  const auto regex{sourcemeta::core::to_regex(
      R"(\\\[)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\\\\\["));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\["),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "["),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_dollar_in_middle_never_matches) {
  const auto regex{sourcemeta::core::to_regex(
      "foo$bar", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("foo$bar"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foo$bar"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foobar"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foo"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_dollar_in_character_class) {
  const auto regex{sourcemeta::core::to_regex(
      "[$]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[$]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "$"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_escaped_dollar) {
  const auto regex{sourcemeta::core::to_regex(
      "\\$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "$"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_multiple_dollars) {
  const auto regex{sourcemeta::core::to_regex(
      "$$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("$$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "anything"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_negated_digit_in_char_class) {
  const auto regex{sourcemeta::core::to_regex(
      "[\\D]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[\\D]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "Z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_negated_word_in_char_class) {
  const auto regex{sourcemeta::core::to_regex(
      "[\\W]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[\\W]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "@"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " "),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "_"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_negated_space_in_char_class) {
  const auto regex{sourcemeta::core::to_regex(
      "[\\S]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[\\S]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " "),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\t"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_mixed_escapes_in_char_class) {
  const auto regex{sourcemeta::core::to_regex(
      "[\\d\\D]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[\\d\\D]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " "),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_escaped_bracket_in_char_class) {
  const auto regex{sourcemeta::core::to_regex(
      "[\\]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[\\]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "]"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "["),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_backslash_in_char_class) {
  const auto regex{sourcemeta::core::to_regex(
      "[\\\\]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[\\\\]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_complex_char_class_with_escaped_chars) {
  const auto regex{sourcemeta::core::to_regex(
      R"([a\]b\\c])", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[a\\]b\\\\c]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "]"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "d"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "["),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_incomplete_unicode_property) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Letter", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_FALSE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("\\p{Letter"));
}

TEST(ecma262_incomplete_unicode_escape) {
  const auto regex{sourcemeta::core::to_regex(
      "\\u{DEAD", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_FALSE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("\\u{DEAD"));
}

TEST(ecma262_backslash_at_end) {
  const auto regex{sourcemeta::core::to_regex(
      "foo\\", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_FALSE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("foo\\"));
}

TEST(ecma262_nested_char_class_attempt) {
  const auto regex{sourcemeta::core::to_regex(
      "[[abc]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[abc]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "d"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "["),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "]"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_dollar_before_alternation) {
  const auto regex{sourcemeta::core::to_regex(
      "foo$|bar", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("foo$|bar"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foo"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "bar"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "barxyz"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foox"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_multiple_backslashes_complex) {
  const auto regex{sourcemeta::core::to_regex(
      R"(\\\\\\\\)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\\\\\\\\\\\\\\\"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\\\\\\\"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\\\"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_right_bracket_as_first_char_in_class) {
  const auto regex{sourcemeta::core::to_regex(
      "[]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("[]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "]"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "["),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_right_bracket_negated_class) {
  const auto regex{sourcemeta::core::to_regex(
      "[^]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("[^]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a]"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "x]"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "]]"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "]"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_dollar_before_opening_paren) {
  const auto regex{sourcemeta::core::to_regex(
      "$(abc)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("$(abc)"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "$abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_caret_not_at_start_of_class) {
  const auto regex{sourcemeta::core::to_regex(
      "[a^b]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[a^b]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "^"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_caret_in_middle_of_pattern) {
  const auto regex{sourcemeta::core::to_regex(
      "a^b", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a^b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a^b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_backslash_before_digit_escape) {
  const auto regex{sourcemeta::core::to_regex(
      R"(\\\d)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\\\\\d"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\0"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\9"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_dash_at_end_of_class) {
  const auto regex{sourcemeta::core::to_regex(
      "[abc-]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[abc-]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "-"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "d"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_dash_at_start_of_class) {
  const auto regex{sourcemeta::core::to_regex(
      "[-abc]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[-abc]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "-"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "d"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_double_caret) {
  const auto regex{sourcemeta::core::to_regex(
      "^^abc", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^^abc"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abcdef"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "^abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "xabc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_caret_after_alternation) {
  const auto regex{sourcemeta::core::to_regex(
      "a|^b", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a|^b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "xb"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_caret_after_opening_paren) {
  const auto regex{sourcemeta::core::to_regex(
      "(^abc)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("(^abc)"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "xabc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_dollar_then_caret) {
  const auto regex{sourcemeta::core::to_regex(
      "a$^b", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a$^b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a$^b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_backspace_in_char_class) {
  const auto regex{sourcemeta::core::to_regex(
      "[\\b]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[\\b]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_whitespace_and_non_whitespace_class) {
  const auto regex{sourcemeta::core::to_regex(
      "[\\s\\S]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[\\s\\S]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " "),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_word_boundary_outside_class) {
  const auto regex{sourcemeta::core::to_regex(
      "\\bword\\b", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\bword\\b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "word"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " word "),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "sword"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "words"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unmatched_closing_paren) {
  const auto regex{sourcemeta::core::to_regex(
      "abc)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_FALSE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("abc)"));
}

TEST(ecma262_unmatched_opening_paren) {
  const auto regex{sourcemeta::core::to_regex(
      "(abc", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_FALSE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("(abc"));
}

TEST(ecma262_quantifier_on_assertion) {
  const auto regex{sourcemeta::core::to_regex(
      "^*", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_FALSE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("^*"));
}

TEST(ecma262_escaped_closing_bracket_in_class) {
  const auto regex{sourcemeta::core::to_regex(
      "[a\\]b]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[a\\]b]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "]"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_unicode_hex_too_large) {
  const auto regex{sourcemeta::core::to_regex(
      "\\u{110000}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_FALSE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("\\u{110000}"));
}

TEST(ecma262_multiple_backslashes_before_d) {
  const auto regex{sourcemeta::core::to_regex(
      R"(\\\\d)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\\\\\\\d"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\\\d"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\\\5"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_backslash_before_closing_bracket) {
  const auto regex{sourcemeta::core::to_regex(
      "[abc\\]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_FALSE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("[abc\\]"));
}

TEST(ecma262_empty_alternation_branch) {
  const auto regex{sourcemeta::core::to_regex(
      "a||b", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a||b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_pipe_at_start) {
  const auto regex{sourcemeta::core::to_regex(
      "|abc", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("|abc"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_pipe_at_end) {
  const auto regex{sourcemeta::core::to_regex(
      "abc|", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("abc|"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_dot_matches_any_except_newline) {
  const auto regex{sourcemeta::core::to_regex(
      "a.b", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a.b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "axb"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a5b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a b"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_escaped_dot_in_char_class) {
  const auto regex{sourcemeta::core::to_regex(
      "[.]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[.]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "."),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_non_greedy_star) {
  const auto regex{sourcemeta::core::to_regex(
      "a*?", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a*?"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aaa"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_non_greedy_plus) {
  const auto regex{sourcemeta::core::to_regex(
      "a+?", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a+?"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aaa"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_lowercase_range) {
  const auto regex{sourcemeta::core::to_regex(
      "[a-z]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[a-z]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "m"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_hex_escape) {
  const auto regex{sourcemeta::core::to_regex(
      "\\x41", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\x41"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "B"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_dollar_before_bracket) {
  const auto regex{sourcemeta::core::to_regex(
      "$[abc]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("$[abc]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "$a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "$b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_quantifier_on_group) {
  const auto regex{sourcemeta::core::to_regex(
      "(ab)+", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("(ab)+"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abab"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_nested_groups) {
  const auto regex{sourcemeta::core::to_regex(
      "((abc))", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("((abc))"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_escaped_pipe) {
  const auto regex{sourcemeta::core::to_regex(
      "a\\|b", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a\\|b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a|b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_escaped_paren) {
  const auto regex{sourcemeta::core::to_regex(
      "\\(abc\\)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\(abc\\)"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "(abc)"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_dollar_at_start) {
  const auto regex{sourcemeta::core::to_regex(
      "$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "anything"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_caret_at_end) {
  const auto regex{sourcemeta::core::to_regex(
      "abc^", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("abc^"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc^"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_escaped_quantifiers) {
  const auto regex{sourcemeta::core::to_regex(
      R"(\*\+\?)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\*\\+\\?"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "*+?"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_escaped_curly_brace) {
  const auto regex{sourcemeta::core::to_regex(
      "\\{3\\}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\{3\\}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "{3}"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "333"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_question_quantifier) {
  const auto regex{sourcemeta::core::to_regex(
      "ab?c", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("ab?c"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ac"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abbc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_zero_quantifier) {
  const auto regex{sourcemeta::core::to_regex(
      "a{0}b", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a{0}b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "xyzb"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_spaces_are_literal) {
  const auto regex{sourcemeta::core::to_regex(
      "a b c", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a b c"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a b c"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_tab_is_literal) {
  const auto regex{sourcemeta::core::to_regex(
      "a\tb", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a\tb"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a\tb"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_backslash_before_closing_paren) {
  const auto regex{sourcemeta::core::to_regex(
      "(abc\\)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_FALSE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("(abc\\)"));
}

TEST(ecma262_caret_dollar_together) {
  const auto regex{sourcemeta::core::to_regex(
      "^$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_multiple_carets_at_start) {
  const auto regex{sourcemeta::core::to_regex(
      "^^^abc", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^^^abc"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abcdef"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "^^abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "xabc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_multiple_dollars_at_end) {
  const auto regex{sourcemeta::core::to_regex(
      "abc$$$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("abc$$$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc$"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_set_subtraction) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-z]--a]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-z]--a]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

// A control escape naming a printable character that is not a letter stands
// for the same member whether a set operation forces the class to be rewritten
// or the class is handed over as it was written, and ECMA-262 names none of
// the three, so the grammar turns all of them away
TEST(ecma262_control_escape_naming_a_non_letter_under_a_set_operation) {
  const auto regex{sourcemeta::core::to_regex(
      "[\\c_--a]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("[\\c_--a]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\x1F"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "_"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_control_escape_naming_a_non_letter_on_its_own) {
  const auto regex{sourcemeta::core::to_regex(
      "[\\c_]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("[\\c_]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\x1F"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "_"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_control_escape_naming_a_non_letter_in_a_bracketed_operand) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\c_]--a]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("[[\\c_]--a]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\x1F"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "_"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

// A control escape at the end of an operand has nothing left to name, as the
// character it would have taken is the bracket that closes the class, so it is
// read as the letter it is written with and the set subtracted holds that
// letter
TEST(ecma262_control_escape_with_nothing_to_name_under_a_set_operation) {
  const auto regex{sourcemeta::core::to_regex(
      "[a--\\c]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("[a--\\c]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "-"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

// The same escape inside a bracketed operand is not syntax the v flag names, so
// the operand is turned away and the class is left with no set to work out
TEST(ecma262_control_escape_with_nothing_to_name_in_a_bracketed_operand) {
  EXPECT_FALSE(sourcemeta::core::to_regex(
                   "[a--[\\c]]", sourcemeta::core::RegexDialect::Permissive)
                   .has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("[a--[\\c]]"));
}

TEST(ecma262_v_flag_subtraction_from_a_union) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a][b]--c]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("[[a][b]--c]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "["),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtraction_from_a_union_with_a_dangling_dash) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-][b]--c]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_FALSE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("[[a-][b]--c]"));
}

TEST(ecma262_v_flag_set_intersection) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\d]&&[0-5]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\d]&&[0-5]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "9"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_vowels) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-z]--[aeiou]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-z]--[aeiou]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "e"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "i"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "o"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "u"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_range) {
  const auto regex{sourcemeta::core::to_regex(
      "[[0-9]--[3-7]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[0-9]--[3-7]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "1"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "2"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "8"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "9"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "3"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "7"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_from_digit) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\d]--[0]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\d]--[0]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "1"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "9"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_from_word) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\w]--[0-9]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\w]--[0-9]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "Z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "_"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "9"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_intersect_word_lowercase) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\w]&&[a-z]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\w]&&[a-z]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "_"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_intersect_even_digits) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\d]&&[02468]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\d]&&[02468]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "2"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "8"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "1"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "9"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_uppercase) {
  const auto regex{sourcemeta::core::to_regex(
      "[[A-Za-z]--[A-Z]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[A-Za-z]--[A-Z]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "Z"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_same_char) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a]--[a]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a]--[a]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_intersect_same_range) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-z]&&[a-z]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-z]&&[a-z]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "m"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_intersect_disjoint) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-c]&&[x-z]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-c]&&[x-z]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "x"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "m"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_hex_letters) {
  const auto regex{sourcemeta::core::to_regex(
      "[[0-9a-f]--[a-f]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[0-9a-f]--[a-f]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "9"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "f"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_intersect_partial_overlap) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-m]&&[h-z]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-m]&&[h-z]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "h"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "j"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "m"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "g"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "n"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_start_of_range) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-e]--[a]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-e]--[a]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "e"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_end_of_range) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-e]--[e]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-e]--[e]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "d"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "e"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_middle_of_range) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-e]--[c]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-e]--[c]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "d"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "e"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_intersect_single_char) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-z]&&[m]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-z]&&[m]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "m"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtraction_in_pattern) {
  const auto regex{sourcemeta::core::to_regex(
      "^[[a-z]--[aeiou]]+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^[[a-z]--[aeiou]]+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "bcdfg"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "xyz"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "hello"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aaa"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_intersection_in_pattern) {
  const auto regex{sourcemeta::core::to_regex(
      "^[\\d&&[0-5]]+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^[\\d&&[0-5]]+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "012345"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "6789"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "123456"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_digit_from_word) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\w]--[\\d]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\w]--[\\d]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "Z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "_"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_intersect_digit_word) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\d]&&[\\w]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\d]&&[\\w]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "9"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "_"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_specific_punct) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\!-\\/]--[#$%]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\!-\\/]--[#$%]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\""),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "&"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "/"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "#"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "$"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "%"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_empty) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-c]--[x-z]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-c]--[x-z]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "x"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_intersect_printable_alpha) {
  const auto regex{sourcemeta::core::to_regex(
      "[[ -~]&&[A-Z]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[ -~]&&[A-Z]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "M"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "Z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " "),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_multiple_ranges) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-z]--[a-cx-z]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-z]--[a-cx-z]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "d"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "m"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "w"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "x"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "y"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_space) {
  const auto regex{sourcemeta::core::to_regex(
      "[[ -\\/]--[ ]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[ -\\/]--[ ]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "/"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " "),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_intersect_to_single) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-c]&&[c-e]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-c]&&[c-e]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "d"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "e"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtraction_with_quantifier) {
  const auto regex{sourcemeta::core::to_regex(
      "^[[0-9]--[0]]{3}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^[[0-9]--[0]]{3}$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "123"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "999"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "012"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "100"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "12"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_caret) {
  const auto regex{sourcemeta::core::to_regex(
      "[[!-@]--[\\^]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[!-@]--[\\^]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "@"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "^"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_intersect_alphanum_upper) {
  const auto regex{sourcemeta::core::to_regex(
      "[[0-9A-Za-z]&&[A-Z0-9]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[0-9A-Za-z]&&[A-Z0-9]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "Z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_entire_range) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-c]--[a-z]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-c]--[a-z]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "d"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_multiple_set_ops_pattern) {
  const auto regex{
      sourcemeta::core::to_regex("^[[a-z]--[aeiou]][[0-9]--[0]]$",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(
      sourcemeta::core::is_regex_ecma("^[[a-z]--[aeiou]][[0-9]--[0]]$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b1"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z9"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a1"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "e5"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_intersect_digit_ranges) {
  const auto regex{sourcemeta::core::to_regex(
      "[[0-5]&&[3-9]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[0-5]&&[3-9]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "3"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "4"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "2"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "6"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "9"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_preserving_hyphen) {
  const auto regex{sourcemeta::core::to_regex(
      "[[0-9\\-]--[5-9]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[0-9\\-]--[5-9]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "4"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "-"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "9"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_intersect_word_underscore) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\w]&&[_]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\w]&&[_]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "_"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_from_union) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-zA-Z0-9]--[A-Z]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-zA-Z0-9]--[A-Z]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "Z"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_large_subtraction) {
  const auto regex{
      sourcemeta::core::to_regex("[[\\x20-\\x7e]--[a-zA-Z0-9]]",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\x20-\\x7e]--[a-zA-Z0-9]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " "),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "@"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "~"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "Z"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_hex_range_subtract_literal) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\x61-\\x7a]--[aeiou]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\x61-\\x7a]--[aeiou]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "e"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_single_from_single) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a]--[b]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a]--[b]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_intersect_single_chars_same) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a]&&[a]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a]&&[a]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_intersect_single_chars_different) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a]&&[b]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a]&&[b]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_hex_intersect_hex) {
  const auto regex{
      sourcemeta::core::to_regex(R"([[\x30-\x39]&&[\x33-\x37]])",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(
      sourcemeta::core::is_regex_ecma("[[\\x30-\\x39]&&[\\x33-\\x37]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "3"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "7"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "2"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "8"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "9"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_all_digits_from_word) {
  const auto regex{sourcemeta::core::to_regex(
      "[[[\\w]--[\\d]]--[_]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[[\\w]--[\\d]]--[_]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "Z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "_"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_intersect_with_escaped_backslash) {
  const auto regex{sourcemeta::core::to_regex(
      R"([[\\a-z]&&[\\]])", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\\\a-z]&&[\\\\]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_control_chars) {
  const auto regex{
      sourcemeta::core::to_regex(R"([[\x00-\x1f]--[\x00-\x08]])",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(
      sourcemeta::core::is_regex_ecma("[[\\x00-\\x1f]--[\\x00-\\x08]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\t"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\x00"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\x08"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_intersect_with_tab_newline) {
  const auto regex{sourcemeta::core::to_regex(
      R"([[\t\n\r ]&&[\t\n]])", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\t\\n\\r ]&&[\\t\\n]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\t"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\r"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " "),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_leaves_single) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-c]--[ab]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-c]--[ab]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_intersect_overlapping_three_char) {
  const auto regex{sourcemeta::core::to_regex(
      "[[abc]&&[bcd]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[abc]&&[bcd]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "d"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_mixed_hex_and_literal_in_subtract) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\x41-\\x5a]--[AEIOU]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\x41-\\x5a]--[AEIOU]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "B"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "Z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "E"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_boundary_chars) {
  const auto regex{sourcemeta::core::to_regex(
      "[[!-~]--[!~]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[!-~]--[!~]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\""),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "}"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "~"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_intersect_complement_like) {
  const auto regex{
      sourcemeta::core::to_regex(R"([[\x00-\x60\x7b-\x7f]&&[\x00-\x7f]])",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(
      "[[\\x00-\\x60\\x7b-\\x7f]&&[\\x00-\\x7f]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_from_shorthand_with_hex) {
  const auto regex{sourcemeta::core::to_regex(
      R"([[\d]--[\x30-\x34]])", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\d]--[\\x30-\\x34]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "9"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "4"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_complex_alphanumeric_filter) {
  const auto regex{sourcemeta::core::to_regex(
      "[[0-9A-Fa-f]--[g-zG-Z]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[0-9A-Fa-f]--[g-zG-Z]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "9"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "f"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "F"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "g"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "G"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_intersect_ranges_at_boundary) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-f]&&[f-k]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-f]&&[f-k]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "f"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "e"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "g"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "k"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_all_but_one_from_range) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-e]--[abde]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-e]--[abde]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "d"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "e"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_multiple_hex_escapes_in_subtraction) {
  const auto regex{sourcemeta::core::to_regex(
      R"([[\x20-\x7e]--[\x30-\x39]--[\x41-\x5a]--[\x61-\x7a]])",
      sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(
      "[[\\x20-\\x7e]--[\\x30-\\x39]--[\\x41-\\x5a]--[\\x61-\\x7a]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " "),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "@"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_mixed_subtract_then_intersect) {
  const auto regex{sourcemeta::core::to_regex(
      "[[[a-z]--[aeiou]]&&[a-m]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[[a-z]--[aeiou]]&&[a-m]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "m"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "n"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_mixed_intersect_then_subtract) {
  const auto regex{sourcemeta::core::to_regex(
      "[[[a-z]&&[a-m]]--[aeiou]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[[a-z]&&[a-m]]--[aeiou]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "m"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "e"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "n"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_nested_class_in_operand) {
  const auto regex{sourcemeta::core::to_regex(
      "[[[a-z][0-9]]--[aeiou]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[[a-z][0-9]]--[aeiou]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "e"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_deeply_nested_brackets) {
  const auto regex{sourcemeta::core::to_regex(
      "[[[[a-z]]]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[[[a-z]]]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_nested_from_nested) {
  const auto regex{sourcemeta::core::to_regex(
      "[[[a-z]]--[[x-z]]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[[a-z]]--[[x-z]]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "w"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "x"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_shorthand_nested_subtract) {
  const auto regex{sourcemeta::core::to_regex(
      "[[[\\d]]--[0]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[[\\d]]--[0]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "1"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "9"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_triple_chained_intersection) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-z]&&[a-m]&&[f-z]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-z]&&[a-m]&&[f-z]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "f"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "m"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "e"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "n"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_empty_result_in_chain) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a]--[a]--[b]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a]--[a]--[b]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_intersect_empty_result_in_chain) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-c]&&[x-z]&&[a-z]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-c]&&[x-z]&&[a-z]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "x"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_operator_inside_nested_not_toplevel) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a\\-\\-b]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a\\-\\-b]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "-"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_v_flag_alternation_after_set_op) {
  const auto regex{
      sourcemeta::core::to_regex("^([[a-z]--[aeiou]]|[0-9])$",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^([[a-z]--[aeiou]]|[0-9])$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_set_op_with_dot_star) {
  const auto regex{sourcemeta::core::to_regex(
      "^.*[[a-z]--[aeiou]]$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^.*[[a-z]--[aeiou]]$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "xxxb"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "123z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "xxxa"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "123e"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_shorthand_only_intersection) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\d]&&[\\w]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\d]&&[\\w]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "9"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "_"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_double_nested_with_subtract) {
  const auto regex{sourcemeta::core::to_regex(
      "[[[a-z]]--[[aeiou]]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[[a-z]]--[[aeiou]]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "e"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_union_in_nested) {
  const auto regex{sourcemeta::core::to_regex(
      "[[[a-c][x-z]]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[[a-c][x-z]]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "x"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "d"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "w"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_from_union_nested) {
  const auto regex{sourcemeta::core::to_regex(
      "[[[a-z][0-9]]--[aeiou0]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[[a-z][0-9]]--[aeiou0]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "1"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "9"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "e"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_four_way_intersection) {
  const auto regex{
      sourcemeta::core::to_regex("[[a-z]&&[a-m]&&[f-z]&&[g-l]]",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-z]&&[a-m]&&[f-z]&&[g-l]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "g"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "l"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "f"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "m"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_alternating_ops) {
  const auto regex{
      sourcemeta::core::to_regex("[[[[a-z]--[aeiou]]&&[a-m]]--[klm]]",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(
      sourcemeta::core::is_regex_ecma("[[[[a-z]--[aeiou]]&&[a-m]]--[klm]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "j"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "k"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "n"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_repeated_char_class) {
  const auto regex{sourcemeta::core::to_regex(
      "^[[a-c]][[d-f]]$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^[[a-c]][[d-f]]$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ad"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "cf"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aa"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "dd"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_whitespace_subtract_space) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\s]--[ ]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\s]--[ ]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\t"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " "),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_negated_digit_intersect) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\D]&&[a-z]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\D]&&[a-z]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "9"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_negated_word_intersect) {
  const auto regex{sourcemeta::core::to_regex(
      R"([[\W]&&[\!-\/]])", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\W]&&[\\!-\\/]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "/"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_negated_space_intersect) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\S]&&[a-z]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\S]&&[a-z]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " "),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\t"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_caret_negation_with_subtract) {
  const auto regex{sourcemeta::core::to_regex(
      "[[^a-z]--[0-9]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[^a-z]--[0-9]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_single_char_range) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-a]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-a]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_literal_hyphen_at_end) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-z\\-]--[aeiou]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-z\\-]--[aeiou]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "-"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "e"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_literal_hyphen_at_start) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\-a-z]--[aeiou]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\-a-z]--[aeiou]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "-"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_with_caret_in_operand) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-z]--[^aeiou]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-z]--[^aeiou]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "e"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_intersect_with_caret_in_operand) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-z]&&[^x-z]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-z]&&[^x-z]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "w"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "x"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_unicode_escape_4digit_subtract) {
  const auto regex{
      sourcemeta::core::to_regex("[[\\u0041-\\u005A]--[ABC]]",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\u0041-\\u005A]--[ABC]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "D"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "Z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "B"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "C"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_unicode_escape_brace_subtract) {
  const auto regex{
      sourcemeta::core::to_regex("[[\\u{0041}-\\u{005A}]--[ABC]]",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(
      sourcemeta::core::is_regex_ecma("[[\\u{0041}-\\u{005A}]--[ABC]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "D"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "Z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "B"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "C"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_backspace_in_class) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\b]--[\\x08]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\b]--[\\x08]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_control_escape_intersect) {
  const auto regex{
      sourcemeta::core::to_regex(R"([[\cA-\cZ]&&[\x01-\x03]])",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\cA-\\cZ]&&[\\x01-\\x03]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\x01"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\x03"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\x04"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_empty_first_operand) {
  const auto regex{sourcemeta::core::to_regex(
      "[--[a-z]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_FALSE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("[--[a-z]]"));
}

TEST(ecma262_v_flag_empty_second_operand) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-z]--]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_FALSE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("[[a-z]--]"));
}

TEST(ecma262_v_flag_double_operator_subtraction) {
  const auto regex{sourcemeta::core::to_regex(
      "[a-z----abc]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_FALSE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[a-z----abc]"));
}

TEST(ecma262_v_flag_subtract_abc_from_az) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-z]--[abc]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-z]--[abc]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "d"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_rightbracket_first_in_nested) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\]-a]--[a]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\]-a]--[a]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "]"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_from_single_shorthand) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\d]--[5]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\d]--[5]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "9"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_intersect_two_shorthands) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\d]&&[\\w]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\d]&&[\\w]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "9"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "_"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_shorthand_from_shorthand) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\w]--[\\d]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\w]--[\\d]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "Z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "_"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "9"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_triple_nested_subtract) {
  const auto regex{sourcemeta::core::to_regex(
      "[[[a-z]]--[[aeiou]]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[[a-z]]--[[aeiou]]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "e"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_empty_nested) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-z]--[]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-z]--[]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_word_minus_alphanumeric) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\w]--[a-zA-Z0-9]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\w]--[a-zA-Z0-9]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "_"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_multiple_escape_sequences_subtract) {
  const auto regex{sourcemeta::core::to_regex(
      R"([[[\t\n\r]]--[\t]])", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[[\\t\\n\\r]]--[\\t]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\r"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\t"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_mixed_unicode_escape_types) {
  const auto regex{
      sourcemeta::core::to_regex("[[\\u0041-\\u{005A}]--[ABC]]",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\u0041-\\u{005A}]--[ABC]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "D"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "Z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "B"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_control_char_range_intersect) {
  const auto regex{
      sourcemeta::core::to_regex(R"([[\x00-\x1F]&&[\x00-\x0F]])",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(
      sourcemeta::core::is_regex_ecma("[[\\x00-\\x1F]&&[\\x00-\\x0F]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string("\x00", 1)),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\x0F"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\x10"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\x1F"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_del_char_subtract) {
  const auto regex{sourcemeta::core::to_regex(
      R"([[\x7E-\x7F]--[\x7E]])", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\x7E-\\x7F]--[\\x7E]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\x7F"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "~"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_form_feed_and_vertical_tab) {
  const auto regex{sourcemeta::core::to_regex(
      R"([[\f\v]--[\f]])", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\f\\v]--[\\f]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\v"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\f"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_null_char_in_operation) {
  const auto regex{sourcemeta::core::to_regex(
      R"([[\x00-\x02]--[\x00]])", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\x00-\\x02]--[\\x00]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\x01"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\x02"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string("\x00", 1)),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_printable_minus_alphanumeric) {
  const auto regex{
      sourcemeta::core::to_regex("[[\\x20-\\x7E]--[a-zA-Z0-9]]",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\x20-\\x7E]--[a-zA-Z0-9]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " "),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "@"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_five_way_chained_intersection) {
  const auto regex{
      sourcemeta::core::to_regex("[[a-z]&&[a-w]&&[a-t]&&[a-q]&&[a-n]]",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(
      sourcemeta::core::is_regex_ecma("[[a-z]&&[a-w]&&[a-t]&&[a-q]&&[a-n]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "n"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "o"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_lowercase_control_escape) {
  const auto regex{
      sourcemeta::core::to_regex(R"([[\ca-\cz]&&[\x01-\x03]])",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\ca-\\cz]&&[\\x01-\\x03]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\x01"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\x03"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\x04"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_all_word_chars) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\w]--[\\w]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\w]--[\\w]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "_"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_intersect_with_itself) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\d]&&[\\d]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\d]&&[\\d]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "9"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_double_backslash_in_operation) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\\\]--[a]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\\\]--[a]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_from_full_ascii_printable) {
  const auto regex{
      sourcemeta::core::to_regex("[[[[[[\\x20-\\x7E]--[\\x20-\\x2F]]--[\\x3A-"
                                 "\\x40]]--[\\x5B-\\x60]]--[\\x7"
                                 "B-\\x7E]]]",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(
      "[[[[[[\\x20-\\x7E]--[\\x20-\\x2F]]--[\\x3A-"
      "\\x40]]--[\\x5B-\\x60]]--[\\x7"
      "B-\\x7E]]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "Z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " "),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "@"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_all_hex_digits_only) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\d]&&[a-fA-F0-9]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\d]&&[a-fA-F0-9]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "9"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "F"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_hex_letter_only) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-fA-F0-9]--[\\d]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-fA-F0-9]--[\\d]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "f"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "F"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "9"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "g"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_escaped_special_regex_chars) {
  const auto regex{sourcemeta::core::to_regex(
      "[[.+*?]--[.]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[.+*?]--[.]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "+"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "*"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "?"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "."),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_escaped_open_bracket) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\[]--[x]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\[]--[x]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "["),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "x"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "]"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_only_special_punctuation) {
  const auto regex{sourcemeta::core::to_regex(
      R"([[\!-\/]&&[\(-+]])", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\!-\\/]&&[\\(-+]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "("),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ")"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "*"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "+"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "/"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_range_with_same_start_end) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-a]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-a]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_at_sign_and_backtick) {
  const auto regex{sourcemeta::core::to_regex(
      "[[@`]--[@]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[@`]--[@]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "`"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "@"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_escaped_hyphen_subtract) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a\\-z]--[a]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a\\-z]--[a]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "-"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_hex_to_literal_range) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\x41-Z]--[ABC]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\x41-Z]--[ABC]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "D"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "Z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "C"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_literal_to_hex_range) {
  const auto regex{sourcemeta::core::to_regex(
      "[[A-\\x5A]--[ABC]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[A-\\x5A]--[ABC]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "D"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "Z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "C"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_multiple_char_classes_in_pattern) {
  const auto regex{
      sourcemeta::core::to_regex("[[a-z]--[aeiou]][[A-Z]--[AEIOU]]",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(
      sourcemeta::core::is_regex_ecma("[[a-z]--[aeiou]][[A-Z]--[AEIOU]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "bB"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "cD"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aA"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "bE"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_in_group) {
  const auto regex{sourcemeta::core::to_regex(
      "(x[[a-z]--[aeiou]]y)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("(x[[a-z]--[aeiou]]y)"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "xby"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "xcy"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "xay"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "xey"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_with_quantifier_range) {
  const auto regex{sourcemeta::core::to_regex(
      "^[[a-z]--[aeiou]]{2,4}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^[[a-z]--[aeiou]]{2,4}$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "bc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "bcdf"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "bcdfg"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_anchored_both_ends) {
  const auto regex{sourcemeta::core::to_regex(
      "^[[a-z]--[aeiou]]$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^[[a-z]--[aeiou]]$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "bb"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_alternation_both_branches) {
  const auto regex{
      sourcemeta::core::to_regex("[[a-m]--[aeiou]]|[[n-z]--[aeiou]]",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(
      sourcemeta::core::is_regex_ecma("[[a-m]--[aeiou]]|[[n-z]--[aeiou]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "p"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "o"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_ten_way_chained_subtraction) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-z]--[a]--[b]--[c]--[d]--[e]--[f]--[g]--[h]--[i]--[j]]",
      sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(
      "[[a-z]--[a]--[b]--[c]--[d]--[e]--[f]--[g]--[h]--[i]--[j]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "k"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "j"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_single_char_minus_single_char_same) {
  const auto regex{sourcemeta::core::to_regex(
      "[[x]--[x]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[x]--[x]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "x"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "y"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_single_char_minus_single_char_different) {
  const auto regex{sourcemeta::core::to_regex(
      "[[x]--[y]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[x]--[y]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "x"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "y"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_caret_not_at_start_in_nested) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a^b]--[a]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a^b]--[a]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "^"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_dollar_in_class) {
  const auto regex{sourcemeta::core::to_regex(
      "[[$a]--[a]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[$a]--[a]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "$"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_pipe_in_class) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\|a]--[a]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\|a]--[a]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "|"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_lookahead_with_operation) {
  const auto regex{sourcemeta::core::to_regex(
      "(?=[[a-z]--[aeiou]]).", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("(?=[[a-z]--[aeiou]])."));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "e"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_lookbehind_with_operation) {
  const auto regex{sourcemeta::core::to_regex(
      "(?<=[[a-z]--[aeiou]])x", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("(?<=[[a-z]--[aeiou]])x"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "bx"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ax"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ex"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_full_ascii_intersect_to_alpha) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\x00-\\x7F]&&[a-zA-Z]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\x00-\\x7F]&&[a-zA-Z]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "Z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_to_result_one_char) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-c]--[ab]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-c]--[ab]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "d"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_intersect_to_result_one_char) {
  const auto regex{sourcemeta::core::to_regex(
      "[[abc]&&[cde]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[abc]&&[cde]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "d"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_space_in_operation) {
  const auto regex{sourcemeta::core::to_regex(
      "[[ a]--[a]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[ a]--[a]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " "),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_bell_char_subtract) {
  const auto regex{sourcemeta::core::to_regex(
      R"([[\x07-\x09]--[\x08]])", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\x07-\\x09]--[\\x08]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\x07"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\t"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_escape_sequence_vs_hex) {
  const auto regex{sourcemeta::core::to_regex(
      "[\\t--[\\x09]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[\\t--[\\x09]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\t"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "t"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_carriage_return_line_feed) {
  const auto regex{sourcemeta::core::to_regex(
      R"([[\r\n]--[\n]])", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\r\\n]--[\\n]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\r"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_repeated_same_subtraction) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-z]--[aeiou]--[aeiou]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[a-z]--[aeiou]--[aeiou]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_quadruple_nested) {
  const auto regex{sourcemeta::core::to_regex(
      "[[[[a-z]]]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[[[a-z]]]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_subtract_superset) {
  const auto regex{sourcemeta::core::to_regex(
      "[[abc]--[a-z]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[abc]--[a-z]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_intersect_disjoint_sets) {
  const auto regex{sourcemeta::core::to_regex(
      "[[abc]&&[xyz]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[abc]&&[xyz]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "x"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_negative_lookahead_with_operation) {
  const auto regex{sourcemeta::core::to_regex(
      "a(?![[a-z]--[aeiou]])", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a(?![[a-z]--[aeiou]])"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ae"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a1"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "az"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_negative_lookbehind_with_operation) {
  const auto regex{sourcemeta::core::to_regex(
      "(?<![[a-z]--[aeiou]])x", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("(?<![[a-z]--[aeiou]])x"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ax"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "1x"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "bx"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "zx"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_non_capturing_group) {
  const auto regex{sourcemeta::core::to_regex(
      "(?:[[a-z]--[aeiou]])+", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("(?:[[a-z]--[aeiou]])+"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "bcdf"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aeiou"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_nested_groups_with_operation) {
  const auto regex{sourcemeta::core::to_regex(
      "(([[a-z]--[aeiou]]))", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("(([[a-z]--[aeiou]]))"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_unknown_escape_sequence) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\q]--[x]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_FALSE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("[[\\q]--[x]]"));
}

TEST(ecma262_v_flag_tilde_and_special_chars) {
  const auto regex{sourcemeta::core::to_regex(
      "[[~!@#]--[~]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[~!@#]--[~]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "@"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "#"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "~"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_equals_and_less_greater) {
  const auto regex{sourcemeta::core::to_regex(
      "[[<=>]--[=]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[<=>]--[=]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "<"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ">"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "="),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_curly_braces_in_class) {
  const auto regex{sourcemeta::core::to_regex(
      R"([[\{\}]--[\{]])", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\{\\}]--[\\{]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "}"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "{"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_parentheses_in_class) {
  const auto regex{sourcemeta::core::to_regex(
      R"([[\(\)]--[\(]])", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\(\\)]--[\\(]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ")"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "("),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_complex_subtract_intersect_subtract) {
  const auto regex{
      sourcemeta::core::to_regex("[[[[a-z]--[aeiou]]&&[b-y]]--[xyz]]",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(
      sourcemeta::core::is_regex_ecma("[[[[a-z]--[aeiou]]&&[b-y]]--[xyz]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "w"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "x"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_ampersand_in_class) {
  const auto regex{sourcemeta::core::to_regex(
      "[[&a]--[a]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[&a]--[a]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "&"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_percent_and_hash) {
  const auto regex{sourcemeta::core::to_regex(
      "[[%#]--[%]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[%#]--[%]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "#"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "%"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_colon_semicolon_comma) {
  const auto regex{sourcemeta::core::to_regex(
      "[[:;,]--[;]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[:;,]--[;]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ":"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ","),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ";"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_question_exclamation) {
  const auto regex{sourcemeta::core::to_regex(
      "[[?!]--[?]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[?!]--[?]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "?"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_underscore_intersect) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\w]&&[^a-zA-Z0-9]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\w]&&[^a-zA-Z0-9]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "_"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_digits_odd_only) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\d]--[02468]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\d]--[02468]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "1"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "3"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "9"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "8"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_digits_even_only) {
  const auto regex{sourcemeta::core::to_regex(
      "[[\\d]&&[02468]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\d]&&[02468]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "4"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "8"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "1"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "9"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_single_quote_double_quote) {
  const auto regex{sourcemeta::core::to_regex(
      "[['\"']--[']]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[['\"']--[']]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\""),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "'"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_forward_slash_backslash) {
  const auto regex{sourcemeta::core::to_regex(
      R"([[\\]--[\/]])", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[\\\\]--[\\/]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "/"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_invalid_unbalanced_parens) {
  const auto regex{sourcemeta::core::to_regex(
      "([[a-z]--[aeiou]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_FALSE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("([[a-z]--[aeiou]]"));
}

TEST(ecma262_v_flag_invalid_bad_quantifier) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-z]--[aeiou]]{5,2}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_FALSE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("[[a-z]--[aeiou]]{5,2}"));
}

TEST(ecma262_v_flag_shorthand_intersection_valid) {
  const auto regex{sourcemeta::core::to_regex(
      "[\\d&&[0-5]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[\\d&&[0-5]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "3"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "7"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_shorthand_subtraction_valid) {
  const auto regex{sourcemeta::core::to_regex(
      "[\\w--[0-9]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[\\w--[0-9]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_shorthand_intersection_with_range_valid) {
  const auto regex{sourcemeta::core::to_regex(
      "[\\w&&[a-z]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[\\w&&[a-z]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "B"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_shorthand_subtract_single_valid) {
  const auto regex{sourcemeta::core::to_regex(
      "[\\d--[0]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[\\d--[0]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_shorthand_to_shorthand_subtract_valid) {
  const auto regex{sourcemeta::core::to_regex(
      "[\\w--\\d]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[\\w--\\d]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_shorthand_to_shorthand_intersect_valid) {
  const auto regex{sourcemeta::core::to_regex(
      "[\\d&&\\w]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[\\d&&\\w]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_chained_shorthand_ops_valid) {
  const auto regex{sourcemeta::core::to_regex(
      "[\\w--\\d--[_]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[\\w--\\d--[_]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "_"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_v_flag_invalid_range_without_nesting) {
  const auto regex{sourcemeta::core::to_regex(
      "[\\x61-\\x7a--[aeiou]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_FALSE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("[\\x61-\\x7a--[aeiou]]"));
}

TEST(ecma262_v_flag_invalid_mixed_ops_without_nesting) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-z]--[aeiou]&&[a-m]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_FALSE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("[[a-z]--[aeiou]&&[a-m]]"));
}

TEST(ecma262_v_flag_invalid_unescaped_hyphen_in_class) {
  const auto regex{sourcemeta::core::to_regex(
      "[[a-z-]--[x]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_FALSE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("[[a-z-]--[x]]"));
}

TEST(ecma262_v_flag_invalid_unescaped_pipe) {
  const auto regex{sourcemeta::core::to_regex(
      "[[|a]--[a]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_FALSE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("[[|a]--[a]]"));
}

TEST(ecma262_lookahead_with_negated_class) {
  const auto regex{
      sourcemeta::core::to_regex(R"(^(?=[^!*,;{}[\]~\n]+$)(?=(.*\w)).+$)",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(
      R"(^(?=[^!*,;{}[\]~\n]+$)(?=(.*\w)).+$)"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "hello"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "test123"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!invalid"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "no,comma"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_literal_open_bracket_in_class) {
  const auto regex{sourcemeta::core::to_regex(
      "[[(]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[[(]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "["),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "("),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_literal_close_bracket_in_class) {
  const auto regex{sourcemeta::core::to_regex(
      R"([)\]])", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(R"([)\]])"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ")"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "]"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_bracket_classes_in_complex_pattern) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^[[(]\d+,\d+[)\]]$)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(R"(^[[(]\d+,\d+[)\]]$)"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "[1,2]"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "(1,2)"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "[1,2)"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "(1,2]"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "1,2"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_datetime_range_pattern) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^((\d{4}-\d{2}-\d{2})|([[(](((\d{4}-\d{2}-\d{2}([Tt]\d{2}:\d{2}:\d{2}(.\d{1,6})?[Zz])?),(\d{4}-\d{2}-\d{2}([Tt]\d{2}:\d{2}:\d{2}(.\d{1,6})?[Zz])?)?)|(,(\d{4}-\d{2}-\d{2}([Tt]\d{2}:\d{2}:\d{2}(.\d{1,6})?[Zz])?)))[)\]]))$)",
      sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(
      R"(^((\d{4}-\d{2}-\d{2})|([[(](((\d{4}-\d{2}-\d{2}([Tt]\d{2}:\d{2}:\d{2}(.\d{1,6})?[Zz])?),(\d{4}-\d{2}-\d{2}([Tt]\d{2}:\d{2}:\d{2}(.\d{1,6})?[Zz])?)?)|(,(\d{4}-\d{2}-\d{2}([Tt]\d{2}:\d{2}:\d{2}(.\d{1,6})?[Zz])?)))[)\]]))$)"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "[2023-04-28T00:00:00Z,]"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "[2023-04-28,2023-04-30]"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(
      sourcemeta::core::matches(
          regex.value(), "[2023-04-28T10:10:10.10Z,2023-04-28T10:10:10.10Z]"),
      sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(
      sourcemeta::core::matches(regex.value(), "[,2023-04-28T10:10:10.10Z]"),
      sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(
      sourcemeta::core::matches(
          regex.value(), "(2023-04-28T10:10:10.10Z,2023-04-28T20:20:10.10Z)"),
      sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(),
                                      "(2023-04-28T10:10:10.10Z,2023-04-28)"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(),
                                      "[2023-04-28,2023-04-28T20:20:10.10Z)"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(
      sourcemeta::core::matches(
          regex.value(), "(2023-04-28T10:10:10.10Z,2023-04-28T20:20:10.10Z]"),
      sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "hello"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "2023"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_empty_class) {
  const auto regex{sourcemeta::core::to_regex(
      "[]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_empty_class_negated) {
  const auto regex{sourcemeta::core::to_regex(
      "[^]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[^]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "1"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_empty_class_negated_anchored) {
  const auto regex{sourcemeta::core::to_regex(
      "^[^]$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^[^]$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_empty_class_negated_quantified) {
  const auto regex{sourcemeta::core::to_regex(
      "[^]+", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[^]+"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_bounded_quantifier_counts_codepoints) {
  const auto regex{sourcemeta::core::to_regex(
      "^.{3,3}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(),
                                      "\xE4\xB8\xAD\xE6\x96\x87\xE5\xAD\x97"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_bounded_quantifier_out_of_order_is_invalid) {
  EXPECT_FALSE(sourcemeta::core::to_regex(
                   "^.{5,2}$", sourcemeta::core::RegexDialect::Permissive)
                   .has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("^.{5,2}$"));
}

TEST(ecma262_bounded_quantifier_with_comma) {
  const auto regex{sourcemeta::core::to_regex(
      "^a{2,3}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aa"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aaa"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aaaa"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_bounded_quantifier_open_ended) {
  const auto regex{sourcemeta::core::to_regex(
      "^a{2,}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aa"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aaaa"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_named_backreference) {
  const auto regex{
      sourcemeta::core::to_regex(R"(^(?<letter>a)\k<letter>$)",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aa"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_named_backreference_with_empty_name) {
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma(R"((?<letter>a)\k<>)"));
}

TEST(ecma262_named_backreference_unterminated) {
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma(R"((?<letter>a)\k<letter)"));
}

TEST(ecma262_class_escape_outside_the_recognised_set) {
  // Only the shorthand classes, the simple escapes and the numeric forms are
  // recognised inside a class, so any other escaped letter is rejected rather
  // than read as the literal character it names
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("[\\q]"));
  EXPECT_FALSE(sourcemeta::core::to_regex(
                   "^[\\q]$", sourcemeta::core::RegexDialect::Permissive)
                   .has_value());
}

TEST(ecma262_class_null_escape) {
  const auto regex{sourcemeta::core::to_regex(
      "^[\\0]$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(1, '\0')),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_class_hex_escape_with_non_hex_digits) {
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("[\\xZZ]"));
}

TEST(ecma262_class_brace_unicode_escape_with_non_hex_digits) {
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("[\\u{ZZ}]"));
}

TEST(ecma262_class_brace_unicode_escape_unterminated) {
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("[\\u{12"));
}

TEST(ecma262_class_brace_unicode_escape_past_the_unicode_range) {
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("[\\u{FFFFFFF}]"));
}

TEST(ecma262_class_intersection) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^[\d&&[0-5]]$)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(R"(^[\d&&[0-5]]$)"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "3"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "7"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_class_subtraction) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^[[a-z]--[aeiou]]$)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(R"(^[[a-z]--[aeiou]]$)"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_class_intersection_of_shorthands) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^[\d&&\w]$)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(R"(^[\d&&\w]$)"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "4"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_class_subtraction_of_shorthands) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^[\w--\d]$)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(R"(^[\w--\d]$)"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "4"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_class_intersection_of_nested_classes) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^[[abc]&&[bcd]]$)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(R"(^[[abc]&&[bcd]]$)"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_class_intersection_with_a_hex_escape) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^[\u0041&&[A-Z]]$)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(R"(^[\u0041&&[A-Z]]$)"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "B"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_class_intersection_with_a_braced_hex_escape) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^[\u{41}&&[A-Z]]$)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(R"(^[\u{41}&&[A-Z]]$)"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "B"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_class_intersection_with_a_null_escape) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^[\0&&[\x00-\x10]]$)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(R"(^[\0&&[\x00-\x10]]$)"));
}

TEST(ecma262_class_intersection_with_a_control_escape) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^[\cA&&[\x00-\x10]]$)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(R"(^[\cA&&[\x00-\x10]]$)"));
}

TEST(ecma262_class_intersection_with_a_simple_escape) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^[\t&&[\x00-\x10]]$)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(R"(^[\t&&[\x00-\x10]]$)"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\t"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_class_intersection_with_a_negated_shorthand) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^[\D&&[a-z]]$)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(R"(^[\D&&[a-z]]$)"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "4"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

// The permissive dialect reads the class set notation of these patterns while
// ECMA-262 rejects them, under either of the readings it is given
TEST(ecma262_class_intersection_with_a_braced_hex_escape_past_unicode) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^[\u{110000}&&[A-Z]]$)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma(R"(^[\u{110000}&&[A-Z]]$)"));
}

TEST(ecma262_class_intersection_with_a_malformed_hex_escape) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^[\u12G4&&[A-Z]]$)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma(R"(^[\u12G4&&[A-Z]]$)"));
}

TEST(ecma262_class_intersection_with_an_unmatched_nested_bracket) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^[[a&&[ab]]$)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma(R"(^[[a&&[ab]]$)"));
}

TEST(ecma262_brace_quantifier_followed_by_a_plus) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^a{2,3}+$)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma(R"(^a{2,3}+$)"));
}

TEST(ecma262_brace_quantifier_with_only_a_minimum_followed_by_a_plus) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^a{2}+$)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma(R"(^a{2}+$)"));
}

// A class taking part in a set operation is expanded into a set of code points
// that reaches only as far as the last ASCII one, so a member named beyond it
// cannot be carried. Dropping it used to leave a class that turns such input
// away, and where it was the only member, one that turns everything away.
TEST(ecma262_class_intersection_with_a_hex_escape_past_ascii) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^[\xe9&&[\xe9]]$)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_FALSE(regex.has_value());
}

TEST(ecma262_class_intersection_with_a_character_past_ascii) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^[é&&[é]]$)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_FALSE(regex.has_value());
}

TEST(ecma262_class_intersection_with_a_braced_escape_past_ascii) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^[\u{e9}&&[\u{e9}]]$)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_FALSE(regex.has_value());
}

TEST(ecma262_class_intersection_with_a_range_ending_past_ascii) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^[[a-\xff]&&[a-z]]$)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_FALSE(regex.has_value());
}

// A range is consumed without coming back to where a lone member is weighed,
// so one opening past ASCII was carried through as though it fitted.
TEST(ecma262_class_intersection_with_a_range_opening_past_ascii) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^[[\xff-a]&&[a-z]]$)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_FALSE(regex.has_value());
}

TEST(ecma262_class_intersection_within_ascii_still_expands) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^[\x61&&[a-z]]$)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

// The four digit escape is read by a different branch from the braced one, and
// both have to report a code point they cannot carry rather than falling
// through to be read as the letters it is written with.
TEST(ecma262_class_intersection_with_a_four_digit_escape_past_ascii) {
  const auto regex{sourcemeta::core::to_regex(
      R"(^[\u00e9&&[\u00e9]]$)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_FALSE(regex.has_value());
}

// A quantifier over a group keeps one backtracking frame per iteration, and
// the fixed stack the just-in-time fast path answers from only holds so many
TEST(ecma262_quantified_group_over_a_long_subject) {
  const auto regex{sourcemeta::core::to_regex(
      "^(a)+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(1364, 'a')),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(1365, 'a')),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(100000, 'a')),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(100000, 'b')),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_non_capturing_quantified_group_over_a_long_subject) {
  const auto regex{sourcemeta::core::to_regex(
      "^(?:a)+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(4095, 'a')),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(4096, 'a')),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(100000, 'a')),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_quantified_alternation_group_over_a_long_subject) {
  const auto regex{sourcemeta::core::to_regex(
      "^(a|b)+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(1023, 'a')),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(1024, 'a')),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(100000, 'b')),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_quantified_nested_group_over_a_long_subject) {
  const auto regex{sourcemeta::core::to_regex(
      "^((a))+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(818, 'a')),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(819, 'a')),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(100000, 'a')),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_quantified_twice_nested_group_over_a_long_subject) {
  const auto regex{sourcemeta::core::to_regex(
      "^(((a)))+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(584, 'a')),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(585, 'a')),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(100000, 'a')),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_dotted_identifier_path_over_a_long_subject) {
  const auto regex{sourcemeta::core::to_regex(
      "^[A-Za-z_][A-Za-z0-9_]*(\\.[A-Za-z_][A-Za-z0-9_]*)*$",
      sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), repeat("a.", 818) + "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), repeat("a.", 819) + "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), repeat("a.", 5000) + "a"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_word_list_over_a_long_subject) {
  const auto regex{sourcemeta::core::to_regex(
      "^(\\w+\\s?)*$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), repeat("word ", 681)),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), repeat("word ", 682)),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), repeat("word ", 5000)),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_comma_separated_list_over_a_long_subject) {
  const auto regex{sourcemeta::core::to_regex(
      "^([a-z]+,)*[a-z]+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(
      sourcemeta::core::matches(regex.value(), repeat("abc,", 1364) + "abc"),
      sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(
      sourcemeta::core::matches(regex.value(), repeat("abc,", 1365) + "abc"),
      sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(
      sourcemeta::core::matches(regex.value(), repeat("abc,", 5000) + "abc"),
      sourcemeta::core::RegexMatchResult::Match);
}

// A quantifier over a single character is turned possessive when nothing can
// follow it, so no frame is kept and the length of the subject stops mattering
TEST(ecma262_quantified_character_over_a_long_subject) {
  const auto regex{sourcemeta::core::to_regex(
      "^a+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(100000, 'a')),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_backreference_over_a_long_subject) {
  const auto regex{sourcemeta::core::to_regex(
      "^(a)+\\1$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(100000, 'a')),
            sourcemeta::core::RegexMatchResult::Match);
}

// The first alternative revisits every way of splitting the subject before it
// gives up, which outgrows the step limit while the second one would match
TEST(ecma262_exponential_backtracking_reaches_no_verdict) {
  const auto regex{sourcemeta::core::to_regex(
      "^(?:(a+)+b|a+)$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(10, 'a')),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(23, 'a')),
            sourcemeta::core::RegexMatchResult::Exhausted);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(40, 'a')),
            sourcemeta::core::RegexMatchResult::Exhausted);
}

TEST(ecma262_anchored_dot_matches_any_other_character) {
  const auto regex{sourcemeta::core::to_regex(
      "^.$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^.$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_anchored_dot_does_not_match_line_feed) {
  const auto regex{sourcemeta::core::to_regex(
      "^.$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^.$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_anchored_dot_does_not_match_carriage_return) {
  const auto regex{sourcemeta::core::to_regex(
      "^.$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^.$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\r"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_anchored_dot_does_not_match_line_separator) {
  const auto regex{sourcemeta::core::to_regex(
      "^.$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^.$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u2028"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_anchored_dot_does_not_match_paragraph_separator) {
  const auto regex{sourcemeta::core::to_regex(
      "^.$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^.$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u2029"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_dot_does_not_match_line_separator) {
  const auto regex{sourcemeta::core::to_regex(
      ".", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("."));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u2028"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_dot_does_not_match_paragraph_separator) {
  const auto regex{sourcemeta::core::to_regex(
      ".", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("."));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u2029"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_dot_does_not_match_only_line_terminators) {
  const auto regex{sourcemeta::core::to_regex(
      ".", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("."));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n\r\u2028\u2029"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_dot_matches_after_a_line_terminator) {
  const auto regex{sourcemeta::core::to_regex(
      ".", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("."));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u2029a"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_dot_matches_the_code_point_before_line_separator) {
  const auto regex{sourcemeta::core::to_regex(
      ".", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("."));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u2027"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_dot_plus_does_not_match_a_line_feed) {
  const auto regex{sourcemeta::core::to_regex(
      ".+", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(".+"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_dot_plus_matches_after_a_line_feed) {
  const auto regex{sourcemeta::core::to_regex(
      ".+", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(".+"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\nx"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_dot_star_matches_a_line_feed) {
  const auto regex{sourcemeta::core::to_regex(
      ".*", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(".*"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_anchored_dot_star_matches_the_empty_string) {
  const auto regex{sourcemeta::core::to_regex(
      "^.*$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^.*$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_anchored_dot_star_does_not_match_a_line_separator) {
  const auto regex{sourcemeta::core::to_regex(
      "^.*$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^.*$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a\u2028b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_anchored_dot_star_group_does_not_match_a_carriage_return) {
  const auto regex{sourcemeta::core::to_regex(
      "^(.*)$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^(.*)$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a\rb"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_anchored_dot_plus_does_not_match_a_paragraph_separator) {
  const auto regex{sourcemeta::core::to_regex(
      "^.+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^.+$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u2029"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_anchored_dot_plus_group_does_not_match_a_line_feed) {
  const auto regex{sourcemeta::core::to_regex(
      "^(.+)$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^(.+)$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a\n"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_range_does_not_match_a_carriage_return) {
  const auto regex{sourcemeta::core::to_regex(
      "^.{1,3}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^.{1,3}$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a\rb"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_range_does_not_match_a_line_separator) {
  const auto regex{sourcemeta::core::to_regex(
      "^.{1,3}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^.{1,3}$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a\u2028"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_range_matches_without_line_terminators) {
  const auto regex{sourcemeta::core::to_regex(
      "^.{1,3}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^.{1,3}$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_dot_in_a_class_is_literal) {
  const auto regex{sourcemeta::core::to_regex(
      "^[.]$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^[.]$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_escaped_dot_is_literal) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\.$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^\\.$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_empty_negated_class_matches_a_line_feed) {
  const auto regex{sourcemeta::core::to_regex(
      "^[^]$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^[^]$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_dot_all_modifier_matches_a_line_feed) {
  const auto regex{sourcemeta::core::to_regex(
      "^(?s:.)$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^(?s:.)$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_dot_all_modifier_matches_a_line_separator) {
  const auto regex{sourcemeta::core::to_regex(
      "^(?s:.)$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^(?s:.)$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u2028"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_dot_all_modifier_removed_inside_a_group) {
  const auto regex{sourcemeta::core::to_regex(
      "^(?s:(?-s:.))$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^(?s:(?-s:.))$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_dot_all_modifier_ends_with_its_group) {
  const auto regex{sourcemeta::core::to_regex(
      "^(?s:a).$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^(?s:a).$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a\n"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_other_modifiers_keep_dot_all_off) {
  const auto regex{sourcemeta::core::to_regex(
      "^(?i:.)$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^(?i:.)$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_escaped_parenthesis_does_not_end_a_dot_all_group) {
  const auto regex{sourcemeta::core::to_regex(
      "^(?s:a\\).)$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("^(?s:a\\).)$"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a)\n"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(pcre_inline_dot_all_flag_applies_to_the_rest_of_the_pattern) {
  const auto regex{sourcemeta::core::to_regex(
      "^(?s).$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(pcre_inline_flag_reset_turns_dot_all_off) {
  const auto regex{sourcemeta::core::to_regex(
      "^(?s:(?^:.))$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(pcre_quoted_dot_is_literal) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\Q.\\E$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "."),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(pcre_unterminated_quoted_dot_is_literal) {
  const auto regex{sourcemeta::core::to_regex(
      "^\\Q.", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "."),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(
    ecma262_without_optimise_for_match_anchored_dot_star_does_not_match_a_line_feed) {
  const auto regex{sourcemeta::core::to_regex(
      "^.*$", sourcemeta::core::RegexDialect::Permissive, false)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a\nb"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_without_optimise_for_match_dot_does_not_match_a_line_separator) {
  const auto regex{sourcemeta::core::to_regex(
      ".", sourcemeta::core::RegexDialect::Permissive, false)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u2028"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(pcre_inline_dot_all_flag_ends_with_its_group) {
  const auto regex{sourcemeta::core::to_regex(
      "^((?s).)b.$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\nb\n"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\nbx"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(pcre_inline_dot_all_flag_removed_for_the_rest_of_the_pattern) {
  const auto regex{sourcemeta::core::to_regex(
      "^(?s:.(?-s).)$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n\n"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\nx"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(pcre_comment_holding_a_dot_all_flag_does_not_set_it) {
  const auto regex{sourcemeta::core::to_regex(
      "^(?#(?s).$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\r"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(pcre_comment_holding_a_dot_all_flag_keeps_the_line_separator_out) {
  const auto regex{sourcemeta::core::to_regex(
      "^(?#(?s).$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u2028"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_dot_plus_matches_after_a_line_separator) {
  const auto regex{sourcemeta::core::to_regex(
      ".+", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u2028a"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_dot_plus_does_not_match_only_paragraph_separators) {
  const auto regex{sourcemeta::core::to_regex(
      ".+", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u2029\u2029"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(
    ecma262_anchored_dot_plus_does_not_match_a_paragraph_separator_among_others) {
  const auto regex{sourcemeta::core::to_regex(
      "^.+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab\u2029cd"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_range_does_not_match_a_paragraph_separator_among_others) {
  const auto regex{sourcemeta::core::to_regex(
      "^.{1,8}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a\u2029b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_range_matches_a_neighbour_of_the_paragraph_separator) {
  const auto regex{sourcemeta::core::to_regex(
      "^.{1,8}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a\u202Fb"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(pcre_posix_class_does_not_close_its_enclosing_class) {
  const auto regex{sourcemeta::core::to_regex(
      "^[[:digit:].]+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "1.2"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(pcre_posix_class_keeps_a_dot_in_its_enclosing_class_literal) {
  const auto regex{sourcemeta::core::to_regex(
      "^[[:digit:].]+$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "1a2"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(pcre_extended_comment_does_not_close_a_dot_all_group) {
  const auto regex{sourcemeta::core::to_regex(
      "^(?sx:# )\n.)$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(pcre_extended_comment_holding_a_dot_all_flag_does_not_set_it) {
  const auto regex{sourcemeta::core::to_regex(
      "^(?x)# (?s)\n.$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u2028"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(pcre_extended_flag_ends_with_its_group) {
  const auto regex{sourcemeta::core::to_regex(
      "^(?x:a)#(?s).$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a#\n"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(pcre_extended_flag_removed_keeps_a_hash_literal) {
  const auto regex{sourcemeta::core::to_regex(
      "^(?x)(?-x:#(?s).)$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "#\n"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(pcre_extended_comment_running_to_the_end) {
  const auto regex{sourcemeta::core::to_regex(
      "^a(?x)# (.", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_range_counts_two_byte_code_points_across_words) {
  const auto regex{sourcemeta::core::to_regex(
      "^.{10,10}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(
                regex.value(),
                "\u00e9\u00e9\u00e9\u00e9\u00e9\u00e9\u00e9\u00e9\u00e9\u00e9"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_range_counts_two_byte_code_points_below_the_minimum) {
  const auto regex{sourcemeta::core::to_regex(
      "^.{11,20}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(
                regex.value(),
                "\u00e9\u00e9\u00e9\u00e9\u00e9\u00e9\u00e9\u00e9\u00e9\u00e9"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_range_counts_two_byte_code_points_above_the_maximum) {
  const auto regex{sourcemeta::core::to_regex(
      "^.{1,9}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(
                regex.value(),
                "\u00e9\u00e9\u00e9\u00e9\u00e9\u00e9\u00e9\u00e9\u00e9\u00e9"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_range_counts_four_byte_code_points_in_a_word) {
  const auto regex{sourcemeta::core::to_regex(
      "^.{4,4}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(
                regex.value(), "\U0001F600\U0001F600\U0001F600\U0001F600"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_range_finds_a_line_feed_inside_a_word) {
  const auto regex{sourcemeta::core::to_regex(
      "^.{1,20}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc\ndefgh"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_range_finds_a_line_feed_after_a_word) {
  const auto regex{sourcemeta::core::to_regex(
      "^.{1,20}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abcdefgh\n"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_range_finds_a_line_separator_across_words) {
  const auto regex{sourcemeta::core::to_regex(
      "^.{1,20}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abcdefg\u2028"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_range_counts_after_a_lead_byte_that_is_not_a_separator) {
  const auto regex{sourcemeta::core::to_regex(
      "^.{9,9}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abcdefg\u2014z"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(ecma262_range_finds_a_line_feed_while_counting) {
  const auto regex{sourcemeta::core::to_regex(
      "^.{1,8}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc\n\u20ACdef"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_range_stops_counting_past_the_maximum) {
  const auto regex{sourcemeta::core::to_regex(
      "^.{1,3}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abcdefghi"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_range_rejects_more_bytes_than_the_maximum_can_take) {
  const auto regex{sourcemeta::core::to_regex(
      "^.{0,2}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abcdefghi"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(ecma262_range_looks_past_a_lead_byte_that_is_not_a_separator) {
  const auto regex{sourcemeta::core::to_regex(
      "^.{1,20}$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u20ACabcdefgh"),
            sourcemeta::core::RegexMatchResult::Match);
}

// A PCRE2 run of inline flags, which ECMA-262 does not have, that the pattern
// ends before closing, so even the permissive dialect turns it down
TEST(pcre_flag_run_cut_off_by_the_end_of_the_pattern_is_invalid) {
  EXPECT_FALSE(sourcemeta::core::to_regex(
                   "^a(?im", sourcemeta::core::RegexDialect::Permissive)
                   .has_value());
}

// Neither ECMA-262 nor PCRE2 admits a brace where a PCRE2 run of inline flags
// would go, so the permissive dialect turns it down too
TEST(pcre_flag_run_holding_a_brace_is_invalid) {
  EXPECT_FALSE(sourcemeta::core::to_regex(
                   "^(?{a)$", sourcemeta::core::RegexDialect::Permissive)
                   .has_value());
}

// Neither ECMA-262 nor PCRE2 admits a bracket where a PCRE2 run of inline
// flags would go, so the permissive dialect turns it down too
TEST(pcre_flag_run_holding_a_bracket_is_invalid) {
  EXPECT_FALSE(sourcemeta::core::to_regex(
                   "^(?[a)$", sourcemeta::core::RegexDialect::Permissive)
                   .has_value());
}

// PCRE2 accepts uppercase inline flags, which ECMA-262 does not, and one that
// is not the dot-all flag leaves the dot unable to match a line terminator
TEST(pcre_uppercase_flag_run_keeps_dot_all_off) {
  const auto regex{sourcemeta::core::to_regex(
      "^(?U:.)$", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

// A PCRE2 comment, which ECMA-262 does not have, that the pattern ends before
// closing, so even the permissive dialect turns it down
TEST(pcre_comment_cut_off_by_the_end_of_the_pattern_is_invalid) {
  EXPECT_FALSE(sourcemeta::core::to_regex(
                   "^a(?#abc", sourcemeta::core::RegexDialect::Permissive)
                   .has_value());
}
