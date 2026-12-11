#include <sourcemeta/core/markdown.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

struct Strikethrough {
  std::string_view name;
  std::string_view source;
  std::string_view expected;
};

TEST_TABLE(
    Strikethrough,
    {.name = "strikethrough",
     .source = "~~deleted~~",
     .expected = "<p><del>deleted</del></p>\n"},
    {.name = "strikethrough_with_other_formatting",
     .source = "~~deleted **bold** text~~",
     .expected = "<p><del>deleted <strong>bold</strong> text</del></p>\n"},
    {.name = "strikethrough_in_sentence",
     .source = "This is ~~wrong~~ correct",
     .expected = "<p>This is <del>wrong</del> correct</p>\n"},
    {.name = "strikethrough_inside_table_cell",
     .source = "| h |\n| - |\n| ~~old~~ |",
     .expected = "<table>\n<thead>\n<tr>\n<th>h</th>\n</tr>\n</thead>\n"
                 "<tbody>\n<tr>\n<td><del>old</del></td>\n</tr>\n"
                 "</tbody>\n</table>\n"},
    {.name = "strikethrough_with_code",
     .source = "~~use `old_func()`~~",
     .expected = "<p><del>use <code>old_func()</code></del></p>\n"},
    {.name = "strikethrough_with_link",
     .source = "~~[removed](https://example.com)~~",
     .expected =
         "<p><del><a href=\"https://example.com\">removed</a></del></p>\n"},
    {.name = "strikethrough_bold_italic_combined",
     .source = "~~***all three***~~",
     .expected = "<p><del><em><strong>all three</strong></em></del></p>\n"},
    {.name = "single_tilde_strikethrough",
     .source = "~not deleted~",
     .expected = "<p><del>not deleted</del></p>\n"},
    {.name = "strikethrough_spanning_lines",
     .source = "~~one\ntwo~~",
     .expected = "<p><del>one\n"
                 "two</del></p>\n"},
    {.name = "strikethrough_triple_tildes_inline",
     .source = "x ~~~y~~~ z",
     .expected = "<p>x ~~~y~~~ z</p>\n"},
    {.name = "strikethrough_unclosed",
     .source = "x ~~y",
     .expected = "<p>x ~~y</p>\n"},
    {.name = "strikethrough_with_surrounding_whitespace",
     .source = "x ~~ y ~~ z",
     .expected = "<p>x ~~ y ~~ z</p>\n"},
    {.name = "strikethrough_and_emphasis_overlap",
     .source = "~~_x~~_",
     .expected = "<p><del>_x</del>_</p>\n"},
    {.name = "strikethrough_escaped_closing",
     .source = "~~x\\~~",
     .expected = "<p>~~x~~</p>\n"},
    {.name = "strikethrough_inside_link_text",
     .source = "[~~old~~ new](/x)",
     .expected = "<p><a href=\"/x\"><del>old</del> new</a></p>\n"},
    {.name = "strikethrough_with_one_or_two_tildes",
     .source = "~~Hi~~ Hello, ~there~ world!",
     .expected = "<p><del>Hi</del> Hello, <del>there</del> world!</p>\n"},
    {.name = "strikethrough_stops_at_the_end_of_a_paragraph",
     .source = "This ~~has a\n\nnew paragraph~~.",
     .expected = "<p>This ~~has a</p>\n"
                 "<p>new paragraph~~.</p>\n"},
    {.name = "strikethrough_with_three_tildes_does_not_strike",
     .source = "This will ~~~not~~~ strike.",
     .expected = "<p>This will ~~~not~~~ strike.</p>\n"},
    {.name = "strikethrough_pairs_need_the_same_number_of_tildes",
     .source = "~one~~\n\n~~two~",
     .expected = "<p>~one~~</p>\n"
                 "<p>~~two~</p>\n"},
    {.name = "strikethrough_with_single_tilde_inside_double_tildes",
     .source = "~~a~b~~",
     .expected = "<p><del>a~b</del></p>\n"},
    // A run of tildes with punctuation on both sides and no whitespace before
    // it is both left and right flanking, which the clauses of GFM section 6.5
    // reach only through the punctuation before and after it
    {.name = "strikethrough_run_between_punctuation_on_both_sides",
     .source = "x.~~.y.~~.z",
     .expected = "<p>x.<del>.y.</del>.z</p>\n"}) {
  EXPECT_EQ(sourcemeta::core::markdown_to_html(test_case.source),
            test_case.expected);
}
