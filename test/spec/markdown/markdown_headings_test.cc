#include <sourcemeta/core/markdown.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

struct Heading {
  std::string_view name;
  std::string_view source;
  std::string_view expected;
};

TEST_TABLE(
    Heading,
    {.name = "atx_heading_level_1",
     .source = "# Heading 1",
     .expected = "<h1>Heading 1</h1>\n"},
    {.name = "atx_heading_level_2",
     .source = "## Heading 2",
     .expected = "<h2>Heading 2</h2>\n"},
    {.name = "atx_heading_level_3",
     .source = "### Heading 3",
     .expected = "<h3>Heading 3</h3>\n"},
    {.name = "atx_heading_level_4",
     .source = "#### Heading 4",
     .expected = "<h4>Heading 4</h4>\n"},
    {.name = "atx_heading_level_5",
     .source = "##### Heading 5",
     .expected = "<h5>Heading 5</h5>\n"},
    {.name = "atx_heading_level_6",
     .source = "###### Heading 6",
     .expected = "<h6>Heading 6</h6>\n"},
    {.name = "atx_heading_with_closing_hashes",
     .source = "## Heading ##",
     .expected = "<h2>Heading</h2>\n"},
    {.name = "setext_heading_level_1",
     .source = "Heading 1\n=========",
     .expected = "<h1>Heading 1</h1>\n"},
    {.name = "setext_heading_level_2",
     .source = "Heading 2\n---------",
     .expected = "<h2>Heading 2</h2>\n"},
    {.name = "heading_followed_by_paragraph",
     .source = "# Title\n\nSome text here.",
     .expected = "<h1>Title</h1>\n<p>Some text here.</p>\n"},
    {.name = "link_inside_heading",
     .source = "## [Link](https://example.com)",
     .expected = "<h2><a href=\"https://example.com\">Link</a></h2>\n"},
    {.name = "inline_code_inside_heading",
     .source = "## The `main` function",
     .expected = "<h2>The <code>main</code> function</h2>\n"},
    {.name = "consecutive_headings",
     .source = "# One\n\n## Two\n\n### Three",
     .expected = "<h1>One</h1>\n<h2>Two</h2>\n<h3>Three</h3>\n"},
    {.name = "heading_with_thematic_break",
     .source = "# Title\n\n---\n\nContent",
     .expected = "<h1>Title</h1>\n<hr />\n<p>Content</p>\n"},
    {.name = "heading_with_bold_and_code",
     .source = "## **Bold** and `code`",
     .expected = "<h2><strong>Bold</strong> and <code>code</code></h2>\n"},
    {.name = "dashes_after_paragraph_make_setext_heading",
     .source = "alpha\n-----\nbeta",
     .expected = "<h2>alpha</h2>\n"
                 "<p>beta</p>\n"},
    {.name = "atx_heading_eight_hashes_is_paragraph",
     .source = "######## title",
     .expected = "<p>######## title</p>\n"},
    {.name = "atx_heading_without_space_is_paragraph",
     .source = "#1 fan\n\n##tag",
     .expected = "<p>#1 fan</p>\n"
                 "<p>##tag</p>\n"},
    {.name = "atx_heading_escaped_hash_is_paragraph",
     .source = "\\# title",
     .expected = "<p># title</p>\n"},
    {.name = "atx_heading_inline_content",
     .source = "## plain *em* \\*raw\\*",
     .expected = "<h2>plain <em>em</em> *raw*</h2>\n"},
    {.name = "atx_heading_surrounding_spaces_ignored",
     .source = "###      spaced out      ",
     .expected = "<h3>spaced out</h3>\n"},
    {.name = "atx_heading_indented_up_to_three_spaces",
     .source = "   #### deep\n  # shallow",
     .expected = "<h4>deep</h4>\n"
                 "<h1>shallow</h1>\n"},
    {.name = "atx_heading_indented_four_spaces_is_code",
     .source = "    ## code",
     .expected = "<pre><code>## code\n"
                 "</code></pre>\n"},
    {.name = "atx_heading_indented_four_spaces_continues_paragraph",
     .source = "text\n    ## more",
     .expected = "<p>text\n"
                 "## more</p>\n"},
    {.name = "atx_heading_closing_sequence_of_any_length",
     .source = "## title #######\n#### title #",
     .expected = "<h2>title</h2>\n"
                 "<h4>title</h4>\n"},
    {.name = "atx_heading_closing_sequence_followed_by_spaces",
     .source = "## title ##   ",
     .expected = "<h2>title</h2>\n"},
    {.name = "atx_heading_hashes_followed_by_text_are_content",
     .source = "## title ## tail",
     .expected = "<h2>title ## tail</h2>\n"},
    {.name = "atx_heading_closing_sequence_needs_preceding_space",
     .source = "## title##",
     .expected = "<h2>title##</h2>\n"},
    {.name = "atx_heading_escaped_closing_hashes",
     .source = "## title \\##\n# title #\\#",
     .expected = "<h2>title ##</h2>\n"
                 "<h1>title ##</h1>\n"},
    {.name = "atx_heading_between_thematic_breaks",
     .source = "---\n# title\n---",
     .expected = "<hr />\n"
                 "<h1>title</h1>\n"
                 "<hr />\n"},
    {.name = "atx_heading_interrupts_paragraph",
     .source = "one line\n## heading\nnext line",
     .expected = "<p>one line</p>\n"
                 "<h2>heading</h2>\n"
                 "<p>next line</p>\n"},
    {.name = "atx_heading_empty",
     .source = "#\n## \n#### ####",
     .expected = "<h1></h1>\n"
                 "<h2></h2>\n"
                 "<h4></h4>\n"},
    {.name = "setext_heading_single_character_underline",
     .source = "Title *em*\n=",
     .expected = "<h1>Title <em>em</em></h1>\n"},
    {.name = "setext_heading_multiline_content",
     .source = "First *line\nsecond* line\n---",
     .expected = "<h2>First <em>line\n"
                 "second</em> line</h2>\n"},
    {.name = "setext_heading_content_surrounding_spaces_stripped",
     .source = " Title *em\ntext*  \n===",
     .expected = "<h1>Title <em>em\n"
                 "text</em></h1>\n"},
    {.name = "setext_heading_indented_content",
     .source = "  Title\n  ===\n\n   Other\n-",
     .expected = "<h1>Title</h1>\n"
                 "<h2>Other</h2>\n"},
    {.name = "setext_heading_content_indented_four_spaces_is_code",
     .source = "    Title\n    ===",
     .expected = "<pre><code>Title\n"
                 "===\n"
                 "</code></pre>\n"},
    {.name = "setext_heading_underline_indented_up_to_three_spaces",
     .source = "Title\n  ===   ",
     .expected = "<h1>Title</h1>\n"},
    {.name = "setext_heading_underline_indented_four_spaces_is_paragraph",
     .source = "Title\n    ===",
     .expected = "<p>Title\n"
                 "===</p>\n"},
    {.name = "setext_heading_underline_with_internal_space_is_paragraph",
     .source = "Title\n== ==",
     .expected = "<p>Title\n"
                 "== ==</p>\n"},
    {.name = "setext_heading_trailing_spaces_are_not_hard_break",
     .source = "Title   \n===",
     .expected = "<h1>Title</h1>\n"},
    {.name = "setext_heading_trailing_backslash_is_literal",
     .source = "Title\\\n===",
     .expected = "<h1>Title\\</h1>\n"},
    {.name = "setext_heading_underline_breaks_code_span",
     .source = "`code\n===\n`",
     .expected = "<h1>`code</h1>\n"
                 "<p>`</p>\n"},
    {.name = "setext_heading_equals_underline_is_lazy_continuation",
     .source = "> Title\n===",
     .expected = "<blockquote>\n"
                 "<p>Title\n"
                 "===</p>\n"
                 "</blockquote>\n"},
    {.name = "setext_heading_dashes_after_lazy_line_are_thematic_break",
     .source = "> quote\ncontinued\n---",
     .expected = "<blockquote>\n"
                 "<p>quote\n"
                 "continued</p>\n"
                 "</blockquote>\n"
                 "<hr />\n"},
    {.name = "setext_heading_equals_after_list_item_is_lazy_continuation",
     .source = "* Item\n===",
     .expected = "<ul>\n"
                 "<li>Item\n"
                 "===</li>\n"
                 "</ul>\n"},
    {.name = "setext_heading_multiline_paragraph_content",
     .source = "Line one\nLine two\n===",
     .expected = "<h1>Line one\n"
                 "Line two</h1>\n"},
    {.name = "setext_heading_equals_line_then_heading",
     .source = "===\nTitle\n===\nText\n---",
     .expected = "<h1>===\n"
                 "Title</h1>\n"
                 "<h2>Text</h2>\n"},
    {.name = "setext_heading_underline_without_content_is_paragraph",
     .source = "\n==",
     .expected = "<p>==</p>\n"},
    {.name = "setext_heading_dashes_after_thematic_break",
     .source = "***\n---",
     .expected = "<hr />\n"
                 "<hr />\n"},
    {.name = "setext_heading_dashes_after_list_item",
     .source = "* item\n---",
     .expected = "<ul>\n"
                 "<li>item</li>\n"
                 "</ul>\n"
                 "<hr />\n"},
    {.name = "setext_heading_equals_after_indented_code",
     .source = "    code\n===",
     .expected = "<pre><code>code\n"
                 "</code></pre>\n"
                 "<p>===</p>\n"},
    {.name = "setext_heading_escaped_content",
     .source = "\\- not a list\n---",
     .expected = "<h2>- not a list</h2>\n"},
    {.name = "setext_heading_after_blank_line_separated_paragraph",
     .source = "Intro\n\nTitle\n===\nBody",
     .expected = "<p>Intro</p>\n"
                 "<h1>Title</h1>\n"
                 "<p>Body</p>\n"},
    {.name = "setext_heading_spaced_dashes_after_blank_line",
     .source = "One\ntwo\n\n- - -\n\nthree",
     .expected = "<p>One\n"
                 "two</p>\n"
                 "<hr />\n"
                 "<p>three</p>\n"},
    {.name = "setext_heading_underscores_are_thematic_break",
     .source = "One\ntwo\n___\nthree",
     .expected = "<p>One\n"
                 "two</p>\n"
                 "<hr />\n"
                 "<p>three</p>\n"},
    {.name = "setext_heading_escaped_equals_are_paragraph",
     .source = "One\ntwo\n\\===\nthree",
     .expected = "<p>One\n"
                 "two\n"
                 "===\n"
                 "three</p>\n"},
    // GFM section 4.2 admits one to six opening hashes, so a seventh makes the
    // line a paragraph rather than a heading
    {.name = "atx_heading_with_seven_hashes_is_a_paragraph",
     .source = "####### Seven",
     .expected = "<p>####### Seven</p>\n"},
    // GFM section 4.3 admits trailing whitespace after the underline of a
    // setext heading, which includes a tabulation
    {.name = "setext_heading_underline_with_a_trailing_tabulation",
     .source = "Title\n=\t",
     .expected = "<h1>Title</h1>\n"},
    // GFM section 4.2 admits an empty heading, whose closing sequence is the
    // whole of what follows the opening one
    {.name = "atx_heading_of_only_hashes",
     .source = "###",
     .expected = "<h3></h3>\n"},
    {.name = "atx_heading_of_only_hashes_and_spaces",
     .source = "###   ",
     .expected = "<h3></h3>\n"},
    {.name = "atx_heading_with_a_closing_sequence_and_nothing_else",
     .source = "### ###",
     .expected = "<h3></h3>\n"},
    // GFM section 4.2 lets a closing sequence of number signs be all an ATX
    // heading holds, which leaves it empty
    {.name = "indented_atx_heading_of_nothing_but_number_signs",
     .source = " ## \n",
     .expected = "<h2></h2>\n"},
    // GFM section 4.2 drops the closing sequence of number signs of an ATX
    // heading along with the whitespace that comes before it
    {.name = "atx_heading_with_spaces_before_its_closing_sequence",
     .source = "# one  #\n",
     .expected = "<h1>one</h1>\n"}) {
  EXPECT_EQ(sourcemeta::core::markdown_to_html(test_case.source),
            test_case.expected);
}
