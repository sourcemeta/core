#include <sourcemeta/core/regex.h>
#include <sourcemeta/core/test.h>

#include <string> // std::string

TEST(rfc9485_edge_dollar_literal) {
  // NOTE: This test deviates from RFC 9485, which allows $ as literal in
  // middle. We prefer ECMA-262 compliance where $ is ALWAYS an assertion.
  const auto regex{sourcemeta::core::to_regex(
      "a$b", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a$b"));
  // In ECMA-262, $ is always an end assertion, never a literal
  // Pattern "a$b" means: match "a", assert end, match "b"
  // This can NEVER match anything
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a$b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_preprocessing_escaped_backslash_dollar) {
  // NOTE: This test deviates from RFC 9485, which treats $ as literal in
  // middle. We prefer ECMA-262 compliance where $ is ALWAYS an assertion.
  const auto regex{sourcemeta::core::to_regex(
      "\\\\$foo", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\\\$foo"));
  // In ECMA-262: \\ = literal backslash, $ = end assertion, foo = literal "foo"
  // Pattern "\\$foo" means: match backslash, assert end, match "foo"
  // This can NEVER match anything
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\$foo"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "$foo"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_literal_single_char) {
  const auto regex{sourcemeta::core::to_regex(
      "a", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "bar"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "xyz"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_literal_sequence) {
  const auto regex{sourcemeta::core::to_regex(
      "hello", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("hello"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "hello"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "hello world"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "world"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_dot_wildcard) {
  const auto regex{sourcemeta::core::to_regex(
      "a.c", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a.c"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "axc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a1c"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ac"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_quantifier_star) {
  const auto regex{sourcemeta::core::to_regex(
      "ab*c", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("ab*c"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ac"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abbc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abbbc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "adc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_quantifier_plus) {
  const auto regex{sourcemeta::core::to_regex(
      "ab+c", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("ab+c"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abbc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abbbc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ac"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_quantifier_question) {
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

TEST(rfc9485_quantifier_exact) {
  const auto regex{sourcemeta::core::to_regex(
      "a{3}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a{3}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aaa"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aaaa"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aa"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_quantifier_at_least) {
  const auto regex{sourcemeta::core::to_regex(
      "a{2,}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a{2,}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aa"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aaa"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aaaa"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_quantifier_range) {
  const auto regex{sourcemeta::core::to_regex(
      "a{2,4}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a{2,4}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aa"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aaa"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aaaa"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aaaaa"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_alternation_simple) {
  const auto regex{sourcemeta::core::to_regex(
      "cat|dog", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("cat|dog"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "cat"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "dog"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "bird"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_alternation_multiple) {
  const auto regex{sourcemeta::core::to_regex(
      "red|green|blue", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("red|green|blue"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "red"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "green"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "blue"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "yellow"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_alternation_empty_branch) {
  const auto regex{sourcemeta::core::to_regex(
      "a|", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a|"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "xyz"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(rfc9485_charclass_simple) {
  const auto regex{sourcemeta::core::to_regex(
      "[abc]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[abc]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "d"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_charclass_range) {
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
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_charclass_multiple_ranges) {
  const auto regex{sourcemeta::core::to_regex(
      "[a-zA-Z0-9]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[a-zA-Z0-9]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "Z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "-"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_charclass_negated) {
  const auto regex{sourcemeta::core::to_regex(
      "[^abc]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[^abc]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "d"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "x"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "1"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_charclass_dash_at_start) {
  const auto regex{sourcemeta::core::to_regex(
      "[-abc]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[-abc]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "-"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "x"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_charclass_dash_at_end) {
  const auto regex{sourcemeta::core::to_regex(
      "[abc-]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[abc-]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "-"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "x"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_escape_left_paren) {
  const auto regex{sourcemeta::core::to_regex(
      "\\(test", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\(test"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "(test"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "test"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_escape_right_paren) {
  const auto regex{sourcemeta::core::to_regex(
      "test\\)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("test\\)"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "test)"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "test"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_escape_left_bracket) {
  const auto regex{sourcemeta::core::to_regex(
      "\\[test", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\[test"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "[test"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "test"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_escape_right_bracket) {
  const auto regex{sourcemeta::core::to_regex(
      "test\\]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("test\\]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "test]"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "test"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_escape_left_brace) {
  const auto regex{sourcemeta::core::to_regex(
      "\\{test", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\{test"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "{test"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "test"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_escape_right_brace) {
  const auto regex{sourcemeta::core::to_regex(
      "test\\}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("test\\}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "test}"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "test"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_escape_asterisk) {
  const auto regex{sourcemeta::core::to_regex(
      "a\\*b", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a\\*b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a*b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aab"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_escape_plus) {
  const auto regex{sourcemeta::core::to_regex(
      "a\\+b", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a\\+b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a+b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_escape_question) {
  const auto regex{sourcemeta::core::to_regex(
      "a\\?b", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a\\?b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a?b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_escape_dot) {
  const auto regex{sourcemeta::core::to_regex(
      "a\\.b", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a\\.b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a.b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "axb"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_escape_dash) {
  const auto regex{sourcemeta::core::to_regex(
      "a\\-b", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("a\\-b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a-b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_escape_newline) {
  const auto regex{sourcemeta::core::to_regex(
      "a\\nb", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a\\nb"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a\nb"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "anb"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_escape_carriage_return) {
  const auto regex{sourcemeta::core::to_regex(
      "a\\rb", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a\\rb"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a\rb"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "arb"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_escape_tab) {
  const auto regex{sourcemeta::core::to_regex(
      "a\\tb", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a\\tb"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a\tb"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "atb"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_letter) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{L}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{L}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "Z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "é"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "中"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_uppercase_letter) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Lu}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Lu}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "Z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_lowercase_letter) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Ll}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Ll}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_titlecase_letter) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Lt}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Lt}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u01C5"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_modifier_letter) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Lm}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Lm}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u02B0"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_other_letter) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Lo}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Lo}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "中"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_mark) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{M}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{M}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u0300"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_nonspacing_mark) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Mn}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Mn}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u0300"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_spacing_mark) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Mc}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Mc}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u0903"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_enclosing_mark) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Me}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Me}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u0488"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_number) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{N}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{N}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u0660"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_decimal_number) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Nd}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Nd}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "9"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u0660"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_letter_number) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Nl}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Nl}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u2160"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_other_number) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{No}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{No}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u00B2"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_punctuation) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{P}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{P}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "."),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ","),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_connector_punctuation) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Pc}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Pc}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "_"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "."),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_dash_punctuation) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Pd}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Pd}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "-"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "."),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_open_punctuation) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Ps}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Ps}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "("),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "["),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ")"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_close_punctuation) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Pe}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Pe}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ")"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "]"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "("),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_initial_punctuation) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Pi}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Pi}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u00AB"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "."),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_final_punctuation) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Pf}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Pf}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u00BB"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "."),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_other_punctuation) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Po}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Po}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "."),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "("),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_separator) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Z}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Z}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " "),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u00A0"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_space_separator) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Zs}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Zs}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " "),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u00A0"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_line_separator) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Zl}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Zl}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u2028"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " "),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_paragraph_separator) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Zp}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Zp}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u2029"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " "),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_symbol) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{S}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{S}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "$"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "+"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "©"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_math_symbol) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Sm}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Sm}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "+"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "="),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "$"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_currency_symbol) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Sc}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Sc}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "$"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "€"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "+"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_modifier_symbol) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Sk}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Sk}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "^"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "$"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_other_symbol) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{So}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{So}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "©"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "$"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_other) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{C}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{C}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(1, '\0')),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_control) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Cc}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Cc}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(1, '\0')),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\x1F"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_format) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Cf}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Cf}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\u00AD"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_unassigned) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Cn}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Cn}"));
}

