#include <sourcemeta/core/markdown.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

struct List {
  std::string_view name;
  std::string_view source;
  std::string_view expected;
};

TEST_TABLE(
    List,
    {.name = "unordered_list_with_dashes",
     .source = "- one\n- two\n- three",
     .expected = "<ul>\n<li>one</li>\n<li>two</li>\n<li>three</li>\n</ul>\n"},
    {.name = "unordered_list_with_asterisks",
     .source = "* one\n* two\n* three",
     .expected = "<ul>\n<li>one</li>\n<li>two</li>\n<li>three</li>\n</ul>\n"},
    {.name = "unordered_list_with_plus",
     .source = "+ one\n+ two\n+ three",
     .expected = "<ul>\n<li>one</li>\n<li>two</li>\n<li>three</li>\n</ul>\n"},
    {.name = "nested_unordered_list",
     .source = "- outer\n  - inner\n  - inner2\n- outer2",
     .expected = "<ul>\n<li>outer\n<ul>\n<li>inner</li>\n<li>inner2</li>\n"
                 "</ul>\n</li>\n<li>outer2</li>\n</ul>\n"},
    {.name = "ordered_list",
     .source = "1. one\n2. two\n3. three",
     .expected = "<ol>\n<li>one</li>\n<li>two</li>\n<li>three</li>\n</ol>\n"},
    {.name = "ordered_list_starting_at_nonone",
     .source = "3. three\n4. four\n5. five",
     .expected =
         "<ol start=\"3\">\n<li>three</li>\n<li>four</li>\n<li>five</li>\n"
         "</ol>\n"},
    {.name = "nested_ordered_in_unordered",
     .source = "- item\n  1. sub one\n  2. sub two\n- item2",
     .expected = "<ul>\n<li>item\n<ol>\n<li>sub one</li>\n<li>sub two</li>\n"
                 "</ol>\n</li>\n<li>item2</li>\n</ul>\n"},
    {.name = "loose_list",
     .source = "- one\n\n- two\n\n- three",
     .expected = "<ul>\n<li>\n<p>one</p>\n</li>\n<li>\n<p>two</p>\n</li>\n"
                 "<li>\n<p>three</p>\n</li>\n</ul>\n"},
    {.name = "list_with_code_block",
     .source = "- item:\n\n  ```\n  code\n  ```\n\n- next",
     .expected = "<ul>\n<li>\n<p>item:</p>\n<pre><code>code\n</code></pre>\n"
                 "</li>\n<li>\n<p>next</p>\n</li>\n</ul>\n"},
    {.name = "deeply_nested_list",
     .source = "- a\n  - b\n    - c\n      - d",
     .expected = "<ul>\n<li>a\n<ul>\n<li>b\n<ul>\n<li>c\n<ul>\n<li>d</li>\n"
                 "</ul>\n</li>\n</ul>\n</li>\n</ul>\n</li>\n</ul>\n"},
    {.name = "ordered_list_with_paragraphs",
     .source = "1. first\n\n   more text\n\n2. second",
     .expected = "<ol>\n<li>\n<p>first</p>\n<p>more text</p>\n</li>\n"
                 "<li>\n<p>second</p>\n</li>\n</ol>\n"},
    {.name = "list_item_with_multiple_paragraphs",
     .source = "- paragraph one\n\n  paragraph two\n\n  paragraph three",
     .expected = "<ul>\n<li>\n<p>paragraph one</p>\n<p>paragraph two</p>\n"
                 "<p>paragraph three</p>\n</li>\n</ul>\n"},
    {.name = "list_marker_takes_precedence_over_code_span",
     .source = "* `alpha\n* beta`",
     .expected = "<ul>\n"
                 "<li>`alpha</li>\n"
                 "<li>beta`</li>\n"
                 "</ul>\n"},
    {.name = "list_item_content_needs_marker_width_indentation",
     .source = "* one\n\n two",
     .expected = "<ul>\n"
                 "<li>one</li>\n"
                 "</ul>\n"
                 "<p>two</p>\n"},
    {.name = "list_item_content_with_marker_width_indentation",
     .source = "* one\n\n  two",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>one</p>\n"
                 "<p>two</p>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "list_item_wide_marker_content_not_indented_enough",
     .source = "1.   one\n\n    two",
     .expected = "<ol>\n"
                 "<li>one</li>\n"
                 "</ol>\n"
                 "<pre><code>two\n"
                 "</code></pre>\n"},
    {.name = "list_item_wide_marker_content_indented_enough",
     .source = "1.   one\n\n     two",
     .expected = "<ol>\n"
                 "<li>\n"
                 "<p>one</p>\n"
                 "<p>two</p>\n"
                 "</li>\n"
                 "</ol>\n"},
    {.name = "list_item_inside_nested_blockquotes",
     .source = "> > - one\n> >\n> >   two",
     .expected = "<blockquote>\n"
                 "<blockquote>\n"
                 "<ul>\n"
                 "<li>\n"
                 "<p>one</p>\n"
                 "<p>two</p>\n"
                 "</li>\n"
                 "</ul>\n"
                 "</blockquote>\n"
                 "</blockquote>\n"},
    {.name = "list_item_inside_nested_blockquotes_not_indented_enough",
     .source = "> > - one\n> >\n> > two",
     .expected = "<blockquote>\n"
                 "<blockquote>\n"
                 "<ul>\n"
                 "<li>one</li>\n"
                 "</ul>\n"
                 "<p>two</p>\n"
                 "</blockquote>\n"
                 "</blockquote>\n"},
    {.name = "list_item_marker_needs_following_space",
     .source = "*one\n\n1)two",
     .expected = "<p>*one</p>\n"
                 "<p>1)two</p>\n"},
    {.name = "list_item_multiple_blank_lines_between_blocks",
     .source = "* one\n\n\n\n  two",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>one</p>\n"
                 "<p>two</p>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "list_item_with_several_block_types",
     .source = "2. one\n\n   ~~~\n   code\n   ~~~\n\n   two\n\n   > quote",
     .expected = "<ol start=\"2\">\n"
                 "<li>\n"
                 "<p>one</p>\n"
                 "<pre><code>code\n"
                 "</code></pre>\n"
                 "<p>two</p>\n"
                 "<blockquote>\n"
                 "<p>quote</p>\n"
                 "</blockquote>\n"
                 "</li>\n"
                 "</ol>\n"},
    {.name = "list_item_code_block_with_blank_lines",
     .source = "* one\n\n      code\n\n\n      more",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>one</p>\n"
                 "<pre><code>code\n"
                 "\n"
                 "\n"
                 "more\n"
                 "</code></pre>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "ordered_list_nine_digit_number",
     .source = "999999999) max",
     .expected = "<ol start=\"999999999\">\n"
                 "<li>max</li>\n"
                 "</ol>\n"},
    {.name = "ordered_list_ten_digit_number_is_paragraph",
     .source = "9999999999) over",
     .expected = "<p>9999999999) over</p>\n"},
    {.name = "ordered_list_starting_at_zero",
     .source = "0) zero",
     .expected = "<ol start=\"0\">\n"
                 "<li>zero</li>\n"
                 "</ol>\n"},
    {.name = "ordered_list_number_with_leading_zeros",
     .source = "0007. seven",
     .expected = "<ol start=\"7\">\n"
                 "<li>seven</li>\n"
                 "</ol>\n"},
    {.name = "ordered_list_negative_number_is_paragraph",
     .source = "-5) negative",
     .expected = "<p>-5) negative</p>\n"},
    {.name = "list_item_indented_code_after_paragraph",
     .source = "* text\n\n      code",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>text</p>\n"
                 "<pre><code>code\n"
                 "</code></pre>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "ordered_list_item_indented_code_after_paragraph",
     .source = " 100. text\n\n          code",
     .expected = "<ol start=\"100\">\n"
                 "<li>\n"
                 "<p>text</p>\n"
                 "<pre><code>code\n"
                 "</code></pre>\n"
                 "</li>\n"
                 "</ol>\n"},
    {.name = "list_item_starting_with_indented_code",
     .source = "*     code\n\n  text\n\n      more",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<pre><code>code\n"
                 "</code></pre>\n"
                 "<p>text</p>\n"
                 "<pre><code>more\n"
                 "</code></pre>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "list_item_starting_with_indented_code_and_extra_space",
     .source = "*      code\n\n  text",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<pre><code> code\n"
                 "</code></pre>\n"
                 "<p>text</p>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "list_item_starting_with_blank_line",
     .source = "*\n  one\n*\n  ~~~\n  code\n  ~~~",
     .expected = "<ul>\n"
                 "<li>one</li>\n"
                 "<li>\n"
                 "<pre><code>code\n"
                 "</code></pre>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "list_item_starting_with_blank_line_and_trailing_spaces",
     .source = "1.  \n   one",
     .expected = "<ol>\n"
                 "<li>one</li>\n"
                 "</ol>\n"},
    {.name = "list_item_at_most_one_starting_blank_line",
     .source = "*\n\n  one",
     .expected = "<ul>\n"
                 "<li></li>\n"
                 "</ul>\n"
                 "<p>one</p>\n"},
    {.name = "list_item_empty_between_items",
     .source = "* one\n*\n* two",
     .expected = "<ul>\n"
                 "<li>one</li>\n"
                 "<li></li>\n"
                 "<li>two</li>\n"
                 "</ul>\n"},
    {.name = "list_item_empty_with_trailing_spaces",
     .source = "* one\n*  \n* two",
     .expected = "<ul>\n"
                 "<li>one</li>\n"
                 "<li></li>\n"
                 "<li>two</li>\n"
                 "</ul>\n"},
    {.name = "ordered_list_item_empty_between_items",
     .source = "1) one\n2)\n3) two",
     .expected = "<ol>\n"
                 "<li>one</li>\n"
                 "<li></li>\n"
                 "<li>two</li>\n"
                 "</ol>\n"},
    {.name = "list_consisting_of_single_empty_item",
     .source = "-",
     .expected = "<ul>\n"
                 "<li></li>\n"
                 "</ul>\n"},
    {.name = "list_item_empty_cannot_interrupt_paragraph",
     .source = "text\n-\n\ntext\n1)",
     .expected = "<h2>text</h2>\n"
                 "<p>text\n"
                 "1)</p>\n"},
    {.name = "list_item_indented_one_space",
     .source = "  1. one\n     two\n\n         code",
     .expected = "<ol>\n"
                 "<li>\n"
                 "<p>one\n"
                 "two</p>\n"
                 "<pre><code>code\n"
                 "</code></pre>\n"
                 "</li>\n"
                 "</ol>\n"},
    {.name = "list_item_indented_four_spaces_is_code",
     .source = "    - one\n      two",
     .expected = "<pre><code>- one\n"
                 "  two\n"
                 "</code></pre>\n"},
    {.name = "list_item_lazy_continuation_lines",
     .source = " * one\ntwo\n\n       code",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>one\n"
                 "two</p>\n"
                 "<pre><code>code\n"
                 "</code></pre>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "list_item_partially_lazy_continuation",
     .source = " * one\n  two\nthree",
     .expected = "<ul>\n"
                 "<li>one\n"
                 "two\n"
                 "three</li>\n"
                 "</ul>\n"},
    {.name = "list_item_laziness_inside_nested_containers",
     .source = "> * > quoted\nlazy line",
     .expected = "<blockquote>\n"
                 "<ul>\n"
                 "<li>\n"
                 "<blockquote>\n"
                 "<p>quoted\n"
                 "lazy line</p>\n"
                 "</blockquote>\n"
                 "</li>\n"
                 "</ul>\n"
                 "</blockquote>\n"},
    {.name = "list_nested_with_sufficient_indentation",
     .source = "* a\n  * b\n    * c",
     .expected = "<ul>\n"
                 "<li>a\n"
                 "<ul>\n"
                 "<li>b\n"
                 "<ul>\n"
                 "<li>c</li>\n"
                 "</ul>\n"
                 "</li>\n"
                 "</ul>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "list_not_nested_with_one_space_increments",
     .source = "* a\n * b\n  * c",
     .expected = "<ul>\n"
                 "<li>a</li>\n"
                 "<li>b</li>\n"
                 "<li>c</li>\n"
                 "</ul>\n"},
    {.name = "ordered_list_nested_needs_marker_width_indentation",
     .source = "100. a\n     * b",
     .expected = "<ol start=\"100\">\n"
                 "<li>a\n"
                 "<ul>\n"
                 "<li>b</li>\n"
                 "</ul>\n"
                 "</li>\n"
                 "</ol>\n"},
    {.name = "ordered_list_not_nested_with_insufficient_indentation",
     .source = "100. a\n    * b",
     .expected = "<ol start=\"100\">\n"
                 "<li>a\n"
                 "* b</li>\n"
                 "</ol>\n"},
    {.name = "list_item_containing_only_list",
     .source = "+ + one",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<ul>\n"
                 "<li>one</li>\n"
                 "</ul>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "list_item_containing_nested_ordered_list",
     .source = "3) * 4) deep",
     .expected = "<ol start=\"3\">\n"
                 "<li>\n"
                 "<ul>\n"
                 "<li>\n"
                 "<ol start=\"4\">\n"
                 "<li>deep</li>\n"
                 "</ol>\n"
                 "</li>\n"
                 "</ul>\n"
                 "</li>\n"
                 "</ol>\n"},
    {.name = "list_item_containing_headings",
     .source = "* ## Title\n* Text\n  ===\n  more",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<h2>Title</h2>\n"
                 "</li>\n"
                 "<li>\n"
                 "<h1>Text</h1>\n"
                 "more</li>\n"
                 "</ul>\n"},
    {.name = "list_changing_bullet_character_starts_new_list",
     .source = "* one\n* two\n- three",
     .expected = "<ul>\n"
                 "<li>one</li>\n"
                 "<li>two</li>\n"
                 "</ul>\n"
                 "<ul>\n"
                 "<li>three</li>\n"
                 "</ul>\n"},
    {.name = "list_changing_delimiter_starts_new_list",
     .source = "1) one\n2) two\n3. three",
     .expected = "<ol>\n"
                 "<li>one</li>\n"
                 "<li>two</li>\n"
                 "</ol>\n"
                 "<ol start=\"3\">\n"
                 "<li>three</li>\n"
                 "</ol>\n"},
    {.name = "list_interrupts_paragraph",
     .source = "Text\n* one\n* two",
     .expected = "<p>Text</p>\n"
                 "<ul>\n"
                 "<li>one</li>\n"
                 "<li>two</li>\n"
                 "</ul>\n"},
    {.name = "ordered_list_not_starting_at_one_cannot_interrupt_paragraph",
     .source = "We counted\n42. items in total",
     .expected = "<p>We counted\n"
                 "42. items in total</p>\n"},
    {.name = "ordered_list_starting_at_one_interrupts_paragraph",
     .source = "We counted\n1. items in total",
     .expected = "<p>We counted</p>\n"
                 "<ol>\n"
                 "<li>items in total</li>\n"
                 "</ol>\n"},
    {.name = "list_items_separated_by_multiple_blank_lines",
     .source = "* one\n\n\n* two",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>one</p>\n"
                 "</li>\n"
                 "<li>\n"
                 "<p>two</p>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "list_nested_item_with_blank_lines",
     .source = "* a\n  * b\n\n\n    c",
     .expected = "<ul>\n"
                 "<li>a\n"
                 "<ul>\n"
                 "<li>\n"
                 "<p>b</p>\n"
                 "<p>c</p>\n"
                 "</li>\n"
                 "</ul>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "list_separated_by_html_comment",
     .source = "* one\n\n<!-- split -->\n\n* two",
     .expected = "<ul>\n"
                 "<li>one</li>\n"
                 "</ul>\n"
                 "<!-- raw HTML omitted -->\n"
                 "<ul>\n"
                 "<li>two</li>\n"
                 "</ul>\n"},
    {.name = "list_items_with_varying_marker_indentation",
     .source = "* a\n * b\n  * c\n * d\n* e",
     .expected = "<ul>\n"
                 "<li>a</li>\n"
                 "<li>b</li>\n"
                 "<li>c</li>\n"
                 "<li>d</li>\n"
                 "<li>e</li>\n"
                 "</ul>\n"},
    {.name = "list_item_indented_four_spaces_continues_previous_item",
     .source = "* a\n * b\n  * c\n    * d",
     .expected = "<ul>\n"
                 "<li>a</li>\n"
                 "<li>b</li>\n"
                 "<li>c\n"
                 "<ul>\n"
                 "<li>d</li>\n"
                 "</ul>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "ordered_list_item_indented_five_spaces_is_code",
     .source = "1) a\n\n 2) b\n\n     3) c",
     .expected = "<ol>\n"
                 "<li>\n"
                 "<p>a</p>\n"
                 "</li>\n"
                 "<li>\n"
                 "<p>b</p>\n"
                 "<ol start=\"3\">\n"
                 "<li>c</li>\n"
                 "</ol>\n"
                 "</li>\n"
                 "</ol>\n"},
    {.name = "list_loose_with_blank_line_between_items",
     .source = "* a\n\n* b\n* c",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>a</p>\n"
                 "</li>\n"
                 "<li>\n"
                 "<p>b</p>\n"
                 "</li>\n"
                 "<li>\n"
                 "<p>c</p>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "list_loose_with_empty_item",
     .source = "- a\n-\n\n- b",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>a</p>\n"
                 "</li>\n"
                 "<li></li>\n"
                 "<li>\n"
                 "<p>b</p>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "list_loose_with_blank_line_inside_item",
     .source = "* a\n\n  b\n* c",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>a</p>\n"
                 "<p>b</p>\n"
                 "</li>\n"
                 "<li>\n"
                 "<p>c</p>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "list_loose_with_blank_line_before_reference_definition",
     .source = "* a\n\n  [r]: /r\n* b",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>a</p>\n"
                 "</li>\n"
                 "<li>\n"
                 "<p>b</p>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "list_tight_with_blank_lines_inside_code_block",
     .source = "* a\n* ~~~\n  x\n\n  ~~~\n* b",
     .expected = "<ul>\n"
                 "<li>a</li>\n"
                 "<li>\n"
                 "<pre><code>x\n"
                 "\n"
                 "</code></pre>\n"
                 "</li>\n"
                 "<li>b</li>\n"
                 "</ul>\n"},
    {.name = "list_tight_with_loose_sublist",
     .source = "* a\n  * b\n\n  * c\n* d",
     .expected = "<ul>\n"
                 "<li>a\n"
                 "<ul>\n"
                 "<li>\n"
                 "<p>b</p>\n"
                 "</li>\n"
                 "<li>\n"
                 "<p>c</p>\n"
                 "</li>\n"
                 "</ul>\n"
                 "</li>\n"
                 "<li>d</li>\n"
                 "</ul>\n"},
    {.name = "list_tight_with_blank_blockquote_line",
     .source = "- a\n  > b\n  >\n  > c\n- d",
     .expected = "<ul>\n"
                 "<li>a\n"
                 "<blockquote>\n"
                 "<p>b</p>\n"
                 "<p>c</p>\n"
                 "</blockquote>\n"
                 "</li>\n"
                 "<li>d</li>\n"
                 "</ul>\n"},
    {.name = "list_tight_with_blockquote_and_code",
     .source = "* a\n  > b\n  ~~~\n  c\n  ~~~\n* d",
     .expected = "<ul>\n"
                 "<li>a\n"
                 "<blockquote>\n"
                 "<p>b</p>\n"
                 "</blockquote>\n"
                 "<pre><code>c\n"
                 "</code></pre>\n"
                 "</li>\n"
                 "<li>d</li>\n"
                 "</ul>\n"},
    {.name = "list_single_tight_nested_ordered_item",
     .source = "1. a\n   1. b",
     .expected = "<ol>\n"
                 "<li>a\n"
                 "<ol>\n"
                 "<li>b</li>\n"
                 "</ol>\n"
                 "</li>\n"
                 "</ol>\n"},
    {.name = "list_loose_single_item_with_code",
     .source = "* ~~~\n  x\n  ~~~\n\n  y",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<pre><code>x\n"
                 "</code></pre>\n"
                 "<p>y</p>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "list_outer_loose_inner_tight",
     .source = "1. a\n   - b\n\n   c",
     .expected = "<ol>\n"
                 "<li>\n"
                 "<p>a</p>\n"
                 "<ul>\n"
                 "<li>b</li>\n"
                 "</ul>\n"
                 "<p>c</p>\n"
                 "</li>\n"
                 "</ol>\n"},
    {.name = "list_tight_sublist_inside_loose_list",
     .source = "* a\n  1. b\n  2. c\n\n* d",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>a</p>\n"
                 "<ol>\n"
                 "<li>b</li>\n"
                 "<li>c</li>\n"
                 "</ol>\n"
                 "</li>\n"
                 "<li>\n"
                 "<p>d</p>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name =
         "list_items_separated_by_blank_line_after_thematic_break_are_loose",
     .source = "- ***\n\n- b\n",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<hr />\n"
                 "</li>\n"
                 "<li>\n"
                 "<p>b</p>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "list_item_with_table_header_stays_tight",
     .source = "- | a |\n  | --- |\n- b\n",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<table>\n"
                 "<thead>\n"
                 "<tr>\n"
                 "<th>a</th>\n"
                 "</tr>\n"
                 "</thead>\n"
                 "</table>\n"
                 "</li>\n"
                 "<li>b</li>\n"
                 "</ul>\n"},
    // GFM section 5.3 makes a list loose when any of its constituent items are
    // separated by blank lines, which a nested list answers for its own items
    // as well as for the one holding it
    {.name = "three_levels_of_nesting_with_a_blank_line_in_the_innermost",
     .source = "- - - a\n\n    - b\n- c\n",
     .expected = "<ul>\n<li>\n<ul>\n<li>\n<ul>\n<li>\n<p>a</p>\n</li>\n"
                 "<li>\n<p>b</p>\n</li>\n</ul>\n</li>\n</ul>\n</li>\n"
                 "<li>c</li>\n</ul>\n"},
    {.name = "nested_list_followed_by_a_sibling_item",
     .source = "- a\n  - b\n\n  - c\n- d\n",
     .expected = "<ul>\n<li>a\n<ul>\n<li>\n<p>b</p>\n</li>\n"
                 "<li>\n<p>c</p>\n</li>\n</ul>\n</li>\n<li>d</li>\n</ul>\n"},
    // A blank line that carries the indentation of an item continues it, and an
    // item that holds nothing yet does not end with a blank line on the line
    // its marker sits on
    {.name = "empty_item_followed_by_an_indented_blank_line",
     .source = "- \n  \n",
     .expected = "<ul>\n<li></li>\n</ul>\n"},
    // GFM section 5.4 reads a list as loose when any of its items are separated
    // by blank lines, which an item that holds nothing at all cannot be
    {.name = "nested_list_whose_last_item_holds_nothing",
     .source = "- - a\n  -\n- b\n",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<ul>\n"
                 "<li>a</li>\n"
                 "<li></li>\n"
                 "</ul>\n"
                 "</li>\n"
                 "<li>b</li>\n"
                 "</ul>\n"},
    {.name = "empty_item_followed_by_two_indented_blank_lines",
     .source = "- \n  \n  \n",
     .expected = "<ul>\n<li></li>\n</ul>\n"},
    {.name = "item_with_text_followed_by_three_indented_blank_lines",
     .source = "- a\n  \n  \n  \n",
     .expected = "<ul>\n<li>a</li>\n</ul>\n"},
    // A marker indented past where the content of the item starts is none of
    // its own, so the line it opens continues the paragraph of the item instead
    {.name = "list_marker_indented_past_the_content_of_its_item",
     .source = "   - a\n    - b\n",
     .expected = "<ul>\n<li>a\n- b</li>\n</ul>\n"}) {
  EXPECT_EQ(sourcemeta::core::markdown_to_html(test_case.source),
            test_case.expected);
}
