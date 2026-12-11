#include <sourcemeta/core/markdown.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

struct Escape {
  std::string_view name;
  std::string_view source;
  std::string_view expected;
};

TEST_TABLE(
    Escape,
    {.name = "escape_asterisk",
     .source = "\\*not italic\\*",
     .expected = "<p>*not italic*</p>\n"},
    {.name = "escape_hash",
     .source = "\\# not a heading",
     .expected = "<p># not a heading</p>\n"},
    {.name = "escape_brackets",
     .source = "\\[not a link\\](url)",
     .expected = "<p>[not a link](url)</p>\n"},
    {.name = "escape_backtick",
     .source = "\\`not code\\`",
     .expected = "<p>`not code`</p>\n"},
    {.name = "backslash_escapes_every_ascii_punctuation",
     .source =
         "a\\~b\\}c\\|d\\{e\\`f\\_g\\^h\\]i\\\\j\\[k\\@l\\?m\\>n\\=o\\<p\\;q\\:"
         "r\\/s\\.t\\-u\\,v\\+w\\*x\\)y\\(z\\'1\\&2\\%3\\$4\\#5\\\"6\\!",
     .expected = "<p>a~b}c|d{e`f_g^h]i\\j[k@l?m&gt;n=o&lt;p;q:r/"
                 "s.t-u,v+w*x)y(z&#39;1&amp;2%3$4#5&quot;6!</p>\n"},
    {.name = "backslash_before_other_characters_is_literal",
     .source = "\\Z \\9 \\é \\€ \\\t",
     .expected = "<p>\\Z \\9 \\\xc3\xa9 \\\xe2\x82\xac \\</p>\n"},
    {.name = "backslash_escaped_markup_is_literal",
     .source = "\\_no emphasis_\n\\<em> no tag\n\\![no image](/x.png)\n2\\) no "
               "list\n\\+ no list\n\\> no quote\n\\&amp; no entity",
     .expected = "<p>_no emphasis_\n"
                 "&lt;em&gt; no tag\n"
                 "!<a href=\"/x.png\">no image</a>\n"
                 "2) no list\n"
                 "+ no list\n"
                 "&gt; no quote\n"
                 "&amp;amp; no entity</p>\n"},
    {.name = "backslash_escaped_backslash_before_emphasis",
     .source = "\\\\_emphasis_",
     .expected = "<p>\\<em>emphasis</em></p>\n"},
    {.name = "backslash_at_end_of_line_is_hard_break",
     .source = "one\\\ntwo",
     .expected = "<p>one<br />\n"
                 "two</p>\n"},
    {.name = "backslash_inside_code_span_is_literal",
     .source = "`\\*\\_`",
     .expected = "<p><code>\\*\\_</code></p>\n"},
    {.name = "backslash_inside_indented_code_is_literal",
     .source = "    \\*\\_",
     .expected = "<pre><code>\\*\\_\n"
                 "</code></pre>\n"},
    {.name = "backslash_inside_fenced_code_is_literal",
     .source = "```\n\\*\\_\n```",
     .expected = "<pre><code>\\*\\_\n"
                 "</code></pre>\n"},
    {.name = "backslash_inside_autolink_is_literal",
     .source = "<https://sourcemeta.com/\\_\\*>",
     .expected = "<p><a "
                 "href=\"https://sourcemeta.com/%5C_%5C*\">https://"
                 "sourcemeta.com/\\_\\*</a></p>\n"},
    {.name = "backslash_escapes_in_link_destination_and_title",
     .source = "[docs](/a\\_b 'c\\_d')",
     .expected = "<p><a href=\"/a_b\" title=\"c_d\">docs</a></p>\n"},
    {.name = "backslash_escapes_in_reference_definition",
     .source = "[docs]\n\n[docs]: /a\\_b 'c\\_d'",
     .expected = "<p><a href=\"/a_b\" title=\"c_d\">docs</a></p>\n"}) {
  EXPECT_EQ(sourcemeta::core::markdown_to_html(test_case.source),
            test_case.expected);
}
