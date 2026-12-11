#include <sourcemeta/core/langtag.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

struct CanonicalLangtag {
  std::string_view name;
  std::string_view value;
  bool expected;
};

TEST_TABLE(
    CanonicalLangtag,
    // RFC 5646 Section 2.1.1: a lowercase primary language subtag is canonical
    {.name = "canonical_simple_language_en", .value = "en", .expected = true},
    {.name = "canonical_simple_language_mas", .value = "mas", .expected = true},

    // RFC 5646 Section 2.1.1: the primary language subtag is lowercase
    {.name = "canonical_uppercase_language_rejected_en",
     .value = "EN",
     .expected = false},
    {.name = "canonical_uppercase_language_rejected_en_2",
     .value = "En",
     .expected = false},

    // RFC 5646 Section 2.1.1: a four-letter subtag at the start of the tag is a
    // primary language, not a script, so it stays lowercase
    {.name = "canonical_four_letter_language_lowercase_aaaa",
     .value = "aaaa",
     .expected = true},
    {.name = "canonical_four_letter_language_lowercase_aaaa_2",
     .value = "Aaaa",
     .expected = false},

    // RFC 5646 Section 2.1.1: region subtags are uppercase
    {.name = "canonical_region_uppercase_en_gb",
     .value = "en-GB",
     .expected = true},
    {.name = "canonical_region_uppercase_de_de",
     .value = "de-DE",
     .expected = true},
    {.name = "canonical_region_uppercase_en_gb_2",
     .value = "en-gb",
     .expected = false},
    {.name = "canonical_region_uppercase_en_gb_3",
     .value = "en-Gb",
     .expected = false},

    // RFC 5646 Section 2.1.1: numeric region subtags carry no casing
    {.name = "canonical_numeric_region_es_419",
     .value = "es-419",
     .expected = true},

    // RFC 5646 Section 2.1.1: script subtags are titlecase
    {.name = "canonical_script_titlecase_zh_hant",
     .value = "zh-Hant",
     .expected = true},
    {.name = "canonical_script_titlecase_zh_hant_2",
     .value = "zh-hant",
     .expected = false},
    {.name = "canonical_script_titlecase_zh_hant_3",
     .value = "zh-HANT",
     .expected = false},
    {.name = "canonical_script_titlecase_zh_hant_4",
     .value = "zh-hANT",
     .expected = false},

    // RFC 5646 Section 2.1.1: titlecase script and uppercase region together
    {.name = "canonical_script_and_region_zh_hant_hk",
     .value = "zh-Hant-HK",
     .expected = true},
    {.name = "canonical_script_and_region_sr_latn_rs",
     .value = "sr-Latn-RS",
     .expected = true},

    // RFC 5646 Section 2.1.1: extended language subtags are lowercase
    {.name = "canonical_extlang_lowercase_zh_yue_hant_cn",
     .value = "zh-yue-Hant-CN",
     .expected = true},
    {.name = "canonical_extlang_lowercase_zh_yue",
     .value = "zh-YUE",
     .expected = false},

    // RFC 5646 Section 2.1.1: variant subtags are lowercase
    {.name = "canonical_variant_lowercase_sl_rozaj_biske",
     .value = "sl-rozaj-biske",
     .expected = true},
    {.name = "canonical_variant_lowercase_sl_rozaj",
     .value = "sl-ROZAJ",
     .expected = false},

    // RFC 5646 Section 2.1.1: a digit-led variant keeps its letters lowercase
    {.name = "canonical_digit_led_variant_de_ch_1901",
     .value = "de-CH-1901",
     .expected = true},
    {.name = "canonical_digit_led_variant_de_1abc",
     .value = "de-1abc",
     .expected = true},
    {.name = "canonical_digit_led_variant_de_1abc_2",
     .value = "de-1ABC",
     .expected = false},

    // RFC 5646 Section 2.1.1: extension singletons are lowercase
    {.name = "canonical_singleton_lowercase_en_a_bbb",
     .value = "en-a-bbb",
     .expected = true},
    {.name = "canonical_singleton_lowercase_en_a_bbb_2",
     .value = "en-A-bbb",
     .expected = false},

    // RFC 5646 Section 2.1.1: extension subtags are lowercase
    {.name = "canonical_extension_subtags_lowercase_en_us_u_islamcal",
     .value = "en-US-u-islamcal",
     .expected = true},
    {.name = "canonical_extension_subtags_lowercase_en_a_bbb",
     .value = "en-a-BBB",
     .expected = false},

    // RFC 5646 Section 2.1.1: two-letter and four-letter subtags that occur
    // after a singleton stay lowercase, as in the examples of that section
    {.name = "canonical_after_singleton_lowercase_en_ca_x_ca",
     .value = "en-CA-x-ca",
     .expected = true},
    {.name = "canonical_after_singleton_lowercase_az_latn_x_latn",
     .value = "az-Latn-x-latn",
     .expected = true},
    {.name = "canonical_after_singleton_lowercase_en_ca_x_ca_2",
     .value = "en-CA-x-CA",
     .expected = false},
    {.name = "canonical_after_singleton_lowercase_az_latn_x_latn_2",
     .value = "az-Latn-x-Latn",
     .expected = false},

    // RFC 5646 Section 2.1.1: private use tags are lowercase throughout
    {.name = "canonical_private_use_lowercase_x_foo",
     .value = "x-foo",
     .expected = true},
    {.name = "canonical_private_use_lowercase_x_ab",
     .value = "x-ab",
     .expected = true},
    {.name = "canonical_private_use_lowercase_x_foo_2",
     .value = "X-foo",
     .expected = false},
    {.name = "canonical_private_use_lowercase_x_foo_3",
     .value = "x-FOO",
     .expected = false},
    {.name = "canonical_private_use_lowercase_x_ab_2",
     .value = "x-AB",
     .expected = false},

    // RFC 5646 Appendix A: a well-formed private use sequence with uppercase
    // subtags is not canonical
    {.name = "canonical_rfc_private_use_examples_de_ch_x_phonebk",
     .value = "de-CH-x-phonebk",
     .expected = true},
    {.name = "canonical_rfc_private_use_examples_az_arab_x_ayb",
     .value = "az-Arab-x-AYB",
     .expected = false},

    // RFC 5646 Section 2.2.8: the registry deprecates every irregular
    // grandfathered tag in favour of a canonical replacement
    {.name = "canonical_irregular_grandfathered_rejected_en_gb_oed",
     .value = "en-GB-oed",
     .expected = false},
    {.name = "canonical_irregular_grandfathered_rejected_i_klingon",
     .value = "i-klingon",
     .expected = false},
    {.name = "canonical_irregular_grandfathered_rejected_sgn_be_fr",
     .value = "sgn-BE-FR",
     .expected = false},

    // RFC 5646 Section 2.2.8: the regular grandfathered tags match the grammar
    // and are already lowercase
    {.name = "canonical_regular_grandfathered_zh_min_nan",
     .value = "zh-min-nan",
     .expected = true},
    {.name = "canonical_regular_grandfathered_art_lojban",
     .value = "art-lojban",
     .expected = true},

    // RFC 5646 Section 2.1: a canonical tag is first of all a language tag
    {.name = "canonical_malformed_rejected_empty",
     .value = "",
     .expected = false},
    {.name = "canonical_malformed_rejected_en",
     .value = "en-",
     .expected = false},
    {.name = "canonical_malformed_rejected_de_419_de",
     .value = "de-419-DE",
     .expected = false}) {
  EXPECT_EQ(sourcemeta::core::is_canonical_langtag(test_case.value),
            test_case.expected);
}

