#include <sourcemeta/core/regex.h>
#include <sourcemeta/core/test.h>

#include <cstddef>     // std::size_t
#include <string>      // std::string
#include <string_view> // std::string_view

struct RegexECMA {
  std::string_view name;
  std::string_view value;
  bool expected;
};

TEST_TABLE(
    RegexECMA,
    {.name = "suite_valid_basic", .value = "([abc])+\\s+$", .expected = true},
    {.name = "suite_invalid_unclosed_paren",
     .value = "^(abc]",
     .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "suite_invalid_perl_extension_alarm",
     .value = "\\a",
     .expected = false},
    {.name = "valid_empty", .value = "", .expected = true},
    {.name = "valid_anchor_start", .value = "^foo", .expected = true},
    {.name = "valid_anchor_end", .value = "foo$", .expected = true},
    {.name = "valid_anchor_both", .value = "^foo$", .expected = true},
    {.name = "valid_character_class", .value = "[abc]", .expected = true},
    {.name = "valid_negated_class", .value = "[^abc]", .expected = true},
    {.name = "valid_range_class", .value = "[a-z]", .expected = true},
    {.name = "invalid_unclosed_class", .value = "[abc", .expected = false},
    {.name = "valid_empty_class", .value = "[]", .expected = true},
    {.name = "valid_empty_class_negated", .value = "[^]", .expected = true},
    {.name = "valid_digit_escape", .value = "\\d", .expected = true},
    {.name = "valid_word_escape", .value = "\\w", .expected = true},
    {.name = "valid_space_escape", .value = "\\s", .expected = true},
    {.name = "valid_word_boundary", .value = "\\bfoo\\b", .expected = true},
    {.name = "valid_newline_escape", .value = "\\n", .expected = true},
    {.name = "valid_tab_escape", .value = "\\t", .expected = true},
    {.name = "valid_carriage_return_escape", .value = "\\r", .expected = true},
    {.name = "valid_form_feed_escape", .value = "\\f", .expected = true},
    {.name = "valid_vertical_tab_escape", .value = "\\v", .expected = true},
    {.name = "valid_null_escape", .value = "\\0", .expected = true},
    {.name = "valid_hex_escape", .value = "\\x41", .expected = true},
    {.name = "valid_unicode_4digit", .value = "\\u0041", .expected = true},
    {.name = "valid_unicode_braced", .value = "\\u{1F600}", .expected = true},

    // Without a Unicode reading Annex B of ECMA-262 has Node take this
    // literally
    {.name = "valid_unicode_braced_out_of_range",
     .value = "\\u{110000}",
     .expected = false},
    {.name = "valid_control_escape", .value = "\\cA", .expected = true},
    {.name = "valid_unicode_property",
     .value = "\\p{Letter}",
     .expected = true},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "invalid_alarm_escape", .value = "\\a", .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "invalid_escape_e", .value = "\\e", .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "invalid_escape_h", .value = "\\h", .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "invalid_escape_q", .value = "\\q", .expected = false},
    {.name = "valid_quantifier_star", .value = "a*", .expected = true},
    {.name = "valid_quantifier_plus", .value = "a+", .expected = true},
    {.name = "valid_quantifier_optional", .value = "a?", .expected = true},
    {.name = "valid_quantifier_range", .value = "a{2,5}", .expected = true},
    {.name = "valid_quantifier_exact", .value = "a{3}", .expected = true},
    {.name = "valid_quantifier_open", .value = "a{3,}", .expected = true},
    {.name = "invalid_quantifier_reversed",
     .value = "a{5,2}",
     .expected = false},
    {.name = "invalid_quantifier_no_target", .value = "+", .expected = false},
    {.name = "valid_group", .value = "(foo)", .expected = true},
    {.name = "valid_non_capturing_group", .value = "(?:foo)", .expected = true},
    {.name = "valid_alternation", .value = "foo|bar", .expected = true},
    {.name = "invalid_unclosed_group", .value = "(foo", .expected = false},
    {.name = "invalid_unopened_group", .value = "foo)", .expected = false},
    {.name = "valid_lookahead", .value = "foo(?=bar)", .expected = true},
    {.name = "valid_negative_lookahead",
     .value = "foo(?!bar)",
     .expected = true},
    {.name = "valid_lookbehind", .value = "(?<=foo)bar", .expected = true},
    {.name = "valid_negative_lookbehind",
     .value = "(?<!foo)bar",
     .expected = true},
    {.name = "invalid_possessive_range_quantifier",
     .value = "a{2,3}+",
     .expected = false},
    {.name = "invalid_possessive_exact_quantifier",
     .value = "a{3}+",
     .expected = false},
    {.name = "invalid_possessive_open_quantifier",
     .value = "a{3,}+",
     .expected = false},

    // Node reads a brace outside a quantifier as literal text through Annex B
    {.name = "invalid_plus_after_unescaped_brace",
     .value = "a}+",
     .expected = false},

    // Node reads a brace outside a quantifier as literal text through Annex B
    {.name = "invalid_plus_after_escaped_brace_quantifier",
     .value = "a\\{2,3}+",
     .expected = false},
    {.name = "valid_variable_width_lookbehind",
     .value = "(?<=a+)b",
     .expected = true},
    {.name = "valid_variable_width_negative_lookbehind",
     .value = "(?<!a+)b",
     .expected = true},
    {.name = "valid_bounded_variable_width_lookbehind",
     .value = "(?<=a{2,5})b",
     .expected = true},
    {.name = "valid_nested_variable_width_lookbehind",
     .value = "(?<=(?<=a)b)c",
     .expected = true},
    {.name = "valid_dot_star", .value = ".*", .expected = true},
    {.name = "valid_anchored_dot_star", .value = "^.*$", .expected = true},
    {.name = "valid_dot_plus", .value = ".+", .expected = true},
    {.name = "valid_single_dot", .value = ".", .expected = true},
    {.name = "valid_uuid_pattern",
     .value = "^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$",
     .expected = true},
    {.name = "valid_email_loose",
     .value = "^[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\\.[A-Za-z]{2,}$",
     .expected = true},
    {.name = "valid_iso_date",
     .value = "^\\d{4}-\\d{2}-\\d{2}$",
     .expected = true},
    {.name = "valid_named_group", .value = "(?<name>foo)", .expected = true},
    // A joiner carries no category that would continue an identifier, so a
    // group name admits each of the two by name rather than by category
    {.name = "valid_named_group_holding_a_zero_width_non_joiner",
     .value = "(?<a\\u200Cb>x)",
     .expected = true},
    {.name = "valid_named_group_holding_a_zero_width_joiner",
     .value = "(?<a\\u200Db>x)",
     .expected = true},
    {.name = "valid_named_backreference",
     .value = "(?<name>foo)\\k<name>",
     .expected = true},
    {.name = "invalid_python_named_group",
     .value = "(?P<name>foo)",
     .expected = false},
    {.name = "invalid_atomic_group", .value = "(?>foo)", .expected = false},
    {.name = "invalid_inline_option_group",
     .value = "(?i)foo",
     .expected = false},
    {.name = "valid_inline_option_scoped",
     .value = "(?i:foo)",
     .expected = true},
    {.name = "invalid_branch_reset_group",
     .value = "(?|a|b)",
     .expected = false},
    {.name = "invalid_conditional_group",
     .value = "(?(1)yes|no)",
     .expected = false},
    {.name = "invalid_subroutine_call", .value = "(?&name)", .expected = false},
    {.name = "invalid_recursion", .value = "(?R)", .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "invalid_backreference_uppercase_k",
     .value = "foo\\Kbar",
     .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "invalid_line_break_escape", .value = "\\R", .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "invalid_quote_sequence", .value = "\\Qfoo\\E", .expected = false},
    {.name = "posix_class_alpha_reads_as_a_nested_class",
     .value = "[[:alpha:]]",
     .expected = true},
    {.name = "invalid_possessive_quantifier",
     .value = "a*+",
     .expected = false},
    {.name = "invalid_backtracking_control",
     .value = "(*FAIL)",
     .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "invalid_perl_g_backreference",
     .value = "(foo)\\g{1}",
     .expected = false},
    {.name = "valid_literal_open_bracket_colon_in_class",
     .value = "[[:abc]",
     .expected = true},
    {.name = "valid_literal_colon_inside_class",
     .value = "[a:b]",
     .expected = true},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "invalid_unterminated_named_backreference",
     .value = "\\k<name",
     .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "invalid_empty_named_backreference",
     .value = "\\k<>",
     .expected = false},
    {.name = "atomic_atomic_group", .value = "(?>abc)", .expected = false},
    {.name = "atomic_atomic_alternation",
     .value = "(?>a|ab)c",
     .expected = false},
    {.name = "backref_ecma_named_backref",
     .value = "(?<n>a)\\k<n>",
     .expected = true},
    {.name = "backref_net_named_backref",
     .value = "(?<n>a)\\k'n'",
     .expected = false},
    {.name = "backref_python_named_backref",
     .value = "(?P<n>a)(?P=n)",
     .expected = false},
    {.name = "backref_numeric_backref", .value = "(a)\\1", .expected = true},
    {.name = "backref_forward_numeric_backref",
     .value = "\\1(a)",
     .expected = true},
    {.name = "class_uprop_in_class", .value = "[\\p{L}]", .expected = true},
    {.name = "class_v_flag_intersection", .value = "[a&&b]", .expected = true},
    {.name = "class_reversed_range", .value = "[z-a]", .expected = false},
    {.name = "class_trailing_dash", .value = "[a-]", .expected = true},
    {.name = "class_leading_dash", .value = "[-a]", .expected = true},
    {.name = "class_backspace_in_class", .value = "[\\b]", .expected = true},
    {.name = "comment_comment_group",
     .value = "(?#comment)a",
     .expected = false},
    {.name = "comment_mid_comment", .value = "a(?#c)b", .expected = false},
    {.name = "comment_cut_off_by_the_end_of_the_pattern",
     .value = "^a(?#abc",
     .expected = false},
    {.name = "conditional_numeric_conditional",
     .value = "(?(1)a|b)",
     .expected = false},
    {.name = "conditional_named_conditional",
     .value = "(?(name)a|b)",
     .expected = false},
    {.name = "conditional_assertion_conditional",
     .value = "(?(?=x)a|b)",
     .expected = false},
    {.name = "conditional_conditional_no_else",
     .value = "(?(1)a)",
     .expected = false},
    {.name = "escape_uprop", .value = "\\p{L}", .expected = true},
    {.name = "escape_neg_uprop", .value = "\\P{L}", .expected = true},
    {.name = "escape_script_prop",
     .value = "\\p{Script=Greek}",
     .expected = true},
    {.name = "escape_binary_prop",
     .value = "\\p{Alphabetic}",
     .expected = true},
    {.name = "escape_general_category_prop",
     .value = "\\p{General_Category=Lu}",
     .expected = true},
    {.name = "escape_general_category_alias_prop",
     .value = "\\p{gc=Lu}",
     .expected = true},
    {.name = "escape_general_category_long_value_prop",
     .value = "\\p{gc=Uppercase_Letter}",
     .expected = true},
    {.name = "escape_negated_general_category_prop",
     .value = "\\P{gc=Lu}",
     .expected = true},
    {.name = "escape_general_category_prop_in_class",
     .value = "[\\p{gc=Lu}]",
     .expected = true},

    // Without a Unicode reading Annex B of ECMA-262 has Node take this
    // literally
    {.name = "escape_general_category_prop_unknown_value",
     .value = "\\p{gc=NotAProperty}",
     .expected = false},

    // Without a Unicode reading Annex B of ECMA-262 has Node take this
    // literally
    {.name = "escape_general_category_prop_empty_value",
     .value = "\\p{gc=}",
     .expected = false},
    {.name = "escape_cased_letter_prop",
     .value = "\\p{Cased_Letter}",
     .expected = true},
    {.name = "escape_combining_mark_prop",
     .value = "\\p{Combining_Mark}",
     .expected = true},
    {.name = "escape_surrogate_prop",
     .value = "\\p{Surrogate}",
     .expected = true},
    {.name = "escape_punct_prop", .value = "\\p{punct}", .expected = true},
    {.name = "escape_cntrl_prop", .value = "\\p{cntrl}", .expected = true},
    {.name = "escape_uxxxx", .value = "A", .expected = true},
    {.name = "escape_escaped_slash", .value = "\\/", .expected = true},
    {.name = "inline_flag_flag_i", .value = "(?i)abc", .expected = false},
    {.name = "inline_flag_flags_ims", .value = "(?ims)abc", .expected = false},
    {.name = "inline_flag_flag_u", .value = "(?u)abc", .expected = false},
    {.name = "inline_flag_scoped_flag_on",
     .value = "(?i:abc)",
     .expected = true},
    {.name = "inline_flag_scoped_flag_off",
     .value = "(?-i:abc)",
     .expected = true},
    {.name = "inline_flag_scoped_on_off",
     .value = "(?i-s:abc)",
     .expected = true},
    {.name = "inline_flag_verbose_extended",
     .value = "(?x) a b c",
     .expected = false},
    {.name = "inline_flag_inline_flag_in_group",
     .value = "(?P<n>(?i)a)",
     .expected = false},
    {.name = "inline_flag_cut_off_by_the_end_of_the_pattern",
     .value = "^a(?im",
     .expected = false},
    {.name = "inline_flag_scoped_uppercase_flag",
     .value = "^(?U:.)$",
     .expected = false},
    {.name = "inline_flag_scoped_flag_run_holding_a_brace",
     .value = "^(?{a)$",
     .expected = false},
    {.name = "inline_flag_scoped_flag_run_holding_a_bracket",
     .value = "^(?[a)$",
     .expected = false},
    {.name = "lookaround_lookahead", .value = "(?=x)", .expected = true},
    {.name = "lookaround_neg_lookahead", .value = "(?!x)", .expected = true},
    {.name = "lookaround_fixed_lookbehind",
     .value = "(?<=x)",
     .expected = true},
    {.name = "lookaround_neg_lookbehind", .value = "(?<!x)", .expected = true},
    {.name = "lookaround_group_in_lookbehind",
     .value = "(?<=(?:ab)+)c",
     .expected = true},
    {.name = "misc_branch_reset", .value = "(?|(a)|(b))", .expected = false},
    {.name = "misc_pcre_callout", .value = "(?C1)", .expected = false},
    {.name = "misc_pcre_control_verb_notempty",
     .value = "(*NOTEMPTY)^a*$",
     .expected = false},
    {.name = "misc_pcre_control_verb_notempty_atstart",
     .value = "(*NOTEMPTY_ATSTART)^a*$",
     .expected = false},
    {.name = "misc_pcre_control_verb_no_jit",
     .value = "(*NO_JIT)^a+$",
     .expected = false},
    {.name = "misc_non_capturing_control",
     .value = "(?:abc)",
     .expected = true},
    {.name = "misc_unclosed_group", .value = "(?P<n>abc", .expected = false},
    {.name = "misc_unmatched_close", .value = "abc)", .expected = false},
    {.name = "misc_trailing_alternation", .value = "a|", .expected = true},
    {.name = "misc_leading_alternation", .value = "|a", .expected = true},
    {.name = "misc_empty_named_group", .value = "(?<n>)", .expected = true},
    {.name = "misc_escaped_backslash_control_valid",
     .value = "\\\\",
     .expected = true},
    {.name = "misc_unclosed_class", .value = "[a", .expected = false},
    {.name = "misc_lone_open", .value = "(", .expected = false},
    {.name = "named_group_ecma_named_group",
     .value = "(?<name>x)",
     .expected = true},
    {.name = "named_group_python_pcre_named_group",
     .value = "(?P<name>x)",
     .expected = false},
    {.name = "named_group_net_named_group",
     .value = "(?'name'x)",
     .expected = false},
    {.name = "named_group_duplicate_name_ecma_v_flag_allows_in_alternati",
     .value = "(?<n>a)(?<n>b)",
     .expected = false},
    {.name = "named_group_digit_leading_name",
     .value = "(?<1a>x)",
     .expected = false},
    {.name = "named_group_empty_name", .value = "(?<>x)", .expected = false},
    {.name = "possessive_possessive", .value = "a++", .expected = false},
    {.name = "possessive_possessive_2", .value = "a?+", .expected = false},
    {.name = "quantifier_reversed_interval",
     .value = "a{2,1}",
     .expected = false},
    {.name = "quantifier_open_upper_control",
     .value = "a{2,}",
     .expected = true},
    {.name = "quantifier_exact_at_pcre2_limit",
     .value = "a{65535}",
     .expected = true},
    {.name = "quantifier_exact_past_pcre2_limit",
     .value = "a{65536}",
     .expected = true},
    {.name = "quantifier_exact_past_unsigned_range",
     .value = "a{4294967295}",
     .expected = true},
    {.name = "quantifier_exact_padded_past_pcre2_limit",
     .value = "a{0000070000}",
     .expected = true},
    {.name = "quantifier_interval_past_pcre2_limit",
     .value = "a{1,99999}",
     .expected = true},
    {.name = "quantifier_open_past_pcre2_limit",
     .value = "a{99999,}",
     .expected = true},
    {.name = "quantifier_reversed_interval_past_pcre2_limit",
     .value = "a{99999,2}",
     .expected = false},
    {.name = "quantifier_reversed_interval_both_past_pcre2_limit",
     .value = "a{100000,99999}",
     .expected = false},
    {.name = "quantifier_class_past_pcre2_limit",
     .value = "[a-z]{70000}",
     .expected = true},
    {.name = "quantifier_group_past_pcre2_limit",
     .value = "(?:ab){70000}",
     .expected = true},
    {.name = "quantifier_capturing_group_past_pcre2_size",
     .value = "(ab){10000}",
     .expected = true},
    {.name = "quantifier_escaped_braces_past_pcre2_limit",
     .value = "a\\{70000\\}",
     .expected = true},
    {.name = "quantifier_class_member_braces_past_pcre2_limit",
     .value = "[a{70000}]",
     .expected = true},
    {.name = "quantifier_no_atom", .value = "{2}", .expected = false},
    {.name = "quantifier_leading_star", .value = "*abc", .expected = false},
    {.name = "quantifier_leading_plus", .value = "+abc", .expected = false},
    {.name = "quantifier_leading_question", .value = "?abc", .expected = false},
    {.name = "quantifier_double_star", .value = "a**", .expected = false},
    {.name = "quantifier_stacked_interval",
     .value = "a{2}{3}",
     .expected = false},
    {.name = "recursion_subroutine_number",
     .value = "a(?1)",
     .expected = false},
    {.name = "recursion_python_subroutine",
     .value = "(?P<n>a)(?P>n)",
     .expected = false},
    {.name = "recursion_pcre_subroutine",
     .value = "(?<n>a)(?&n)",
     .expected = false},
    {.name = "recursion_recursion_0", .value = "(?0)", .expected = false},
    {.name = "redos_nested_quantifier_valid",
     .value = "(a+)+$",
     .expected = true},
    {.name = "redos_alternation_star_valid",
     .value = "(a|a)*",
     .expected = true},
    {.name = "redos_repeated_group_valid",
     .value = "(.*a){20}",
     .expected = true},
    {.name = "modifier_group_add_flags",
     .value = "(?ims:abc)",
     .expected = true},
    {.name = "modifier_group_remove_flags",
     .value = "(?-ims:abc)",
     .expected = true},
    {.name = "modifier_group_both_empty",
     .value = "(?-:abc)",
     .expected = false},
    {.name = "modifier_group_repeated_flag",
     .value = "(?ii:abc)",
     .expected = false},
    {.name = "modifier_group_flag_on_both_sides",
     .value = "(?i-i:abc)",
     .expected = false},
    {.name = "modifier_group_unknown_flag",
     .value = "(?x:abc)",
     .expected = false},
    {.name = "group_name_leading_dollar_sign",
     .value = "(?<$foo>a)",
     .expected = true},
    {.name = "group_name_escaped_code_point",
     .value = "(?<\\u0041>a)",
     .expected = true},
    {.name = "group_name_outside_ascii",
     .value = "(?<caf\xc3\xa9>a)",
     .expected = true},
    {.name = "group_name_not_an_identifier",
     .value = "(?<a\xe2\x98\x83>x)",
     .expected = false},
    {.name = "group_name_repeated_across_alternatives",
     .value = "(?<x>a)|(?<x>b)",
     .expected = true},
    {.name = "group_name_repeated_within_one_alternative",
     .value = "(?<x>a)(?<x>b)",
     .expected = false},
    {.name = "group_name_repeated_across_nested_alternatives",
     .value = "(?:(?<x>a)|(?<x>b))",
     .expected = true},
    {.name = "group_name_repeated_after_an_alternation",
     .value = "(?:(?<x>a)|(?<x>b))(?<x>c)",
     .expected = false},
    {.name = "group_name_repeated_beside_an_alternation",
     .value = "(?:(?<x>a)|(?<x>b))|(?<x>c)",
     .expected = true},
    {.name = "group_name_repeated_across_wrapped_alternatives",
     .value = "((?<x>a))|(?<x>b)",
     .expected = true},
    {.name = "group_name_repeated_within_its_own_group",
     .value = "(?<x>(?<x>a))",
     .expected = false},
    {.name = "group_name_repeated_within_its_own_alternation",
     .value = "(?<x>a|(?<x>b))",
     .expected = false},
    {.name = "group_name_repeated_through_an_escape",
     .value = "(?<\\u0041>a)(?<A>b)",
     .expected = false},
    {.name = "group_name_repeated_through_an_escape_across_alternatives",
     .value = "(?<\\u0041>a)|(?<A>b)",
     .expected = true},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "named_backreference_without_a_group",
     .value = "\\k<x>",
     .expected = false},

    // Annex B of ECMA-262 has Node read this as a legacy octal escape
    {.name = "numbered_backreference_past_the_group_count",
     .value = "(a)\\2",
     .expected = false},
    {.name = "lone_lead_surrogate_escape",
     .value = "\\uD83D",
     .expected = true},
    {.name = "surrogate_pair_escape",
     .value = "\\uD83D\\uDE00",
     .expected = true},
    {.name = "surrogate_pair_escape_in_class",
     .value = "[\\uD83D\\uDE00]",
     .expected = true},

    // Without a Unicode reading Annex B of ECMA-262 has Node take this
    // literally
    {.name = "code_point_escape_past_the_unicode_range",
     .value = "\\u{110000}",
     .expected = false},
    {.name = "quantified_lookbehind", .value = "(?<=a)*", .expected = false},
    {.name = "quantified_negative_lookbehind",
     .value = "(?<!a)+",
     .expected = false},
    {.name = "quantified_word_boundary", .value = "\\b*", .expected = false},
    {.name = "quantified_non_word_boundary",
     .value = "\\B{2}",
     .expected = false},

    // Annex B of ECMA-262 lets Node put a quantifier on a lookahead
    {.name = "quantified_lookahead", .value = "(?=a)*", .expected = false},
    {.name = "assigned_binary_property",
     .value = "\\p{Assigned}",
     .expected = true},
    {.name = "nfkc_casefold_binary_property",
     .value = "\\p{Changes_When_NFKC_Casefolded}",
     .expected = true},
    {.name = "nfkc_casefold_binary_property_alias",
     .value = "\\p{CWKCF}",
     .expected = true},
    {.name = "script_value_alias",
     .value = "\\p{Script=Grek}",
     .expected = true},

    // ECMA-262 22.2.1 defers to PropertyValueAliases.txt, which lists this
    // value even though no code point carries it, so Node turns it down and we
    // do not
    {.name = "script_value_that_no_code_point_carries",
     .value = "\\p{Script=Hrkt}",
     .expected = true},
    {.name = "script_value_alias_that_no_code_point_carries",
     .value = "\\p{sc=Katakana_Or_Hiragana}",
     .expected = true},

    // Without a Unicode reading Annex B of ECMA-262 has Node take this
    // literally
    {.name = "script_value_unknown",
     .value = "\\p{Script=Nowhere}",
     .expected = false},

    // Without a Unicode reading Annex B of ECMA-262 has Node take this
    // literally
    {.name = "general_category_value_rejected_for_script",
     .value = "\\p{Script=Lu}",
     .expected = false},

    // Without a Unicode reading Annex B of ECMA-262 has Node take this
    // literally
    {.name = "script_value_rejected_for_general_category",
     .value = "\\p{gc=Greek}",
     .expected = false},

    // Without a Unicode reading Annex B of ECMA-262 has Node take this
    // literally
    {.name = "lone_script_value", .value = "\\p{Greek}", .expected = false},
    {.name = "property_of_strings_needs_set_notation",
     .value = "[\\p{RGI_Emoji}]",
     .expected = true},

    // Without a Unicode reading Annex B of ECMA-262 has Node take this
    // literally
    {.name = "property_of_strings_cannot_be_negated",
     .value = "\\P{RGI_Emoji}",
     .expected = false},
    {.name = "set_notation_string_disjunction",
     .value = "[\\q{abc|d}]",
     .expected = true},

    // Only the set notation reading rejects this, so Node accepts it
    {.name = "set_notation_strings_cannot_be_negated",
     .value = "[^\\q{abc}]",
     .expected = false},

    // ECMA-262 22.2.1.8 carries the flag past a range, as a union that starts
    // with one returns "MayContainStrings of the ClassUnion" that trails it
    {.name = "set_notation_strings_cannot_be_negated_after_a_range",
     .value = "[^a-z\\q{ab}]",
     .expected = false},

    // ECMA-262 22.2.1.8 gives the empty string the same flag, as the empty
    // alternative of a string disjunction "returns true"
    {.name = "set_notation_empty_string_cannot_be_negated",
     .value = "[^\\q{}]",
     .expected = false},
    {.name = "set_notation_one_character_string_can_be_negated",
     .value = "[^\\q{a}]",
     .expected = true},

    // Only the set notation reading rejects this, so Node accepts it
    {.name = "set_notation_range_cannot_lead_an_operator",
     .value = "[a-z--[aeiou]]",
     .expected = false},

    // Only the set notation reading rejects this, so Node accepts it
    {.name = "set_notation_doubled_punctuator",
     .value = "[\\q{a}$$]",
     .expected = false},
    {.name = "doubled_punctuator_outside_set_notation",
     .value = "[a$$b]",
     .expected = true},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "lone_closing_bracket", .value = "]", .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "lone_closing_bracket_after_an_atom",
     .value = "a]",
     .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "closing_bracket_after_a_character_class",
     .value = "[a]]",
     .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "closing_bracket_between_literals",
     .value = "foo]bar",
     .expected = false},

    // Node reads a brace outside a quantifier as literal text through Annex B
    {.name = "lone_closing_brace", .value = "}", .expected = false},

    // Node reads a brace outside a quantifier as literal text through Annex B
    {.name = "lone_closing_brace_after_an_atom",
     .value = "a}",
     .expected = false},

    // Node reads a brace outside a quantifier as literal text through Annex B
    {.name = "lone_opening_brace", .value = "{", .expected = false},

    // Node reads a brace outside a quantifier as literal text through Annex B
    {.name = "lone_opening_brace_after_an_atom",
     .value = "a{",
     .expected = false},

    // Node reads a brace outside a quantifier as literal text through Annex B
    {.name = "braces_in_reverse_order", .value = "}{", .expected = false},

    // Node reads a brace outside a quantifier as literal text through Annex B
    {.name = "empty_braces", .value = "{}", .expected = false},

    // Node reads a brace outside a quantifier as literal text through Annex B
    {.name = "empty_braces_after_an_atom", .value = "x{}", .expected = false},

    // Node reads a brace outside a quantifier as literal text through Annex B
    {.name = "brace_quantifier_without_a_lower_bound",
     .value = "a{,3}",
     .expected = false},

    // Node reads a brace outside a quantifier as literal text through Annex B
    {.name = "brace_quantifier_left_unterminated",
     .value = "a{2,",
     .expected = false},

    // Node reads a brace outside a quantifier as literal text through Annex B
    {.name = "brace_quantifier_with_three_bounds",
     .value = "a{1,2,3}",
     .expected = false},

    // Node reads a brace outside a quantifier as literal text through Annex B
    {.name = "brace_quantifier_with_a_negative_bound",
     .value = "a{-1}",
     .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "escaped_opening_bracket_without_a_closing_one",
     .value = "\\d+:\\[1-9]+|N",
     .expected = false},
    {.name = "alternation_grouped_between_anchors",
     .value = "^\\d+:([1-9]+|N)$",
     .expected = true},
    {.name = "lone_closing_paren", .value = ")", .expected = false},
    {.name = "lone_opening_bracket", .value = "[", .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "perl_match_reset_escape", .value = "\\K", .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "perl_quote_start_escape", .value = "\\Q", .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "perl_quote_end_escape", .value = "\\E", .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "perl_subroutine_escape", .value = "\\g", .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "perl_absolute_start_anchor", .value = "\\A", .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "perl_absolute_end_anchor", .value = "\\z", .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "perl_end_of_input_anchor", .value = "\\Z", .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "perl_end_of_input_anchor_after_a_literal",
     .value = "foo\\Z",
     .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "perl_match_start_anchor", .value = "\\G", .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "perl_non_newline_escape", .value = "\\N", .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "perl_grapheme_cluster_escape", .value = "\\X", .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "perl_single_byte_escape", .value = "\\C", .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "escape_of_an_arbitrary_letter",
     .value = "\\m",
     .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "alarm_escape_inside_a_class",
     .value = "[\\a]",
     .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "escape_of_an_arbitrary_letter_inside_a_class",
     .value = "[\\q]",
     .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "perl_end_of_input_anchor_inside_a_class",
     .value = "[\\Z]",
     .expected = false},

    // Only the reading with neither Unicode flag allows escaping punctuation
    {.name = "escaped_dash_outside_a_class", .value = "\\-", .expected = false},

    // Only the reading with neither Unicode flag allows escaping punctuation
    {.name = "escaped_space", .value = "\\ ", .expected = false},

    // Only the reading with neither Unicode flag allows escaping punctuation
    {.name = "escaped_tilde", .value = "\\~", .expected = false},

    // Only the reading with neither Unicode flag allows escaping punctuation
    {.name = "escaped_percent_sign", .value = "\\%", .expected = false},
    {.name = "escaped_dash_inside_a_class", .value = "[\\-]", .expected = true},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "control_escape_without_a_letter",
     .value = "\\c",
     .expected = false},
    {.name = "control_escape_with_a_lowercase_letter",
     .value = "\\ck",
     .expected = true},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "control_escape_with_a_digit", .value = "\\c1", .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "control_escape_with_an_underscore",
     .value = "\\c_",
     .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "control_escape_with_a_digit_inside_a_class",
     .value = "[\\c1]",
     .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "control_escape_with_an_underscore_inside_a_class",
     .value = "[\\c_]",
     .expected = false},

    // Annex B of ECMA-262 has Node read this as a legacy octal escape
    {.name = "legacy_octal_escape", .value = "\\012", .expected = false},

    // Annex B of ECMA-262 has Node read this as a legacy octal escape
    {.name = "legacy_octal_escape_of_two_zeroes",
     .value = "\\00",
     .expected = false},

    // Annex B of ECMA-262 has Node read this as a legacy octal escape
    {.name = "null_escape_followed_by_a_digit",
     .value = "\\08",
     .expected = false},

    // Annex B of ECMA-262 has Node read this as a legacy octal escape
    {.name = "legacy_octal_escape_inside_a_class",
     .value = "[\\012]",
     .expected = false},

    // Annex B of ECMA-262 has Node read a backreference with no group as octal
    {.name = "backreference_without_any_group",
     .value = "\\1",
     .expected = false},

    // Annex B of ECMA-262 has Node read a backreference with no group as octal
    {.name = "backreference_inside_a_class",
     .value = "[\\1]",
     .expected = false},
    {.name = "backreference_within_the_group_count",
     .value = "(a)(b)\\2",
     .expected = true},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "escape_of_the_digit_eight", .value = "\\8", .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "escape_of_the_digit_nine", .value = "\\9", .expected = false},

    // Node reads this as literal text through Annex B of ECMA-262
    {.name = "escape_of_the_digit_eight_inside_a_class",
     .value = "[\\8]",
     .expected = false},

    // Annex B of ECMA-262 lets Node put a quantifier on a lookahead
    {.name = "quantified_negative_lookahead",
     .value = "(?!a)+",
     .expected = false},

    // Annex B of ECMA-262 lets Node put a quantifier on a lookahead
    {.name = "optional_lookahead", .value = "(?=a)?", .expected = false},

    // Annex B of ECMA-262 lets Node put a quantifier on a lookahead
    {.name = "lookahead_with_a_brace_quantifier",
     .value = "(?=a){2}",
     .expected = false},
    {.name = "quantified_start_anchor", .value = "^*", .expected = false},
    {.name = "quantified_end_anchor", .value = "$*", .expected = false},

    // Annex B of ECMA-262 lets Node use a shorthand as a range endpoint
    {.name = "class_range_starting_with_a_shorthand",
     .value = "[\\d-z]",
     .expected = false},

    // Annex B of ECMA-262 lets Node use a shorthand as a range endpoint
    {.name = "class_range_ending_with_a_shorthand",
     .value = "[a-\\d]",
     .expected = false},

    // Annex B of ECMA-262 lets Node use a shorthand as a range endpoint
    {.name = "class_range_between_two_shorthands",
     .value = "[\\w-\\d]",
     .expected = false},
    {.name = "shorthand_before_a_trailing_dash",
     .value = "[\\d-]",
     .expected = true},
    {.name = "leading_dash_before_a_shorthand",
     .value = "[-\\d]",
     .expected = true},
    {.name = "class_range_between_braced_code_point_escapes",
     .value = "[\\u{1F600}-\\u{1F601}]",
     .expected = true},
    {.name = "braced_code_point_escape_in_the_basic_plane",
     .value = "\\u{61}",
     .expected = true},
    {.name = "braced_code_point_escape_inside_a_class",
     .value = "[\\u{61}]",
     .expected = true},
    {.name = "set_notation_difference_with_a_property",
     .value = "[\\p{L}--[aeiou]]",
     .expected = true},
    {.name = "set_notation_intersection_of_two_classes",
     .value = "[[a-z]&&[b-d]]",
     .expected = true},
    {.name = "set_notation_single_string",
     .value = "[\\q{abc}]",
     .expected = true},
    {.name = "basic_emoji_property_of_strings",
     .value = "[\\p{Basic_Emoji}]",
     .expected = true},
    {.name = "lone_trailing_surrogate_escape",
     .value = "\\uDE00",
     .expected = true},
    {.name = "astral_character_as_a_literal",
     .value = "\xf0\x9f\x98\x80",
     .expected = true},
    {.name = "astral_character_inside_a_class",
     .value = "[\xf0\x9f\x98\x80]",
     .expected = true},
    {.name = "class_range_between_astral_characters",
     .value = "[\xf0\x9f\x98\x80-\xf0\x9f\x98\x81]",
     .expected = true},
    {.name = "base64_pattern",
     .value =
         "^(?:[A-Za-z0-9+/]{4})*(?:[A-Za-z0-9+/]{2}==|[A-Za-z0-9+/]{3}=)?$",
     .expected = true},
    {.name = "capitalised_word_pattern",
     .value = "^\\p{Lu}\\p{Ll}+$",
     .expected = true},
    {.name = "blank_string_pattern", .value = "^\\s*$", .expected = true},
    {.name = "non_whitespace_pattern", .value = "[^\\s]+", .expected = true},
    {.name = "invalid_second_alternative_of_a_disjunction",
     .value = "a|(",
     .expected = false},
    {.name = "invalid_quantifier_without_a_comma_or_brace",
     .value = "a{1x}",
     .expected = false},
    {.name = "invalid_group_name_escape_that_is_not_unicode",
     .value = "(?<\\x>a)",
     .expected = false},
    {.name = "invalid_unicode_property_without_a_brace",
     .value = "\\px",
     .expected = false},
    {.name = "invalid_unicode_escape_with_too_few_digits",
     .value = "\\u12",
     .expected = false},
    {.name = "valid_lead_surrogate_escape_without_a_trail",
     .value = "\\uD800\\u0041",
     .expected = true},

    // A class written with set notation is only read that way once the plain
    // Unicode reading has rejected the pattern, which a string literal member
    // does
    {.name = "valid_class_intersection",
     .value = "[\\q{a}&&\\q{b}]",
     .expected = true},
    {.name = "invalid_class_intersection_with_three_ampersands",
     .value = "[\\q{a}&&&b]",
     .expected = false},
    {.name = "invalid_class_intersection_without_a_right_operand",
     .value = "[\\q{a}&&]",
     .expected = false},
    {.name = "invalid_class_subtraction_without_a_right_operand",
     .value = "[\\q{a}--]",
     .expected = false},
    {.name = "valid_class_with_a_multi_character_string_literal",
     .value = "[\\q{abc}]",
     .expected = true},
    {.name = "valid_class_with_alternative_string_literals",
     .value = "[\\q{abc|de}]",
     .expected = true},
    {.name = "invalid_negated_class_of_string_literals",
     .value = "[^\\q{abc}]",
     .expected = false},
    {.name = "invalid_unicode_property_inside_a_class",
     .value = "[\\px]",
     .expected = false},
    {.name = "invalid_string_literal_member_inside_a_class",
     .value = "[\\q{a\\x}]",
     .expected = false},
    {.name = "invalid_unterminated_string_literal_inside_a_class",
     .value = "[\\q{a",
     .expected = false},
    {.name = "invalid_utf8_pattern", .value = "\xFF\xFE", .expected = false},

    // ECMA-262 IdentifierStartChar admits an underscore, which no group name
    // here begins with
    {.name = "accepts_a_group_name_starting_with_an_underscore",
     .value = "(?<_a>x)",
     .expected = true},

    // IdentifierPartChar admits a dollar sign
    {.name = "accepts_a_group_name_continuing_with_a_dollar",
     .value = "(?<a$>x)",
     .expected = true},

    // IdentifierPartChar names U+200C among the two characters it adds beyond
    // the Unicode identifier set
    {.name = "accepts_a_group_name_continuing_with_a_zero_width_non_joiner",
     .value = "(?<a\xE2\x80\x8C>x)",
     .expected = true},

    // The second of those two is U+200D
    {.name = "accepts_a_group_name_continuing_with_a_zero_width_joiner",
     .value = "(?<a\xE2\x80\x8D>x)",
     .expected = true},

    // A property escape names a property, so an empty pair of braces names
    // nothing
    {.name = "rejects_a_property_with_no_name",
     .value = "\\p{}",
     .expected = false},

    // Only the non-binary properties the specification lists may take a
    // value, so an unlisted name is no property
    {.name = "rejects_a_non_binary_property_that_is_not_listed",
     .value = "\\p{Bogus=Latin}",
     .expected = false},

    // A hexadecimal digit is nothing below the decimal digits either, which the
    // upper-case half of the test has to decide on its own
    {.name = "rejects_a_unicode_escape_of_characters_below_the_digits",
     .value = "\\u!!!!",
     .expected = false},

    // ECMA-262 puts the zero width non-joiner into IdentifierPart, so a group
    // name may carry one after its first character
    {.name = "accepts_a_group_name_holding_a_zero_width_non_joiner",
     .value = "(?<a\xE2\x80\x8C>x)",
     .expected = true},
    {.name = "accepts_a_group_name_holding_a_zero_width_joiner",
     .value = "(?<a\xE2\x80\x8D>x)",
     .expected = true},
    {.name = "rejects_a_group_that_opens_at_the_end_of_the_pattern",
     .value = "(",
     .expected = false},
    {.name = "rejects_an_unclosed_lookahead",
     .value = "(?=a",
     .expected = false},
    {.name = "rejects_an_unclosed_named_group",
     .value = "(?<name>a",
     .expected = false},

    // A back reference that names an earlier group than one already seen leaves
    // the largest reference where it was
    {.name = "accepts_back_references_in_descending_order",
     .value = "(a)(b)\\2\\1",
     .expected = true},
    {.name = "rejects_a_property_with_no_name_before_its_value",
     .value = "\\p{=Latin}",
     .expected = false},
    {.name = "rejects_a_property_value_that_is_never_closed",
     .value = "\\p{Script=Latin",
     .expected = false},

    // A property name may hold digits, which does not make an unlisted one
    // listed
    {.name = "rejects_an_unlisted_property_name_holding_a_digit",
     .value = "\\p{Bogus1}",
     .expected = false},
    {.name = "rejects_a_hex_escape_whose_second_digit_is_not_hexadecimal",
     .value = "\\xA!",
     .expected = false},

    // A lead surrogate only pairs with an escape that spells a trail surrogate,
    // so an escape of another kind leaves it standing as its own code point
    {.name = "accepts_a_lead_surrogate_followed_by_another_escape",
     .value = "\\uD800\\d",
     .expected = true},
    {.name = "rejects_a_lead_surrogate_followed_by_a_malformed_escape",
     .value = "\\uD800\\uZZZZ",
     .expected = false},
    {.name = "rejects_a_class_whose_range_runs_to_the_end_of_the_pattern",
     .value = "[a-",
     .expected = false},
    {.name = "rejects_a_class_range_ending_in_a_malformed_escape",
     .value = "[a-\\xZZ]",
     .expected = false},

    // A modifier may not be named twice in the same run
    {.name = "rejects_a_repeated_modifier_among_those_removed",
     .value = "(?-ss:a)",
     .expected = false},

    // Set notation belongs to the v mode of ECMA-262, which is tried once the
    // plain unicode reading has turned the pattern down
    {.name = "accepts_an_intersection_of_two_classes",
     .value = "[[a-z]&&[b]]",
     .expected = true},
    {.name = "accepts_a_difference_of_two_classes",
     .value = "[[a-z]--[b]]",
     .expected = true},

    // An intersection of two string operands may still stand for strings
    {.name = "accepts_an_intersection_of_two_string_operands",
     .value = "[\\q{ab}&&\\q{ab}]",
     .expected = true},

    // Intersecting with a class of single characters cannot yield a string
    {.name = "accepts_an_intersection_of_a_string_operand_and_a_class",
     .value = "[\\q{ab}&&[a]]",
     .expected = true},
    {.name = "rejects_an_intersection_followed_by_a_stray_character",
     .value = "[[a]&&[b]x]",
     .expected = false},
    {.name = "accepts_a_union_of_two_string_operands",
     .value = "[\\q{ab}\\q{cd}]",
     .expected = true},

    // A single character before the difference operator is an operand rather
    // than the start of a range
    {.name = "accepts_a_difference_whose_left_side_is_one_character",
     .value = "[a--[b]]",
     .expected = true},
    {.name = "rejects_a_range_ending_in_a_string_operand",
     .value = "[a-\\q{x}]",
     .expected = false},

    // There is no sensible complement of a set of strings, so a negated class
    // may not hold one
    {.name = "rejects_a_negated_operand_standing_for_strings",
     .value = "[[^\\q{ab}]--[x]]",
     .expected = false},
    {.name = "accepts_a_difference_whose_left_side_is_a_negated_property",
     .value = "[\\P{L}--[a]]",
     .expected = true},
    {.name = "rejects_a_string_operand_that_is_never_closed",
     .value = "[\\q{ab--[x]]",
     .expected = false},

    // A punctuator is only held back when it is doubled, so a lone one is an
    // ordinary member of the class
    {.name = "accepts_a_lone_reserved_punctuator_inside_a_set_operand",
     .value = "[[a]--[!]]",
     .expected = true},
    {.name = "accepts_a_negated_property_inside_a_class",
     .value = "[\\P{L}]",
     .expected = true},
    {.name = "rejects_an_unclosed_lookbehind",
     .value = "(?<=a",
     .expected = false},
    {.name = "rejects_an_unclosed_non_capturing_group",
     .value = "(?:a",
     .expected = false},
    {.name = "rejects_a_repeated_modifier_among_those_added",
     .value = "(?ii:a)",
     .expected = false},

    // A lead surrogate pairs only with a trail surrogate, so an escape naming
    // any other code point leaves the two standing apart
    {.name = "accepts_a_lead_surrogate_followed_by_a_plain_escape",
     .value = "\\uD800\\u0041",
     .expected = true},
    {.name = "accepts_a_lead_surrogate_followed_by_an_escape_above_the_trail "
             "surrogates",
     .value = "\\uD800\\uE000",
     .expected = true},
    {.name = "accepts_an_intersection_of_three_classes",
     .value = "[[a-z]&&[b]&&[b]]",
     .expected = true},
    // A single ampersand is an ordinary member of a class written with set
    // notation, while a doubled one operates on what stands either side of it
    {.name = "accepts_a_union_holding_a_single_ampersand",
     .value = "[[a]&b]",
     .expected = true},
    {.name = "rejects_an_intersection_followed_by_a_single_ampersand",
     .value = "[[a]&&[b]&c]",
     .expected = false},
    {.name = "rejects_a_difference_followed_by_a_single_dash",
     .value = "[[a]--[b]-c]",
     .expected = false},
    {.name = "accepts_a_difference_of_three_classes",
     .value = "[[a-z]--[b]--[c]]",
     .expected = true},
    {.name = "accepts_an_intersection_of_a_string_operand_and_two_classes",
     .value = "[\\q{ab}&&[a]&&[b]]",
     .expected = true},

    // Set notation counts the hyphen among its syntax characters, so one
    // standing for itself has to be escaped
    {.name = "rejects_an_unescaped_trailing_hyphen_inside_a_set_operand",
     .value = "[[a-]--[b]]",
     .expected = false},
    {.name = "accepts_an_escaped_trailing_hyphen_inside_a_set_operand",
     .value = "[[a\\-]--[b]]",
     .expected = true},

    // Only the punctuators the specification reserves are held back when
    // doubled, so an ordinary character may repeat
    {.name = "accepts_a_doubled_ordinary_character_inside_a_set_operand",
     .value = "[[a]--[bb]]",
     .expected = true},
    {.name = "rejects_a_string_operand_whose_brace_never_closes",
     .value = "[[a]--\\q{b]]",
     .expected = false},

    // ECMA-262 ClassStringDisjunction closes with a brace, so one that runs to
    // the end of the class or of the pattern closes nothing
    {.name = "rejects_a_string_disjunction_unclosed_at_the_class_end",
     .value = "[\\q{abc]",
     .expected = false},
    {.name = "rejects_a_string_disjunction_unclosed_at_the_pattern_end",
     .value = "[\\q{abc",
     .expected = false},
    {.name = "rejects_an_unclosed_string_disjunction_holding_an_alternation",
     .value = "[\\q{ab|cd]",
     .expected = false}) {
  EXPECT_EQ(sourcemeta::core::is_regex_ecma(test_case.value),
            test_case.expected);
}

// A nesting case is a depth rather than a pattern anyone would write out, so
// these state the bracket and how deep to go and leave the recipe to build it
struct RegexECMANesting {
  std::string_view name;
  char open;
  char close;
  std::size_t depth;
  bool expected;
};

TEST_TABLE(RegexECMANesting,
           {.name = "deeply_nested_groups_within_the_depth_bound",
            .open = '(',
            .close = ')',
            .depth = 200,
            .expected = true},
           {.name = "deeply_nested_groups_past_the_depth_bound",
            .open = '(',
            .close = ')',
            .depth = 100000,
            .expected = false},
           {.name = "deeply_nested_classes_past_the_depth_bound",
            .open = '[',
            .close = ']',
            .depth = 100000,
            .expected = false},
           {.name = "deeply_nested_groups_at_the_depth_bound",
            .open = '(',
            .close = ')',
            .depth = 255,
            .expected = true},
           {.name = "deeply_nested_groups_one_past_the_depth_bound",
            .open = '(',
            .close = ')',
            .depth = 256,
            .expected = false}) {
  EXPECT_EQ(sourcemeta::core::is_regex_ecma(
                std::string(test_case.depth, test_case.open) + "a" +
                std::string(test_case.depth, test_case.close)),
            test_case.expected);
}
