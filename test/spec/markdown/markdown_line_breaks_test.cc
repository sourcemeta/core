#include <sourcemeta/core/markdown.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

struct LineBreak {
  std::string_view name;
  std::string_view source;
  std::string_view expected;
};

TEST_TABLE(LineBreak,
           {.name = "soft_line_break",
            .source = "line one\nline two",
            .expected = "<p>line one\nline two</p>\n"},
           {.name = "hard_line_break_with_two_spaces",
            .source = "line one  \nline two",
            .expected = "<p>line one<br />\nline two</p>\n"},
           {.name = "hard_line_break_with_backslash",
            .source = "line one\\\nline two",
            .expected = "<p>line one<br />\nline two</p>\n"},
           {.name = "hard_break_with_many_spaces",
            .source = "one     \ntwo",
            .expected = "<p>one<br />\n"
                        "two</p>\n"},
           {.name = "hard_break_leading_spaces_on_next_line_ignored",
            .source = "one  \n        two",
            .expected = "<p>one<br />\n"
                        "two</p>\n"},
           {.name = "hard_break_inside_emphasis",
            .source = "_one  \ntwo_\n\n__one\\\ntwo__",
            .expected = "<p><em>one<br />\n"
                        "two</em></p>\n"
                        "<p><strong>one<br />\n"
                        "two</strong></p>\n"},
           {.name = "hard_break_not_inside_code_span",
            .source = "`one  \ntwo`",
            .expected = "<p><code>one   two</code></p>\n"},
           {.name = "hard_break_not_at_end_of_block",
            .source = "text\\\n\ntext   \n\n## title\\",
            .expected = "<p>text\\</p>\n"
                        "<p>text</p>\n"
                        "<h2>title\\</h2>\n"},
           {.name = "soft_break_surrounding_spaces_stripped",
            .source = "one \n  two",
            .expected = "<p>one\n"
                        "two</p>\n"}) {
  EXPECT_EQ(sourcemeta::core::markdown_to_html(test_case.source),
            test_case.expected);
}