struct LangtagEquals {
  std::string_view name;
  std::string_view left;
  std::string_view right;
  bool expected;
};

TEST_TABLE(
    LangtagEquals,
    {.name = "equals_identical_tags_en_en",
     .left = "en",
     .right = "en",
     .expected = true},
    {.name = "equals_identical_tags_en_us_en_us",
     .left = "en-US",
     .right = "en-US",
     .expected = true},
    {.name = "equals_identical_tags_zh_hant_hk_zh_hant_hk",
     .left = "zh-Hant-HK",
     .right = "zh-Hant-HK",
     .expected = true},
    {.name = "equals_identical_tags_x_private_x_private",
     .left = "x-private",
     .right = "x-private",
     .expected = true},

    // RFC 5646 Section 2.1.1: the tag mn-Cyrl-MN is not distinct from
    // MN-cYRL-mn or mN-cYrL-Mn
    {.name = "equals_rfc_case_insensitivity_examples_mn_cyrl_mn_mn_cyrl_mn",
     .left = "mn-Cyrl-MN",
     .right = "MN-cYRL-mn",
     .expected = true},
    {.name = "equals_rfc_case_insensitivity_examples_mn_cyrl_mn_mn_cyrl_mn_2",
     .left = "mn-Cyrl-MN",
     .right = "mN-cYrL-Mn",
     .expected = true},
    {.name = "equals_rfc_case_insensitivity_examples_mn_cyrl_mn_mn_cyrl_mn_3",
     .left = "MN-cYRL-mn",
     .right = "mN-cYrL-Mn",
     .expected = true},

    // RFC 5646 Section 2.1.1: tags and their subtags are case insensitive
    {.name = "equals_primary_language_casing_en_en",
     .left = "en",
     .right = "EN",
     .expected = true},
    {.name = "equals_primary_language_casing_en_en_2",
     .left = "en",
     .right = "En",
     .expected = true},
    {.name = "equals_primary_language_casing_de_de",
     .left = "de",
     .right = "dE",
     .expected = true},

    // RFC 5646 Section 2.1.1: region subtags are case insensitive even though
    // convention capitalizes them
    {.name = "equals_region_casing_en_us_en_us",
     .left = "en-US",
     .right = "en-us",
     .expected = true},
    {.name = "equals_region_casing_en_us_en_us_2",
     .left = "en-US",
     .right = "EN-US",
     .expected = true},
    {.name = "equals_region_casing_en_us_en_us_3",
     .left = "en-us",
     .right = "EN-Us",
     .expected = true},
    {.name = "equals_region_casing_es_419_es_419",
     .left = "es-419",
     .right = "ES-419",
     .expected = true},

    // RFC 5646 Section 2.1.1: script subtags are case insensitive even though
    // convention titlecases them
    {.name = "equals_script_casing_zh_hant_zh_hant",
     .left = "zh-Hant",
     .right = "zh-hant",
     .expected = true},
    {.name = "equals_script_casing_zh_hant_zh_hant_2",
     .left = "zh-Hant",
     .right = "ZH-HANT",
     .expected = true},
    {.name = "equals_script_casing_sr_cyrl_rs_sr_cyrl_rs",
     .left = "sr-Cyrl-RS",
     .right = "SR-CYRL-RS",
     .expected = true},

    // RFC 5646 Section 2.1.1: extended language subtags are case insensitive
    {.name = "equals_extended_language_casing_zh_cmn_hans_cn_zh_cmn_hans_cn",
     .left = "zh-cmn-Hans-CN",
     .right = "ZH-CMN-HANS-CN",
     .expected = true},
    {.name = "equals_extended_language_casing_zh_yue_hk_zh_yue_hk",
     .left = "zh-yue-HK",
     .right = "zh-YUE-hk",
     .expected = true},

    // RFC 5646 Section 2.1.1: variant subtags are case insensitive
    {.name = "equals_variant_casing_sl_rozaj_sl_rozaj",
     .left = "sl-rozaj",
     .right = "sl-Rozaj",
     .expected = true},
    {.name = "equals_variant_casing_sl_rozaj_biske_sl_rozaj_biske",
     .left = "sl-rozaj-biske",
     .right = "SL-ROZAJ-BISKE",
     .expected = true},
    {.name = "equals_variant_casing_de_ch_1901_de_ch_1901",
     .left = "de-CH-1901",
     .right = "de-ch-1901",
     .expected = true},

    // RFC 5646 Section 2.1.1: extension subtags, including the singleton, are
    // case insensitive
    {.name = "equals_extension_casing_en_us_u_islamcal_en_us_u_islamcal",
     .left = "en-US-u-islamcal",
     .right = "en-us-U-ISLAMCAL",
     .expected = true},
    {.name = "equals_extension_casing_zh_cn_a_myext_x_private_zh_cn_a_myext_x_"
             "private",
     .left = "zh-CN-a-myext-x-private",
     .right = "ZH-cn-A-MYEXT-X-PRIVATE",
     .expected = true},

    // RFC 5646 Section 2.1.1: private use subtags, including the singleton, are
    // case insensitive
    {.name = "equals_private_use_casing_de_ch_x_phonebk_de_ch_x_phonebk",
     .left = "de-CH-x-phonebk",
     .right = "DE-ch-X-PHONEBK",
     .expected = true},
    {.name = "equals_private_use_casing_x_foo_x_foo",
     .left = "x-foo",
     .right = "X-FOO",
     .expected = true},
    {.name = "equals_private_use_casing_az_arab_x_ayb_az_arab_x_ayb",
     .left = "az-Arab-x-AYB",
     .right = "az-arab-x-ayb",
     .expected = true},

    // RFC 5646 Section 2.1.1: grandfathered tags are case insensitive like any
    // other tag
    {.name = "equals_grandfathered_casing_i_klingon_i_klingon",
     .left = "i-klingon",
     .right = "I-KLINGON",
     .expected = true},
    {.name = "equals_grandfathered_casing_en_gb_oed_en_gb_oed",
     .left = "en-GB-oed",
     .right = "EN-gb-OED",
     .expected = true},
    {.name = "equals_grandfathered_casing_sgn_be_fr_sgn_be_fr",
     .left = "sgn-BE-FR",
     .right = "sgn-be-fr",
     .expected = true},
    {.name = "equals_grandfathered_casing_zh_min_nan_zh_min_nan",
     .left = "zh-min-nan",
     .right = "ZH-MIN-NAN",
     .expected = true},
    {.name = "equals_distinct_languages_en_fr",
     .left = "en",
     .right = "fr",
     .expected = false},
    {.name = "equals_distinct_languages_de_es",
     .left = "de",
     .right = "es",
     .expected = false},
    {.name = "equals_distinct_languages_en_fr_2",
     .left = "EN",
     .right = "FR",
     .expected = false},
    {.name = "equals_distinct_regions_en_us_en_gb",
     .left = "en-US",
     .right = "en-GB",
     .expected = false},
    {.name = "equals_distinct_regions_en_us_en_gb_2",
     .left = "en-us",
     .right = "en-gb",
     .expected = false},
    {.name = "equals_distinct_regions_es_419_es_420",
     .left = "es-419",
     .right = "es-420",
     .expected = false},
    {.name = "equals_distinct_scripts_zh_hant_zh_hans",
     .left = "zh-Hant",
     .right = "zh-Hans",
     .expected = false},
    {.name = "equals_distinct_scripts_sr_cyrl_sr_latn",
     .left = "sr-Cyrl",
     .right = "sr-Latn",
     .expected = false},

    // A tag never equals its own prefix, as a missing subtag is not a subtag
    // difference in casing
    {.name = "equals_prefix_is_not_equal_en_en_us",
     .left = "en",
     .right = "en-US",
     .expected = false},
    {.name = "equals_prefix_is_not_equal_en_us_en",
     .left = "en-US",
     .right = "en",
     .expected = false},
    {.name = "equals_prefix_is_not_equal_zh_hant_zh",
     .left = "zh-Hant",
     .right = "zh",
     .expected = false},
    {.name = "equals_prefix_is_not_equal_zh_hant_hk_zh_hant",
     .left = "zh-Hant-HK",
     .right = "zh-Hant",
     .expected = false},
    {.name = "equals_distinct_lengths_en_eng",
     .left = "en",
     .right = "eng",
     .expected = false},
    {.name = "equals_distinct_lengths_de_ch_1901_de_ch_19011",
     .left = "de-CH-1901",
     .right = "de-CH-19011",
     .expected = false},

    // RFC 5646 Section 2.1: subtags are distinguished and separated by hyphens,
    // so a different separator never matches
    {.name = "equals_distinct_separators_en_us_en_low_line_us",
     .left = "en-US",
     .right = "en_US",
     .expected = false},
    {.name = "equals_distinct_separators_en_us_en_space_us",
     .left = "en-US",
     .right = "en US",
     .expected = false},

    // RFC 5646 Section 4.5: reordering extension sequences is a
    // canonicalization concern, so tags whose extension sequences differ in
    // order are not equal
    {.name = "equals_extension_order_matters_en_a_bbb_b_ccc_en_b_ccc_a_bbb",
     .left = "en-a-bbb-b-ccc",
     .right = "en-b-ccc-a-bbb",
     .expected = false},

    // The comparison does not validate its arguments
    {.name = "equals_no_validation_empty_empty",
     .left = "",
     .right = "",
     .expected = true},
    {.name = "equals_no_validation_en_en",
     .left = "en-",
     .right = "EN-",
     .expected = true},
    {.name = "equals_no_validation_empty_en",
     .left = "",
     .right = "en",
     .expected = false},
    {.name = "equals_no_validation_en_empty",
     .left = "en",
     .right = "",
     .expected = false}) {
  EXPECT_EQ(sourcemeta::core::langtag_equals(test_case.left, test_case.right),
            test_case.expected);
}

