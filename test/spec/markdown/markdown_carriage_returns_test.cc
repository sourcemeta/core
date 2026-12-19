#include <sourcemeta/core/markdown.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

// CommonMark 0.29 section 2.1 counts a carriage return that is not followed by
// a line feed as a line ending of its own, so every construct that a line feed
// delimits a carriage return delimits too

struct CarriageReturn {
  std::string_view name;
  std::string_view source;
  bool safe;
  std::string_view expected;
};

TEST_TABLE(
    CarriageReturn,
    {.name = "soft_line_break",
     .source = "line one\rline two",
     .safe = true,
     .expected = "<p>line one\nline two</p>\n"},
    {.name = "hard_line_break_with_two_spaces",
     .source = "line one  \rline two",
     .safe = true,
     .expected = "<p>line one<br />\nline two</p>\n"},
    {.name = "hard_line_break_with_backslash",
     .source = "line one\\\rline two",
     .safe = true,
     .expected = "<p>line one<br />\nline two</p>\n"},
    {.name = "blank_line_separates_paragraphs",
     .source = "one\r\rtwo",
     .safe = true,
     .expected = "<p>one</p>\n<p>two</p>\n"},
    {.name = "trailing_carriage_return",
     .source = "one\r",
     .safe = true,
     .expected = "<p>one</p>\n"},
    {.name = "atx_heading",
     .source = "# Title\rbody",
     .safe = true,
     .expected = "<h1>Title</h1>\n<p>body</p>\n"},
    {.name = "setext_heading",
     .source = "Title\r=====",
     .safe = true,
     .expected = "<h1>Title</h1>\n"},
    {.name = "thematic_break",
     .source = "one\r\r---\r\rtwo",
     .safe = true,
     .expected = "<p>one</p>\n<hr />\n<p>two</p>\n"},
    {.name = "bullet_list",
     .source = "- one\r- two",
     .safe = true,
     .expected = "<ul>\n<li>one</li>\n<li>two</li>\n</ul>\n"},
    {.name = "block_quote",
     .source = "> one\r> two",
     .safe = true,
     .expected = "<blockquote>\n<p>one\ntwo</p>\n</blockquote>\n"},
    {.name = "fenced_code_block",
     .source = "```\rcode\r```",
     .safe = true,
     .expected = "<pre><code>code\n</code></pre>\n"},
    {.name = "indented_code_block",
     .source = "    code\r    more",
     .safe = true,
     .expected = "<pre><code>code\nmore\n</code></pre>\n"},
    {.name = "link_reference_definition",
     .source = "[foo]: /url\r\r[foo]",
     .safe = true,
     .expected = "<p><a href=\"/url\">foo</a></p>\n"},
    {.name = "link_reference_definition_with_title",
     .source = "[foo]: /url\r\"Title\"\r\r[foo]",
     .safe = true,
     .expected = "<p><a href=\"/url\" title=\"Title\">foo</a></p>\n"},
    {.name = "table",
     .source = "| a | b |\r| - | - |\r| 1 | 2 |",
     .safe = true,
     .expected = "<table>\n<thead>\n<tr>\n<th>a</th>\n<th>b</th>\n</tr>\n"
                 "</thead>\n<tbody>\n<tr>\n<td>1</td>\n<td>2</td>\n</tr>\n"
                 "</tbody>\n</table>\n"},
    {.name = "html_block",
     .source = "<div>\rtext\r</div>",
     .safe = false,
     .expected = "<div>\ntext\n</div>\n"},
    {.name = "mixed_with_line_feed",
     .source = "one\rtwo\nthree",
     .safe = true,
     .expected = "<p>one\ntwo\nthree</p>\n"},
    {.name = "carriage_return_line_feed_pair_is_one_break",
     .source = "one\r\ntwo",
     .safe = true,
     .expected = "<p>one\ntwo</p>\n"},
    {.name = "carriage_return_line_feed_blank_line",
     .source = "one\r\n\r\ntwo",
     .safe = true,
     .expected = "<p>one</p>\n<p>two</p>\n"},
    {.name = "emphasis_across_carriage_return",
     .source = "*one\rtwo*",
     .safe = true,
     .expected = "<p><em>one\ntwo</em></p>\n"},
    {.name = "code_span_across_carriage_return",
     .source = "`one\rtwo`",
     .safe = true,
     .expected = "<p><code>one two</code></p>\n"},
    {.name = "bullet_list_marker_followed_by_a_carriage_return",
     .source = "-\rone",
     .safe = true,
     .expected = "<ul>\n<li></li>\n</ul>\n<p>one</p>\n"},
    {.name = "ordered_list_marker_followed_by_a_carriage_return",
     .source = "1.\rone",
     .safe = true,
     .expected = "<ol>\n<li></li>\n</ol>\n<p>one</p>\n"}) {
  EXPECT_EQ(
      sourcemeta::core::markdown_to_html(test_case.source, test_case.safe),
      test_case.expected);
}