TEST(rfc9485_unicode_property_private_use) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Co}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Co}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\uE000"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_complement_letter) {
  const auto regex{sourcemeta::core::to_regex(
      "\\P{L}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\P{L}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_complement_number) {
  const auto regex{sourcemeta::core::to_regex(
      "\\P{N}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\P{N}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_property_complement_punctuation) {
  const auto regex{sourcemeta::core::to_regex(
      "\\P{P}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\P{P}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_group_simple) {
  const auto regex{sourcemeta::core::to_regex(
      "(ab)c", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("(ab)c"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ac"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_group_nested) {
  const auto regex{sourcemeta::core::to_regex(
      "((ab)c)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("((ab)c)"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ac"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_group_with_quantifier) {
  const auto regex{sourcemeta::core::to_regex(
      "(ab)+", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("(ab)+"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abab"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ababab"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_group_with_alternation) {
  const auto regex{sourcemeta::core::to_regex(
      "(cat|dog)s", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("(cat|dog)s"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "cats"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "dogs"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "birds"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_complex_email_like) {
  const auto regex{sourcemeta::core::to_regex(
      "[a-z]+@[a-z]+\\.[a-z]+", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[a-z]+@[a-z]+\\.[a-z]+"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "user@example.com"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "test@test.org"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "invalid"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_complex_identifier) {
  const auto regex{sourcemeta::core::to_regex(
      "[a-zA-Z_][a-zA-Z0-9_]*", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[a-zA-Z_][a-zA-Z0-9_]*"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "variable1"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "_private"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "CONSTANT"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "123invalid"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(rfc9485_complex_unicode_word) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{L}+", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{L}+"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "hello"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "世界"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "مرحبا"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "123"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_complex_mixed_quantifiers) {
  const auto regex{sourcemeta::core::to_regex(
      "a{2,3}b+c*", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a{2,3}b+c*"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aab"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aaab"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aabbb"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aaabbcc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_complex_nested_groups_quantifiers) {
  const auto regex{sourcemeta::core::to_regex(
      "((ab)+c)*", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("((ab)+c)*"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ababc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abcabc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(rfc9485_edge_empty_pattern) {
  const auto regex{sourcemeta::core::to_regex(
      "", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(""));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "anything"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(rfc9485_edge_alternation_empty_first) {
  const auto regex{sourcemeta::core::to_regex(
      "|abc", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("|abc"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "xyz"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(rfc9485_edge_alternation_empty_middle) {
  const auto regex{sourcemeta::core::to_regex(
      "a||b", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a||b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "xyz"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(rfc9485_edge_alternation_all_empty) {
  const auto regex{sourcemeta::core::to_regex(
      "||", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("||"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "anything"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(rfc9485_edge_escape_backslash) {
  const auto regex{sourcemeta::core::to_regex(
      "a\\\\b", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a\\\\b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a\\b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_edge_escape_pipe) {
  const auto regex{sourcemeta::core::to_regex(
      "a\\|b", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a\\|b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a|b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_edge_caret_literal) {
  const auto regex{sourcemeta::core::to_regex(
      "a\\^b", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a\\^b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a^b"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(rfc9485_edge_quantifier_zero_exact) {
  const auto regex{sourcemeta::core::to_regex(
      "a{0}b", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a{0}b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(rfc9485_edge_quantifier_zero_or_more) {
  const auto regex{sourcemeta::core::to_regex(
      "a{0,}b", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a{0,}b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aaab"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(rfc9485_edge_quantifier_zero_to_n) {
  const auto regex{sourcemeta::core::to_regex(
      "a{0,3}b", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a{0,3}b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aab"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aaab"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aaaab"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(rfc9485_edge_nested_groups_deep) {
  const auto regex{sourcemeta::core::to_regex(
      "(((a)))", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("(((a)))"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_edge_charclass_only_dash) {
  const auto regex{sourcemeta::core::to_regex(
      "[-]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[-]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "-"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_edge_charclass_dash_both_ends) {
  const auto regex{sourcemeta::core::to_regex(
      "[-a-]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[-a-]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "-"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_edge_charclass_mixed_content) {
  const auto regex{sourcemeta::core::to_regex(
      "[a-z\\p{N}._-]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[a-z\\p{N}._-]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "."),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "_"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "-"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_edge_charclass_escaped_bracket) {
  const auto regex{sourcemeta::core::to_regex(
      "[\\[\\]]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[\\[\\]]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "["),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "]"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_edge_charclass_multiple_ranges) {
  const auto regex{sourcemeta::core::to_regex(
      "[a-cA-C0-2]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[a-cA-C0-2]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "B"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "C"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "1"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "2"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "d"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "D"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "3"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_edge_group_with_alternation_quantified) {
  const auto regex{sourcemeta::core::to_regex(
      "(a|b){2}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("(a|b){2}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aa"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ba"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "bb"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_edge_multiple_dots) {
  const auto regex{sourcemeta::core::to_regex(
      "...", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("..."));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "123"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a\nb"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_edge_quantifier_large_range) {
  const auto regex{sourcemeta::core::to_regex(
      "a{100,200}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a{100,200}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(100, 'a')),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(150, 'a')),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(200, 'a')),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), std::string(99, 'a')),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_edge_alternation_with_groups) {
  const auto regex{sourcemeta::core::to_regex(
      "(abc)|(def)|(ghi)", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("(abc)|(def)|(ghi)"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "def"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ghi"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "jkl"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_edge_charclass_with_unicode_properties) {
  const auto regex{sourcemeta::core::to_regex(
      "[\\p{Lu}\\p{Nd}]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[\\p{Lu}\\p{Nd}]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "Z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_all_major_categories_combined) {
  const auto regex{
      sourcemeta::core::to_regex(R"([\p{L}\p{M}\p{N}\p{P}\p{Z}\p{S}\p{C}])",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(
      "[\\p{L}\\p{M}\\p{N}\\p{P}\\p{Z}\\p{S}\\p{C}]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " "),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "$"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(rfc9485_complement_all_major_categories) {
  const auto regex{sourcemeta::core::to_regex(
      R"(\P{L}\P{N}\P{P})", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\P{L}\\P{N}\\P{P}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "   "),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a  "),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_edge_nested_quantifiers_group) {
  const auto regex{sourcemeta::core::to_regex(
      "((a+)+)+", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("((a+)+)+"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aa"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aaa"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_edge_charclass_negated_with_range) {
  const auto regex{sourcemeta::core::to_regex(
      "[^a-z]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[^a-z]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_edge_consecutive_alternations) {
  const auto regex{sourcemeta::core::to_regex(
      "a|b|c|d|e", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a|b|c|d|e"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "d"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "e"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "f"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_edge_group_quantifier_zero_or_one) {
  const auto regex{sourcemeta::core::to_regex(
      "(abc)?", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("(abc)?"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "xyz"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(rfc9485_edge_mixed_quantifiers_sequence) {
  const auto regex{sourcemeta::core::to_regex(
      "a?b+c*d{2}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("a?b+c*d{2}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "bdd"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abdd"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abbcdd"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abbccccdd"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ad"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_edge_unicode_in_alternation) {
  const auto regex{sourcemeta::core::to_regex(
      R"(\p{Lu}|\p{Ll}|\p{Nd})", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\p{Lu}|\\p{Ll}|\\p{Nd}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "!"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_edge_charclass_single_char) {
  const auto regex{sourcemeta::core::to_regex(
      "[a]", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("[a]"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_edge_complex_real_world_email_subset) {
  const auto regex{
      sourcemeta::core::to_regex("[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\\.[a-z]{2,}",
                                 sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(
      "[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\\.[a-z]{2,}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "test@example.com"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(
      sourcemeta::core::matches(regex.value(), "user.name+tag@example.co.uk"),
      sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "@example.com"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "test@"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_edge_complex_real_world_hex_color) {
  const auto regex{sourcemeta::core::to_regex(
      "#[0-9a-fA-F]{6}", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("#[0-9a-fA-F]{6}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "#FF5733"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "#000000"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "#ffffff"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "#GGG"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_edge_complex_real_world_uuid_partial) {
  const auto regex{sourcemeta::core::to_regex(
      "[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}",
      sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(
      "[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(),
                                      "550e8400-e29b-41d4-a716-446655440000"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "invalid-uuid"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_preprocessing_literal_backslash_p) {
  const auto regex{sourcemeta::core::to_regex(
      R"(\\p\{L\})", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\\\p\\{L\\}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\p{L}"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_preprocessing_literal_backslash_P) {
  const auto regex{sourcemeta::core::to_regex(
      R"(\\P\{N\})", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\\\P\\{N\\}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\P{N}"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_preprocessing_mixed_escaped_and_unicode) {
  const auto regex{sourcemeta::core::to_regex(
      R"(\\p\{L\} \p{L})", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("\\\\p\\{L\\} \\p{L}"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\\p{L} A"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A A"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_quantifier_star_any_string) {
  const auto regex{sourcemeta::core::to_regex(
      ".*", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(".*"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foobar"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(rfc9485_quantifier_plus_non_empty) {
  const auto regex{sourcemeta::core::to_regex(
      ".+", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma(".+"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foobar"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_dot_does_not_match_newline) {
  const auto regex{sourcemeta::core::to_regex(
      ".", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("."));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_dot_does_not_match_carriage_return) {
  const auto regex{sourcemeta::core::to_regex(
      ".", sourcemeta::core::RegexDialect::Permissive)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(sourcemeta::core::is_regex_ecma("."));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\r"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_unicode_range_4byte_deseret) {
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
