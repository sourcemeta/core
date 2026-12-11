#include <sourcemeta/core/markdown.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

struct CodeBlock {
  std::string_view name;
  std::string_view source;
  std::string_view expected;
};

TEST_TABLE(
    CodeBlock,
    {.name = "fenced_code_block_backticks",
     .source = "```\ncode here\n```",
     .expected = "<pre><code>code here\n</code></pre>\n"},
    {.name = "fenced_code_block_tildes",
     .source = "~~~\ncode here\n~~~",
     .expected = "<pre><code>code here\n</code></pre>\n"},
    {.name = "fenced_code_block_with_language",
     .source = "```cpp\nint x = 0;\n```",
     .expected =
         "<pre><code class=\"language-cpp\">int x = 0;\n</code></pre>\n"},
    {.name = "fenced_code_block_html_escaped",
     .source = "```\n<div>&amp;</div>\n```",
     .expected =
         "<pre><code>&lt;div&gt;&amp;amp;&lt;/div&gt;\n</code></pre>\n"},
    {.name = "indented_code_block",
     .source = "    int x = 0;\n    return x;",
     .expected = "<pre><code>int x = 0;\nreturn x;\n</code></pre>\n"},
    {.name = "fenced_code_block_with_empty_lines",
     .source = "```\nline one\n\nline three\n```",
     .expected = "<pre><code>line one\n\nline three\n</code></pre>\n"},
    {.name = "github_pre_lang_format",
     .source = "```python\nprint()\n```",
     .expected =
         "<pre><code class=\"language-python\">print()\n</code></pre>\n"},
    {.name = "indented_code_chunks_separated_by_blank_lines",
     .source = "    first\n\n    second\n \n  \n    third",
     .expected = "<pre><code>first\n"
                 "\n"
                 "second\n"
                 "\n"
                 "\n"
                 "third\n"
                 "</code></pre>\n"},
    {.name = "indented_code_keeps_extra_indentation_on_blank_lines",
     .source = "    first\n        \n        second",
     .expected = "<pre><code>first\n"
                 "    \n"
                 "    second\n"
                 "</code></pre>\n"},
    {.name = "indented_code_cannot_interrupt_paragraph",
     .source = "Text\n        code",
     .expected = "<p>Text\n"
                 "code</p>\n"},
    {.name = "indented_code_ends_at_unindented_line",
     .source = "    code\ntext",
     .expected = "<pre><code>code\n"
                 "</code></pre>\n"
                 "<p>text</p>\n"},
    {.name = "indented_code_between_headings",
     .source = "## Top\n    code\nBottom\n===\n    code\n***",
     .expected = "<h2>Top</h2>\n"
                 "<pre><code>code\n"
                 "</code></pre>\n"
                 "<h1>Bottom</h1>\n"
                 "<pre><code>code\n"
                 "</code></pre>\n"
                 "<hr />\n"},
    {.name = "indented_code_first_line_extra_indentation",
     .source = "      alpha\n    beta",
     .expected = "<pre><code>  alpha\n"
                 "beta\n"
                 "</code></pre>\n"},
    {.name = "indented_code_surrounding_blank_lines_dropped",
     .source = "    \n\n    code\n\n    \n",
     .expected = "<pre><code>code\n"
                 "</code></pre>\n"},
    {.name = "indented_code_trailing_whitespace_kept",
     .source = "    code\t  ",
     .expected = "<pre><code>code\t  \n"
                 "</code></pre>\n"},
    {.name = "indented_code_content_is_not_parsed",
     .source = "    **bold**\n    [link](/x)\n\n    1. item",
     .expected = "<pre><code>**bold**\n"
                 "[link](/x)\n"
                 "\n"
                 "1. item\n"
                 "</code></pre>\n"},
    {.name = "fenced_code_closing_fence_longer_than_opening",
     .source = "~~~\ncode\n~~~~~",
     .expected = "<pre><code>code\n"
                 "</code></pre>\n"},
    {.name = "fenced_code_tildes_not_closed_by_backticks",
     .source = "~~~~\ncode\n````\n~~~~",
     .expected = "<pre><code>code\n"
                 "````\n"
                 "</code></pre>\n"},
    {.name = "fenced_code_backticks_not_closed_by_tildes",
     .source = "````\ncode\n~~~~\n````",
     .expected = "<pre><code>code\n"
                 "~~~~\n"
                 "</code></pre>\n"},
    {.name = "fenced_code_unclosed_empty",
     .source = "~~~",
     .expected = "<pre><code></code></pre>\n"},
    {.name = "fenced_code_unclosed_runs_to_end_of_document",
     .source = "~~~~\n\n~~~\ntext",
     .expected = "<pre><code>\n"
                 "~~~\n"
                 "text\n"
                 "</code></pre>\n"},
    {.name = "fenced_code_unclosed_ends_with_blockquote",
     .source = "> ~~~\n> code\n\ntext",
     .expected = "<blockquote>\n"
                 "<pre><code>code\n"
                 "</code></pre>\n"
                 "</blockquote>\n"
                 "<p>text</p>\n"},
    {.name = "fenced_code_only_blank_lines",
     .source = "~~~\n \n\n~~~",
     .expected = "<pre><code> \n"
                 "\n"
                 "</code></pre>\n"},
    {.name = "fenced_code_empty",
     .source = "~~~\n~~~",
     .expected = "<pre><code></code></pre>\n"},
    {.name = "fenced_code_indentation_removed_from_content",
     .source = "  ~~~\n  one\n two\nthree\n  ~~~",
     .expected = "<pre><code>one\n"
                 "two\n"
                 "three\n"
                 "</code></pre>\n"},
    {.name = "fenced_code_indentation_removed_up_to_fence_indentation",
     .source = " ```\n   one\n  two\n```",
     .expected = "<pre><code>  one\n"
                 " two\n"
                 "</code></pre>\n"},
    {.name = "fenced_code_fence_indented_four_spaces_is_indented_code",
     .source = "    ~~~\n    code\n    ~~~",
     .expected = "<pre><code>~~~\n"
                 "code\n"
                 "~~~\n"
                 "</code></pre>\n"},
    {.name = "fenced_code_closing_fence_indented_differently",
     .source = "  ~~~\ncode\n   ~~~",
     .expected = "<pre><code>code\n"
                 "</code></pre>\n"},
    {.name = "fenced_code_closing_fence_indented_four_spaces_is_content",
     .source = "~~~\ncode\n    ~~~",
     .expected = "<pre><code>code\n"
                 "    ~~~\n"
                 "</code></pre>\n"},
    {.name = "fenced_code_closing_fence_with_internal_space_is_content",
     .source = "```\ncode\n`` ``",
     .expected = "<pre><code>code\n"
                 "`` ``\n"
                 "</code></pre>\n"},
    {.name = "fenced_code_backtick_info_with_backticks_is_code_span",
     .source = "``` x ```\ncode",
     .expected = "<p><code>x</code>\n"
                 "code</p>\n"},
    {.name = "fenced_code_interrupts_paragraph",
     .source = "text\n~~~\ncode\n~~~\nmore",
     .expected = "<p>text</p>\n"
                 "<pre><code>code\n"
                 "</code></pre>\n"
                 "<p>more</p>\n"},
    {.name = "fenced_code_info_string_first_word_is_language",
     .source = "~~~ python extra words here\nprint(1)\n~~~",
     .expected = "<pre><code class=\"language-python\">print(1)\n"
                 "</code></pre>\n"},
    {.name = "fenced_code_info_string_of_symbols",
     .source = "```#!\n```",
     .expected = "<pre><code class=\"language-#!\"></code></pre>\n"},
    {.name = "fenced_code_info_string_escaped_ampersand_is_not_an_entity",
     .source = "```a\\&amp;b\n```",
     .expected = "<pre><code class=\"language-a&amp;amp;b\"></code></pre>\n"},
    {.name = "fenced_code_backtick_fence_info_cannot_contain_backticks",
     .source = "```js`\ncode",
     .expected = "<p>```js`\n"
                 "code</p>\n"},
    {.name = "fenced_code_tilde_fence_info_can_contain_backticks",
     .source = "~~~ `js` ~~~\ncode\n~~~",
     .expected = "<pre><code class=\"language-`js`\">code\n"
                 "</code></pre>\n"},
    {.name = "fenced_code_closing_fence_cannot_have_info",
     .source = "~~~\n~~~ closing\n~~~",
     .expected = "<pre><code>~~~ closing\n"
                 "</code></pre>\n"},
    {.name = "fenced_code_info_string_entities_decoded",
     .source = "```c&#43;&#43;\ncode\n```",
     .expected = "<pre><code class=\"language-c++\">code\n"
                 "</code></pre>\n"},
    {.name = "fenced_code_info_string_backslash_escapes",
     .source = "```c\\#\ncode\n```",
     .expected = "<pre><code class=\"language-c#\">code\n"
                 "</code></pre>\n"},
    // CommonMark 0.29 section 4.4: "Blank lines preceding or following an
    // indented code block are not included in it", so an indented chunk that is
    // nothing but a blank line opens no code block at all
    {.name = "indented_chunk_of_only_blank_lines_is_not_a_code_block",
     .source = "    \n",
     .expected = ""},
    {.name = "indented_code_block_without_a_trailing_line_ending",
     .source = "    code",
     .expected = "<pre><code>code\n</code></pre>\n"},
    {.name = "indented_code_block_ending_with_a_carriage_return",
     .source = "    code\r",
     .expected = "<pre><code>code\n</code></pre>\n"},
    {.name = "fenced_code_block_info_string_ended_by_a_carriage_return",
     .source = "```js\rcode\r```",
     .expected = "<pre><code class=\"language-js\">code\n</code></pre>\n"},
    // CommonMark 0.31.2 section 4.5 has the closing fence "followed only by
    // spaces or tabs, which are ignored", where the older wording GFM carries
    // names spaces alone
    {.name = "fenced_code_block_closing_fence_with_a_trailing_tabulation",
     .source = "```\na\n```\t",
     .expected = "<pre><code>a\n</code></pre>\n"},
    // GFM section 2.2: "Tabs in lines are not expanded to spaces. However, in
    // contexts where spaces help to define block structure, tabs behave as if
    // they were replaced by spaces with a tab stop of 4 characters", so a
    // tabulation opens an indented code block on its own
    {.name = "indented_code_block_opened_by_a_tabulation",
     .source = "\tx\n",
     .expected = "<pre><code>x\n</code></pre>\n"},
    // A list marker takes one column of the tabulation that follows it and
    // leaves the rest, so the code block opens four columns past that and the
    // columns beyond it are content
    {.name = "indented_code_block_opened_by_a_tabulation_inside_a_list_item",
     .source = "-\t\tx\n",
     .expected = "<ul>\n<li>\n<pre><code>  x\n</code></pre>\n</li>\n"
                 "</ul>\n"},
    // A line of nothing but a tab is blank, and GFM section 4.5 keeps every
    // line of a fenced code block
    {.name = "fenced_code_block_holding_a_line_of_one_tab",
     .source = "```\n\t\n```\n",
     .expected = "<pre><code>\t\n</code></pre>\n"},
    // GFM section 6.2 reads a character reference in the info string of a
    // fenced code block, and GFM section 4.5 trims the whitespace of GFM
    // section 2.1 off the info string, which a carriage return written as a
    // reference is
    {.name = "fenced_code_block_whose_info_string_opens_with_a_carriage_return",
     .source = "```&#13;cpp\nx\n```\n",
     .expected = "<pre><code class=\"language-cpp\">x\n</code></pre>\n"},
    // GFM section 4.5 names the first word of the info string as the language
    // of the sample, which the whitespace after it ends
    {.name = "fenced_code_block_whose_info_string_holds_a_carriage_return",
     .source = "```cpp&#13;x\ny\n```\n",
     .expected = "<pre><code class=\"language-cpp\">y\n</code></pre>\n"}) {
  EXPECT_EQ(sourcemeta::core::markdown_to_html(test_case.source),
            test_case.expected);
}
