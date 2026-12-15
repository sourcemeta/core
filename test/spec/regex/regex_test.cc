#include <sourcemeta/core/regex.h>
#include <sourcemeta/core/test.h>

#include <string>      // std::string
#include <string_view> // std::string_view
#include <utility>     // std::move
#include <variant>     // std::holds_alternative

TEST(copy_construct) {
  const auto regex{sourcemeta::core::to_regex("^foo")};
  EXPECT_TRUE(regex.has_value());
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
  const sourcemeta::core::Regex copy{regex.value()};
  EXPECT_EQ(sourcemeta::core::matches(copy, "foo bar"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(copy, "bar foo"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(copy_assign) {
  const auto regex{sourcemeta::core::to_regex("^foo")};
  EXPECT_TRUE(regex.has_value());
  sourcemeta::core::Regex copy{sourcemeta::core::RegexTypeNoop{}};
  copy = regex.value();
  EXPECT_EQ(sourcemeta::core::matches(copy, "foo bar"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(copy, "bar foo"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(move_construct) {
  auto regex{sourcemeta::core::to_regex("^foo")};
  EXPECT_TRUE(regex.has_value());
  const sourcemeta::core::Regex moved{std::move(regex).value()};
  EXPECT_EQ(sourcemeta::core::matches(moved, "foo bar"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(moved, "bar foo"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(move_assign) {
  auto regex{sourcemeta::core::to_regex("^foo")};
  EXPECT_TRUE(regex.has_value());
  sourcemeta::core::Regex moved{sourcemeta::core::RegexTypeNoop{}};
  moved = std::move(regex).value();
  EXPECT_EQ(sourcemeta::core::matches(moved, "foo bar"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(moved, "bar foo"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(to_regex_with_string_view) {
  const std::string_view pattern{"^foo"};
  const auto regex{sourcemeta::core::to_regex(pattern)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foo bar"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(to_regex_with_string_view_subview) {
  const std::string buffer{"prefix^foosuffix"};
  const std::string_view pattern{buffer.data() + 6, 4};
  const auto regex{sourcemeta::core::to_regex(pattern)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "foo bar"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(matches_with_string_view) {
  const auto regex{sourcemeta::core::to_regex("^foo")};
  EXPECT_TRUE(regex.has_value());
  const std::string_view value{"foo bar"};
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), value),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(matches_with_string_view_subview) {
  const auto regex{sourcemeta::core::to_regex("^foo")};
  EXPECT_TRUE(regex.has_value());
  const std::string buffer{"xxxfoo barxxx"};
  const std::string_view value{buffer.data() + 3, 7};
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), value),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(matches_if_valid_with_string_view) {
  const std::string_view pattern{"^foo"};
  const std::string_view value{"foo bar"};
  EXPECT_EQ(sourcemeta::core::matches_if_valid(pattern, value),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(to_regex_default_string_view_does_not_invoke_ub) {
  const std::string_view pattern{};
  EXPECT_EQ(pattern.data(), nullptr);
  const auto regex{sourcemeta::core::to_regex(pattern)};
  EXPECT_TRUE(regex.has_value());
}

// A view that was never pointed anywhere still carries a length to match
// against, and the engine is reached here through a door that does not hand it
// a readable pointer of its own
TEST(matches_default_string_view_without_a_match) {
  const auto regex{sourcemeta::core::to_regex("^[a-z]+$")};
  EXPECT_TRUE(regex.has_value());
  const std::string_view value{};
  EXPECT_EQ(value.data(), nullptr);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), value),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(matches_default_string_view_with_a_match) {
  const auto regex{sourcemeta::core::to_regex("^[a-z]*$")};
  EXPECT_TRUE(regex.has_value());
  const std::string_view value{};
  EXPECT_EQ(value.data(), nullptr);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), value),
            sourcemeta::core::RegexMatchResult::Match);
}

// Proving that nothing matches here means trying every way of splitting the
// leading run, which costs more than the engine is allowed to spend
TEST(catastrophic_backtracking_reaches_no_verdict) {
  const auto regex{sourcemeta::core::to_regex("(a+)+$")};
  EXPECT_TRUE(regex.has_value());
  const std::string value{std::string(64, 'a') + "!"};
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), value),
            sourcemeta::core::RegexMatchResult::Exhausted);
}

TEST(pcre2_equality_of_a_copy) {
  const auto regex{sourcemeta::core::to_regex("(foo|bar)+")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(
      std::holds_alternative<sourcemeta::core::RegexTypePCRE2>(regex.value()));
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
  const sourcemeta::core::Regex copy{regex.value()};
  EXPECT_EQ(copy, regex.value());
}

TEST(pcre2_inequality_of_distinct_compilations) {
  const auto first{sourcemeta::core::to_regex("(foo|bar)+")};
  const auto second{sourcemeta::core::to_regex("(foo|bar)+")};
  EXPECT_TRUE(first.has_value());
  EXPECT_TRUE(second.has_value());
  EXPECT_NE(first.value(), second.value());
}

TEST(non_empty_shortcuts_are_equal) {
  const auto left{sourcemeta::core::to_regex(".")};
  const auto right{sourcemeta::core::to_regex(".")};
  EXPECT_TRUE(left.has_value());
  EXPECT_TRUE(right.has_value());
  EXPECT_EQ(left.value(), right.value());
}

TEST(noop_shortcuts_are_equal) {
  const auto left{sourcemeta::core::to_regex(".*")};
  const auto right{sourcemeta::core::to_regex(".*")};
  EXPECT_TRUE(left.has_value());
  EXPECT_TRUE(right.has_value());
  EXPECT_EQ(left.value(), right.value());
}

// Exhausting a matching resource leaves what to rewrite unknown, the same way
// matching is left without a verdict
TEST(catastrophic_backtracking_rewrites_without_a_result) {
  const auto regex{sourcemeta::core::to_regex("(a+)+$")};
  EXPECT_TRUE(regex.has_value());
  const std::string value{std::string(64, 'a') + "!"};
  EXPECT_FALSE(
      sourcemeta::core::replace_all(regex.value(), value, "#").has_value());
}
