#include <sourcemeta/core/markdown.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

struct CodeSpan {
  std::string_view name;
  std::string_view source;
  std::string_view expected;
};

TEST_TABLE(
    CodeSpan,
    {.name = "inline_code",
     .source = "Use `printf()`",
     .expected = "<p>Use <code>printf()</code></p>\n"},
    {.name = "inline_code_with_backticks_inside",
     .source = "`` there is a ` here ``",
     .expected = "<p><code>there is a ` here</code></p>\n"},
    {.name = "inline_code_preserves_html",
     .source = "`<div class=\"foo\">`",
     .expected = "<p><code>&lt;div class=&quot;foo&quot;&gt;</code></p>\n"},
    {.name = "code_span_with_double_backticks",
     .source = "``a`b``",
     .expected = "<p><code>a`b</code></p>\n"},
    {.name = "code_span_strips_one_surrounding_space",
     .source = "`` `x` ``",
     .expected = "<p><code>`x`</code></p>\n"},
    {.name = "code_span_strips_only_one_space_per_side",
     .source = "``   x   ``",
     .expected = "<p><code>  x  </code></p>\n"},
    {.name = "code_span_space_on_one_side_is_kept",
     .source = "`x `",
     .expected = "<p><code>x </code></p>\n"},
    {.name = "code_span_non_breaking_space_is_kept",
     .source = "`\xC2\xA0"
               "x`",
     .expected = "<p><code>&nbsp;x</code></p>\n"},
    {.name = "code_span_of_only_spaces_is_kept",
     .source = "`   `",
     .expected = "<p><code>   </code></p>\n"},
    {.name = "code_span_line_endings_become_spaces",
     .source = "`one\ntwo\nthree`",
     .expected = "<p><code>one two three</code></p>\n"},
    {.name = "code_span_interior_spaces_are_kept",
     .source = "`a    b  \n  c`",
     .expected = "<p><code>a    b   c</code></p>\n"},
    {.name = "code_span_backslash_is_literal",
     .source = "`a\\`b",
     .expected = "<p><code>a\\</code>b</p>\n"},
    {.name = "code_span_backtick_run_lengths_must_match",
     .source = "``x```",
     .expected = "<p>``x```</p>\n"},
    {.name = "code_span_unmatched_opening_is_literal",
     .source = "``x",
     .expected = "<p>``x</p>\n"},
    {.name = "code_span_longer_closing_run_does_not_close",
     .source = "``x```y``",
     .expected = "<p><code>x```y</code></p>\n"},
    {.name = "code_span_takes_precedence_over_emphasis",
     .source = "_x`_`",
     .expected = "<p>_x<code>_</code></p>\n"},
    {.name = "code_span_takes_precedence_over_link",
     .source = "[text `code](/url`)",
     .expected = "<p>[text <code>code](/url</code>)</p>\n"},
    {.name = "code_span_takes_precedence_over_autolink",
     .source = "`<https://sourcemeta.com/`x>`",
     .expected = "<p><code>&lt;https://sourcemeta.com/</code>x&gt;`</p>\n"},
    {.name = "code_span_of_a_space_and_a_crlf_is_kept",
     .source = "` \r\n`",
     .expected = "<p><code>  </code></p>\n"},
    {.name = "code_span_after_rejected_and_matched_backtick_strings",
     .source = "```a ``b`c`` `d`",
     .expected = "<p>```a <code>b`c</code> <code>d</code></p>\n"},
    // GFM section 6.1 strips one space from each end of a code span only when
    // both ends carry one, so a space at one end alone stays
    {.name = "code_span_with_a_leading_space_only",
     .source = "` a`",
     .expected = "<p><code> a</code></p>\n"},
    {.name = "code_span_with_a_trailing_space_only",
     .source = "`a `",
     .expected = "<p><code>a </code></p>\n"},
    // A code span spanning a line break has that break become a space before
    // the ends are looked at, so one that begins with a space and ends with a
    // letter keeps both
    {.name = "code_span_across_a_line_break_with_a_leading_space_only",
     .source = "` a\nb`",
     .expected = "<p><code> a b</code></p>\n"}) {
  EXPECT_EQ(sourcemeta::core::markdown_to_html(test_case.source),
            test_case.expected);
}
