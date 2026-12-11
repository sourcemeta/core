#include <sourcemeta/core/markdown.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

struct Blockquote {
  std::string_view name;
  std::string_view source;
  std::string_view expected;
};

TEST_TABLE(
    Blockquote,
    {.name = "simple_blockquote",
     .source = "> quoted text",
     .expected = "<blockquote>\n<p>quoted text</p>\n</blockquote>\n"},
    {.name = "multiline_blockquote",
     .source = "> line one\n> line two",
     .expected = "<blockquote>\n<p>line one\nline two</p>\n</blockquote>\n"},
    {.name = "nested_blockquote",
     .source = "> outer\n>> inner",
     .expected = "<blockquote>\n<p>outer</p>\n<blockquote>\n<p>inner</p>\n"
                 "</blockquote>\n</blockquote>\n"},
    {.name = "blockquote_with_formatting",
     .source = "> **bold** and *italic*",
     .expected =
         "<blockquote>\n<p><strong>bold</strong> and <em>italic</em></p>\n"
         "</blockquote>\n"},
    {.name = "blockquote_with_list",
     .source = "> items:\n> - one\n> - two",
     .expected =
         "<blockquote>\n<p>items:</p>\n<ul>\n<li>one</li>\n<li>two</li>\n"
         "</ul>\n</blockquote>\n"},
    {.name = "blockquote_with_code_block",
     .source = "> example:\n>\n>     code here",
     .expected = "<blockquote>\n<p>example:</p>\n"
                 "<pre><code>code here\n</code></pre>\n</blockquote>\n"},
    {.name = "blockquote_with_heading",
     .source = "> ## Quoted heading",
     .expected = "<blockquote>\n<h2>Quoted heading</h2>\n</blockquote>\n"},
    {.name = "deeply_nested_blockquote",
     .source = "> a\n>> b\n>>> c",
     .expected = "<blockquote>\n<p>a</p>\n<blockquote>\n<p>b</p>\n"
                 "<blockquote>\n<p>c</p>\n</blockquote>\n</blockquote>\n"
                 "</blockquote>\n"},
    {.name = "blockquote_followed_by_list",
     .source = "> quote\n\n- item one\n- item two",
     .expected = "<blockquote>\n<p>quote</p>\n</blockquote>\n"
                 "<ul>\n<li>item one</li>\n<li>item two</li>\n</ul>\n"},
    {.name = "blockquote_with_strikethrough",
     .source = "> ~~deleted~~",
     .expected = "<blockquote>\n<p><del>deleted</del></p>\n</blockquote>\n"},
    {.name = "blockquote_marker_without_following_space",
     .source = ">## Title\n>text\n> more",
     .expected = "<blockquote>\n"
                 "<h2>Title</h2>\n"
                 "<p>text\n"
                 "more</p>\n"
                 "</blockquote>\n"},
    {.name = "blockquote_marker_indented_up_to_three_spaces",
     .source = "  > one\n > two\n   > three",
     .expected = "<blockquote>\n"
                 "<p>one\n"
                 "two\n"
                 "three</p>\n"
                 "</blockquote>\n"},
    {.name = "blockquote_marker_indented_four_spaces_is_code",
     .source = "    > one\n    > two",
     .expected = "<pre><code>&gt; one\n"
                 "&gt; two\n"
                 "</code></pre>\n"},
    {.name = "blockquote_lazy_paragraph_continuation",
     .source = "> one\ntwo",
     .expected = "<blockquote>\n"
                 "<p>one\n"
                 "two</p>\n"
                 "</blockquote>\n"},
    {.name = "blockquote_lazy_continuation_between_marked_lines",
     .source = "> one\ntwo\n> three",
     .expected = "<blockquote>\n"
                 "<p>one\n"
                 "two\n"
                 "three</p>\n"
                 "</blockquote>\n"},
    {.name = "blockquote_laziness_does_not_apply_to_thematic_break",
     .source = "> one\n***",
     .expected = "<blockquote>\n"
                 "<p>one</p>\n"
                 "</blockquote>\n"
                 "<hr />\n"},
    {.name = "blockquote_laziness_does_not_apply_to_list",
     .source = "> * one\n* two",
     .expected = "<blockquote>\n"
                 "<ul>\n"
                 "<li>one</li>\n"
                 "</ul>\n"
                 "</blockquote>\n"
                 "<ul>\n"
                 "<li>two</li>\n"
                 "</ul>\n"},
    {.name = "blockquote_laziness_does_not_apply_to_indented_code",
     .source = ">     code\n     more",
     .expected = "<blockquote>\n"
                 "<pre><code>code\n"
                 "</code></pre>\n"
                 "</blockquote>\n"
                 "<pre><code> more\n"
                 "</code></pre>\n"},
    {.name = "blockquote_laziness_does_not_apply_to_fenced_code",
     .source = "> ~~~\ncode\n~~~",
     .expected = "<blockquote>\n"
                 "<pre><code></code></pre>\n"
                 "</blockquote>\n"
                 "<p>code</p>\n"
                 "<pre><code></code></pre>\n"},
    {.name = "blockquote_lazy_line_that_looks_like_list_item",
     .source = "> one\n    * two",
     .expected = "<blockquote>\n"
                 "<p>one\n"
                 "* two</p>\n"
                 "</blockquote>\n"},
    {.name = "blockquote_empty_indented_marker",
     .source = " >",
     .expected = "<blockquote>\n"
                 "</blockquote>\n"},
    {.name = "blockquote_empty_multiple_lines",
     .source = ">\n>\n>   ",
     .expected = "<blockquote>\n"
                 "</blockquote>\n"},
    {.name = "blockquote_blank_first_and_last_lines",
     .source = ">  \n> text\n>",
     .expected = "<blockquote>\n"
                 "<p>text</p>\n"
                 "</blockquote>\n"},
    {.name = "blockquote_blank_line_separates_blockquotes",
     .source = "> one\n\n> two",
     .expected = "<blockquote>\n"
                 "<p>one</p>\n"
                 "</blockquote>\n"
                 "<blockquote>\n"
                 "<p>two</p>\n"
                 "</blockquote>\n"},
    {.name = "blockquote_empty_marker_line_joins_paragraphs",
     .source = "> one\n> \n> two",
     .expected = "<blockquote>\n"
                 "<p>one</p>\n"
                 "<p>two</p>\n"
                 "</blockquote>\n"},
    {.name = "blockquote_interrupts_paragraph",
     .source = "text\n>quote",
     .expected = "<p>text</p>\n"
                 "<blockquote>\n"
                 "<p>quote</p>\n"
                 "</blockquote>\n"},
    {.name = "blockquote_ended_by_thematic_break",
     .source = "> one\n- - -\n> two",
     .expected = "<blockquote>\n"
                 "<p>one</p>\n"
                 "</blockquote>\n"
                 "<hr />\n"
                 "<blockquote>\n"
                 "<p>two</p>\n"
                 "</blockquote>\n"},
    {.name = "blockquote_lazy_line_after_blank_marker_line",
     .source = "> one\n>\ntwo",
     .expected = "<blockquote>\n"
                 "<p>one</p>\n"
                 "</blockquote>\n"
                 "<p>two</p>\n"},
    {.name = "blockquote_nested_lazy_continuation",
     .source = ">> one\ntwo",
     .expected = "<blockquote>\n"
                 "<blockquote>\n"
                 "<p>one\n"
                 "two</p>\n"
                 "</blockquote>\n"
                 "</blockquote>\n"},
    {.name = "blockquote_nested_markers_without_spaces",
     .source = ">>one\n>two\n>>>three",
     .expected = "<blockquote>\n"
                 "<blockquote>\n"
                 "<p>one\n"
                 "two</p>\n"
                 "<blockquote>\n"
                 "<p>three</p>\n"
                 "</blockquote>\n"
                 "</blockquote>\n"
                 "</blockquote>\n"},
    {.name = "blockquote_indented_code_needs_five_spaces",
     .source = ">      code\n\n>   text",
     .expected = "<blockquote>\n"
                 "<pre><code> code\n"
                 "</code></pre>\n"
                 "</blockquote>\n"
                 "<blockquote>\n"
                 "<p>text</p>\n"
                 "</blockquote>\n"}) {
  EXPECT_EQ(sourcemeta::core::markdown_to_html(test_case.source),
            test_case.expected);
}
