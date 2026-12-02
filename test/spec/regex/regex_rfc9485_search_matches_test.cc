#include <sourcemeta/core/regex.h>
#include <sourcemeta/core/test.h>

TEST(rfc9485_search_substring_at_start) {
  const auto regex{sourcemeta::core::to_regex(
      "ab.*", sourcemeta::core::RegexDialect::IRegexpSearch)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abyy"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(rfc9485_search_substring_in_middle) {
  const auto regex{sourcemeta::core::to_regex(
      "ab", sourcemeta::core::RegexDialect::IRegexpSearch)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "xxabyy"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(rfc9485_search_substring_at_end) {
  const auto regex{sourcemeta::core::to_regex(
      "ab", sourcemeta::core::RegexDialect::IRegexpSearch)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "xxab"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(rfc9485_search_full_input_still_matches) {
  const auto regex{sourcemeta::core::to_regex(
      "ab", sourcemeta::core::RegexDialect::IRegexpSearch)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(rfc9485_search_no_occurrence) {
  const auto regex{sourcemeta::core::to_regex(
      "ab", sourcemeta::core::RegexDialect::IRegexpSearch)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "xyz"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ba"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_search_empty_pattern_matches_everything) {
  const auto regex{sourcemeta::core::to_regex(
      "", sourcemeta::core::RegexDialect::IRegexpSearch)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ""),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "anything"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(rfc9485_search_dot_excludes_line_feed) {
  const auto regex{sourcemeta::core::to_regex(
      ".", sourcemeta::core::RegexDialect::IRegexpSearch)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\n\r"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_search_occurrence_after_line_feed) {
  const auto regex{sourcemeta::core::to_regex(
      "b.", sourcemeta::core::RegexDialect::IRegexpSearch)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a\nbc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a\nb\n"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_search_alternation) {
  const auto regex{sourcemeta::core::to_regex(
      "cat|dog", sourcemeta::core::RegexDialect::IRegexpSearch)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "my cat sleeps"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "hotdog"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "bird"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_search_quantifier) {
  const auto regex{sourcemeta::core::to_regex(
      "a{2,3}", sourcemeta::core::RegexDialect::IRegexpSearch)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "xaax"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aaaa"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "xax"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_search_class) {
  const auto regex{sourcemeta::core::to_regex(
      "[0-9]", sourcemeta::core::RegexDialect::IRegexpSearch)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc5def"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abcdef"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_search_category) {
  const auto regex{sourcemeta::core::to_regex(
      "\\p{Lu}", sourcemeta::core::RegexDialect::IRegexpSearch)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aBc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_search_astral) {
  const auto regex{sourcemeta::core::to_regex(
      "🤔", sourcemeta::core::RegexDialect::IRegexpSearch)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a🤔b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "ab"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(rfc9485_search_invalid_shorthand_escape) {
  const auto regex{sourcemeta::core::to_regex(
      "\\d", sourcemeta::core::RegexDialect::IRegexpSearch)};
  EXPECT_FALSE(regex.has_value());
}

TEST(rfc9485_search_invalid_double_quantifier) {
  const auto regex{sourcemeta::core::to_regex(
      "a**", sourcemeta::core::RegexDialect::IRegexpSearch)};
  EXPECT_FALSE(regex.has_value());
}

TEST(rfc9485_search_invalid_reversed_range) {
  const auto regex{sourcemeta::core::to_regex(
      "[z-a]", sourcemeta::core::RegexDialect::IRegexpSearch)};
  EXPECT_FALSE(regex.has_value());
}

TEST(rfc9485_search_invalid_lookahead) {
  const auto regex{sourcemeta::core::to_regex(
      "(?=a)", sourcemeta::core::RegexDialect::IRegexpSearch)};
  EXPECT_FALSE(regex.has_value());
}
