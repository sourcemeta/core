#include <sourcemeta/core/markdown.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

struct Paragraph {
  std::string_view name;
  std::string_view source;
  std::string_view expected;
};

TEST_TABLE(Paragraph,
           {.name = "simple_paragraph",
            .source = "Hello world",
            .expected = "<p>Hello world</p>\n"},
           {.name = "multiple_paragraphs",
            .source = "First paragraph\n\nSecond paragraph",
            .expected = "<p>First paragraph</p>\n<p>Second paragraph</p>\n"},
           {.name = "three_paragraphs",
            .source = "One\n\nTwo\n\nThree",
            .expected = "<p>One</p>\n<p>Two</p>\n<p>Three</p>\n"},
           {.name = "empty_input", .source = "", .expected = ""},
           {.name = "whitespace_only", .source = "   \n\n   ", .expected = ""},
           {.name = "paragraph_with_inline_code_and_link",
            .source = "Use `foo()` from [the docs](https://docs.com).",
            .expected = "<p>Use <code>foo()</code> from "
                        "<a href=\"https://docs.com\">the docs</a>.</p>\n"},
           {.name = "paragraph_leading_spaces_stripped",
            .source = " one\n  two",
            .expected = "<p>one\n"
                        "two</p>\n"},
           {.name = "paragraph_continuation_leading_spaces_stripped",
            .source = "one\n          two\n                     three",
            .expected = "<p>one\n"
                        "two\n"
                        "three</p>\n"},
           {.name = "paragraph_first_line_indented_three_spaces",
            .source = "  first\nsecond",
            .expected = "<p>first\n"
                        "second</p>\n"},
           {.name = "paragraph_first_line_indented_five_spaces_is_code",
            .source = "     first\nsecond",
            .expected = "<pre><code> first\n"
                        "</code></pre>\n"
                        "<p>second</p>\n"},
           {.name = "paragraph_final_trailing_spaces_stripped",
            .source = "one   \ntwo   ",
            .expected = "<p>one<br />\n"
                        "two</p>\n"},
           {.name = "blank_lines_at_start_and_end_ignored",
            .source = "\n  \none\n\n \n## two\n\n\n",
            .expected = "<p>one</p>\n"
                        "<h2>two</h2>\n"}) {
  EXPECT_EQ(sourcemeta::core::markdown_to_html(test_case.source),
            test_case.expected);
}
