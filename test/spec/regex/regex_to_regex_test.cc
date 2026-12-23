#include <sourcemeta/core/regex.h>
#include <sourcemeta/core/test.h>

#include <cstddef> // std::size_t
#include <limits>  // std::numeric_limits
#include <string>  // std::string

TEST(valid_1) {
  const auto regex{sourcemeta::core::to_regex("^foo")};
  EXPECT_TRUE(regex.has_value());
}

TEST(deeply_nested_character_class_is_rejected) {
  const std::string pattern{std::string(100, '[') + std::string(100, ']')};
  EXPECT_FALSE(sourcemeta::core::to_regex(pattern).has_value());
}

TEST(invalid_1) {
  const auto regex{sourcemeta::core::to_regex("(abc")};
  EXPECT_FALSE(regex.has_value());
}

TEST(posix_character_class) {
  const auto regex{sourcemeta::core::to_regex("^[[:digit:]]+$")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(*regex, "123"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(*regex, "abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(posix_alpha_character_class) {
  const auto regex{sourcemeta::core::to_regex("^[[:alpha:]]+$")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(*regex, "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(*regex, "123"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(posix_class_in_osv_style_pattern) {
  const auto regex{
      sourcemeta::core::to_regex("^(AlmaLinux|Alpine)(:[[:digit:]]+)?")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(*regex, "AlmaLinux:9"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(*regex, "Alpine:3"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(*regex, "AlmaLinux"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(pcre_named_capture_group) {
  const auto regex{sourcemeta::core::to_regex("^(?P<year>[0-9]+)$")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(*regex, "2026"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(*regex, "abc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(pcre_possessive_quantifier) {
  const auto regex{sourcemeta::core::to_regex("^a*+b$")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(*regex, "aaab"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(*regex, "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(*regex, "aaa"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(pcre_backtracking_control_verb) {
  const auto regex{sourcemeta::core::to_regex("^(*COMMIT)abc$")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(*regex, "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(*regex, "xyz"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

// Turning the code generator off for a pattern leaves nothing compiled to
// enter, which sends reaching a verdict down the interpretive path
TEST(pcre_no_jit_control_verb) {
  const auto regex{sourcemeta::core::to_regex("(*NO_JIT)^a+$")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(*regex, "aaa"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(*regex, "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

// Asking that matching nothing count as no match at all has no effect, as the
// engine turns the request into a matching setting only on the way through the
// entry point that checks its arguments, which is not the one taken here. This
// pins what the engine does rather than what it documents, as the two disagree
//
// TODO: Expect no match on the empty subject once the engine either applies
// this on the path taken here or reports that a pattern asked for it, neither
// of which it does today. Neither standard this project targets can express
// the request, so nothing beyond this engine depends on it
TEST(pcre_notempty_control_verb) {
  const auto regex{sourcemeta::core::to_regex("(*NOTEMPTY)^a*$")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(*regex, "aaa"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(*regex, ""),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(pcre_unknown_escape) {
  const auto regex{sourcemeta::core::to_regex("\\Aabc$")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(*regex, "abc"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(*regex, "xabc"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(numbered_backreference) {
  const auto regex{sourcemeta::core::to_regex("^(a)\\1$")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(*regex, "aa"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(*regex, "ab"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(*regex, "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(unicode_brace_escape_with_leading_zeros) {
  const auto regex{sourcemeta::core::to_regex("^\\u{00000041}$")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(*regex, "A"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(*regex, "B"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(oversized_unicode_brace_escape_does_not_overflow) {
  // A digit run long enough to overflow a 32-bit accumulator must be handled
  // without undefined behavior
  const auto regex{sourcemeta::core::to_regex("\\u{FFFFFFFFFFFFFFFFFFFFFFFF}")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_named_group_uppercase_start) {
  EXPECT_TRUE(sourcemeta::core::to_regex("(?<Name>x)").has_value());
}

TEST(permissive_named_group_underscore_start) {
  EXPECT_TRUE(sourcemeta::core::to_regex("(?<_a>x)").has_value());
}

TEST(permissive_negated_unicode_property) {
  EXPECT_TRUE(sourcemeta::core::to_regex("\\P{Letter}").has_value());
}

TEST(optimise_for_match_keeps_the_noop_shortcut) {
  const auto regex{sourcemeta::core::to_regex(".*")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(
      std::holds_alternative<sourcemeta::core::RegexTypeNoop>(regex.value()));
}

TEST(without_optimise_for_match_the_noop_shortcut_is_skipped) {
  const auto regex{sourcemeta::core::to_regex(
      ".*", sourcemeta::core::RegexDialect::Permissive, false)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(
      std::holds_alternative<sourcemeta::core::RegexTypePCRE2>(regex.value()));
}

TEST(optimise_for_match_keeps_the_non_empty_shortcut) {
  const auto regex{sourcemeta::core::to_regex(".")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(std::holds_alternative<sourcemeta::core::RegexTypeNonEmpty>(
      regex.value()));
}

TEST(without_optimise_for_match_the_non_empty_shortcut_is_skipped) {
  const auto regex{sourcemeta::core::to_regex(
      ".", sourcemeta::core::RegexDialect::Permissive, false)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(
      std::holds_alternative<sourcemeta::core::RegexTypePCRE2>(regex.value()));
}

TEST(optimise_for_match_keeps_the_prefix_shortcut) {
  const auto regex{sourcemeta::core::to_regex("^foo")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(
      std::holds_alternative<sourcemeta::core::RegexTypePrefix>(regex.value()));
}

TEST(without_optimise_for_match_the_prefix_shortcut_is_skipped) {
  const auto regex{sourcemeta::core::to_regex(
      "^foo", sourcemeta::core::RegexDialect::Permissive, false)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(
      std::holds_alternative<sourcemeta::core::RegexTypePCRE2>(regex.value()));
}

TEST(optimise_for_match_keeps_the_range_shortcut) {
  const auto regex{sourcemeta::core::to_regex("^.{2,4}$")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(
      std::holds_alternative<sourcemeta::core::RegexTypeRange>(regex.value()));
}

TEST(without_optimise_for_match_the_range_shortcut_is_skipped) {
  const auto regex{sourcemeta::core::to_regex(
      "^.{2,4}$", sourcemeta::core::RegexDialect::Permissive, false)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(
      std::holds_alternative<sourcemeta::core::RegexTypePCRE2>(regex.value()));
}

TEST(without_optimise_for_match_an_invalid_range_is_still_rejected) {
  EXPECT_FALSE(
      sourcemeta::core::to_regex(
          "^.{4,2}$", sourcemeta::core::RegexDialect::Permissive, false)
          .has_value());
}

TEST(without_optimise_for_match_the_iregexp_dialect_is_unchanged) {
  const auto regex{sourcemeta::core::to_regex(
      "a", sourcemeta::core::RegexDialect::IRegexp, false)};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(
      std::holds_alternative<sourcemeta::core::RegexTypePCRE2>(regex.value()));
}

TEST(the_noop_shortcut_accepts_every_spelling) {
  EXPECT_TRUE(std::holds_alternative<sourcemeta::core::RegexTypeNoop>(
      sourcemeta::core::to_regex("(.*)").value()));
  EXPECT_TRUE(std::holds_alternative<sourcemeta::core::RegexTypeNoop>(
      sourcemeta::core::to_regex(R"([\s\S]*)").value()));
  EXPECT_TRUE(std::holds_alternative<sourcemeta::core::RegexTypeNoop>(
      sourcemeta::core::to_regex(R"(^[\s\S]*$)").value()));
}

TEST(the_non_empty_shortcut_accepts_every_spelling) {
  EXPECT_TRUE(std::holds_alternative<sourcemeta::core::RegexTypeNonEmpty>(
      sourcemeta::core::to_regex(".+").value()));
}

TEST(an_anchored_dot_star_is_an_unbounded_range) {
  const auto regex{sourcemeta::core::to_regex("^.*$")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(
      std::holds_alternative<sourcemeta::core::RegexTypeRange>(regex.value()));
  EXPECT_EQ(std::get<sourcemeta::core::RegexTypeRange>(regex.value()).first, 0);
  EXPECT_EQ(std::get<sourcemeta::core::RegexTypeRange>(regex.value()).second,
            std::numeric_limits<std::size_t>::max());
}

TEST(an_anchored_dot_star_group_is_an_unbounded_range) {
  const auto regex{sourcemeta::core::to_regex("^(.*)$")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(
      std::holds_alternative<sourcemeta::core::RegexTypeRange>(regex.value()));
  EXPECT_EQ(std::get<sourcemeta::core::RegexTypeRange>(regex.value()).first, 0);
  EXPECT_EQ(std::get<sourcemeta::core::RegexTypeRange>(regex.value()).second,
            std::numeric_limits<std::size_t>::max());
}

TEST(an_anchored_dot_plus_is_a_range_from_one) {
  const auto regex{sourcemeta::core::to_regex("^.+$")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(
      std::holds_alternative<sourcemeta::core::RegexTypeRange>(regex.value()));
  EXPECT_EQ(std::get<sourcemeta::core::RegexTypeRange>(regex.value()).first, 1);
  EXPECT_EQ(std::get<sourcemeta::core::RegexTypeRange>(regex.value()).second,
            std::numeric_limits<std::size_t>::max());
}

TEST(an_anchored_dot_plus_group_is_a_range_from_one) {
  const auto regex{sourcemeta::core::to_regex("^(.+)$")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_TRUE(
      std::holds_alternative<sourcemeta::core::RegexTypeRange>(regex.value()));
  EXPECT_EQ(std::get<sourcemeta::core::RegexTypeRange>(regex.value()).first, 1);
  EXPECT_EQ(std::get<sourcemeta::core::RegexTypeRange>(regex.value()).second,
            std::numeric_limits<std::size_t>::max());
}

TEST(a_range_shortcut_bound_past_the_size_type_is_rejected) {
  EXPECT_FALSE(
      sourcemeta::core::to_regex("^.{99999999999999999999,2}$").has_value());
  EXPECT_FALSE(
      sourcemeta::core::to_regex("^.{2,99999999999999999999}$").has_value());
}

TEST(permissive_class_hex_escape_without_digits) {
  const auto regex{sourcemeta::core::to_regex("[\\x]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_class_hex_escape_with_one_digit) {
  const auto regex{sourcemeta::core::to_regex("[\\x4]")};
  EXPECT_TRUE(regex.has_value());
}

TEST(permissive_class_hex_escape_with_a_non_hex_digit) {
  const auto regex{sourcemeta::core::to_regex("[\\xZZ]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_class_unicode_escape_without_digits) {
  const auto regex{sourcemeta::core::to_regex("[\\u]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_class_unicode_escape_with_an_unclosed_brace) {
  const auto regex{sourcemeta::core::to_regex("[\\u{41]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_class_unicode_escape_with_an_empty_brace) {
  const auto regex{sourcemeta::core::to_regex("[\\u{}]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_class_unicode_escape_with_four_non_hex_digits) {
  const auto regex{sourcemeta::core::to_regex("[\\uZZZZ]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_class_control_escape_without_a_letter) {
  const auto regex{sourcemeta::core::to_regex("[\\c]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_class_control_escape_with_a_digit) {
  const auto regex{sourcemeta::core::to_regex("[\\c1]")};
  EXPECT_TRUE(regex.has_value());
}

TEST(permissive_class_control_escape_with_a_lowercase_letter) {
  const auto regex{sourcemeta::core::to_regex("[\\ca]")};
  EXPECT_TRUE(regex.has_value());
}

TEST(permissive_unicode_escape_without_digits) {
  const auto regex{sourcemeta::core::to_regex("\\u")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_unicode_escape_with_an_unclosed_brace) {
  const auto regex{sourcemeta::core::to_regex("\\u{41")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_unicode_escape_with_a_non_hex_digit_in_the_brace) {
  const auto regex{sourcemeta::core::to_regex("\\u{4Z}")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_unicode_escape_with_one_digit) {
  const auto regex{sourcemeta::core::to_regex("\\u4")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_backreference_escape_without_a_name) {
  const auto regex{sourcemeta::core::to_regex("\\k")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_backreference_escape_without_an_angle_bracket) {
  const auto regex{sourcemeta::core::to_regex("\\ka")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_backreference_escape_with_an_unclosed_name) {
  const auto regex{sourcemeta::core::to_regex("(?<a>x)\\k<a")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_backreference_escape_with_an_empty_name) {
  const auto regex{sourcemeta::core::to_regex("\\k<>")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_property_escape_without_a_brace) {
  const auto regex{sourcemeta::core::to_regex("\\p")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_property_escape_with_a_single_letter_name) {
  const auto regex{sourcemeta::core::to_regex("\\pL")};
  EXPECT_TRUE(regex.has_value());
}

TEST(permissive_group_that_stops_after_its_question_mark) {
  const auto regex{sourcemeta::core::to_regex("(?")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_group_that_stops_after_its_angle_bracket) {
  const auto regex{sourcemeta::core::to_regex("(?<")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_group_name_starting_with_a_digit) {
  const auto regex{sourcemeta::core::to_regex("(?<1a>x)")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_group_name_starting_with_a_dollar_sign) {
  const auto regex{sourcemeta::core::to_regex("(?<$a>x)")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_plus_at_the_start_of_the_pattern) {
  const auto regex{sourcemeta::core::to_regex("+a")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_class_that_never_closes) {
  const auto regex{sourcemeta::core::to_regex("[abc")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_closing_bracket_on_its_own) {
  const auto regex{sourcemeta::core::to_regex("a]b")};
  EXPECT_TRUE(regex.has_value());
}

TEST(permissive_class_with_a_closing_bracket_inside_a_nested_one) {
  const auto regex{sourcemeta::core::to_regex("[[a]]")};
  EXPECT_TRUE(regex.has_value());
}

TEST(permissive_set_difference_with_a_hex_escape_without_digits) {
  const auto regex{sourcemeta::core::to_regex("[\\x--a]")};
  EXPECT_TRUE(regex.has_value());
}

TEST(permissive_set_difference_with_a_hex_escape_with_a_non_hex_digit) {
  const auto regex{sourcemeta::core::to_regex("[\\xZZ--a]")};
  EXPECT_TRUE(regex.has_value());
}

TEST(permissive_set_difference_with_a_unicode_escape_without_digits) {
  const auto regex{sourcemeta::core::to_regex("[\\u--a]")};
  EXPECT_TRUE(regex.has_value());
}

TEST(permissive_set_difference_with_an_unclosed_brace_escape) {
  const auto regex{sourcemeta::core::to_regex("[\\u{41--a]")};
  EXPECT_TRUE(regex.has_value());
}

TEST(permissive_set_difference_with_an_empty_brace_escape) {
  const auto regex{sourcemeta::core::to_regex("[\\u{}--a]")};
  EXPECT_TRUE(regex.has_value());
}

TEST(permissive_set_difference_with_four_non_hex_digits) {
  const auto regex{sourcemeta::core::to_regex("[\\uZZZZ--a]")};
  EXPECT_TRUE(regex.has_value());
}

// The dash a control escape takes is not a dash an operator is written with,
// so the class is left naming a range that descends from the code point the
// escape stands for, and a range the wrong way round is turned away
TEST(permissive_set_difference_with_a_control_escape_without_a_letter) {
  const auto regex{sourcemeta::core::to_regex("[\\c--a]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_set_difference_with_a_control_escape_with_a_digit) {
  const auto regex{sourcemeta::core::to_regex("[\\c1--a]")};
  EXPECT_TRUE(regex.has_value());
}

TEST(permissive_set_difference_with_a_control_escape) {
  const auto regex{sourcemeta::core::to_regex("[\\cA--a]")};
  EXPECT_TRUE(regex.has_value());
}

TEST(permissive_set_difference_with_a_brace_escape_beyond_ascii) {
  const auto regex{sourcemeta::core::to_regex("[\\u{100}--a]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_set_difference_with_a_brace_escape_beyond_the_last_code_point) {
  const auto regex{sourcemeta::core::to_regex("[\\u{110000}--a]")};
  EXPECT_TRUE(regex.has_value());
}

TEST(permissive_set_difference_with_an_escape_beyond_ascii) {
  const auto regex{sourcemeta::core::to_regex("[\\u00FF--a]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_set_difference_with_a_shorthand_operand) {
  const auto regex{sourcemeta::core::to_regex("[\\d--a]")};
  EXPECT_TRUE(regex.has_value());
}

TEST(permissive_set_difference_of_two_nested_brackets) {
  const auto regex{sourcemeta::core::to_regex("[[abc]--[b]]")};
  EXPECT_TRUE(regex.has_value());
}

TEST(permissive_set_operations_that_do_not_agree) {
  const auto regex{sourcemeta::core::to_regex("[[abc]--[b]&&[a]]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_set_difference_with_a_range_ending_in_an_escape) {
  const auto regex{sourcemeta::core::to_regex("[a-\\u{100}--b]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_set_difference_that_removes_everything) {
  const auto regex{sourcemeta::core::to_regex("[a--a]")};
  EXPECT_TRUE(regex.has_value());
}

TEST(permissive_set_difference_with_a_non_hex_digit_in_a_brace_escape) {
  const auto regex{sourcemeta::core::to_regex("[\\u{4Z}--a]")};
  EXPECT_TRUE(regex.has_value());
}

TEST(permissive_set_difference_with_three_hex_digits) {
  const auto regex{sourcemeta::core::to_regex("[\\u004--a]")};
  EXPECT_TRUE(regex.has_value());
}

TEST(permissive_set_difference_with_a_control_escape_beyond_the_letters) {
  const auto regex{sourcemeta::core::to_regex("[\\c{--a]")};
  EXPECT_TRUE(regex.has_value());
}

// A shorthand stands for a class of its own, so it cannot close a range
TEST(permissive_set_difference_with_a_shorthand_closing_a_range) {
  const auto regex{sourcemeta::core::to_regex("[a-\\d--b]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_set_difference_with_a_bracket_left_open_by_its_operand) {
  const auto regex{sourcemeta::core::to_regex("[[a]]--[b]]")};
  EXPECT_TRUE(regex.has_value());
}

TEST(permissive_class_with_a_nested_bracket_after_a_character) {
  const auto regex{sourcemeta::core::to_regex("[x[a]]")};
  EXPECT_TRUE(regex.has_value());
}

TEST(permissive_set_difference_with_a_dash_closing_its_operand) {
  const auto regex{sourcemeta::core::to_regex("[[a-]--[b]]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_class_left_open_by_a_trailing_backslash) {
  const auto regex{sourcemeta::core::to_regex("[[a]--[b\\")};
  EXPECT_TRUE(regex.has_value());
}

TEST(permissive_bracketed_operand_with_a_hex_escape_without_digits) {
  const auto regex{sourcemeta::core::to_regex("[[\\x]--[a]]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_bracketed_operand_with_a_hex_escape_with_a_non_hex_digit) {
  const auto regex{sourcemeta::core::to_regex("[[\\xZZ]--[a]]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_bracketed_operand_with_a_unicode_escape_without_digits) {
  const auto regex{sourcemeta::core::to_regex("[[\\u]--[a]]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_bracketed_operand_with_an_unclosed_brace_escape) {
  const auto regex{sourcemeta::core::to_regex("[[\\u{41]--[a]]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_bracketed_operand_with_three_hex_digits) {
  const auto regex{sourcemeta::core::to_regex("[[\\u004]--[a]]")};
  EXPECT_FALSE(regex.has_value());
}

// The bracket a control escape takes is not the bracket that closes the
// operand, so the operand is left open and is read as far as the content
// reaches, which is how every class left open here is read
TEST(permissive_bracketed_operand_with_a_control_escape_without_a_letter) {
  const auto regex{sourcemeta::core::to_regex("[[\\c]--[a]]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\x1D"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "]"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

// A control escape naming a code point that is not printable is one the engine
// this translates for turns away, so a class carrying one is declined whether
// a set operation forces the rewrite or the class is handed over as written
// (pcre2pattern, Non-printing characters)
TEST(permissive_operand_with_a_control_escape_below_the_printable_range) {
  const auto regex{sourcemeta::core::to_regex("[\\c\t--a]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_operand_with_a_control_escape_above_the_printable_range) {
  const auto regex{sourcemeta::core::to_regex("[\\c\x7F--a]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_bracketed_operand_with_a_control_escape_below_the_range) {
  const auto regex{sourcemeta::core::to_regex("[[\\c\t]--[a]]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_bracketed_operand_with_a_control_escape_above_the_range) {
  const auto regex{sourcemeta::core::to_regex("[[\\c\x7F]--[a]]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_bracketed_operand_with_a_control_escape_with_a_digit) {
  const auto regex{sourcemeta::core::to_regex("[[\\c1]--[a]]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "q"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "1"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

// A class whose content merely carries the two characters of a set operator
// without one standing in it is handed over as it was written
TEST(permissive_class_with_an_escaped_dash_before_a_range) {
  const auto regex{sourcemeta::core::to_regex("[a\\--b]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "-"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "Z"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), " "),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(permissive_class_with_three_intersection_operands) {
  const auto regex{sourcemeta::core::to_regex("[[a-z]&&[b-y]&&[c-x]]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "x"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "y"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(permissive_class_with_three_subtraction_operands) {
  const auto regex{sourcemeta::core::to_regex("[[a-z]--[b]--[c]]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "d"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

// One class carries one kind of operator, so a class naming two of them names
// no set this can work out
TEST(permissive_class_mixing_intersection_and_subtraction) {
  const auto regex{sourcemeta::core::to_regex("[[a-z]&&[b-y]--[c]]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_class_intersected_with_a_bare_shorthand) {
  const auto regex{sourcemeta::core::to_regex("[[a-z]&&\\d]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "5"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(permissive_class_operand_with_an_unknown_escape) {
  const auto regex{sourcemeta::core::to_regex("[[a-z]&&[\\q]]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_class_operand_carrying_a_pipe) {
  const auto regex{sourcemeta::core::to_regex("[[a-z]&&[|]]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_class_operand_ending_in_a_dash) {
  const auto regex{sourcemeta::core::to_regex("[[a-z]&&[a-]]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_class_operand_without_brackets_carrying_a_range) {
  const auto regex{sourcemeta::core::to_regex("[[a-z]&&a-b]")};
  EXPECT_FALSE(regex.has_value());
}

// The set a class is expanded into reaches as far as the last ASCII code
// point, so a member named past it cannot be carried and the rewrite is
// declined rather than handing back a class that turns such input away
TEST(permissive_class_operand_naming_a_code_point_past_ascii) {
  const auto regex{sourcemeta::core::to_regex("[[a-z]&&[\\u{1F600}]]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_class_range_ending_past_ascii) {
  const auto regex{sourcemeta::core::to_regex("[[a-z]&&[a-\\u{1F600}]]")};
  EXPECT_FALSE(regex.has_value());
}

// A value past the last code point names no character at all, so it is read
// the way anything malformed is rather than reported as uncarriable
TEST(permissive_class_operand_naming_a_value_past_every_code_point) {
  const auto regex{sourcemeta::core::to_regex("[[a-z]&&[\\u{110000}]]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "u"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(permissive_class_range_opening_on_a_control_escape) {
  const auto regex{sourcemeta::core::to_regex("[[a-c]&&[\\cA-c]]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "d"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(permissive_class_range_of_hexadecimal_escapes) {
  const auto regex{sourcemeta::core::to_regex("[[a-z]&&[\\x61-\\x63]]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "d"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(permissive_class_range_of_four_digit_escapes) {
  const auto regex{sourcemeta::core::to_regex("[[a-z]&&[\\u0061-\\u0063]]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "d"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(permissive_class_range_of_braced_escapes) {
  const auto regex{sourcemeta::core::to_regex("[[a-z]&&[\\u{41}-\\u{43}]]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "B"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(permissive_class_operand_carrying_an_escaped_bracket) {
  const auto regex{sourcemeta::core::to_regex("[[a-z]&&[\\]]]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "]"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(permissive_class_operand_with_an_empty_braced_escape) {
  const auto regex{sourcemeta::core::to_regex("[[a-z]&&[\\u{}]]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(permissive_class_operand_with_a_braced_escape_of_no_hex_digits) {
  const auto regex{sourcemeta::core::to_regex("[[a-z]&&[\\u{ZZ}]]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_class_operand_with_a_four_digit_escape_of_no_hex_digits) {
  const auto regex{sourcemeta::core::to_regex("[[a-z]&&[\\uZZZZ]]")};
  EXPECT_FALSE(regex.has_value());
}

// The two operands name no member in common, so what is left is a class that
// turns everything away rather than one that cannot be written down
TEST(permissive_class_operand_with_a_control_escape_of_no_letter) {
  const auto regex{sourcemeta::core::to_regex("[[a-z]&&[\\c{]]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), ";"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "{"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(permissive_class_operand_with_a_lowercase_control_escape) {
  const auto regex{sourcemeta::core::to_regex("[[a-z]&&[\\cz]]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "z"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

// Two classes standing side by side name the union of what each holds
TEST(permissive_class_holding_two_classes_without_an_operator) {
  const auto regex{sourcemeta::core::to_regex("[[a-z][A-Z]]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "A"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(permissive_class_whose_operand_carries_a_set_operator_of_its_own) {
  const auto regex{sourcemeta::core::to_regex("[[[a-z]--[b]]&&[a-c]]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(permissive_class_nested_operand_mixing_two_operators) {
  const auto regex{sourcemeta::core::to_regex("[[x][a&&b--c]]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_class_intersected_with_its_own_complement) {
  const auto regex{sourcemeta::core::to_regex("[[a-z]&&[^a-z]]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "0"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(permissive_class_operand_ending_in_a_lone_backslash) {
  const auto regex{sourcemeta::core::to_regex("[[a-z]&&a\\]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(permissive_class_bracketed_operand_ending_in_a_lone_backslash) {
  const auto regex{sourcemeta::core::to_regex("[[a-z]&&[a\\]]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

// A shorthand class stands for no single code point, so one closing a range
// is read as a member of its own alongside the dash before it
TEST(permissive_class_range_closed_by_a_shorthand) {
  const auto regex{sourcemeta::core::to_regex("[[a-z]&&[a-\\d]]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(permissive_class_operand_without_brackets_ending_in_a_dash) {
  const auto regex{sourcemeta::core::to_regex("[[a-z]&&b-]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(permissive_class_operand_without_brackets_opening_on_a_dash) {
  const auto regex{sourcemeta::core::to_regex("[[a-z]&&-b]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(permissive_class_operand_that_is_an_opening_bracket_alone) {
  const auto regex{sourcemeta::core::to_regex("[[a-z]&&[b")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "b"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

// A class left unterminated is handed over as it stands, which is turned down
// where it names a range the wrong way round
TEST(permissive_unterminated_class_naming_a_descending_range) {
  const auto regex{sourcemeta::core::to_regex("[[a--b")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_unterminated_class_ending_in_a_lone_backslash) {
  const auto regex{sourcemeta::core::to_regex("[[a--\\x")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_unterminated_standard_class) {
  const auto regex{sourcemeta::core::to_regex("[a")};
  EXPECT_FALSE(regex.has_value());
}

// A possessive quantifier belongs to PCRE rather than ECMA-262, and is handed
// over as it stands
TEST(permissive_possessive_quantifier_on_a_plus) {
  const auto regex{sourcemeta::core::to_regex("a++")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("a++"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "aa"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(permissive_possessive_quantifier_on_an_optional) {
  const auto regex{sourcemeta::core::to_regex("a?+")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("a?+"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
}

// A closing brace that no quantifier opened is a character of its own, so the
// quantifier after it is nothing possessive
TEST(permissive_plus_after_a_brace_that_opens_nothing) {
  const auto regex{sourcemeta::core::to_regex("12}+")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "12}}"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(permissive_plus_after_a_brace_whose_bound_opens_nothing) {
  const auto regex{sourcemeta::core::to_regex("2,3}+")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "2,3}"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(permissive_plus_after_a_brace_quantifier_whose_brace_is_escaped) {
  const auto regex{sourcemeta::core::to_regex("a\\{2}+")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a{2}"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(permissive_escaped_opening_bracket_outside_a_class) {
  const auto regex{sourcemeta::core::to_regex("a\\[b]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a[b]"),
            sourcemeta::core::RegexMatchResult::Match);
}

TEST(permissive_group_indicator_at_the_end_of_the_pattern) {
  const auto regex{sourcemeta::core::to_regex("a(")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_group_extension_whose_name_opens_on_no_letter) {
  const auto regex{sourcemeta::core::to_regex("(?<{a>b)")};
  EXPECT_FALSE(regex.has_value());
}

// An escape of a character that ECMA-262 does not name is handed over as it
// stands, which PCRE reads as that character
TEST(permissive_escaped_space) {
  const auto regex{sourcemeta::core::to_regex("a\\ b")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_FALSE(sourcemeta::core::is_regex_ecma("a\\ b"));
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a b"),
            sourcemeta::core::RegexMatchResult::Match);
}

// An intersection chains only with further intersections and a subtraction
// only with further subtractions, so the kinds cannot be mixed however far
// into the class the second kind stands
TEST(permissive_class_mixing_two_subtractions_and_an_intersection) {
  const auto regex{sourcemeta::core::to_regex("[a--b--c&&d]")};
  EXPECT_FALSE(regex.has_value());
}

TEST(permissive_class_mixing_two_intersections_and_a_subtraction) {
  const auto regex{sourcemeta::core::to_regex("[a&&b&&c--d]")};
  EXPECT_FALSE(regex.has_value());
}

// A control escape takes whatever character stands after the letter it is
// written with, so a character that a set operator or a class boundary is
// written with belongs to the escape where it stands there, and the scan that
// looks for one of those steps over the escape whole rather than reading the
// character it took (pcre2pattern, Non-printing characters)
TEST(permissive_control_escape_taking_the_first_of_two_ampersands) {
  const auto regex{sourcemeta::core::to_regex("[\\c&&a]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "f"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "&"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

// The same escape stands for the same member where no operator follows it, so
// the two readings of the class agree on what the escape names
TEST(permissive_control_escape_taking_a_lone_ampersand) {
  const auto regex{sourcemeta::core::to_regex("[\\c&x]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "f"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "x"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "&"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "c"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

// An operator that survives the escape being stepped over is an operator, so
// what the escape names is intersected with the other operand rather than
// standing alongside it
TEST(permissive_control_escape_taking_an_opening_bracket) {
  const auto regex{sourcemeta::core::to_regex("[\\c[&&a]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\x1B"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "&"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "["),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(permissive_control_escape_taking_a_closing_bracket) {
  const auto regex{sourcemeta::core::to_regex("[\\c]&&a]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\x1D"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "&"),
            sourcemeta::core::RegexMatchResult::NoMatch);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "]"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

// A class that holds a control escape and stands alone is handed over as it
// was written, and the engine it is handed to takes the escape the same way,
// so a bracket the escape took does not close the class there either
TEST(permissive_control_escape_taking_a_closing_bracket_without_an_operator) {
  const auto regex{sourcemeta::core::to_regex("[\\c]a]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\x1D"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "]"),
            sourcemeta::core::RegexMatchResult::NoMatch);
}

TEST(permissive_control_escape_taking_an_opening_bracket_without_an_operator) {
  const auto regex{sourcemeta::core::to_regex("[\\c[a]")};
  EXPECT_TRUE(regex.has_value());
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "\x1B"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "a"),
            sourcemeta::core::RegexMatchResult::Match);
  EXPECT_EQ(sourcemeta::core::matches(regex.value(), "["),
            sourcemeta::core::RegexMatchResult::NoMatch);
}
