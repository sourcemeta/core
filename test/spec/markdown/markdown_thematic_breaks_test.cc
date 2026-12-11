#include <sourcemeta/core/markdown.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

struct ThematicBreak {
  std::string_view name;
  std::string_view source;
  std::string_view expected;
};

TEST_TABLE(ThematicBreak,
           {.name = "thematic_break_with_dashes",
            .source = "---",
            .expected = "<hr />\n"},
           {.name = "thematic_break_with_asterisks",
            .source = "***",
            .expected = "<hr />\n"},
           {.name = "thematic_break_with_underscores",
            .source = "___",
            .expected = "<hr />\n"},
           {.name = "thematic_break_with_spaces",
            .source = "- - -",
            .expected = "<hr />\n"},
           {.name = "consecutive_thematic_breaks",
            .source = "---\n\n---",
            .expected = "<hr />\n<hr />\n"},
           {.name = "thematic_break_with_trailing_whitespace",
            .source = "***\t  ",
            .expected = "<hr />\n"},
           {.name = "thematic_break_plus_signs_is_paragraph",
            .source = "++++",
            .expected = "<p>++++</p>\n"},
           {.name = "thematic_break_equals_signs_is_paragraph",
            .source = "= = = =",
            .expected = "<p>= = = =</p>\n"},
           {.name = "thematic_break_two_characters_is_paragraph",
            .source = "**\n\n__",
            .expected = "<p>**</p>\n"
                        "<p>__</p>\n"},
           {.name = "thematic_break_indented_one_to_three_spaces",
            .source = "   ___\n  ---\n ***",
            .expected = "<hr />\n"
                        "<hr />\n"
                        "<hr />\n"},
           {.name = "thematic_break_indented_four_spaces_is_code",
            .source = "    ---",
            .expected = "<pre><code>---\n"
                        "</code></pre>\n"},
           {.name = "thematic_break_indented_four_spaces_continues_paragraph",
            .source = "Paragraph text\n    ___",
            .expected = "<p>Paragraph text\n"
                        "___</p>\n"},
           {.name = "thematic_break_many_characters",
            .source = "-------------------------------------------------",
            .expected = "<hr />\n"},
           {.name = "thematic_break_spaces_between_characters",
            .source = "* * * *",
            .expected = "<hr />\n"},
           {.name = "thematic_break_with_other_characters_is_paragraph",
            .source = "- - - x\n\nx______\n\n***x***",
            .expected = "<ul>\n"
                        "<li>\n"
                        "<ul>\n"
                        "<li>\n"
                        "<ul>\n"
                        "<li>x</li>\n"
                        "</ul>\n"
                        "</li>\n"
                        "</ul>\n"
                        "</li>\n"
                        "</ul>\n"
                        "<p>x______</p>\n"
                        "<p><em><strong>x</strong></em></p>\n"},
           {.name = "thematic_break_mixed_characters_is_paragraph",
            .source = "-*-",
            .expected = "<p>-*-</p>\n"},
           {.name = "thematic_break_interrupts_paragraph",
            .source = "alpha\n___\nbeta",
            .expected = "<p>alpha</p>\n"
                        "<hr />\n"
                        "<p>beta</p>\n"},
           {.name = "thematic_break_takes_precedence_over_list_item",
            .source = "- one\n- - -\n- two",
            .expected = "<ul>\n"
                        "<li>one</li>\n"
                        "</ul>\n"
                        "<hr />\n"
                        "<ul>\n"
                        "<li>two</li>\n"
                        "</ul>\n"},
           {.name = "thematic_break_inside_list_item",
            .source = "* one\n* - - -",
            .expected = "<ul>\n"
                        "<li>one</li>\n"
                        "<li>\n"
                        "<hr />\n"
                        "</li>\n"
                        "</ul>\n"}) {
  EXPECT_EQ(sourcemeta::core::markdown_to_html(test_case.source),
            test_case.expected);
}
