#include <sourcemeta/core/markdown.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

struct Emphasis {
  std::string_view name;
  std::string_view source;
  std::string_view expected;
};

TEST_TABLE(
    Emphasis,
    {.name = "italic_with_asterisks",
     .source = "*italic*",
     .expected = "<p><em>italic</em></p>\n"},
    {.name = "italic_with_underscores",
     .source = "_italic_",
     .expected = "<p><em>italic</em></p>\n"},
    {.name = "bold_with_asterisks",
     .source = "**bold**",
     .expected = "<p><strong>bold</strong></p>\n"},
    {.name = "bold_with_underscores",
     .source = "__bold__",
     .expected = "<p><strong>bold</strong></p>\n"},
    {.name = "bold_and_italic",
     .source = "***bold italic***",
     .expected = "<p><em><strong>bold italic</strong></em></p>\n"},
    {.name = "bold_inside_italic",
     .source = "*this is **bold** inside italic*",
     .expected =
         "<p><em>this is <strong>bold</strong> inside italic</em></p>\n"},
    {.name = "italic_inside_bold",
     .source = "**this is *italic* inside bold**",
     .expected =
         "<p><strong>this is <em>italic</em> inside bold</strong></p>\n"},
    {.name = "emphasis_across_words",
     .source = "this is **all bold** here",
     .expected = "<p>this is <strong>all bold</strong> here</p>\n"},
    {.name = "bold_and_italic_in_list_item",
     .source = "- ***bold italic item***\n- normal",
     .expected = "<ul>\n<li><em><strong>bold italic item</strong></em></li>\n"
                 "<li>normal</li>\n</ul>\n"},
    {.name = "emphasis_does_not_cross_code_span",
     .source = "*start `code* end`",
     .expected = "<p>*start <code>code* end</code></p>\n"},
    {.name = "single_character_emphasis",
     .source = "*a*",
     .expected = "<p><em>a</em></p>\n"},
    {.name = "emphasis_opening_followed_by_whitespace",
     .source = "x _ y z_",
     .expected = "<p>x _ y z_</p>\n"},
    {.name = "emphasis_opening_between_letter_and_punctuation",
     .source = "x*(y)*",
     .expected = "<p>x*(y)*</p>\n"},
    {.name = "emphasis_opening_followed_by_non_breaking_space",
     .source = "_\xC2\xA0"
               "x\xC2\xA0_",
     .expected = "<p>_&nbsp;x&nbsp;_</p>\n"},
    {.name = "emphasis_intraword_with_asterisks",
     .source = "un*frigging*believable",
     .expected = "<p>un<em>frigging</em>believable</p>\n"},
    {.name = "emphasis_intraword_with_underscores_is_literal",
     .source = "snake_case_name",
     .expected = "<p>snake_case_name</p>\n"},
    {.name = "emphasis_intraword_with_underscores_in_cyrillic",
     .source = "река_течёт_быстро",
     .expected = "<p>\xd1\x80\xd0\xb5\xd0\xba\xd0\xb0_"
                 "\xd1\x82\xd0\xb5\xd1\x87\xd1\x91\xd1\x82_"
                 "\xd0\xb1\xd1\x8b\xd1\x81\xd1\x82\xd1\x80\xd0\xbe</p>\n"},
    {.name = "emphasis_between_digits",
     .source = "1*2*3\n\n1_2_3",
     .expected = "<p>1<em>2</em>3</p>\n"
                 "<p>1_2_3</p>\n"},
    {.name = "emphasis_underscore_between_letters_and_punctuation",
     .source = "x_(y)_z",
     .expected = "<p>x_(y)_z</p>\n"},
    {.name = "emphasis_underscore_after_punctuation",
     .source = "x._[y]_",
     .expected = "<p>x.<em>[y]</em></p>\n"},
    {.name = "emphasis_mismatched_delimiter_characters",
     .source = "*x_",
     .expected = "<p>*x_</p>\n"},
    {.name = "emphasis_closing_preceded_by_whitespace",
     .source = "_x y _",
     .expected = "<p>_x y _</p>\n"},
    {.name = "emphasis_closing_on_new_line",
     .source = "_x y\n_",
     .expected = "<p>_x y\n"
                 "_</p>\n"},
    {.name = "emphasis_closing_not_right_flanking",
     .source = "_[_x]",
     .expected = "<p>_[_x]</p>\n"},
    {.name = "emphasis_nested_with_punctuation",
     .source = "_[_x_]_",
     .expected = "<p><em>[<em>x</em>]</em></p>\n"},
    {.name = "emphasis_closing_followed_by_letter",
     .source = "*x*y",
     .expected = "<p><em>x</em>y</p>\n"},
    {.name = "emphasis_underscore_closing_followed_by_letter",
     .source = "_x_y\n\n_x_y_z_",
     .expected = "<p>_x_y</p>\n"
                 "<p><em>x_y_z</em></p>\n"},
    {.name = "emphasis_underscore_followed_by_punctuation",
     .source = "_[x]_!",
     .expected = "<p><em>[x]</em>!</p>\n"},
    {.name = "strong_emphasis_opening_followed_by_whitespace",
     .source = "__ x y__",
     .expected = "<p>__ x y__</p>\n"},
    {.name = "strong_emphasis_between_letter_and_punctuation",
     .source = "x__(y)__",
     .expected = "<p>x__(y)__</p>\n"},
    {.name = "strong_emphasis_intraword_with_asterisks",
     .source = "x**y**z",
     .expected = "<p>x<strong>y</strong>z</p>\n"},
    {.name = "strong_emphasis_nested_asterisks",
     .source = "**x, **y**, z**",
     .expected = "<p><strong>x, <strong>y</strong>, z</strong></p>\n"},
    {.name = "strong_emphasis_underscore_after_punctuation",
     .source = "x.__[y]__",
     .expected = "<p>x.<strong>[y]</strong></p>\n"},
    {.name = "emphasis_rule_of_three_nested_strong",
     .source = "_x__y__z_",
     .expected = "<p><em>x__y__z</em></p>\n"},
    {.name = "emphasis_rule_of_three_unmatched",
     .source = "_x__y_",
     .expected = "<p><em>x__y</em></p>\n"},
    {.name = "emphasis_rule_of_three_triple_opening",
     .source = "___x__ y_",
     .expected = "<p><em><strong>x</strong> y</em></p>\n"},
    {.name = "emphasis_rule_of_three_triple_closing",
     .source = "_x __y___",
     .expected = "<p><em>x <strong>y</strong></em></p>\n"},
    {.name = "emphasis_rule_of_three_intraword",
     .source = "a***b***c",
     .expected = "<p>a<em><strong>b</strong></em>c</p>\n"},
    {.name = "emphasis_rule_of_three_long_runs",
     .source = "a****b*******c",
     .expected = "<p>a<strong><strong>b</strong></strong>***c</p>\n"},
    {.name = "emphasis_containing_link",
     .source = "_see [docs](/manual)_",
     .expected = "<p><em>see <a href=\"/manual\">docs</a></em></p>\n"},
    {.name = "emphasis_empty_delimiters_are_literal",
     .source = "__ empty strong\n\n____ empty double",
     .expected = "<p>__ empty strong</p>\n"
                 "<p>____ empty double</p>\n"},
    {.name = "emphasis_spanning_lines",
     .source = "_one\ntwo_",
     .expected = "<p><em>one\n"
                 "two</em></p>\n"},
    {.name = "strong_emphasis_nested_inside_itself",
     .source = "**x **y** z**",
     .expected = "<p><strong>x <strong>y</strong> z</strong></p>\n"},
    {.name = "strong_emphasis_quadruple_delimiters",
     .source = "****x****",
     .expected = "<p><strong><strong>x</strong></strong></p>\n"},
    {.name = "strong_emphasis_quintuple_delimiters",
     .source = "*****x*****",
     .expected = "<p><em><strong><strong>x</strong></strong></em></p>\n"},
    {.name = "emphasis_with_escaped_delimiters",
     .source = "x _\\__\n\nx __\\___",
     .expected = "<p>x <em>_</em></p>\n"
                 "<p>x <strong>_</strong></p>\n"},
    {.name = "emphasis_with_excess_delimiters",
     .source = "_x__\n\n__x_\n\n_x____",
     .expected = "<p><em>x</em>_</p>\n"
                 "<p>_<em>x</em></p>\n"
                 "<p><em>x</em>___</p>\n"},
    {.name = "emphasis_overlapping_delimiters",
     .source = "_x *y_ z*",
     .expected = "<p><em>x *y</em> z*</p>\n"},
    {.name = "emphasis_overlapping_strong_and_emphasis",
     .source = "_x **y _z w** v_",
     .expected = "<p><em>x <strong>y _z w</strong> v</em></p>\n"},
    {.name = "emphasis_unclosed_outer_strong",
     .source = "__x __y z__",
     .expected = "<p>__x <strong>y z</strong></p>\n"},
    {.name = "emphasis_unclosed_outer_emphasis",
     .source = "_x _y z_",
     .expected = "<p>_x <em>y z</em></p>\n"},
    {.name = "emphasis_does_not_span_link_brackets",
     .source = "_[x_](/url)",
     .expected = "<p>_<a href=\"/url\">x_</a></p>\n"},
    {.name = "emphasis_asterisk_does_not_span_link_brackets",
     .source = "*x [y*](/url)",
     .expected = "<p>*x <a href=\"/url\">y*</a></p>\n"},
    {.name = "strong_emphasis_does_not_span_code_span",
     .source = "**x `**` y**",
     .expected = "<p><strong>x <code>**</code> y</strong></p>\n"},
    {.name = "emphasis_does_not_span_autolink",
     .source =
         "_x<https://sourcemeta.com/?a=_>\n\n**x<https://sourcemeta.com/?b=**>",
     .expected = "<p>_x<a "
                 "href=\"https://sourcemeta.com/?a=_\">https://"
                 "sourcemeta.com/?a=_</a></p>\n"
                 "<p>**x<a "
                 "href=\"https://sourcemeta.com/?b=**\">https://"
                 "sourcemeta.com/?b=**</a></p>\n"},
    {.name = "emphasis_does_not_span_link_text_brackets",
     .source = "_a [b_ c]",
     .expected = "<p><em>a [b</em> c]</p>\n"},
    {.name = "emphasis_underscore_closer_before_tilde",
     .source = "_a_~b",
     .expected = "<p><em>a</em>~b</p>\n"},
    // U+203F carries this category. CommonMark section 6.2 makes a run
    // left-flanking only where it is not followed by punctuation, or is
    // followed by punctuation and preceded by whitespace or punctuation, so a
    // run between a letter and this character opens nothing and the asterisks
    // stay literal
    {.name = "emphasis_between_a_letter_and_connector_punctuation",
     .source = "foo*"
               "\xE2\x80\xBF"
               "bar*",
     .expected = "<p>foo*"
                 "\xE2\x80\xBF"
                 "bar*</p>\n"},
    // U+2013 carries this category. CommonMark section 6.2 makes a run
    // left-flanking only where it is not followed by punctuation, or is
    // followed by punctuation and preceded by whitespace or punctuation, so a
    // run between a letter and this character opens nothing and the asterisks
    // stay literal
    {.name = "emphasis_between_a_letter_and_dash_punctuation",
     .source = "foo*"
               "\xE2\x80\x93"
               "bar*",
     .expected = "<p>foo*"
                 "\xE2\x80\x93"
                 "bar*</p>\n"},
    // U+2045 carries this category. CommonMark section 6.2 makes a run
    // left-flanking only where it is not followed by punctuation, or is
    // followed by punctuation and preceded by whitespace or punctuation, so a
    // run between a letter and this character opens nothing and the asterisks
    // stay literal
    {.name = "emphasis_between_a_letter_and_open_punctuation",
     .source = "foo*"
               "\xE2\x81\x85"
               "bar*",
     .expected = "<p>foo*"
                 "\xE2\x81\x85"
                 "bar*</p>\n"},
    // U+2046 carries this category. CommonMark section 6.2 makes a run
    // left-flanking only where it is not followed by punctuation, or is
    // followed by punctuation and preceded by whitespace or punctuation, so a
    // run between a letter and this character opens nothing and the asterisks
    // stay literal
    {.name = "emphasis_between_a_letter_and_close_punctuation",
     .source = "foo*"
               "\xE2\x81\x86"
               "bar*",
     .expected = "<p>foo*"
                 "\xE2\x81\x86"
                 "bar*</p>\n"},
    // U+2018 carries this category. CommonMark section 6.2 makes a run
    // left-flanking only where it is not followed by punctuation, or is
    // followed by punctuation and preceded by whitespace or punctuation, so a
    // run between a letter and this character opens nothing and the asterisks
    // stay literal
    {.name = "emphasis_between_a_letter_and_initial_punctuation",
     .source = "foo*"
               "\xE2\x80\x98"
               "bar*",
     .expected = "<p>foo*"
                 "\xE2\x80\x98"
                 "bar*</p>\n"},
    // U+2019 carries this category. CommonMark section 6.2 makes a run
    // left-flanking only where it is not followed by punctuation, or is
    // followed by punctuation and preceded by whitespace or punctuation, so a
    // run between a letter and this character opens nothing and the asterisks
    // stay literal
    {.name = "emphasis_between_a_letter_and_final_punctuation",
     .source = "foo*"
               "\xE2\x80\x99"
               "bar*",
     .expected = "<p>foo*"
                 "\xE2\x80\x99"
                 "bar*</p>\n"},
    // U+00A1 carries this category. CommonMark section 6.2 makes a run
    // left-flanking only where it is not followed by punctuation, or is
    // followed by punctuation and preceded by whitespace or punctuation, so a
    // run between a letter and this character opens nothing and the asterisks
    // stay literal
    {.name = "emphasis_between_a_letter_and_other_punctuation",
     .source = "foo*"
               "\xC2\xA1"
               "bar*",
     .expected = "<p>foo*"
                 "\xC2\xA1"
                 "bar*</p>\n"},
    // GFM section 6.4 leaves the delimiters a closer did not take in place,
    // where they can only close, so the next closer reads past them
    {.name = "closer_left_over_by_an_earlier_one_opens_nothing",
     .source = "*a** b*",
     .expected = "<p><em>a</em>* b*</p>\n"},
    // The whitespace of GFM section 2.1 includes the form feed, so a run it
    // flanks opens and closes emphasis the way a space would
    {.name = "italic_flanked_by_form_feeds",
     .source = "a\f*italic*\fb",
     .expected = "<p>a\f<em>italic</em>\fb</p>\n"},
    // The tabulation of that same whitespace, which a paragraph carries through
    // rather than expanding, so it reaches a run as the character it is
    {.name = "italic_flanked_by_tabulations",
     .source = "a\t*italic*\tb",
     .expected = "<p>a\t<em>italic</em>\tb</p>\n"},
    // The punctuation of GFM section 2.1 includes the connector punctuation
    // above the ASCII range, here the fullwidth low line of U+FF3F
    {.name = "italic_flanked_by_connector_punctuation",
     .source = "\xEF\xBC\xBF*italic*\xEF\xBC\xBF",
     .expected = "<p>\xEF\xBC\xBF<em>italic</em>\xEF\xBC\xBF</p>\n"}) {
  EXPECT_EQ(sourcemeta::core::markdown_to_html(test_case.source),
            test_case.expected);
}
