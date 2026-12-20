#include <sourcemeta/core/test.h>

#include "clitest.h"

#include <filesystem>
#include <string_view>

TEST(word_separators_do_not_add_a_trailing_operand) {
  const auto words{
      sourcemeta::core::clitest_split_words("one\rtwo\nthree ", 1)};
  EXPECT_EQ(words.size(), 3U);
  EXPECT_EQ(words.at(0), "one");
  EXPECT_EQ(words.at(1), "two");
  EXPECT_EQ(words.at(2), "three");
}

TEST(diagnostics_on_one_line_are_ordered_by_message_then_context) {
  const sourcemeta::core::CLITestProblem first{
      .line = 1, .message = "a", .context = "z"};
  const sourcemeta::core::CLITestProblem second{
      .line = 1, .message = "b", .context = "a"};
  const sourcemeta::core::CLITestProblem third{
      .line = 1, .message = "b", .context = "b"};
  EXPECT_TRUE(first < second);
  EXPECT_FALSE(second < first);
  EXPECT_TRUE(second < third);
  EXPECT_FALSE(third < second);
  EXPECT_FALSE(first < first);
}

TEST(empty_and_unterminated_lines_round_trip) {
  for (const std::string_view input : {"", "one", "one\n", "\n"}) {
    const auto lines{sourcemeta::core::clitest_lines(input)};
    EXPECT_EQ(sourcemeta::core::clitest_join(lines.values, lines.terminated),
              input);
  }
  EXPECT_TRUE(sourcemeta::core::clitest_join({}).empty());
}

TEST(missing_inherited_binding_has_no_value) {
  EXPECT_FALSE(
      sourcemeta::core::clitest_inherited("SOURCEMETA_CLITEST_UNSET_FOR_TEST")
          .has_value());
}

TEST(absolute_paths_are_not_prefixed_by_the_sandbox) {
  const sourcemeta::core::CLITestEnvironment environment{.sandbox = "sandbox",
                                                         .bindings = {}};
  EXPECT_EQ(sourcemeta::core::clitest_resolve(environment, "/file", 1),
            std::filesystem::path{"/file"});
  const auto native{std::filesystem::current_path()};
  EXPECT_EQ(sourcemeta::core::clitest_resolve(environment, native.string(), 1),
            native);
}

TEST(suite_suffix_requires_a_nonempty_name) {
  EXPECT_EQ(sourcemeta::core::test_suite_from_path("_test.cc"), "_test");
  EXPECT_EQ(sourcemeta::core::test_suite_from_path("foo_test.cc"), "foo");
}

TEST(only_the_expected_value_has_a_line_break) {
  const auto difference{
      sourcemeta::core::test_stringify_difference("first", "first\nsecond")};
  EXPECT_TRUE(difference.contains("+second"));
  EXPECT_FALSE(difference.ends_with('\n'));
}

TEST(a_copy_cycle_is_not_itself_a_comparison) {
  EXPECT_FALSE(sourcemeta::core::clitest_asserted(
      "first", {}, {{"first", {"second"}}, {"second", {"first"}}}));
}

TEST(unrecognised_escape_in_double_quotes_keeps_the_backslash) {
  const auto words{sourcemeta::core::clitest_split_words(R"("a\qb")", 1)};
  EXPECT_EQ(words.at(0), R"(a\qb)");
}

TEST(variable_names_exclude_punctuation_between_upper_and_lower_case) {
  EXPECT_FALSE(sourcemeta::core::clitest_is_name_start('['));
}

TEST(absolute_parent_segments_stop_at_the_root) {
  EXPECT_EQ(sourcemeta::core::clitest_normalise_path("/a/../.."), "/");
  EXPECT_EQ(sourcemeta::core::clitest_normalise_path("//a/../.."), "//");
  EXPECT_EQ(sourcemeta::core::clitest_normalise_path("a/../.."), "..");
  EXPECT_EQ(sourcemeta::core::clitest_normalise_path("../../b"), "../../b");
}
