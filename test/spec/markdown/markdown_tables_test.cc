#include <sourcemeta/core/markdown.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

struct Table {
  std::string_view name;
  std::string_view source;
  std::string_view expected;
};

TEST_TABLE(
    Table,
    {.name = "simple_table",
     .source = "| a | b |\n| - | - |\n| 1 | 2 |",
     .expected =
         "<table>\n<thead>\n<tr>\n<th>a</th>\n<th>b</th>\n</tr>\n</thead>\n"
         "<tbody>\n<tr>\n<td>1</td>\n<td>2</td>\n</tr>\n</tbody>\n</table>\n"},
    {.name = "table_with_alignment",
     .source =
         "| left | center | right |\n| :--- | :---: | ---: |\n| a | b | c |",
     .expected = "<table>\n<thead>\n<tr>\n"
                 "<th align=\"left\">left</th>\n"
                 "<th align=\"center\">center</th>\n"
                 "<th align=\"right\">right</th>\n"
                 "</tr>\n</thead>\n<tbody>\n<tr>\n"
                 "<td align=\"left\">a</td>\n"
                 "<td align=\"center\">b</td>\n"
                 "<td align=\"right\">c</td>\n"
                 "</tr>\n</tbody>\n</table>\n"},
    {.name = "table_with_formatting_in_cells",
     .source = "| h |\n| - |\n| **bold** |",
     .expected = "<table>\n<thead>\n<tr>\n<th>h</th>\n</tr>\n</thead>\n"
                 "<tbody>\n<tr>\n<td><strong>bold</strong></td>\n</tr>\n"
                 "</tbody>\n</table>\n"},
    {.name = "table_with_multiple_rows",
     .source = "| x | y |\n| - | - |\n| 1 | 2 |\n| 3 | 4 |\n| 5 | 6 |",
     .expected =
         "<table>\n<thead>\n<tr>\n<th>x</th>\n<th>y</th>\n</tr>\n</thead>\n"
         "<tbody>\n<tr>\n<td>1</td>\n<td>2</td>\n</tr>\n"
         "<tr>\n<td>3</td>\n<td>4</td>\n</tr>\n"
         "<tr>\n<td>5</td>\n<td>6</td>\n</tr>\n</tbody>\n</table>\n"},
    {.name = "table_with_pipe_in_cell",
     .source = "| h |\n| - |\n| a \\| b |",
     .expected = "<table>\n<thead>\n<tr>\n<th>h</th>\n</tr>\n</thead>\n"
                 "<tbody>\n<tr>\n<td>a | b</td>\n</tr>\n</tbody>\n</table>\n"},
    {.name = "link_inside_table_cell",
     .source = "| h |\n| - |\n| [click](https://example.com) |",
     .expected = "<table>\n<thead>\n<tr>\n<th>h</th>\n</tr>\n</thead>\n"
                 "<tbody>\n<tr>\n<td><a href=\"https://example.com\">click</a>"
                 "</td>\n</tr>\n</tbody>\n</table>\n"},
    {.name = "code_inside_table_cell",
     .source = "| h |\n| - |\n| `code` |",
     .expected = "<table>\n<thead>\n<tr>\n<th>h</th>\n</tr>\n</thead>\n"
                 "<tbody>\n<tr>\n<td><code>code</code></td>\n</tr>\n"
                 "</tbody>\n</table>\n"},
    {.name = "empty_table_cells",
     .source = "| a | b |\n| - | - |\n|   |   |",
     .expected =
         "<table>\n<thead>\n<tr>\n<th>a</th>\n<th>b</th>\n</tr>\n</thead>\n"
         "<tbody>\n<tr>\n<td></td>\n<td></td>\n</tr>\n</tbody>\n</table>\n"},
    {.name = "table_header_only",
     .source = "| a | b |\n| - | - |",
     .expected = "<table>\n<thead>\n<tr>\n<th>a</th>\n<th>b</th>\n</tr>\n</"
                 "thead>\n</table>\n"},
    {.name = "table_after_paragraph",
     .source = "Here is a table:\n\n| a |\n| - |\n| 1 |",
     .expected = "<p>Here is a table:</p>\n"
                 "<table>\n<thead>\n<tr>\n<th>a</th>\n</tr>\n</thead>\n"
                 "<tbody>\n<tr>\n<td>1</td>\n</tr>\n</tbody>\n</table>\n"},
    {.name = "table_with_inline_code_in_header",
     .source = "| `key` | `value` |\n| - | - |\n| a | b |",
     .expected = "<table>\n<thead>\n<tr>\n<th><code>key</code></th>\n"
                 "<th><code>value</code></th>\n</tr>\n</thead>\n"
                 "<tbody>\n<tr>\n<td>a</td>\n<td>b</td>\n</tr>\n"
                 "</tbody>\n</table>\n"},
    {.name = "table_escaped_pipes_inside_inline_content",
     .source = "| code |\n| ---- |\n| `a\\|b` |\n| _c\\|d_ |",
     .expected = "<table>\n"
                 "<thead>\n"
                 "<tr>\n"
                 "<th>code</th>\n"
                 "</tr>\n"
                 "</thead>\n"
                 "<tbody>\n"
                 "<tr>\n"
                 "<td><code>a|b</code></td>\n"
                 "</tr>\n"
                 "<tr>\n"
                 "<td><em>c|d</em></td>\n"
                 "</tr>\n"
                 "</tbody>\n"
                 "</table>\n"},
    {.name = "table_ends_at_blank_line",
     .source = "| a | b |\n|---|---|\n| 1 | 2 |\n\nafter",
     .expected = "<table>\n"
                 "<thead>\n"
                 "<tr>\n"
                 "<th>a</th>\n"
                 "<th>b</th>\n"
                 "</tr>\n"
                 "</thead>\n"
                 "<tbody>\n"
                 "<tr>\n"
                 "<td>1</td>\n"
                 "<td>2</td>\n"
                 "</tr>\n"
                 "</tbody>\n"
                 "</table>\n"
                 "<p>after</p>\n"},
    {.name = "table_ends_at_blockquote",
     .source = "| a |\n|---|\n| 1 |\n> quote",
     .expected = "<table>\n"
                 "<thead>\n"
                 "<tr>\n"
                 "<th>a</th>\n"
                 "</tr>\n"
                 "</thead>\n"
                 "<tbody>\n"
                 "<tr>\n"
                 "<td>1</td>\n"
                 "</tr>\n"
                 "</tbody>\n"
                 "</table>\n"
                 "<blockquote>\n"
                 "<p>quote</p>\n"
                 "</blockquote>\n"},
    {.name = "table_line_without_pipes_is_row",
     .source = "| a | b |\n|---|---|\ntext row",
     .expected = "<table>\n"
                 "<thead>\n"
                 "<tr>\n"
                 "<th>a</th>\n"
                 "<th>b</th>\n"
                 "</tr>\n"
                 "</thead>\n"
                 "<tbody>\n"
                 "<tr>\n"
                 "<td>text row</td>\n"
                 "<td></td>\n"
                 "</tr>\n"
                 "</tbody>\n"
                 "</table>\n"},
    {.name = "table_delimiter_count_mismatch_is_not_table",
     .source = "| a | b | c |\n| - | - |",
     .expected = "<p>| a | b | c |\n"
                 "| - | - |</p>\n"},
    {.name = "table_rows_with_fewer_and_more_cells",
     .source = "| a | b |\n| - | - |\n| 1 |\n| 1 | 2 | 3 |",
     .expected = "<table>\n"
                 "<thead>\n"
                 "<tr>\n"
                 "<th>a</th>\n"
                 "<th>b</th>\n"
                 "</tr>\n"
                 "</thead>\n"
                 "<tbody>\n"
                 "<tr>\n"
                 "<td>1</td>\n"
                 "<td></td>\n"
                 "</tr>\n"
                 "<tr>\n"
                 "<td>1</td>\n"
                 "<td>2</td>\n"
                 "</tr>\n"
                 "</tbody>\n"
                 "</table>\n"},
    {.name = "table_without_outer_pipes",
     .source = "x | y\n:-- | --:\n1 | 2",
     .expected = "<table>\n"
                 "<thead>\n"
                 "<tr>\n"
                 "<th align=\"left\">x</th>\n"
                 "<th align=\"right\">y</th>\n"
                 "</tr>\n"
                 "</thead>\n"
                 "<tbody>\n"
                 "<tr>\n"
                 "<td align=\"left\">1</td>\n"
                 "<td align=\"right\">2</td>\n"
                 "</tr>\n"
                 "</tbody>\n"
                 "</table>\n"},
    {.name = "table_single_column_with_pipes",
     .source = "| only |\n| :-: |\n| one |",
     .expected = "<table>\n"
                 "<thead>\n"
                 "<tr>\n"
                 "<th align=\"center\">only</th>\n"
                 "</tr>\n"
                 "</thead>\n"
                 "<tbody>\n"
                 "<tr>\n"
                 "<td align=\"center\">one</td>\n"
                 "</tr>\n"
                 "</tbody>\n"
                 "</table>\n"},
    {.name = "table_every_alignment",
     .source = "| l | r | c | n |\n|:--|--:|:-:|---|\n| 1 | 2 | 3 | 4 |",
     .expected = "<table>\n"
                 "<thead>\n"
                 "<tr>\n"
                 "<th align=\"left\">l</th>\n"
                 "<th align=\"right\">r</th>\n"
                 "<th align=\"center\">c</th>\n"
                 "<th>n</th>\n"
                 "</tr>\n"
                 "</thead>\n"
                 "<tbody>\n"
                 "<tr>\n"
                 "<td align=\"left\">1</td>\n"
                 "<td align=\"right\">2</td>\n"
                 "<td align=\"center\">3</td>\n"
                 "<td>4</td>\n"
                 "</tr>\n"
                 "</tbody>\n"
                 "</table>\n"},
    {.name = "table_delimiter_row_with_surrounding_spaces",
     .source = "x|y\n  --- |  :---:  ",
     .expected = "<table>\n"
                 "<thead>\n"
                 "<tr>\n"
                 "<th>x</th>\n"
                 "<th align=\"center\">y</th>\n"
                 "</tr>\n"
                 "</thead>\n"
                 "</table>\n"},
    {.name = "table_header_cell_with_escaped_pipe",
     .source = "| a \\| b | c |\n| - | - |",
     .expected = "<table>\n"
                 "<thead>\n"
                 "<tr>\n"
                 "<th>a | b</th>\n"
                 "<th>c</th>\n"
                 "</tr>\n"
                 "</thead>\n"
                 "</table>\n"},
    {.name = "table_cell_with_reference_link",
     .source = "| [manual] |\n| --- |\n\n[manual]: /manual",
     .expected = "<table>\n"
                 "<thead>\n"
                 "<tr>\n"
                 "<th><a href=\"/manual\">manual</a></th>\n"
                 "</tr>\n"
                 "</thead>\n"
                 "</table>\n"},
    {.name = "table_interrupts_paragraph",
     .source = "intro\na | b\n- | -",
     .expected = "<p>intro\n"
                 "a | b</p>\n"
                 "<ul>\n"
                 "<li>| -</li>\n"
                 "</ul>\n"},
    {.name = "table_inside_list_item",
     .source = "* a | b\n  - | -\n  1 | 2",
     .expected = "<ul>\n"
                 "<li>a | b\n"
                 "<ul>\n"
                 "<li>| -\n"
                 "1 | 2</li>\n"
                 "</ul>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "table_inside_blockquote",
     .source = "> a | b\n> - | -\n> 1 | 2",
     .expected = "<blockquote>\n"
                 "<p>a | b</p>\n"
                 "<ul>\n"
                 "<li>| -\n"
                 "1 | 2</li>\n"
                 "</ul>\n"
                 "</blockquote>\n"},
    {.name = "table_cell_with_entities",
     .source = "| &lt;tag&gt; |\n| --- |",
     .expected = "<table>\n"
                 "<thead>\n"
                 "<tr>\n"
                 "<th>&lt;tag&gt;</th>\n"
                 "</tr>\n"
                 "</thead>\n"
                 "</table>\n"},
    {.name = "table_empty_header_cells",
     .source = "|  |  |\n|--|--|\n| x | y |",
     .expected = "<table>\n"
                 "<thead>\n"
                 "<tr>\n"
                 "<th></th>\n"
                 "<th></th>\n"
                 "</tr>\n"
                 "</thead>\n"
                 "<tbody>\n"
                 "<tr>\n"
                 "<td>x</td>\n"
                 "<td>y</td>\n"
                 "</tr>\n"
                 "</tbody>\n"
                 "</table>\n"},
    {.name = "table_emphasis_does_not_span_cells",
     .source = "| _a | b_ |\n|---|---|",
     .expected = "<table>\n"
                 "<thead>\n"
                 "<tr>\n"
                 "<th>_a</th>\n"
                 "<th>b_</th>\n"
                 "</tr>\n"
                 "</thead>\n"
                 "</table>\n"},
    {.name = "table_invalid_delimiter_row_is_paragraph",
     .source = "| a |\n| :-:x |",
     .expected = "<p>| a |\n"
                 "| :-:x |</p>\n"},
    {.name = "table_delimiter_count_mismatch_without_outer_pipes",
     .source = "x | y | z\n- | -",
     .expected = "<p>x | y | z</p>\n"
                 "<ul>\n"
                 "<li>| -</li>\n"
                 "</ul>\n"},
    {.name = "table_leading_pipe_without_trailing_pipe",
     .source = "| x | y\n|---|---\n| 1 | 2",
     .expected = "<table>\n"
                 "<thead>\n"
                 "<tr>\n"
                 "<th>x</th>\n"
                 "<th>y</th>\n"
                 "</tr>\n"
                 "</thead>\n"
                 "<tbody>\n"
                 "<tr>\n"
                 "<td>1</td>\n"
                 "<td>2</td>\n"
                 "</tr>\n"
                 "</tbody>\n"
                 "</table>\n"},
    // GFM section 4.10 lets a table header interrupt a paragraph, so the lines
    // before it stay a paragraph of their own and the header is read over the
    // last one alone
    {.name = "table_header_splits_the_paragraph_before_it",
     .source = "a\n| c | d |\n| --- | --- |",
     .expected = "<p>a</p>\n<table>\n<thead>\n<tr>\n<th>c</th>\n"
                 "<th>d</th>\n</tr>\n</thead>\n</table>\n"},
    // Trailing space after the delimiter row's last pipe, which the row scanner
    // has to step over before it can accept the row
    {.name = "table_header_splits_the_paragraph_with_a_padded_delimiter_row",
     .source = "a\n| c | d |\n| --- | --- |   ",
     .expected = "<p>a</p>\n<table>\n<thead>\n<tr>\n<th>c</th>\n"
                 "<th>d</th>\n</tr>\n</thead>\n</table>\n"},
    // A line of a paragraph that opens with a vertical tab or a form feed is a
    // candidate for a table header, since the extension admits both within a
    // line
    {.name = "table_header_candidate_opening_with_a_line_tabulation",
     .source = "Head\n\vnot a table",
     .expected = "<p>Head\n\vnot a table</p>\n"},
    {.name = "table_header_candidate_opening_with_a_form_feed",
     .source = "Head\n\fnot a table",
     .expected = "<p>Head\n\fnot a table</p>\n"},
    // Only a backslash before a pipe is an escape inside a cell, so one before
    // any other character stays where it is
    {.name = "table_cell_with_a_backslash_before_another_character",
     .source = "| a |\n| - |\n| x\\y |",
     .expected = "<table>\n<thead>\n<tr>\n<th>a</th>\n</tr>\n</thead>\n"
                 "<tbody>\n<tr>\n<td>x\\y</td>\n</tr>\n</tbody>\n"
                 "</table>\n"},
    // GFM section 4.10 requires the delimiter row to hold as many cells as the
    // header row, and the header is the last line of the paragraph above it, so
    // a paragraph of several lines is weighed by that line alone
    {.name = "delimiter_row_under_a_paragraph_of_several_lines",
     .source = "one | two\nthree\n| --- | --- |\n",
     .expected = "<p>one | two\nthree\n| --- | --- |</p>\n"},
    // GFM section 4.10: "The remainder of the table's rows may vary in the
    // number of cells. If a row has fewer cells than the header row, empty
    // cells are inserted", so a line carrying no pipe at all is still a row of
    // one cell
    {.name = "row_without_a_pipe_is_a_row_of_one_cell",
     .source = "| a | b |\n| --- | --- |\n| 1 | 2 |\nplain\n",
     .expected = "<table>\n<thead>\n<tr>\n<th>a</th>\n<th>b</th>\n</tr>\n"
                 "</thead>\n<tbody>\n<tr>\n<td>1</td>\n<td>2</td>\n</tr>\n"
                 "<tr>\n<td>plain</td>\n<td></td>\n</tr>\n</tbody>\n"
                 "</table>\n"},
    // That section ends the table at "the first empty line, or beginning of
    // another block-level structure", which a heading is
    {.name = "heading_after_a_table_ends_it",
     .source = "| a |\n| --- |\n| 1 |\n# Title\n",
     .expected = "<table>\n<thead>\n<tr>\n<th>a</th>\n</tr>\n</thead>\n"
                 "<tbody>\n<tr>\n<td>1</td>\n</tr>\n</tbody>\n</table>\n"
                 "<h1>Title</h1>\n"},
    // GFM section 4.10 needs the header row and the delimiter row to match in
    // cell count, and a row of one pipe holds no cells at all
    {.name = "header_row_of_a_lone_pipe",
     .source = "|\n|---|\n",
     .expected = "<p>|\n|---|</p>\n"}) {
  EXPECT_EQ(sourcemeta::core::markdown_to_html(test_case.source),
            test_case.expected);
}