struct Langtag {
  std::string_view name;
  std::string_view value;
  bool expected;
};

TEST_TABLE(
    Langtag,

    // RFC 5646 Appendix A: simple language subtag
    {.name = "rfc_simple_language_subtag_de", .value = "de", .expected = true},
    {.name = "rfc_simple_language_subtag_fr", .value = "fr", .expected = true},
    {.name = "rfc_simple_language_subtag_ja", .value = "ja", .expected = true},

    // RFC 5646 Appendix A: language subtag plus script subtag
    {.name = "rfc_language_plus_script_zh_hant",
     .value = "zh-Hant",
     .expected = true},
    {.name = "rfc_language_plus_script_zh_hans",
     .value = "zh-Hans",
     .expected = true},
    {.name = "rfc_language_plus_script_sr_cyrl",
     .value = "sr-Cyrl",
     .expected = true},
    {.name = "rfc_language_plus_script_sr_latn",
     .value = "sr-Latn",
     .expected = true},

    // RFC 5646 Appendix A: extended language subtags
    {.name = "rfc_extended_language_subtags_zh_cmn_hans_cn",
     .value = "zh-cmn-Hans-CN",
     .expected = true},
    {.name = "rfc_extended_language_subtags_cmn_hans_cn",
     .value = "cmn-Hans-CN",
     .expected = true},
    {.name = "rfc_extended_language_subtags_zh_yue_hk",
     .value = "zh-yue-HK",
     .expected = true},
    {.name = "rfc_extended_language_subtags_yue_hk",
     .value = "yue-HK",
     .expected = true},

    // RFC 5646 Appendix A: language-script-region
    {.name = "rfc_language_script_region_zh_hans_cn",
     .value = "zh-Hans-CN",
     .expected = true},
    {.name = "rfc_language_script_region_sr_latn_rs",
     .value = "sr-Latn-RS",
     .expected = true},

    // RFC 5646 Appendix A: language-variant
    {.name = "rfc_language_variant_sl_rozaj",
     .value = "sl-rozaj",
     .expected = true},
    {.name = "rfc_language_variant_sl_rozaj_biske",
     .value = "sl-rozaj-biske",
     .expected = true},
    {.name = "rfc_language_variant_sl_nedis",
     .value = "sl-nedis",
     .expected = true},

    // RFC 5646 Appendix A: language-region-variant
    {.name = "rfc_language_region_variant_de_ch_1901",
     .value = "de-CH-1901",
     .expected = true},
    {.name = "rfc_language_region_variant_sl_it_nedis",
     .value = "sl-IT-nedis",
     .expected = true},

    // RFC 5646 Appendix A: language-script-region-variant
    {.name = "rfc_language_script_region_variant_hy_latn_it_arevela",
     .value = "hy-Latn-IT-arevela",
     .expected = true},

    // RFC 5646 Appendix A: language-region
    {.name = "rfc_language_region_de_de", .value = "de-DE", .expected = true},
    {.name = "rfc_language_region_en_us", .value = "en-US", .expected = true},
    {.name = "rfc_language_region_es_419", .value = "es-419", .expected = true},

    // RFC 5646 Appendix A: private use subtags
    {.name = "rfc_private_use_subtags_de_ch_x_phonebk",
     .value = "de-CH-x-phonebk",
     .expected = true},
    {.name = "rfc_private_use_subtags_az_arab_x_ayb",
     .value = "az-Arab-x-AYB",
     .expected = true},

    // RFC 5646 Appendix A: tags using the private use registry values
    {.name = "rfc_private_use_registry_values_qaa_qaaa_qm_x_southern",
     .value = "qaa-Qaaa-QM-x-southern",
     .expected = true},
    {.name = "rfc_private_use_registry_values_de_qaaa",
     .value = "de-Qaaa",
     .expected = true},
    {.name = "rfc_private_use_registry_values_sr_latn_qm",
     .value = "sr-Latn-QM",
     .expected = true},
    {.name = "rfc_private_use_registry_values_sr_qaaa_rs",
     .value = "sr-Qaaa-RS",
     .expected = true},

    // RFC 5646 Appendix A: tags using extensions
    {.name = "rfc_extensions_en_us_u_islamcal",
     .value = "en-US-u-islamcal",
     .expected = true},
    {.name = "rfc_extensions_zh_cn_a_myext_x_private",
     .value = "zh-CN-a-myext-x-private",
     .expected = true},
    {.name = "rfc_extensions_en_a_myext_b_another",
     .value = "en-a-myext-b-another",
     .expected = true},

    // RFC 5646 Appendix A: private use only
    {.name = "rfc_private_use_only_x_whatever",
     .value = "x-whatever",
     .expected = true},

    // RFC 5646 Appendix A: invalid, two region subtags
    {.name = "rfc_invalid_two_region_subtags_de_419_de",
     .value = "de-419-DE",
     .expected = false},

    // RFC 5646 Appendix A: invalid, single-character primary language
    {.name = "rfc_invalid_single_character_primary_a_de",
     .value = "a-DE",
     .expected = false},

    // RFC 5646 Appendix A: invalid, two extensions with the same singleton
    {.name = "rfc_invalid_duplicate_singleton_ar_a_aaa_b_bbb_a_ccc",
     .value = "ar-a-aaa-b-bbb-a-ccc",
     .expected = false},

    // RFC 5646 Appendix A: invalid, singleton with no following subtag
    {.name = "rfc_invalid_extension_without_subtag_tlh_a_b_foo",
     .value = "tlh-a-b-foo",
     .expected = false},

    // RFC 5646 Section 2.2.1: primary language of two letters
    {.name = "language_two_letters_en", .value = "en", .expected = true},

    // RFC 5646 Section 2.2.1: primary language of three letters
    {.name = "language_three_letters_mas", .value = "mas", .expected = true},

    // RFC 5646 Section 2.2.1: four-letter reserved primary language
    {.name = "language_four_letters_reserved_aaaa",
     .value = "aaaa",
     .expected = true},

    // RFC 5646 Section 2.2.1: a four-letter primary language takes no extended
    // language but still admits a script and region
    {.name = "language_four_letters_with_script_region_aaaa_latn_us",
     .value = "aaaa-Latn-US",
     .expected = true},

    // RFC 5646 Section 2.2.1: registered primary language of five to eight
    // letters
    {.name = "language_five_to_eight_letters_abcde",
     .value = "abcde",
     .expected = true},
    {.name = "language_five_to_eight_letters_abcdefgh",
     .value = "abcdefgh",
     .expected = true},

    // RFC 5646 Section 2.2.1: a long primary language still admits a region
    {.name = "language_five_to_eight_letters_with_region_abcde_us",
     .value = "abcde-US",
     .expected = true},

    // RFC 5646 Section 2.2.1: a single-letter primary language is not allowed
    {.name = "language_one_letter_rejected_a", .value = "a", .expected = false},

    // RFC 5646 Section 2.2.1: a primary language longer than eight letters is
    // not allowed
    {.name = "language_nine_letters_rejected_abcdefghi",
     .value = "abcdefghi",
     .expected = false},

    // RFC 5646 Section 2.2.1: the primary language is letters only
    {.name = "language_with_digit_rejected_e2",
     .value = "e2",
     .expected = false},
    {.name = "language_with_digit_rejected_12",
     .value = "12",
     .expected = false},

    // RFC 5646 Section 2.2.2: a single extended language subtag
    {.name = "single_extlang_zh_yue", .value = "zh-yue", .expected = true},

    // RFC 5646 Section 2.2.2: up to three extended language subtags
    {.name = "three_extlangs_zh_aaa_bbb_ccc",
     .value = "zh-aaa-bbb-ccc",
     .expected = true},

    // RFC 5646 Section 2.2.2: more than three extended language subtags is not
    // allowed
    {.name = "four_extlangs_rejected_zh_aaa_bbb_ccc_ddd",
     .value = "zh-aaa-bbb-ccc-ddd",
     .expected = false},

    // RFC 5646 Section 2.2.2: extended language subtags only follow a two or
    // three letter primary language A four-letter or longer primary language
    // cannot take an extended language
    {.name = "extlang_only_after_short_primary_aaaa_bbb",
     .value = "aaaa-bbb",
     .expected = false},
    {.name = "extlang_only_after_short_primary_abcde_fgh",
     .value = "abcde-fgh",
     .expected = false},

    // RFC 5646 Section 2.2.3: a script subtag after an extended language
    {.name = "script_after_extlang_zh_yue_hant_cn",
     .value = "zh-yue-Hant-CN",
     .expected = true},

    // RFC 5646 Section 2.1: extlang, script, region, variant, extension and
    // private use all present in a single tag
    {.name = "full_langtag_zh_yue_hant_cn_1994_a_bbb_x_foo",
     .value = "zh-yue-Hant-CN-1994-a-bbb-x-foo",
     .expected = true},

    // RFC 5646 Section 2.2.3: at most one script subtag
    {.name = "two_scripts_rejected_zh_hant_latn",
     .value = "zh-Hant-Latn",
     .expected = false},

    // RFC 5646 Section 2.2.4: an alphabetic region subtag
    {.name = "region_alpha_en_gb", .value = "en-GB", .expected = true},

    // RFC 5646 Section 2.2.4: a numeric region subtag
    {.name = "region_numeric_es_005", .value = "es-005", .expected = true},

    // RFC 5646 Section 2.2.4: a numeric region subtag has exactly three digits
    {.name = "two_digit_region_rejected_en_12",
     .value = "en-12",
     .expected = false},

    // RFC 5646 Section 2.2.4: at most one region subtag
    {.name = "two_regions_rejected_en_us_gb",
     .value = "en-US-GB",
     .expected = false},

    // RFC 5646 Section 2.2.5: a variant of five to eight characters
    {.name = "variant_five_letters_de_nedis",
     .value = "de-nedis",
     .expected = true},

    // RFC 5646 Section 2.2.5: a variant of eight characters
    {.name = "variant_eight_characters_de_abcdefgh",
     .value = "de-abcdefgh",
     .expected = true},

    // RFC 5646 Section 2.2.5: a four-character variant beginning with a digit
    {.name = "digit_led_four_character_variant_de_1994",
     .value = "de-1994",
     .expected = true},
    {.name = "digit_led_four_character_variant_de_1234",
     .value = "de-1234",
     .expected = true},

    // RFC 5646 Section 2.2.5: a digit-led four-character variant may mix
    // letters
    {.name = "digit_led_four_character_variant_with_letters_de_1abc",
     .value = "de-1abc",
     .expected = true},
    {.name = "digit_led_four_character_variant_with_letters_de_1a2b",
     .value = "de-1a2b",
     .expected = true},

    // RFC 5646 Section 2.2.5: variant = 5*8alphanum / (DIGIT 3alphanum), so a
    // ninth character carries the subtag past every shape a variant may take
    {.name = "variant_of_nine_characters_rejected_de_abcdefghi",
     .value = "de-abcdefghi",
     .expected = false},

    // RFC 5646 Section 2.2.5: the characters after the leading digit of a
    // four-character variant are alphanumeric
    {.name = "digit_led_four_character_variant_with_a_symbol_rejected_de_1a_"
             "low_line_b",
     .value = "de-1a_b",
     .expected = false},

    // RFC 5646 Section 2.2.6: singleton = DIGIT / a-w / y-z, so a subtag of one
    // character that is not alphanumeric opens neither an extension nor the
    // private use
    {.name = "single_character_symbol_subtag_rejected_de_low_line_abc",
     .value = "de-_-abc",
     .expected = false},

    // RFC 5646 Section 2.2.6: extension = singleton 1*("-" (2*8alphanum))
    {.name = "extension_subtag_with_a_symbol_rejected_de_a_ab_low_line_c",
     .value = "de-a-ab_c",
     .expected = false},

    // RFC 5646 Section 2.2.7: privateuse = "x" 1*("-" (1*8alphanum)), so a
    // ninth character ends the private use and leaves the tag with a remainder
    {.name = "private_use_subtag_of_nine_characters_rejected_x_abc_abcdefghi",
     .value = "x-abc-abcdefghi",
     .expected = false},

    // RFC 5646 Section 2.2.5: a four-character subtag must begin with a digit
    // A four-character subtag is only a variant when it begins with a digit
    {.name = "four_character_non_digit_led_rejected_de_ab12",
     .value = "de-ab12",
     .expected = false},

    // RFC 5646 Section 2.2.5: several variant subtags in a row
    {.name = "multiple_variants_sl_rozaj_biske_1994",
     .value = "sl-rozaj-biske-1994",
     .expected = true},

    // RFC 5646 Section 2.2.5: the same variant must not appear twice
    {.name = "duplicate_variant_rejected_de_1994_1994",
     .value = "de-1994-1994",
     .expected = false},
    {.name = "duplicate_variant_rejected_sl_rozaj_rozaj",
     .value = "sl-rozaj-rozaj",
     .expected = false},

    // RFC 5646 Section 2.2.5: variant duplication is detected case
    // insensitively
    {.name = "duplicate_variant_case_insensitive_rejected_sl_rozaj_rozaj",
     .value = "sl-rozaj-ROZAJ",
     .expected = false},

    // RFC 5646 Section 2.2.6: a digit singleton introduces an extension
    {.name = "digit_singleton_extension_en_0_bbb",
     .value = "en-0-bbb",
     .expected = true},

    // RFC 5646 Section 2.2.6: an extension may carry several subtags
    {.name = "extension_multiple_subtags_en_a_bbb_ccc_ddd",
     .value = "en-a-bbb-ccc-ddd",
     .expected = true},

    // RFC 5646 Section 2.2.6: several extensions with different singletons
    {.name = "multiple_extensions_en_a_bbb_c_ddd",
     .value = "en-a-bbb-c-ddd",
     .expected = true},

    // RFC 5646 Section 2.2.6: every letter except "x" is a valid singleton,
    // including the letters bordering the reserved "x"
    {.name = "extension_singleton_letter_boundaries_en_w_aa",
     .value = "en-w-aa",
     .expected = true},
    {.name = "extension_singleton_letter_boundaries_en_y_aa",
     .value = "en-y-aa",
     .expected = true},
    {.name = "extension_singleton_letter_boundaries_en_z_aa",
     .value = "en-z-aa",
     .expected = true},

    // RFC 5646 Section 2.2.6: a singleton must be followed by a subtag
    {.name = "bare_extension_singleton_rejected_en_a",
     .value = "en-a",
     .expected = false},

    // RFC 5646 Section 2.2.6: a singleton cannot be followed by another
    // singleton
    {.name = "adjacent_singletons_rejected_en_a_b",
     .value = "en-a-b",
     .expected = false},

    // RFC 5646 Section 2.2.6: an extension subtag is at most eight characters
    {.name = "extension_subtag_too_long_rejected_en_a_123456789",
     .value = "en-a-123456789",
     .expected = false},

    // RFC 5646 Section 2.2.6: an eight-character extension subtag is allowed
    {.name = "extension_subtag_eight_characters_en_a_abcd1234",
     .value = "en-a-abcd1234",
     .expected = true},

    // RFC 5646 Section 2.2.6: an extension subtag is at least two characters
    {.name = "extension_subtag_single_character_rejected_en_a_b_ccc",
     .value = "en-a-b-ccc",
     .expected = false},

    // RFC 5646 Section 2.2.6: a singleton must not appear more than once
    {.name = "duplicate_singleton_rejected_en_a_bbb_a_ccc",
     .value = "en-a-bbb-a-ccc",
     .expected = false},

    // RFC 5646 Section 2.2.6: singleton duplication is detected case
    // insensitively
    {.name = "duplicate_singleton_case_insensitive_rejected_en_a_bbb_a_ccc",
     .value = "en-a-bbb-A-ccc",
     .expected = false},

    // RFC 5646 Section 2.2.6: a digit singleton must not appear more than once
    {.name = "duplicate_digit_singleton_rejected_en_0_aaa_0_bbb",
     .value = "en-0-aaa-0-bbb",
     .expected = false},

    // RFC 5646 Section 2.2.7: a private use tag with a single subtag
    {.name = "private_use_only_single_subtag_x_foo",
     .value = "x-foo",
     .expected = true},

    // RFC 5646 Section 2.2.7: a private use tag with several subtags
    {.name = "private_use_only_multiple_subtags_x_a_b_c",
     .value = "x-a-b-c",
     .expected = true},

    // RFC 5646 Section 2.2.7: a private use subtag of a single character
    {.name = "private_use_single_character_subtag_x_a",
     .value = "x-a",
     .expected = true},

    // RFC 5646 Section 2.2.7: a single-character private use subtag is allowed
    // after a language, where an extension subtag could never be that short
    {.name = "private_use_single_character_subtag_after_language_en_x_c",
     .value = "en-x-c",
     .expected = true},

    // RFC 5646 Section 2.2.7: the private use singleton is case insensitive
    {.name = "private_use_uppercase_singleton_x_foo",
     .value = "X-foo",
     .expected = true},

    // RFC 5646 Section 2.2.7: an uppercase "X" introduces private use after a
    // language and is never treated as an extension singleton
    {.name = "private_use_uppercase_singleton_after_language_en_x_foo",
     .value = "en-X-foo",
     .expected = true},

    // RFC 5646 Section 2.2.7: a private use sequence after an extension
    {.name = "private_use_after_extension_en_a_bb_x_cc",
     .value = "en-a-bb-x-cc",
     .expected = true},

    // RFC 5646 Section 2.2.7: a private use singleton must be followed by a
    // subtag
    {.name = "bare_private_use_singleton_rejected_x",
     .value = "x",
     .expected = false},
    {.name = "bare_private_use_singleton_rejected_en_x",
     .value = "en-x",
     .expected = false},

    // RFC 5646 Section 2.2.7: a private use subtag is at most eight characters
    {.name = "private_use_subtag_too_long_rejected_x_123456789",
     .value = "x-123456789",
     .expected = false},

    // RFC 5646 Section 2.2.7: an eight-character private use subtag is allowed
    {.name = "private_use_subtag_eight_characters_x_abcd1234",
     .value = "x-abcd1234",
     .expected = true},

    // RFC 5646 Section 2.2.8: the irregular grandfathered tags
    {.name = "grandfathered_irregular_en_gb_oed",
     .value = "en-GB-oed",
     .expected = true},
    {.name = "grandfathered_irregular_i_ami",
     .value = "i-ami",
     .expected = true},
    {.name = "grandfathered_irregular_i_bnn",
     .value = "i-bnn",
     .expected = true},
    {.name = "grandfathered_irregular_i_default",
     .value = "i-default",
     .expected = true},
    {.name = "grandfathered_irregular_i_enochian",
     .value = "i-enochian",
     .expected = true},
    {.name = "grandfathered_irregular_i_hak",
     .value = "i-hak",
     .expected = true},
    {.name = "grandfathered_irregular_i_klingon",
     .value = "i-klingon",
     .expected = true},
    {.name = "grandfathered_irregular_i_lux",
     .value = "i-lux",
     .expected = true},
    {.name = "grandfathered_irregular_i_mingo",
     .value = "i-mingo",
     .expected = true},
    {.name = "grandfathered_irregular_i_navajo",
     .value = "i-navajo",
     .expected = true},
    {.name = "grandfathered_irregular_i_pwn",
     .value = "i-pwn",
     .expected = true},
    {.name = "grandfathered_irregular_i_tao",
     .value = "i-tao",
     .expected = true},
    {.name = "grandfathered_irregular_i_tay",
     .value = "i-tay",
     .expected = true},
    {.name = "grandfathered_irregular_i_tsu",
     .value = "i-tsu",
     .expected = true},
    {.name = "grandfathered_irregular_sgn_be_fr",
     .value = "sgn-BE-FR",
     .expected = true},
    {.name = "grandfathered_irregular_sgn_be_nl",
     .value = "sgn-BE-NL",
     .expected = true},
    {.name = "grandfathered_irregular_sgn_ch_de",
     .value = "sgn-CH-DE",
     .expected = true},

    // RFC 5646 Section 2.2.8: irregular grandfathered tags are case insensitive
    {.name = "grandfathered_irregular_case_insensitive_i_ami",
     .value = "I-AMI",
     .expected = true},
    {.name = "grandfathered_irregular_case_insensitive_en_gb_oed",
     .value = "EN-gb-OED",
     .expected = true},

    // RFC 5646 Section 2.2.8: the regular grandfathered tags match the langtag
    // grammar
    {.name = "grandfathered_regular_via_grammar_art_lojban",
     .value = "art-lojban",
     .expected = true},
    {.name = "grandfathered_regular_via_grammar_cel_gaulish",
     .value = "cel-gaulish",
     .expected = true},
    {.name = "grandfathered_regular_via_grammar_no_bok",
     .value = "no-bok",
     .expected = true},
    {.name = "grandfathered_regular_via_grammar_no_nyn",
     .value = "no-nyn",
     .expected = true},
    {.name = "grandfathered_regular_via_grammar_zh_guoyu",
     .value = "zh-guoyu",
     .expected = true},
    {.name = "grandfathered_regular_via_grammar_zh_hakka",
     .value = "zh-hakka",
     .expected = true},
    {.name = "grandfathered_regular_via_grammar_zh_min",
     .value = "zh-min",
     .expected = true},
    {.name = "grandfathered_regular_via_grammar_zh_min_nan",
     .value = "zh-min-nan",
     .expected = true},
    {.name = "grandfathered_regular_via_grammar_zh_xiang",
     .value = "zh-xiang",
     .expected = true},

    // RFC 5646 Section 2.1.1: language tags are not case sensitive
    {.name = "case_insensitive_en_us", .value = "EN-us", .expected = true},
    {.name = "case_insensitive_zh_hant_hk",
     .value = "zh-hant-hk",
     .expected = true},
    {.name = "case_insensitive_de_ch_1901",
     .value = "DE-ch-1901",
     .expected = true},

    // RFC 5646 Section 2.2.9: well-formedness does not require registered
    // subtags Unregistered subtags are still well-formed
    {.name = "well_formed_but_not_valid_zz_zzzz",
     .value = "zz-Zzzz",
     .expected = true},
    {.name = "well_formed_but_not_valid_qaa", .value = "qaa", .expected = true},

    // RFC 5646 Section 2.1: the empty string is not a language tag
    {.name = "empty_empty", .value = "", .expected = false},

    // RFC 5646 Section 2.1: a lone separator is not a language tag
    {.name = "only_hyphen_empty", .value = "-", .expected = false},

    // RFC 5646 Section 2.1: a tag must not begin with a separator
    {.name = "leading_hyphen_en", .value = "-en", .expected = false},

    // RFC 5646 Section 2.1: a tag must not end with a separator
    {.name = "trailing_hyphen_en", .value = "en-", .expected = false},

    // RFC 5646 Section 2.1: subtags must not be empty
    {.name = "double_hyphen_en_us", .value = "en--US", .expected = false},

    // RFC 5646 Section 2.1: subtags are alphanumeric only
    {.name = "non_alphanumeric_character_en_low_line_us",
     .value = "en_US",
     .expected = false},
    {.name = "non_alphanumeric_character_en_us_exclamation_mark",
     .value = "en-US!",
     .expected = false},
    {.name = "non_alphanumeric_character_en_full_stop_us",
     .value = "en.US",
     .expected = false},

    // RFC 5646 Section 2.1: subtags are limited to ASCII letters and digits
    {.name = "non_ascii_character_én", .value = "én", .expected = false},
    {.name = "non_ascii_character_en_café",
     .value = "en-café",
     .expected = false},

    // RFC 5646 Section 2.1: whitespace is not part of the grammar
    {.name = "whitespace_space_en", .value = " en", .expected = false},
    {.name = "whitespace_en_space", .value = "en ", .expected = false},
    {.name = "whitespace_en_space_us", .value = "en US", .expected = false}) {
  EXPECT_EQ(sourcemeta::core::is_langtag(test_case.value), test_case.expected);
}
