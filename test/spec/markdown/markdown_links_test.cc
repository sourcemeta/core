#include <sourcemeta/core/markdown.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

struct Link {
  std::string_view name;
  std::string_view source;
  std::string_view expected;
};

TEST_TABLE(
    Link,
    {.name = "inline_link",
     .source = "[click here](https://example.com)",
     .expected = "<p><a href=\"https://example.com\">click here</a></p>\n"},
    {.name = "inline_link_with_title",
     .source = "[click](https://example.com \"My Title\")",
     .expected = "<p><a href=\"https://example.com\" title=\"My "
                 "Title\">click</a></p>\n"},
    {.name = "reference_link",
     .source = "[click][ref]\n\n[ref]: https://example.com",
     .expected = "<p><a href=\"https://example.com\">click</a></p>\n"},
    {.name = "reference_link_with_title",
     .source = "[click][ref]\n\n[ref]: https://example.com \"Title\"",
     .expected =
         "<p><a href=\"https://example.com\" title=\"Title\">click</a></p>\n"},
    {.name = "collapsed_reference_link",
     .source = "[example][]\n\n[example]: https://example.com",
     .expected = "<p><a href=\"https://example.com\">example</a></p>\n"},
    {.name = "shortcut_reference_link",
     .source = "[example]\n\n[example]: https://example.com",
     .expected = "<p><a href=\"https://example.com\">example</a></p>\n"},
    {.name = "link_with_emphasis_inside",
     .source = "[**bold link**](https://example.com)",
     .expected = "<p><a href=\"https://example.com\"><strong>bold "
                 "link</strong></a></p>\n"},
    {.name = "code_inside_link",
     .source = "[`code`](https://example.com)",
     .expected =
         "<p><a href=\"https://example.com\"><code>code</code></a></p>\n"},
    {.name = "link_with_special_chars_in_url",
     .source = "[search](https://example.com/q?a=1&b=2)",
     .expected =
         "<p><a href=\"https://example.com/q?a=1&amp;b=2\">search</a></p>\n"},
    {.name = "link_reference_definition_title_on_next_line",
     .source = "[docs]: /manual\n\"The manual\"\n\n[docs]",
     .expected = "<p><a href=\"/manual\" title=\"The manual\">docs</a></p>\n"},
    {.name = "link_reference_definition_spread_over_lines",
     .source = "  [docs]:\n    /manual\n     (Manual)  \n\n[docs]",
     .expected = "<p><a href=\"/manual\" title=\"Manual\">docs</a></p>\n"},
    {.name = "link_reference_definition_multiline_title",
     .source = "[docs]: /manual \"\nfirst\nsecond\n\"\n\n[docs]",
     .expected = "<p><a href=\"/manual\" title=\"\n"
                 "first\n"
                 "second\n"
                 "\">docs</a></p>\n"},
    {.name = "link_reference_definition_title_with_blank_line_is_invalid",
     .source = "[docs]: /manual \"first\n\nsecond\"\n\n[docs]",
     .expected = "<p>[docs]: /manual &quot;first</p>\n"
                 "<p>second&quot;</p>\n"
                 "<p>[docs]</p>\n"},
    {.name = "link_reference_definition_destination_on_next_line",
     .source = "[docs]:\n  /manual\n\n[docs]",
     .expected = "<p><a href=\"/manual\">docs</a></p>\n"},
    {.name = "link_reference_definition_missing_destination",
     .source = "[docs]:\n\ntext [docs]",
     .expected = "<p>[docs]:</p>\n"
                 "<p>text [docs]</p>\n"},
    {.name = "link_reference_definition_empty_angle_destination",
     .source = "[docs]: <>\n\n[docs]",
     .expected = "<p><a href=\"\">docs</a></p>\n"},
    {.name = "link_reference_definition_title_without_separating_space",
     .source = "[docs]: /manual\"title\"\n\n[docs]",
     .expected = "<p><a href=\"/manual%22title%22\">docs</a></p>\n"},
    {.name = "link_reference_definition_backslash_escapes",
     .source = "[docs]: /a\\b\\#c 'it\\'s'\n\n[docs]",
     .expected = "<p><a href=\"/a%5Cb#c\" title=\"it&#39;s\">docs</a></p>\n"},
    {.name = "link_reference_definition_after_its_use",
     .source = "See [docs].\n\n[docs]: /manual",
     .expected = "<p>See <a href=\"/manual\">docs</a>.</p>\n"},
    {.name = "link_reference_definition_first_one_wins",
     .source = "[docs]\n\n[docs]: /one\n\n[docs]: /two",
     .expected = "<p><a href=\"/one\">docs</a></p>\n"},
    {.name = "link_reference_definition_label_case_insensitive",
     .source = "[DoCs]: /manual\n\n[dOcS]",
     .expected = "<p><a href=\"/manual\">dOcS</a></p>\n"},
    {.name = "link_reference_definition_label_full_case_folding",
     .source = "[STRASSE]: /road\n\n[straße]",
     .expected = "<p><a href=\"/road\">stra\xc3\x9f"
                 "e</a></p>\n"},
    {.name = "link_reference_definition_alone_renders_nothing",
     .source = "[docs]: /manual 'Manual'",
     .expected = ""},
    {.name = "link_reference_definition_with_trailing_text_is_paragraph",
     .source = "[docs]: /manual 'Manual' trailing",
     .expected = "<p>[docs]: /manual &#39;Manual&#39; trailing</p>\n"},
    {.name = "link_reference_definition_title_with_trailing_text_on_next_line",
     .source = "[docs]: /manual\n'Manual' trailing\n\n[docs]",
     .expected = "<p>&#39;Manual&#39; trailing</p>\n"
                 "<p><a href=\"/manual\">docs</a></p>\n"},
    {.name = "link_reference_definition_indented_four_spaces_is_code",
     .source = "    [docs]: /manual\n\n[docs]",
     .expected = "<pre><code>[docs]: /manual\n"
                 "</code></pre>\n"
                 "<p>[docs]</p>\n"},
    {.name = "link_reference_definition_inside_fenced_code_is_content",
     .source = "~~~\n[docs]: /manual\n~~~\n\n[docs]",
     .expected = "<pre><code>[docs]: /manual\n"
                 "</code></pre>\n"
                 "<p>[docs]</p>\n"},
    {.name = "link_reference_definition_cannot_interrupt_paragraph",
     .source = "Intro\n[docs]: /manual\n\n[docs]",
     .expected = "<p>Intro\n"
                 "[docs]: /manual</p>\n"
                 "<p>[docs]</p>\n"},
    {.name = "link_reference_definition_between_heading_and_blockquote",
     .source = "## [Docs]\n[docs]: /manual\n> quoted",
     .expected = "<h2><a href=\"/manual\">Docs</a></h2>\n"
                 "<blockquote>\n"
                 "<p>quoted</p>\n"
                 "</blockquote>\n"},
    {.name = "link_reference_definition_followed_by_dashes",
     .source = "[docs]: /manual\n---\n[docs]",
     .expected = "<p>---\n"
                 "<a href=\"/manual\">docs</a></p>\n"},
    {.name = "link_reference_definitions_consecutive",
     .source =
         "[one]: /1 'One'\n[two]: /2\n  'Two'\n[three]: </3>\n\n[one] [two] "
         "[three]",
     .expected = "<p><a href=\"/1\" title=\"One\">one</a> <a href=\"/2\" "
                 "title=\"Two\">two</a> <a href=\"/3\">three</a></p>\n"},
    {.name = "link_reference_definition_inside_blockquote_is_global",
     .source = "> [docs]: /manual\n\n[docs]",
     .expected = "<blockquote>\n"
                 "</blockquote>\n"
                 "<p><a href=\"/manual\">docs</a></p>\n"},
    {.name = "link_reference_definition_label_whitespace_normalized",
     .source = "[the   long\n label]: /manual\n\n[The long label]",
     .expected = "<p><a href=\"/manual\">The long label</a></p>\n"},
    {.name = "link_reference_definition_label_line_tabulation_normalized",
     .source = "[the\flong\vlabel]: /manual\n\n[The long label]",
     .expected = "<p><a href=\"/manual\">The long label</a></p>\n"},
    {.name = "link_reference_definition_empty_label_is_invalid",
     .source = "[]: /manual\n\n[] text",
     .expected = "<p>[]: /manual</p>\n"
                 "<p>[] text</p>\n"},
    {.name = "link_reference_definition_whitespace_label_is_invalid",
     .source = "[  ]: /manual\n\n[  ]",
     .expected = "<p>[  ]: /manual</p>\n"
                 "<p>[  ]</p>\n"},
    {.name = "link_destination_single_space",
     .source = "[docs]( )",
     .expected = "<p><a href=\"\">docs</a></p>\n"},
    {.name = "link_destination_empty_angle_brackets_with_spaces",
     .source = "[docs]( <> )",
     .expected = "<p><a href=\"\">docs</a></p>\n"},
    {.name = "link_destination_angle_brackets_with_spaces",
     .source = "[docs](<a b c>)",
     .expected = "<p><a href=\"a%20b%20c\">docs</a></p>\n"},
    {.name = "link_destination_angle_brackets_with_surrounding_spaces",
     .source = "[docs](< a >)",
     .expected = "<p><a href=\"%20a%20\">docs</a></p>\n"},
    {.name = "link_destination_with_space_is_not_link",
     .source = "[docs](/a b)",
     .expected = "<p>[docs](/a b)</p>\n"},
    {.name = "link_destination_with_control_character_is_not_link",
     .source = "[docs](/a\x01y)",
     .expected = "<p>[docs](/a\x01y)</p>\n"},
    {.name = "link_destination_with_newline_is_not_link",
     .source = "[docs](/a\n/b)",
     .expected = "<p>[docs](/a\n"
                 "/b)</p>\n"},
    {.name = "link_destination_angle_brackets_with_newline_is_not_link",
     .source = "[docs](</a\nb>)",
     .expected = "<p>[docs](&lt;/a\n"
                 "b&gt;)</p>\n"},
    {.name = "link_destination_angle_brackets_with_closing_paren",
     .source = "[docs](<a)b>)",
     .expected = "<p><a href=\"a)b\">docs</a></p>\n"},
    {.name = "link_destination_unmatched_angle_bracket",
     .source = "[docs](<a\\>)",
     .expected = "<p>[docs](&lt;a&gt;)</p>\n"},
    {.name = "link_destination_invalid_angle_bracket_forms",
     .source = "[x](<y)z\n[x](<y>z)",
     .expected = "<p>[x](&lt;y)z\n"
                 "[x](<!-- raw HTML omitted -->z)</p>\n"},
    {.name = "link_destination_escaped_parentheses",
     .source = "[docs](\\(a\\)b)",
     .expected = "<p><a href=\"(a)b\">docs</a></p>\n"},
    {.name = "link_destination_balanced_parentheses",
     .source = "[docs](a(b(c)d)e)",
     .expected = "<p><a href=\"a(b(c)d)e\">docs</a></p>\n"},
    {.name = "link_destination_unbalanced_parentheses_is_not_link",
     .source = "[docs](a(b(c)d)",
     .expected = "<p>[docs](a(b(c)d)</p>\n"},
    {.name = "link_destination_escaped_ampersand_is_not_an_entity",
     .source = "[docs](/x\\&amp;y)",
     .expected = "<p><a href=\"/x&amp;amp;y\">docs</a></p>\n"},
    {.name = "link_destination_escaped_unbalanced_parentheses",
     .source = "[docs](a\\(b\\(c)",
     .expected = "<p><a href=\"a(b(c\">docs</a></p>\n"},
    {.name = "link_destination_angle_brackets_unbalanced_parentheses",
     .source = "[docs](<a(b(c>)",
     .expected = "<p><a href=\"a(b(c\">docs</a></p>\n"},
    {.name = "link_destination_backslash_escapes",
     .source = "[docs](a\\]\\!)",
     .expected = "<p><a href=\"a%5D!\">docs</a></p>\n"},
    {.name = "link_destination_fragments_and_queries",
     .source = "[x](#top)\n\n[y](https://sourcemeta.com/?q=1#top)",
     .expected = "<p><a href=\"#top\">x</a></p>\n"
                 "<p><a href=\"https://sourcemeta.com/?q=1#top\">y</a></p>\n"},
    {.name = "link_destination_backslash_before_letter",
     .source = "[docs](a\\zb)",
     .expected = "<p><a href=\"a%5Czb\">docs</a></p>\n"},
    {.name = "link_destination_percent_encoding_and_entities",
     .source = "[docs](caf%C3%A9&eacute;)",
     .expected = "<p><a href=\"caf%C3%A9%C3%A9\">docs</a></p>\n"},
    {.name = "link_destination_that_looks_like_title",
     .source = "[docs]('Title')",
     .expected = "<p><a href=\"&#39;Title&#39;\">docs</a></p>\n"},
    {.name = "link_title_quote_styles",
     .source = "[a](/x 'one') [b](/y (two)) [c](/z \"three\")",
     .expected =
         "<p><a href=\"/x\" title=\"one\">a</a> <a href=\"/y\" "
         "title=\"two\">b</a> <a href=\"/z\" title=\"three\">c</a></p>\n"},
    {.name = "link_title_escaped_quotes_and_entities",
     .source = "[docs](/x 'it\\'s &amp; more')",
     .expected =
         "<p><a href=\"/x\" title=\"it&#39;s &amp; more\">docs</a></p>\n"},
    {.name = "link_title_escaped_ampersand_is_not_an_entity",
     .source = "[docs](/x 'a\\&amp;b')",
     .expected = "<p><a href=\"/x\" title=\"a&amp;amp;b\">docs</a></p>\n"},
    {.name = "link_title_separated_by_non_breaking_space",
     .source = "[docs](/x\xC2\xA0'title')",
     .expected = "<p><a href=\"/x%C2%A0&#39;title&#39;\">docs</a></p>\n"},
    {.name = "link_title_with_unescaped_inner_quote_is_not_link",
     .source = "[docs](/x 'a'b')",
     .expected = "<p>[docs](/x &#39;a&#39;b&#39;)</p>\n"},
    {.name = "link_title_parentheses_with_quotes_inside",
     .source = "[docs](/x (with 'single' and \"double\"))",
     .expected = "<p><a href=\"/x\" title=\"with &#39;single&#39; and "
                 "&quot;double&quot;\">docs</a></p>\n"},
    {.name = "link_whitespace_around_destination_and_title",
     .source = "[docs](\n  /x\n  'title'\n)",
     .expected = "<p><a href=\"/x\" title=\"title\">docs</a></p>\n"},
    {.name = "link_spaces_before_parentheses_is_not_link",
     .source = "[docs]  (/x)",
     .expected = "<p>[docs]  (/x)</p>\n"},
    {.name = "link_text_with_balanced_brackets",
     .source = "[a [b] [c [d]]](/x)",
     .expected = "<p><a href=\"/x\">a [b] [c [d]]</a></p>\n"},
    {.name = "link_text_with_unbalanced_closing_bracket",
     .source = "[a] b](/x)",
     .expected = "<p>[a] b](/x)</p>\n"},
    {.name = "link_text_with_unbalanced_opening_bracket",
     .source = "[a [b](/x)",
     .expected = "<p>[a <a href=\"/x\">b</a></p>\n"},
    {.name = "link_text_with_escaped_bracket",
     .source = "[a \\] b](/x)",
     .expected = "<p><a href=\"/x\">a ] b</a></p>\n"},
    {.name = "link_text_with_inline_content",
     .source = "[_a_ __b__ `c` ~~d~~](/x)",
     .expected = "<p><a href=\"/x\"><em>a</em> <strong>b</strong> "
                 "<code>c</code> <del>d</del></a></p>\n"},
    {.name = "link_text_with_image",
     .source = "[![logo](/logo.png 'Logo')](/home)",
     .expected = "<p><a href=\"/home\"><img src=\"/logo.png\" alt=\"logo\" "
                 "title=\"Logo\" /></a></p>\n"},
    {.name = "link_inside_link_text_is_not_allowed",
     .source = "[a [b](/inner) c](/outer)",
     .expected = "<p>[a <a href=\"/inner\">b</a> c](/outer)</p>\n"},
    {.name = "link_inside_emphasis_inside_link_text",
     .source = "[a _[b](/inner)_](/outer)",
     .expected = "<p>[a <em><a href=\"/inner\">b</a></em>](/outer)</p>\n"},
    {.name = "link_text_brackets_take_precedence_over_emphasis",
     .source = "_[a_](/x)",
     .expected = "<p>_<a href=\"/x\">a_</a></p>\n"},
    {.name = "link_brackets_take_precedence_over_emphasis",
     .source = "[a _b](/x_)",
     .expected = "<p><a href=\"/x_\">a _b</a></p>\n"},
    {.name = "link_code_span_takes_precedence",
     .source = "[a`](/x)`",
     .expected = "<p>[a<code>](/x)</code></p>\n"},
    {.name = "link_autolink_takes_precedence",
     .source = "[a<https://sourcemeta.com/?q=](/x)>",
     .expected = "<p>[a<a "
                 "href=\"https://sourcemeta.com/?q=%5D(/x)\">https://"
                 "sourcemeta.com/?q=](/x)</a></p>\n"},
    {.name = "reference_link_full",
     .source = "[the docs][manual]\n\n[manual]: /manual 'Manual'",
     .expected = "<p><a href=\"/manual\" title=\"Manual\">the docs</a></p>\n"},
    {.name = "reference_link_text_with_nested_brackets",
     .source = "[a [b] c][ref]\n\n[ref]: /ref",
     .expected = "<p><a href=\"/ref\">a [b] c</a></p>\n"},
    {.name = "reference_link_label_case_folding",
     .source = "[text][MaNuAl]\n\n[manual]: /manual",
     .expected = "<p><a href=\"/manual\">text</a></p>\n"},
    {.name = "reference_link_label_titlecase_digraph_folding",
     .source = "[ǅ]\n\n[ǆ]: /digraph",
     .expected = "<p><a href=\"/digraph\">\xc7\x85</a></p>\n"},
    {.name = "reference_link_space_between_labels_is_shortcut",
     .source = "[a] [ref]\n\n[ref]: /ref",
     .expected = "<p>[a] <a href=\"/ref\">ref</a></p>\n"},
    {.name = "reference_link_newline_between_labels_is_shortcut",
     .source = "[a]\n[ref]\n\n[ref]: /ref",
     .expected = "<p>[a]\n"
                 "<a href=\"/ref\">ref</a></p>\n"},
    {.name = "reference_link_uses_first_definition",
     .source = "[a][ref]\n\n[ref]: /first\n[ref]: /second",
     .expected = "<p><a href=\"/first\">a</a></p>\n"},
    {.name = "reference_link_label_escapes_are_literal",
     .source = "[a][ref\\*]\n\n[ref*]: /ref",
     .expected = "<p>[a][ref*]</p>\n"},
    {.name = "reference_link_label_with_unescaped_bracket_is_invalid",
     .source = "[a][b]c]\n\n[b]c]: /x",
     .expected = "<p>[a][b]c]</p>\n"
                 "<p>[b]c]: /x</p>\n"},
    {.name = "reference_link_label_with_escaped_bracket",
     .source = "[a][b\\]c]\n\n[b\\]c]: /x",
     .expected = "<p><a href=\"/x\">a</a></p>\n"},
    {.name = "reference_link_label_with_escaped_backslash",
     .source = "[a\\\\b]: /x\n\n[a\\\\b]",
     .expected = "<p><a href=\"/x\">a\\b</a></p>\n"},
    {.name = "reference_link_empty_brackets_are_literal",
     .source = "[][]\n\n[]: /x",
     .expected = "<p>[][]</p>\n"
                 "<p>[]: /x</p>\n"},
    {.name = "collapsed_reference_link_case_insensitive",
     .source = "[MANUAL][]\n\n[manual]: /manual",
     .expected = "<p><a href=\"/manual\">MANUAL</a></p>\n"},
    {.name = "collapsed_reference_link_across_lines_is_shortcut",
     .source = "[manual]\n[]\n\n[manual]: /manual",
     .expected = "<p><a href=\"/manual\">manual</a>\n"
                 "[]</p>\n"},
    {.name = "shortcut_reference_link_with_emphasis",
     .source = "[_the_ manual]\n\n[_the_ manual]: /manual",
     .expected = "<p><a href=\"/manual\"><em>the</em> manual</a></p>\n"},
    {.name = "shortcut_reference_link_escaped",
     .source = "\\[manual\\]\n\n[manual]: /manual",
     .expected = "<p>[manual]</p>\n"},
    {.name = "shortcut_reference_link_label_with_underscore",
     .source = "[manual_]: /manual\n\n_[manual_]",
     .expected = "<p>_<a href=\"/manual\">manual_</a></p>\n"},
    {.name = "reference_link_full_takes_precedence_over_shortcut",
     .source = "[a][b][c]\n\n[b]: /b\n[c]: /c",
     .expected = "<p><a href=\"/b\">a</a><a href=\"/c\">c</a></p>\n"},
    {.name = "reference_link_undefined_label_falls_back",
     .source = "[a][b][c]\n\n[a]: /a\n[c]: /c",
     .expected = "<p>[a]<a href=\"/c\">b</a></p>\n"},
    {.name = "inline_link_takes_precedence_over_reference",
     .source = "[manual]()\n\n[manual]: /manual",
     .expected = "<p><a href=\"\">manual</a></p>\n"},
    {.name = "inline_link_invalid_falls_back_to_reference",
     .source = "[manual](a b)\n\n[manual]: /manual",
     .expected = "<p><a href=\"/manual\">manual</a>(a b)</p>\n"},
    {.name = "link_destination_angle_brackets_backslash_before_line_ending",
     .source = "[x](<a\\\nb>)",
     .expected = "<p>[x](&lt;a<br />\n"
                 "b&gt;)</p>\n"},
    {.name = "link_destination_angle_brackets_with_carriage_return_is_not_link",
     .source = "[x](</a\rb>)",
     .expected = "<p>[x](&lt;/a\n"
                 "b&gt;)</p>\n"},
    {.name = "link_title_escaped_backslash_before_closing_quote",
     .source = R"MD([x](/y "a\\"))MD",
     .expected = "<p><a href=\"/y\" title=\"a\\\">x</a></p>\n"},
    {.name = "link_title_escaped_backslash_does_not_escape_the_quote",
     .source = R"MD([x](/y "a\\"b"))MD",
     .expected = "<p>[x](/y &quot;a\\&quot;b&quot;)</p>\n"},
    {.name = "link_title_escaped_backslash_before_opening_parenthesis",
     .source = "[x](/y (a\\\\(b))",
     .expected = "<p>[x](/y (a\\(b))</p>\n"},
    {.name = "link_reference_definition_before_title_followed_by_text",
     .source = "[foo]: /url\n\"title\" ok",
     .expected = "<p>&quot;title&quot; ok</p>\n"},
    {.name = "link_inside_link_text_with_later_bracket_is_not_allowed",
     .source = "[a [b](/c) [d] e](/u)",
     .expected = "<p>[a <a href=\"/c\">b</a> [d] e](/u)</p>\n"},
    {.name = "reference_link_label_with_a_space_before_a_non_ascii_character",
     .source = "[click][a \u00e9]\n\n[a \u00e9]: https://example.com",
     .expected = "<p><a href=\"https://example.com\">click</a></p>\n"},
    // CommonMark section 4.7 asks a link label to hold at least one character
    // that is not whitespace, so this defines nothing and stays a paragraph
    {.name = "link_reference_definition_with_a_blank_label",
     .source = "[ ]: /url\n\n[ ]",
     .expected = "<p>[ ]: /url</p>\n<p>[ ]</p>\n"},
    // CommonMark section 6.3 excludes ASCII control characters from an
    // unbracketed destination, and the whitespace ones are turned away a step
    // earlier
    {.name = "link_destination_starting_with_a_control_character",
     .source = "[a](\x01"
               "b)",
     .expected = "<p>[a](\x01"
                 "b)</p>\n"},
    {.name = "link_destination_starting_with_delete",
     .source = "[a](\x7F"
               "b)",
     .expected = "<p>[a](\x7F"
                 "b)</p>\n"},
    // GFM section 4.7 needs a closing bracket to end a link label, so a label
    // that runs to the end of the input defines nothing
    {.name = "an_unterminated_link_label_defines_nothing",
     .source = "[foo",
     .expected = "<p>[foo</p>\n"},
    // GFM section 6.1 only lets ASCII punctuation be backslash-escaped, so a
    // backslash before a letter stays part of the label and of the text
    {.name = "a_link_label_escaping_a_character_that_is_not_punctuation",
     .source = "[a\\zb]: /url\n\n[a\\zb]",
     .expected = "<p><a href=\"/url\">a\\zb</a></p>\n"},
    // A destination between angle brackets needs its closing bracket, which a
    // trailing backslash cannot stand in for
    {.name = "a_bracketed_destination_ending_in_a_backslash",
     .source = "[a]: <foo\\",
     .expected = "<p>[a]: &lt;foo\\</p>\n"},
    // GFM section 6.6 forbids an unescaped angle bracket inside a bracketed
    // destination, so what follows is read as inline content instead
    {.name = "a_bracketed_destination_holding_an_unescaped_opening_bracket",
     .source = "[a]: <a<b>",
     .expected = "<p>[a]: &lt;a<!-- raw HTML omitted --></p>\n"},
    // A trailing backslash is not escaping anything, so it belongs to the
    // destination and is encoded with it
    {.name = "a_bare_destination_ending_in_a_backslash",
     .source = "[a]: foo\\\n\n[a]",
     .expected = "<p><a href=\"foo%5C\">a</a></p>\n"},
    // GFM section 6.6 lets an implementation cap parentheses nesting, and a
    // destination past the cap is no destination at all
    {.name = "a_bare_destination_nesting_parentheses_past_the_limit",
     .source = "[a]: (((((((((((((((((((((((((((((((((x\n\n[a]",
     .expected =
         "<p>[a]: (((((((((((((((((((((((((((((((((x</p>\n<p>[a]</p>\n"},
    // A title that never closes leaves content on the line after the
    // destination, which disqualifies the whole definition
    {.name = "a_title_opening_with_a_quote_that_never_closes",
     .source = "[a]: /url 'title\n\n[a]",
     .expected = "<p>[a]: /url &#39;title</p>\n<p>[a]</p>\n"},
    // The same holds for a parenthesised title, which is the other
    // spelling GFM section 6.6 allows
    {.name = "a_title_opening_with_a_parenthesis_that_never_closes",
     .source = "[a]: /url (title\n\n[a]",
     .expected = "<p>[a]: /url (title</p>\n<p>[a]</p>\n"},
    {.name = "an_empty_title_yields_no_title_attribute",
     .source = "[a]: /url ''\n\n[a]",
     .expected = "<p><a href=\"/url\">a</a></p>\n"},
    {.name = "a_tab_between_a_label_and_its_destination",
     .source = "[a]:\t/url\n\n[a]",
     .expected = "<p><a href=\"/url\">a</a></p>\n"},
    {.name = "a_reference_definition_separated_by_a_carriage_return",
     .source = "[a]: /url\r\n\r\n[a]",
     .expected = "<p><a href=\"/url\">a</a></p>\n"},
    // A definition produces no output of its own, and needs no line ending to
    // be complete
    {.name = "a_reference_definition_at_the_very_end_of_the_input",
     .source = "[a]: /url",
     .expected = ""},
    // GFM section 4.7 needs a label to hold at least one non-whitespace
    // character, so one made only of spaces matches no definition
    {.name = "a_reference_label_that_normalizes_to_nothing",
     .source = "[a]: /url\n\n[ ]",
     .expected = "<p>[ ]</p>\n"},
    // Matching a link label folds its case, which reads it as UTF-8, and a byte
    // that opens no sequence stands for the replacement character so that two
    // labels carrying it still match each other
    {.name = "label_with_a_byte_that_opens_no_utf8_sequence",
     .source = "[\xFF]: http://example.com\n\n[\xFF]\n",
     .expected = "<p><a href=\"http://example.com\">\xEF\xBF\xBD</a></p>\n"},
    // GFM section 6.2 ends a numeric character reference with a semicolon, so
    // one that runs to the end of a title is text
    {.name = "title_ending_in_a_decimal_reference_without_a_semicolon",
     .source = "[a](/url \"one&#123\")",
     .expected = "<p><a href=\"/url\" title=\"one&amp;#123\">a</a></p>\n"},
    // GFM section 6.2 ends a hexadecimal character reference with a semicolon
    // too
    {.name = "title_ending_in_a_hexadecimal_reference_without_a_semicolon",
     .source = "[a](/url \"one&#x41\")",
     .expected = "<p><a href=\"/url\" title=\"one&amp;#x41\">a</a></p>\n"},
    // GFM section 6.1 only escapes an ASCII punctuation character, so a
    // backslash that ends the input leaves the destination unclosed
    {.name = "destination_ending_in_a_backslash",
     .source = "[a](/url\\",
     .expected = "<p>[a](/url\\</p>\n"},
    {.name = "angle_bracket_destination_ending_in_a_backslash",
     .source = "[a](</url\\",
     .expected = "<p>[a](&lt;/url\\</p>\n"},
    {.name = "title_ending_in_a_backslash",
     .source = "[a](/url \"one\\",
     .expected = "<p>[a](/url &quot;one\\</p>\n"},
    // GFM section 4.7 needs the label of a link reference definition to hold a
    // character that is not whitespace, and GFM section 2.1 counts the line
    // tabulation as whitespace, which leaves this label holding nothing
    {.name = "reference_definition_whose_label_is_a_line_tabulation",
     .source = "[\v]: /url\n\n[\v]\n",
     .expected = "<p>[\v]</p>\n"}) {
  EXPECT_EQ(sourcemeta::core::markdown_to_html(test_case.source),
            test_case.expected);
}
