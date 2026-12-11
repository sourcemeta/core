#include <sourcemeta/core/markdown.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

using namespace std::literals::string_view_literals;

struct Character {
  std::string_view name;
  std::string_view source;
  std::string_view expected;
};

TEST_TABLE(
    Character,
    {.name = "ampersand_in_text",
     .source = "AT&T",
     .expected = "<p>AT&amp;T</p>\n"},
    {.name = "angle_brackets_in_text",
     .source = "1 < 2 and 3 > 2",
     .expected = "<p>1 &lt; 2 and 3 &gt; 2</p>\n"},
    {.name = "unicode_content",
     .source = "Hello \xC3\xA9\xC3\xA0\xC3\xBC",
     .expected = "<p>Hello \xC3\xA9\xC3\xA0\xC3\xBC</p>\n"},
    {.name = "cjk_characters",
     .source = "\xE4\xBD\xA0\xE5\xA5\xBD",
     .expected = "<p>\xE4\xBD\xA0\xE5\xA5\xBD</p>\n"},
    {.name = "emoji",
     .source = "\xF0\x9F\x98\x80",
     .expected = "<p>\xF0\x9F\x98\x80</p>\n"},
    {.name = "invalid_utf8_is_replaced",
     .source = "hello \xFF world",
     .expected = "<p>hello \xEF\xBF\xBD world</p>\n"},
    {.name = "tab_indented_code_block",
     .source = "\tlime\tpear\t\tplum",
     .expected = "<pre><code>lime\tpear\t\tplum\n"
                 "</code></pre>\n"},
    {.name = "tab_after_space_indented_code_block",
     .source = " \tlime\tpear",
     .expected = "<pre><code>lime\tpear\n"
                 "</code></pre>\n"},
    {.name = "tab_list_item_continuation",
     .source = " - kiwi\n\n\tmango",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>kiwi</p>\n"
                 "<p>mango</p>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "tab_list_item_indented_code",
     .source = "* kiwi\n\n\t\tmango",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>kiwi</p>\n"
                 "<pre><code>  mango\n"
                 "</code></pre>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "tab_after_blockquote_marker",
     .source = ">\t\tcedar\n>\t\toak",
     .expected = "<blockquote>\n"
                 "<pre><code>  cedar\n"
                 "  oak\n"
                 "</code></pre>\n"
                 "</blockquote>\n"},
    {.name = "tab_after_list_marker",
     .source = "+\t\tcedar",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<pre><code>  cedar\n"
                 "</code></pre>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "tab_after_heading_marker",
     .source = "##\tTitle",
     .expected = "<h2>Title</h2>\n"},
    {.name = "tab_between_thematic_break_characters",
     .source = "-\t-\t-",
     .expected = "<hr />\n"},
    {.name = "crlf_line_endings",
     .source = "## Title\r\ntext\r\n\r\nmore",
     .expected = "<h2>Title</h2>\n"
                 "<p>text</p>\n"
                 "<p>more</p>\n"},
    {.name = "cr_line_endings",
     .source = "## Title\rtext\r\rmore",
     .expected = "<h2>Title</h2>\n"
                 "<p>text</p>\n"
                 "<p>more</p>\n"},
    {.name = "mixed_line_endings",
     .source = "one\rtwo\r\nthree\nfour",
     .expected = "<p>one\n"
                 "two\n"
                 "three\n"
                 "four</p>\n"},
    {.name = "byte_order_mark_before_list",
     .source = "\xEF\xBB\xBF"
               "* item",
     .expected = "<ul>\n"
                 "<li>item</li>\n"
                 "</ul>\n"},
    {.name = "text_with_special_characters",
     .source = "cost: $5 + 10% ; done?",
     .expected = "<p>cost: $5 + 10% ; done?</p>\n"},
    {.name = "text_with_greek_characters",
     .source = "λέξη και φράση",
     .expected = "<p>\xce\xbb\xce\xad\xce\xbe\xce\xb7 \xce\xba\xce\xb1\xce\xb9 "
                 "\xcf\x86\xcf\x81\xce\xac\xcf\x83\xce\xb7</p>\n"},
    {.name = "text_internal_spaces_preserved",
     .source = "wide     gap",
     .expected = "<p>wide     gap</p>\n"},
    {.name = "invalid_utf8_truncated_two_byte_sequence_at_end",
     .source = "caf\xC3",
     .expected = "<p>caf\xef\xbf\xbd</p>\n"},
    {.name = "invalid_utf8_truncated_three_byte_sequence_mid_text",
     .source = "x\xE2\x82"
               "b",
     .expected = "<p>x\xef\xbf\xbd"
                 "b</p>\n"},
    {.name = "invalid_utf8_truncated_four_byte_sequence_before_newline",
     .source = "x\xF0\x9F\x98\ny",
     .expected = "<p>x\xef\xbf\xbd\n"
                 "y</p>\n"},
    {.name = "invalid_utf8_stray_continuation_byte",
     .source = "x\x80y",
     .expected = "<p>x\xef\xbf\xbdy</p>\n"},
    {.name = "invalid_utf8_consecutive_continuation_bytes",
     .source = "\x80\x81\xBF",
     .expected = "<p>\xef\xbf\xbd\xef\xbf\xbd\xef\xbf\xbd</p>\n"},
    {.name = "invalid_utf8_overlong_encoded_slash",
     .source = "path\xC0\xAF"
               "etc",
     .expected = "<p>path\xef\xbf\xbd\xef\xbf\xbd"
                 "etc</p>\n"},
    {.name = "invalid_utf8_overlong_encoded_nul",
     .source = "x\xE0\x80\x80y",
     .expected = "<p>x\xef\xbf\xbd\xef\xbf\xbd\xef\xbf\xbdy</p>\n"},
    {.name = "invalid_utf8_encoded_surrogate",
     .source = "x\xED\xA0\x80y",
     .expected = "<p>x\xef\xbf\xbd\xef\xbf\xbd\xef\xbf\xbdy</p>\n"},
    {.name = "invalid_utf8_code_point_above_unicode_range",
     .source = "x\xF4\x90\x80\x80y",
     .expected = "<p>x\xef\xbf\xbd\xef\xbf\xbd\xef\xbf\xbd\xef\xbf\xbdy</p>\n"},
    {.name = "invalid_utf8_five_byte_sequence",
     .source = "x\xF8\x88\x80\x80\x80y",
     .expected =
         "<p>x\xef\xbf\xbd\xef\xbf\xbd\xef\xbf\xbd\xef\xbf\xbd\xef\xbf\xbdy<"
         "/p>\n"},
    {.name = "invalid_utf8_lead_byte_followed_by_ascii",
     .source = "\xE4"
               "abc",
     .expected = "<p>\xef\xbf\xbd"
                 "abc</p>\n"},
    {.name = "invalid_utf8_bytes_fe_and_ff",
     .source = "\xFE\xFF text",
     .expected = "<p>\xef\xbf\xbd\xef\xbf\xbd text</p>\n"},
    {.name = "invalid_utf8_in_heading",
     .source = "# t\xFFitle",
     .expected = "<h1>t\xef\xbf\xbditle</h1>\n"},
    {.name = "invalid_utf8_in_code_span",
     .source = "`a\xFF"
               "b`",
     .expected = "<p><code>a\xef\xbf\xbd"
                 "b</code></p>\n"},
    {.name = "invalid_utf8_in_fenced_code",
     .source = "```\n\xC3\n```",
     .expected = "<pre><code>\xef\xbf\xbd\n"
                 "</code></pre>\n"},
    {.name = "invalid_utf8_in_fenced_code_info_string",
     .source = "```l\xFF"
               "ang\ncode\n```",
     .expected = "<pre><code class=\"language-l\xef\xbf\xbd"
                 "ang\">code\n"
                 "</code></pre>\n"},
    {.name = "invalid_utf8_in_indented_code",
     .source = "    \xE2\x82\n    next",
     .expected = "<pre><code>\xef\xbf\xbd\n"
                 "next\n"
                 "</code></pre>\n"},
    {.name = "invalid_utf8_in_link_destination",
     .source = "[x](/a\xFF"
               "b)",
     .expected = "<p><a href=\"/a%EF%BF%BDb\">x</a></p>\n"},
    {.name = "invalid_utf8_in_link_title",
     .source = "[x](/a 't\xC3')",
     .expected = "<p><a href=\"/a\" title=\"t\xef\xbf\xbd\">x</a></p>\n"},
    {.name = "invalid_utf8_in_reference_label",
     .source = "[l\xFF]\n\n[l\xFF]: /x",
     .expected = "<p><a href=\"/x\">l\xef\xbf\xbd</a></p>\n"},
    {.name = "invalid_utf8_in_autolink",
     .source = "<https://sourcemeta.com/\xFF>",
     .expected = "<p><a "
                 "href=\"https://sourcemeta.com/%EF%BF%BD\">https://"
                 "sourcemeta.com/\xef\xbf\xbd</a></p>\n"},
    {.name = "invalid_utf8_in_extended_autolink",
     .source = "www.sourcemeta.com/\xC3path",
     .expected =
         "<p><a "
         "href=\"http://www.sourcemeta.com/"
         "%EF%BF%BDpath\">www.sourcemeta.com/\xef\xbf\xbdpath</a></p>\n"},
    {.name = "invalid_utf8_in_table_cell",
     .source = "| a |\n| - |\n| \xFF |",
     .expected = "<table>\n"
                 "<thead>\n"
                 "<tr>\n"
                 "<th>a</th>\n"
                 "</tr>\n"
                 "</thead>\n"
                 "<tbody>\n"
                 "<tr>\n"
                 "<td>\xef\xbf\xbd</td>\n"
                 "</tr>\n"
                 "</tbody>\n"
                 "</table>\n"},
    {.name = "invalid_utf8_in_image_description",
     .source = "![\xC3](/i.png)",
     .expected = "<p><img src=\"/i.png\" alt=\"\xef\xbf\xbd\" /></p>\n"},
    {.name = "invalid_utf8_between_emphasis_delimiters",
     .source = "*\xFF*",
     .expected = "<p><em>\xef\xbf\xbd</em></p>\n"},
    {.name = "invalid_utf8_in_footnote_label",
     .source = "x[^\xFF]\n\n[^\xFF]: note",
     .expected =
         "<p>x<sup class=\"footnote-ref\"><a href=\"#fn-%EF%BF%BD\" "
         "id=\"fnref-%EF%BF%BD\" data-footnote-ref>1</a></sup></p>\n"
         "<section class=\"footnotes\" data-footnotes>\n"
         "<ol>\n"
         "<li id=\"fn-%EF%BF%BD\">\n"
         "<p>note <a href=\"#fnref-%EF%BF%BD\" class=\"footnote-backref\" "
         "data-footnote-backref data-footnote-backref-idx=\"1\" "
         "aria-label=\"Back to reference 1\">\xe2\x86\xa9</a></p>\n"
         "</li>\n"
         "</ol>\n"
         "</section>\n"},
    {.name = "invalid_utf8_inside_entity_like_text",
     .source = "&\xFF"
               "amp;",
     .expected = "<p>&amp;\xef\xbf\xbd"
                 "amp;</p>\n"},
    {.name = "nul_character_at_start",
     .source = "\0text"sv,
     .expected = "<p>\xef\xbf\xbdtext</p>\n"},
    {.name = "nul_character_in_code_span",
     .source = "`x\0y`"sv,
     .expected = "<p><code>x\xef\xbf\xbdy</code></p>\n"},
    {.name = "nul_character_in_fenced_code",
     .source = "```\nx\0y\n```"sv,
     .expected = "<pre><code>x\xef\xbf\xbdy\n"
                 "</code></pre>\n"},
    {.name = "nul_character_in_link_destination",
     .source = "[x](/a\0z)"sv,
     .expected = "<p><a href=\"/a%EF%BF%BDz\">x</a></p>\n"},
    {.name = "nul_character_in_heading",
     .source = "# a\0"sv,
     .expected = "<h1>a\xef\xbf\xbd</h1>\n"},
    {.name = "nul_character_in_table_cell",
     .source = "| a |\n| - |\n| \0 |"sv,
     .expected = "<table>\n"
                 "<thead>\n"
                 "<tr>\n"
                 "<th>a</th>\n"
                 "</tr>\n"
                 "</thead>\n"
                 "<tbody>\n"
                 "<tr>\n"
                 "<td>\xef\xbf\xbd</td>\n"
                 "</tr>\n"
                 "</tbody>\n"
                 "</table>\n"},
    {.name = "start_of_heading_control_character_preserved",
     .source = "x\x01y",
     .expected = "<p>x\x01y</p>\n"},
    {.name = "delete_character_preserved",
     .source = "x\x7Fy",
     .expected = "<p>x\x7fy</p>\n"},
    {.name = "form_feed_between_words",
     .source = "a\fz",
     .expected = "<p>a\x0cz</p>\n"},
    {.name = "vertical_tab_between_words",
     .source = "a\vz",
     .expected = "<p>a\x0bz</p>\n"},
    {.name = "form_feed_between_thematic_break_characters",
     .source = "-\f-\f-",
     .expected = "<p>-\x0c-\x0c-</p>\n"},
    {.name = "lone_carriage_return_at_end",
     .source = "text\r",
     .expected = "<p>text</p>\n"},
    {.name = "carriage_return_before_list_item",
     .source = "a\r* b",
     .expected = "<p>a</p>\n"
                 "<ul>\n"
                 "<li>b</li>\n"
                 "</ul>\n"},
    {.name = "crlf_after_trailing_spaces_is_hard_break",
     .source = "a  \r\nb",
     .expected = "<p>a<br />\n"
                 "b</p>\n"},
    {.name = "non_breaking_space_after_list_marker_is_not_list",
     .source = "*\xC2\xA0item",
     .expected = "<p>*&nbsp;item</p>\n"},
    {.name = "em_spaces_do_not_indent_code",
     .source = "\xE2\x80\x83\xE2\x80\x83\xE2\x80\x83\xE2\x80\x83"
               "code",
     .expected = "<p>\xe2\x80\x83\xe2\x80\x83\xe2\x80\x83\xe2\x80\x83"
                 "code</p>\n"},
    {.name = "zero_width_joiner_sequence_preserved",
     .source = "\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x92\xBB",
     .expected = "<p>\xf0\x9f\x91\xa8\xe2\x80\x8d\xf0\x9f\x92\xbb</p>\n"},
    {.name = "combining_accent_preserved",
     .source = "e\xCC\x81",
     .expected = "<p>e\xcc\x81</p>\n"},
    {.name = "right_to_left_text_preserved",
     .source = "\xD7\xA9\xD7\x9C\xD7\x95\xD7\x9D",
     .expected = "<p>\xd7\xa9\xd7\x9c\xd7\x95\xd7\x9d</p>\n"},
    {.name = "byte_order_mark_after_first_line",
     .source = "a\n\xEF\xBB\xBF"
               "b",
     .expected = "<p>a\n"
                 "\xef\xbb\xbf"
                 "b</p>\n"},
    {.name = "four_byte_character_in_link_destination",
     .source = "[x](/\xF0\x9F\x98\x80)",
     .expected = "<p><a href=\"/%F0%9F%98%80\">x</a></p>\n"},
    {.name = "non_ascii_link_destination_is_percent_encoded",
     .source = "[x](/caf\xC3\xA9)",
     .expected = "<p><a href=\"/caf%C3%A9\">x</a></p>\n"},
    {.name = "quotes_in_text_are_escaped",
     .source = "say \"hi\" and 'bye'",
     .expected = "<p>say &quot;hi&quot; and &#39;bye&#39;</p>\n"},
    {.name = "nul_characters_are_replaced",
     .source = "one\0two\0"sv,
     .expected = "<p>one\xef\xbf\xbdtwo\xef\xbf\xbd</p>\n"},
    // A label is matched against the definitions by the name it reduces to, and
    // what a byte sequence that is not well formed stands for is settled on the
    // whole input beforehand, so both halves of the pair reduce to the same
    // name
    {.name = "invalid_utf8_in_a_link_reference_label_is_replaced",
     .source = "[\xFF]: /url\n\n[\xFF]",
     .expected = "<p><a href=\"/url\">\xEF\xBF\xBD</a></p>\n"},
    // GFM section 2.1 counts a tab among the Unicode whitespace that the
    // flanking rules of GFM section 6.4 read around a delimiter run
    {.name = "tab_before_an_emphasis_opener",
     .source = "one\t*two*",
     .expected = "<p>one\t<em>two</em></p>\n"},
    // GFM section 2.1 counts a form feed among the Unicode whitespace too,
    // while leaving the line tabulation out of that class
    {.name = "form_feed_before_an_emphasis_opener",
     .source = "one\f*two*",
     .expected = "<p>one\f<em>two</em></p>\n"},
    // GFM section 6.2 ends a character reference with a semicolon, so a digit
    // run that something else follows is text
    {.name = "decimal_reference_followed_by_a_letter",
     .source = "one &#123x two",
     .expected = "<p>one &amp;#123x two</p>\n"}) {
  EXPECT_EQ(sourcemeta::core::markdown_to_html(test_case.source),
            test_case.expected);
}
