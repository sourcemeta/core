#include <sourcemeta/core/benchmark.h>
#include <sourcemeta/core/regex.h>

#include <cassert> // assert
#include <string>  // std::string

#define BENCHMARK_REGEX_RESULT(name, pattern, input, expected)                 \
  BENCHMARK(name) {                                                            \
    const auto regex{sourcemeta::core::to_regex(pattern)};                     \
    assert(regex.has_value());                                                 \
    for (auto iteration : state) {                                             \
      auto result{sourcemeta::core::matches(regex.value(), input)};            \
      assert(result == (expected));                                            \
      sourcemeta::core::benchmark_do_not_optimize(result);                     \
    }                                                                          \
  }

#define BENCHMARK_REGEX(name, pattern, input)                                  \
  BENCHMARK_REGEX_RESULT(name, pattern, input,                                 \
                         sourcemeta::core::RegexMatchResult::Match)

// A subject too long to spell out is built once, outside what is measured
#define BENCHMARK_REGEX_SUBJECT(name, pattern, subject, expected)              \
  BENCHMARK(name) {                                                            \
    const auto regex{sourcemeta::core::to_regex(pattern)};                     \
    assert(regex.has_value());                                                 \
    const std::string value{subject};                                          \
    for (auto iteration : state) {                                             \
      auto result{sourcemeta::core::matches(regex.value(), value)};            \
      assert(result == (expected));                                            \
      sourcemeta::core::benchmark_do_not_optimize(result);                     \
    }                                                                          \
  }

BENCHMARK_REGEX(Regex_Lower_S_Or_Upper_S_Asterisk, "[\\s\\S]*", "foo")
BENCHMARK_REGEX(Regex_Caret_Lower_S_Or_Upper_S_Asterisk_Dollar, "^[\\s\\S]*$",
                "foo")
BENCHMARK_REGEX(Regex_Period_Asterisk, ".*", "foo")
BENCHMARK_REGEX(Regex_Group_Period_Asterisk_Group, "(.*)", "foo")
BENCHMARK_REGEX(Regex_Period_Plus, ".+", "foo")
BENCHMARK_REGEX(Regex_Period, ".", "foo")
BENCHMARK_REGEX(Regex_Caret_Period_Plus_Dollar, "^.+$", "foo")
BENCHMARK_REGEX(Regex_Caret_Group_Period_Plus_Group_Dollar, "^(.+)$", "foo")
BENCHMARK_REGEX(Regex_Caret_Period_Asterisk_Dollar, "^.*$", "foo")
BENCHMARK_REGEX(Regex_Caret_Group_Period_Asterisk_Group_Dollar, "^(.*)$", "foo")
BENCHMARK_REGEX(Regex_Caret_X_Hyphen, "^x-", "x-foo")
BENCHMARK_REGEX(Regex_Period_Md_Dollar, "\\.md$", "foo.md")
BENCHMARK_REGEX(Regex_Caret_Slash_Period_Asterisk, "^/.*", "/foo/bar")
BENCHMARK_REGEX(Regex_Caret_Period_Range_Dollar, "^.{1,256}$", "foobar")
// As a stress test, it is supposed to have O(2^n) complexity
BENCHMARK_REGEX(Regex_Nested_Backtrack, "^(x+x+)+y$", "xxxxxxxxxxxxxxxxy")

// A quantifier over a group keeps one frame per iteration, which outgrows the
// fixed stack of the fast path at around a kilobyte of subject
BENCHMARK_REGEX_SUBJECT(Regex_Quantified_Group_Long_Subject, "^(a)+$",
                        std::string(1365, 'a'),
                        sourcemeta::core::RegexMatchResult::Match)

// The first alternative backtracks exponentially before the second one
// matches, so the step limit stops this short of a verdict
BENCHMARK_REGEX_SUBJECT(Regex_Nested_Backtrack_Without_Verdict,
                        "^(?:(a+)+b|a+)$", std::string(24, 'a'),
                        sourcemeta::core::RegexMatchResult::Exhausted)

// None of the forms above answer a class, so these reach the engine. The
// subjects are short enough that what one call costs to set up weighs more
// than what it costs to run, which is where a cheaper call shows
BENCHMARK_REGEX(Regex_Caret_Lower_A_To_Z_Plus_Dollar, "^[a-z]+$", "foobar")
BENCHMARK_REGEX_RESULT(Regex_Caret_Lower_A_To_Z_Plus_Dollar_Without_Match,
                       "^[a-z]+$", "foobar1",
                       sourcemeta::core::RegexMatchResult::NoMatch)

// The same expression over a subject that takes long enough to scan to drown
// out what one call costs to set up, as a control on the two above
BENCHMARK_REGEX_SUBJECT(Regex_Caret_Lower_A_To_Z_Plus_Dollar_Long_Subject,
                        "^[a-z]+$", std::string(4096, 'a'),
                        sourcemeta::core::RegexMatchResult::Match)
