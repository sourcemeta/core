#include <sourcemeta/core/regex.h>
#include <sourcemeta/core/test.h>

#include <string> // std::string

TEST(match_pattern_true) {
  EXPECT_EQ(sourcemeta::core::matches_if_valid("^foo", "foobar"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(match_pattern_false) {
  EXPECT_EQ(sourcemeta::core::matches_if_valid("^bar", "foobar"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(match_pattern_invalid) {
  EXPECT_FALSE(sourcemeta::core::matches_if_valid("^(", "foobar").has_value());
}

TEST(match_pattern_without_a_verdict) {
  EXPECT_EQ(sourcemeta::core::matches_if_valid("^(?:(a+)+b|a+)$",
                                               std::string(40, 'a')),
            sourcemeta::core::RegexMatchResult::Exhausted);
}
