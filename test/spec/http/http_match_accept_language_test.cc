#include <sourcemeta/core/http.h>
#include <sourcemeta/core/test.h>

TEST(exact_match) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("en", {"en", "fr"}),
            "en");
}

TEST(prefix_match_at_subtag_boundary) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("en-US", {"en", "fr"}),
            "en");
}

TEST(longer_prefix_match) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("en-US-x-foo", {"en"}),
            "en");
}

TEST(candidate_more_specific_than_range_no_match) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("en", {"en-US"}), "");
}

// RFC 9110 §5.6.1.2: "A recipient MUST parse and ignore a reasonable number
// of empty list elements", and the padding around a separator belongs to
// neither entry beside it
TEST(padding_around_a_trailing_separator_is_ignored) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("en , ", {"en"}),
            "en");
}

// RFC 9110 §12.4.2 names the weight "q", so every other parameter leaves the
// default weight of 1 in place
TEST(a_parameter_other_than_the_weight_is_ignored) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("en;foo=bar", {"en"}),
            "en");
}

TEST(a_parameter_without_a_value_is_ignored) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("en;foo", {"en"}),
            "en");
}

// RFC 9110 §5.6.6: "parameters = *( OWS ";" OWS [ parameter ] )", so a
// separator that no parameter follows names none
TEST(a_separator_that_no_parameter_follows_is_ignored) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("en;q=0.5;", {"en"}),
            "en");
}

// An entry that carries parameters and no language range names nothing to
// match against
TEST(an_entry_carrying_only_parameters_is_ignored) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language(";q=1, en", {"en"}),
            "en");
}

TEST(wildcard_returns_first_candidate) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("*", {"en", "fr"}),
            "en");
}

TEST(empty_header_returns_first_candidate) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("", {"en", "fr"}),
            "en");
}

TEST(q_value_prefers_higher) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("en;q=0.5, fr;q=0.9",
                                                         {"en", "fr"}),
            "fr");
}

TEST(q_value_zero_excludes_entry) {
  EXPECT_EQ(
      sourcemeta::core::http_match_accept_language("en;q=0, fr", {"en", "fr"}),
      "fr");
}

TEST(q_value_default_is_one) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("fr-CA;q=0.9, en",
                                                         {"en", "fr"}),
            "en");
}

TEST(prefix_match_with_q_value) {
  EXPECT_EQ(
      sourcemeta::core::http_match_accept_language("fr-CA;q=0.9", {"en", "fr"}),
      "fr");
}

TEST(no_match_returns_empty) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("de", {"en", "fr"}),
            "");
}

TEST(empty_candidate_list_returns_empty) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("en", {}), "");
}

TEST(candidate_order_breaks_q_tie) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("en;q=0.5, fr;q=0.5",
                                                         {"fr", "en"}),
            "fr");
}

TEST(exact_match_outranks_prefix_at_same_q) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("en-US, fr",
                                                         {"en-US", "fr"}),
            "en-US");
}

TEST(wildcard_loses_to_exact_match) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("*, fr", {"en", "fr"}),
            "fr");
}

TEST(hyphen_not_at_boundary_does_not_match) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("enx-US", {"en"}), "");
}

TEST(multi_token_range_truncates_correctly) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("zh-Hant-TW", {"zh"}),
            "zh");
}

TEST(three_candidates_picks_best) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language(
                "en;q=0.3, de;q=0.7, fr;q=0.9", {"en", "de", "fr"}),
            "fr");
}

TEST(whitespace_only_header_returns_first_candidate) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("   ", {"en"}), "en");
}

TEST(case_insensitive_exact_match) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("EN", {"en"}), "en");
}

TEST(case_insensitive_prefix_match) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("EN-US", {"en", "fr"}),
            "en");
}

TEST(case_insensitive_mixed_case_with_q_value) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language(
                "Fr-CA;q=0.9, En;q=0.5", {"en", "fr"}),
            "fr");
}

TEST(case_insensitive_subtag_boundary) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("ZH-Hant-TW", {"zh"}),
            "zh");
}

TEST(case_insensitive_candidate_uppercase) {
  EXPECT_EQ(
      sourcemeta::core::http_match_accept_language("fr-CA;q=0.9", {"EN", "FR"}),
      "FR");
}

TEST(hyphen_followed_by_matching_chars_not_a_full_match) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("english", {"en"}),
            "");
}

TEST(mixed_q_with_wildcard) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("fr;q=0.5, *;q=0.1",
                                                         {"en", "fr"}),
            "fr");
}

TEST(q_one_no_decimal_for_priority) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("fr;q=1, en;q=0",
                                                         {"en", "fr"}),
            "fr");
}

TEST(leading_and_trailing_comma_tolerated) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language(",fr,", {"fr"}), "fr");
}

TEST(three_subtag_match) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("en-GB-x-private",
                                                         {"en-GB", "en"}),
            "en-GB");
}

TEST(specific_zero_quality_refuses_despite_less_specific_acceptance) {
  // RFC 9110 Section 12.4.2: q=0 means not acceptable, so the exact "en;q=0"
  // matching the "en" candidate, so it refuses that candidate despite the
  // higher-quality less specific range
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("en;q=0, en-US;q=1",
                                                         {"en", "de"}),
            "");
}

TEST(specific_quality_governs_over_less_specific_higher_quality) {
  // The exact "en;q=0.2" governs the "en" candidate over the less specific
  // "en-US;q=0.9", so "fr;q=0.5" outranks it
  EXPECT_EQ(sourcemeta::core::http_match_accept_language(
                "en;q=0.2, en-US;q=0.9, fr;q=0.5", {"en", "fr"}),
            "fr");
}

TEST(specific_higher_quality_governs_over_less_specific) {
  // The exact "en;q=0.9" governs the "en" candidate over "en-US;q=0.1"
  EXPECT_EQ(sourcemeta::core::http_match_accept_language(
                "en;q=0.9, en-US;q=0.1", {"en", "de"}),
            "en");
}

TEST(specific_zero_quality_alone_refuses_candidate) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language("en-US;q=0",
                                                         {"en-US", "fr"}),
            "");
}

// RFC 9110 Section 12.5.4 lets a header name the same language range twice,
// and the weight a candidate is matched at is the highest of those it matches,
// so the order the two are written in does not decide it
TEST(repeated_language_range_with_a_higher_weight_second) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language(
                "en;q=0.2, en;q=0.8, fr;q=0.5", {"fr", "en"}),
            "en");
}

TEST(repeated_language_range_with_a_higher_weight_first) {
  EXPECT_EQ(sourcemeta::core::http_match_accept_language(
                "en;q=0.8, en;q=0.2, fr;q=0.5", {"fr", "en"}),
            "en");
}
