#include <sourcemeta/core/markdown.h>
#include <sourcemeta/core/test.h>

#include <string>      // std::string
#include <string_view> // std::string_view

struct Footnote {
  std::string_view name;
  std::string_view source;
  std::string_view expected;
};

TEST_TABLE(
    Footnote,
    {.name = "footnote_basic",
     .source = "Text[^1]\n\n[^1]: Footnote content",
     .expected =
         "<p>Text<sup class=\"footnote-ref\"><a href=\"#fn-1\" id=\"fnref-1\""
         " data-footnote-ref>1</a></sup></p>\n"
         "<section class=\"footnotes\" data-footnotes>\n<ol>\n"
         "<li id=\"fn-1\">\n<p>Footnote content "
         "<a href=\"#fnref-1\" class=\"footnote-backref\""
         " data-footnote-backref data-footnote-backref-idx=\"1\""
         " aria-label=\"Back to reference 1\">\xe2\x86\xa9</a></p>\n"
         "</li>\n</ol>\n</section>\n"},
    {.name = "footnote_multiple",
     .source = "A[^1] and B[^2]\n\n[^1]: First\n\n[^2]: Second",
     .expected =
         "<p>A<sup class=\"footnote-ref\"><a href=\"#fn-1\" id=\"fnref-1\""
         " data-footnote-ref>1</a></sup> and "
         "B<sup class=\"footnote-ref\"><a href=\"#fn-2\" id=\"fnref-2\""
         " data-footnote-ref>2</a></sup></p>\n"
         "<section class=\"footnotes\" data-footnotes>\n<ol>\n"
         "<li id=\"fn-1\">\n<p>First "
         "<a href=\"#fnref-1\" class=\"footnote-backref\""
         " data-footnote-backref data-footnote-backref-idx=\"1\""
         " aria-label=\"Back to reference 1\">\xe2\x86\xa9</a></p>\n"
         "</li>\n"
         "<li id=\"fn-2\">\n<p>Second "
         "<a href=\"#fnref-2\" class=\"footnote-backref\""
         " data-footnote-backref data-footnote-backref-idx=\"2\""
         " aria-label=\"Back to reference 2\">\xe2\x86\xa9</a></p>\n"
         "</li>\n</ol>\n</section>\n"},
    {.name = "footnote_referenced_multiple_times",
     .source = "one[^n] two[^n] three[^n]\n\n[^n]: shared",
     .expected =
         "<p>one<sup class=\"footnote-ref\"><a href=\"#fn-n\" id=\"fnref-n\" "
         "data-footnote-ref>1</a></sup> two<sup class=\"footnote-ref\"><a "
         "href=\"#fn-n\" id=\"fnref-n-2\" data-footnote-ref>1</a></sup> "
         "three<sup "
         "class=\"footnote-ref\"><a href=\"#fn-n\" id=\"fnref-n-3\" "
         "data-footnote-ref>1</a></sup></p>\n"
         "<section class=\"footnotes\" data-footnotes>\n"
         "<ol>\n"
         "<li id=\"fn-n\">\n"
         "<p>shared <a href=\"#fnref-n\" class=\"footnote-backref\" "
         "data-footnote-backref data-footnote-backref-idx=\"1\" "
         "aria-label=\"Back "
         "to reference 1\">\xe2\x86\xa9</a> <a href=\"#fnref-n-2\" "
         "class=\"footnote-backref\" data-footnote-backref "
         "data-footnote-backref-idx=\"1-2\" aria-label=\"Back to reference "
         "1-2\">\xe2\x86\xa9<sup class=\"footnote-ref\">2</sup></a> <a "
         "href=\"#fnref-n-3\" class=\"footnote-backref\" data-footnote-backref "
         "data-footnote-backref-idx=\"1-3\" aria-label=\"Back to reference "
         "1-3\">\xe2\x86\xa9<sup class=\"footnote-ref\">3</sup></a></p>\n"
         "</li>\n"
         "</ol>\n"
         "</section>\n"},
    {.name = "footnote_unreferenced_definition_omitted",
     .source = "body\n\n[^orphan]: unused",
     .expected = "<p>body</p>\n"},
    {.name = "footnote_reference_without_definition",
     .source = "body[^ghost]",
     .expected = "<p>body[^ghost]</p>\n"},
    {.name = "footnote_label_case_insensitive",
     .source = "body[^LABEL]\n\n[^label]: text",
     .expected = "<p>body<sup class=\"footnote-ref\"><a href=\"#fn-label\" "
                 "id=\"fnref-label\" data-footnote-ref>1</a></sup></p>\n"
                 "<section class=\"footnotes\" data-footnotes>\n"
                 "<ol>\n"
                 "<li id=\"fn-label\">\n"
                 "<p>text <a href=\"#fnref-label\" class=\"footnote-backref\" "
                 "data-footnote-backref data-footnote-backref-idx=\"1\" "
                 "aria-label=\"Back to reference 1\">\xe2\x86\xa9</a></p>\n"
                 "</li>\n"
                 "</ol>\n"
                 "</section>\n"},
    {.name = "footnote_definition_with_multiple_blocks",
     .source = "body[^m]\n\n[^m]: first\n\n    > quoted\n\n    * item",
     .expected = "<p>body<sup class=\"footnote-ref\"><a href=\"#fn-m\" "
                 "id=\"fnref-m\" data-footnote-ref>1</a></sup></p>\n"
                 "<section class=\"footnotes\" data-footnotes>\n"
                 "<ol>\n"
                 "<li id=\"fn-m\">\n"
                 "<p>first</p>\n"
                 "<blockquote>\n"
                 "<p>quoted</p>\n"
                 "</blockquote>\n"
                 "<ul>\n"
                 "<li>item</li>\n"
                 "</ul>\n"
                 "<a href=\"#fnref-m\" class=\"footnote-backref\" "
                 "data-footnote-backref data-footnote-backref-idx=\"1\" "
                 "aria-label=\"Back to reference 1\">\xe2\x86\xa9</a>\n"
                 "</li>\n"
                 "</ol>\n"
                 "</section>\n"},
    {.name = "footnote_numbering_follows_references",
     .source = "x[^z] y[^y] z[^x]\n\n[^x]: X\n[^y]: Y\n[^z]: Z",
     .expected =
         "<p>x<sup class=\"footnote-ref\"><a href=\"#fn-z\" id=\"fnref-z\" "
         "data-footnote-ref>1</a></sup> y<sup class=\"footnote-ref\"><a "
         "href=\"#fn-y\" id=\"fnref-y\" data-footnote-ref>2</a></sup> z<sup "
         "class=\"footnote-ref\"><a href=\"#fn-x\" id=\"fnref-x\" "
         "data-footnote-ref>3</a></sup></p>\n"
         "<section class=\"footnotes\" data-footnotes>\n"
         "<ol>\n"
         "<li id=\"fn-z\">\n"
         "<p>Z <a href=\"#fnref-z\" class=\"footnote-backref\" "
         "data-footnote-backref data-footnote-backref-idx=\"1\" "
         "aria-label=\"Back to reference 1\">\xe2\x86\xa9</a></p>\n"
         "</li>\n"
         "<li id=\"fn-y\">\n"
         "<p>Y <a href=\"#fnref-y\" class=\"footnote-backref\" "
         "data-footnote-backref data-footnote-backref-idx=\"2\" "
         "aria-label=\"Back to reference 2\">\xe2\x86\xa9</a></p>\n"
         "</li>\n"
         "<li id=\"fn-x\">\n"
         "<p>X <a href=\"#fnref-x\" class=\"footnote-backref\" "
         "data-footnote-backref data-footnote-backref-idx=\"3\" "
         "aria-label=\"Back to reference 3\">\xe2\x86\xa9</a></p>\n"
         "</li>\n"
         "</ol>\n"
         "</section>\n"},
    {.name = "footnote_label_with_special_characters",
     .source = "body[^a&b<c>]\n\n[^a&b<c>]: text",
     .expected =
         "<p>body<sup class=\"footnote-ref\"><a href=\"#fn-a&amp;b%3Cc%3E\" "
         "id=\"fnref-a&amp;b%3Cc%3E\" data-footnote-ref>1</a></sup></p>\n"
         "<section class=\"footnotes\" data-footnotes>\n"
         "<ol>\n"
         "<li id=\"fn-a&amp;b%3Cc%3E\">\n"
         "<p>text <a href=\"#fnref-a&amp;b%3Cc%3E\" class=\"footnote-backref\" "
         "data-footnote-backref data-footnote-backref-idx=\"1\" "
         "aria-label=\"Back "
         "to reference 1\">\xe2\x86\xa9</a></p>\n"
         "</li>\n"
         "</ol>\n"
         "</section>\n"},
    {.name = "footnote_reference_in_table_cell",
     .source = "| h |\n| - |\n| c[^t] |\n\n[^t]: table note",
     .expected =
         "<table>\n"
         "<thead>\n"
         "<tr>\n"
         "<th>h</th>\n"
         "</tr>\n"
         "</thead>\n"
         "<tbody>\n"
         "<tr>\n"
         "<td>c<sup class=\"footnote-ref\"><a href=\"#fn-t\" id=\"fnref-t\" "
         "data-footnote-ref>1</a></sup></td>\n"
         "</tr>\n"
         "</tbody>\n"
         "</table>\n"
         "<section class=\"footnotes\" data-footnotes>\n"
         "<ol>\n"
         "<li id=\"fn-t\">\n"
         "<p>table note <a href=\"#fnref-t\" class=\"footnote-backref\" "
         "data-footnote-backref data-footnote-backref-idx=\"1\" "
         "aria-label=\"Back to reference 1\">\xe2\x86\xa9</a></p>\n"
         "</li>\n"
         "</ol>\n"
         "</section>\n"},
    {.name = "footnote_reference_inside_definition",
     .source = "body[^a]\n\n[^a]: refers[^b]\n\n[^b]: nested",
     .expected = "<p>body<sup class=\"footnote-ref\"><a href=\"#fn-a\" "
                 "id=\"fnref-a\" data-footnote-ref>1</a></sup></p>\n"
                 "<section class=\"footnotes\" data-footnotes>\n"
                 "<ol>\n"
                 "<li id=\"fn-a\">\n"
                 "<p>refers<sup class=\"footnote-ref\"><a href=\"#fn-b\" "
                 "id=\"fnref-b\" data-footnote-ref>2</a></sup> <a "
                 "href=\"#fnref-a\" class=\"footnote-backref\" "
                 "data-footnote-backref data-footnote-backref-idx=\"1\" "
                 "aria-label=\"Back to reference 1\">\xe2\x86\xa9</a></p>\n"
                 "</li>\n"
                 "<li id=\"fn-b\">\n"
                 "<p>nested <a href=\"#fnref-b\" class=\"footnote-backref\" "
                 "data-footnote-backref data-footnote-backref-idx=\"2\" "
                 "aria-label=\"Back to reference 2\">\xe2\x86\xa9</a></p>\n"
                 "</li>\n"
                 "</ol>\n"
                 "</section>\n"},
    {.name = "footnote_definition_inside_blockquote",
     .source = "body[^q]\n\n> [^q]: inside quote",
     .expected =
         "<p>body<sup class=\"footnote-ref\"><a href=\"#fn-q\" "
         "id=\"fnref-q\" data-footnote-ref>1</a></sup></p>\n"
         "<blockquote>\n"
         "</blockquote>\n"
         "<section class=\"footnotes\" data-footnotes>\n"
         "<ol>\n"
         "<li id=\"fn-q\">\n"
         "<p>inside quote <a href=\"#fnref-q\" class=\"footnote-backref\" "
         "data-footnote-backref data-footnote-backref-idx=\"1\" "
         "aria-label=\"Back to reference 1\">\xe2\x86\xa9</a></p>\n"
         "</li>\n"
         "</ol>\n"
         "</section>\n"},
    {.name = "footnote_label_with_space_is_not_footnote",
     .source = "body[^two words]\n\n[^two words]: text",
     .expected = "<p>body<a href=\"text\">^two words</a></p>\n"},
    {.name = "footnote_definition_nested_inside_another_definition",
     .source = "[^a]\n\n[^a]: outer\n    [^b]: inner\n\n[^b]",
     .expected =
         "<p><sup class=\"footnote-ref\"><a href=\"#fn-a\" id=\"fnref-a\" "
         "data-footnote-ref>1</a></sup></p>\n"
         "<p><sup class=\"footnote-ref\"><a href=\"#fn-b\" id=\"fnref-b\" "
         "data-footnote-ref>2</a></sup></p>\n"
         "<section class=\"footnotes\" data-footnotes>\n<ol>\n"
         "<li id=\"fn-a\">\n"
         "<p>outer <a href=\"#fnref-a\" class=\"footnote-backref\" "
         "data-footnote-backref data-footnote-backref-idx=\"1\" "
         "aria-label=\"Back to reference 1\">\xe2\x86\xa9</a></p>\n"
         "</li>\n"
         "<li id=\"fn-b\">\n"
         "<p>inner <a href=\"#fnref-b\" class=\"footnote-backref\" "
         "data-footnote-backref data-footnote-backref-idx=\"2\" "
         "aria-label=\"Back to reference 2\">\xe2\x86\xa9</a></p>\n"
         "</li>\n</ol>\n</section>\n"},
    {.name = "footnote_nested_definition_referenced_without_its_parent",
     .source = "[^b]\n\n[^a]: outer\n    [^b]: inner",
     .expected =
         "<p><sup class=\"footnote-ref\"><a href=\"#fn-b\" id=\"fnref-b\" "
         "data-footnote-ref>1</a></sup></p>\n"
         "<section class=\"footnotes\" data-footnotes>\n<ol>\n"
         "<li id=\"fn-b\">\n"
         "<p>inner <a href=\"#fnref-b\" class=\"footnote-backref\" "
         "data-footnote-backref data-footnote-backref-idx=\"1\" "
         "aria-label=\"Back to reference 1\">\xe2\x86\xa9</a></p>\n"
         "</li>\n</ol>\n</section>\n"},
    {.name = "footnote_nested_definition_with_the_same_label_takes_precedence",
     .source = "[^x]\n\n[^x]: one\n    [^x]: two",
     .expected =
         "<p><sup class=\"footnote-ref\"><a href=\"#fn-x\" id=\"fnref-x\" "
         "data-footnote-ref>1</a></sup></p>\n"
         "<section class=\"footnotes\" data-footnotes>\n<ol>\n"
         "<li id=\"fn-x\">\n"
         "<p>two <a href=\"#fnref-x\" class=\"footnote-backref\" "
         "data-footnote-backref data-footnote-backref-idx=\"1\" "
         "aria-label=\"Back to reference 1\">\xe2\x86\xa9</a></p>\n"
         "</li>\n</ol>\n</section>\n"},
    {.name = "footnote_label_with_number_sign",
     .source = "body[^a#b]\n\n[^a#b]: text",
     .expected = "<p>body<sup class=\"footnote-ref\"><a href=\"#fn-a%23b\" "
                 "id=\"fnref-a%23b\" data-footnote-ref>1</a></sup></p>\n"
                 "<section class=\"footnotes\" data-footnotes>\n"
                 "<ol>\n"
                 "<li id=\"fn-a%23b\">\n"
                 "<p>text <a href=\"#fnref-a%23b\" class=\"footnote-backref\" "
                 "data-footnote-backref data-footnote-backref-idx=\"1\" "
                 "aria-label=\"Back to reference 1\">\xe2\x86\xa9</a></p>\n"
                 "</li>\n"
                 "</ol>\n"
                 "</section>\n"},
    // GFM section 2.1 counts line tabulation and form feed as whitespace, so a
    // label made only of those normalises away. Such a definition can never be
    // referenced, and leaving it in the tree opens a footnotes section that
    // nothing closes until the end of the document.
    {.name = "footnote_definition_with_a_label_that_normalises_away_is_dropped",
     .source = "[^\v]: note\n\ntext\n",
     .expected = "<p>text</p>\n"},
    {.name = "footnote_definition_with_a_form_feed_label_is_dropped",
     .source = "[^\f]: note\n\ntext\n",
     .expected = "<p>text</p>\n"},
    // Forming a footnote reference out of an unmatched bracket drops everything
    // between its brackets, so a reference nested in another one is created
    // first and then leaves the document. It never resolves, and the outer
    // label keeps the text the inner brackets were written as
    {.name = "footnote_reference_nested_in_another_reference",
     .source = "Text[^a[^b]c]\n\n[^a[^b]c]: Note",
     .expected = "<p>Text[^a[^b]c]</p>\n<p>[^a[^b]c]: Note</p>\n"},
    // A footnote reference needs a label, so empty brackets are not one
    {.name = "footnote_reference_without_a_label",
     .source = "Text[^] rest",
     .expected = "<p>Text[^] rest</p>\n"},
    // A label of nothing between the caret and the closing bracket is no
    // footnote definition, which leaves the line to GFM section 6.6 as a link
    // reference definition whose label is the caret
    {.name =
         "footnote_definition_without_a_label_is_a_link_reference_definition",
     .source = "Text[^]\n\n[^]: Note",
     .expected = "<p>Text<a href=\"Note\">^</a></p>\n"},
    // A label that carries whitespace never reaches its closing bracket, so the
    // line is no footnote definition either
    {.name = "footnote_definition_with_whitespace_in_the_label",
     .source = "Text[^a b]\n\n[^a b]: Note",
     .expected = "<p>Text<a href=\"Note\">^a b</a></p>\n"},
    // A definition admits whitespace after its colon, which includes a
    // tabulation
    {.name = "footnote_definition_with_a_tabulation_after_the_colon",
     .source = "Text[^1]\n\n[^1]:\tNote",
     .expected =
         "<p>Text<sup class=\"footnote-ref\"><a href=\"#fn-1\" id=\"fnref-1\""
         " data-footnote-ref>1</a></sup></p>\n"
         "<section class=\"footnotes\" data-footnotes>\n<ol>\n"
         "<li id=\"fn-1\">\n<p>Note "
         "<a href=\"#fnref-1\" class=\"footnote-backref\""
         " data-footnote-backref data-footnote-backref-idx=\"1\""
         " aria-label=\"Back to reference 1\">\xe2\x86\xa9</a></p>\n"
         "</li>\n</ol>\n</section>\n"},
    // A footnote label ends at the line it sits on, so a definition whose
    // bracket is never closed defines nothing and the reference it would have
    // answered stands as text
    {.name = "footnote_definition_label_left_unclosed_at_the_line_end",
     .source = "[^foo\nbar\n\n[^foo]: note",
     .expected = "<p>[^foo\nbar</p>\n"},
    // A label ends at a tabulation too, so the bracket that follows one closes
    // nothing
    {.name = "footnote_definition_label_broken_by_a_tabulation",
     .source = "[^foo\tbar]: note\n\ntext",
     .expected = "<p>text</p>\n"},
    // A blank line of nothing at all continues a footnote definition, so the
    // fenced code block it holds takes both of them
    {.name = "footnote_definition_holding_blank_lines_in_a_code_block",
     .source = "[^a]: ```\n\n\n    ```\n\ntext[^a]\n",
     .expected = "<p>text<sup class=\"footnote-ref\"><a href=\"#fn-a\" "
                 "id=\"fnref-a\" data-footnote-ref>1</a></sup></p>\n"
                 "<section class=\"footnotes\" data-footnotes>\n"
                 "<ol>\n"
                 "<li id=\"fn-a\">\n"
                 "<pre><code>\n"
                 "\n"
                 "</code></pre>\n"
                 "<a href=\"#fnref-a\" class=\"footnote-backref\" "
                 "data-footnote-backref data-footnote-backref-idx=\"1\" "
                 "aria-label=\"Back to reference 1\">\xe2\x86\xa9</a>\n"
                 "</li>\n"
                 "</ol>\n"
                 "</section>\n"},
    // A blank line that carries spaces without the indentation of the
    // definition ends it, which leaves the lines after it outside
    {.name = "footnote_definition_whose_blank_line_carries_spaces",
     .source = "[^a]: ```\n\n   \n    ```\n\ntext[^a]\n",
     .expected = "<pre><code>```\n"
                 "</code></pre>\n"
                 "<p>text<sup class=\"footnote-ref\"><a href=\"#fn-a\" "
                 "id=\"fnref-a\" data-footnote-ref>1</a></sup></p>\n"
                 "<section class=\"footnotes\" data-footnotes>\n"
                 "<ol>\n"
                 "<li id=\"fn-a\">\n"
                 "<pre><code>\n"
                 "</code></pre>\n"
                 "<a href=\"#fnref-a\" class=\"footnote-backref\" "
                 "data-footnote-backref data-footnote-backref-idx=\"1\" "
                 "aria-label=\"Back to reference 1\">\xe2\x86\xa9</a>\n"
                 "</li>\n"
                 "</ol>\n"
                 "</section>\n"},
    {.name = "footnote_references_within_one_emphasis",
     .source = "*[^a][^b]*\n\n[^a]: A\n\n[^b]: B\n",
     .expected =
         "<p><em><sup class=\"footnote-ref\"><a href=\"#fn-a\" id=\"fnref-a\" "
         "data-footnote-ref>1</a></sup><sup class=\"footnote-ref\"><a "
         "href=\"#fn-b\" id=\"fnref-b\" "
         "data-footnote-ref>2</a></sup></em></p>\n"
         "<section class=\"footnotes\" data-footnotes>\n"
         "<ol>\n"
         "<li id=\"fn-a\">\n"
         "<p>A <a href=\"#fnref-a\" class=\"footnote-backref\" "
         "data-footnote-backref data-footnote-backref-idx=\"1\" "
         "aria-label=\"Back "
         "to reference 1\">\xe2\x86\xa9</a></p>\n"
         "</li>\n"
         "<li id=\"fn-b\">\n"
         "<p>B <a href=\"#fnref-b\" class=\"footnote-backref\" "
         "data-footnote-backref data-footnote-backref-idx=\"2\" "
         "aria-label=\"Back "
         "to reference 2\">\xe2\x86\xa9</a></p>\n"
         "</li>\n"
         "</ol>\n"
         "</section>\n"},
    // A label no definition names leaves the reference as the text it was
    // written as, which drops the references that the text between its brackets
    // held
    {.name = "footnote_references_within_an_emphasis_a_reference_dropped",
     .source = "[^x *[^y][^z]*]\n\n[^x]: X\n\n[^y]: Y\n\n[^z]: Z\n",
     .expected = "<p>[^x *[^y][^z]*]</p>\n"},
    // The label of a reference is the text between its brackets as the input
    // writes it, so a definition names the same characters back
    {.name = "footnote_reference_whose_label_holds_emphasis",
     .source = "[^*a*]\n\n[^*a*]: X\n",
     .expected = "<p><sup class=\"footnote-ref\"><a href=\"#fn-*a*\" "
                 "id=\"fnref-*a*\" data-footnote-ref>1</a></sup></p>\n"
                 "<section class=\"footnotes\" data-footnotes>\n"
                 "<ol>\n"
                 "<li id=\"fn-*a*\">\n"
                 "<p>X <a href=\"#fnref-*a*\" class=\"footnote-backref\" "
                 "data-footnote-backref data-footnote-backref-idx=\"1\" "
                 "aria-label=\"Back to reference 1\">\xe2\x86\xa9</a></p>\n"
                 "</li>\n"
                 "</ol>\n"
                 "</section>\n"},
    // The caret that opens a reference has to be written in the input, as the
    // label is read from there
    {.name = "footnote_reference_whose_caret_is_a_character_reference",
     .source = "[&#94;a]\n\n[^a]: X\n",
     .expected = "<p>[^a]</p>\n"},
    {.name = "footnote_reference_whose_caret_is_escaped",
     .source = "[\\^a]\n\n[^a]: X\n",
     .expected = "<p>[^a]</p>\n"},
    // A definition writes its label on a line of its own, so a label that runs
    // over a line ending names none of them
    {.name = "footnote_reference_whose_label_runs_over_a_line_ending",
     .source = "[^a\nb]\n\n[^a]: X\n",
     .expected = "<p>[^a\nb]</p>\n"}) {
  EXPECT_EQ(sourcemeta::core::markdown_to_html(test_case.source),
            test_case.expected);
}

// A label of more codepoints than GFM section 6.6 admits for a link label
// cannot name a definition, so the reference stays the text it was written as
// even when a definition of exactly that label is present
TEST(footnote_reference_label_over_the_length_limit) {
  const std::string label(1000, 'a');
  const auto result{sourcemeta::core::markdown_to_html(
      "Text[^" + label + "]\n\n[^" + label + "]: Note")};
  EXPECT_EQ(result, "<p>Text[^" + label + "]</p>\n");
}
