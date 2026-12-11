#include <sourcemeta/core/markdown.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

struct TaskList {
  std::string_view name;
  std::string_view source;
  std::string_view expected;
};

TEST_TABLE(
    TaskList,
    {.name = "task_list_unchecked",
     .source = "- [ ] todo",
     .expected =
         "<ul>\n<li><input type=\"checkbox\" disabled=\"\" /> todo</li>\n"
         "</ul>\n"},
    {.name = "task_list_checked",
     .source = "- [x] done",
     .expected =
         "<ul>\n<li><input type=\"checkbox\" checked=\"\" disabled=\"\" />"
         " done</li>\n</ul>\n"},
    {.name = "task_list_mixed",
     .source = "- [x] done\n- [ ] todo\n- [x] also done",
     .expected =
         "<ul>\n"
         "<li><input type=\"checkbox\" checked=\"\" disabled=\"\" /> "
         "done</li>\n"
         "<li><input type=\"checkbox\" disabled=\"\" /> todo</li>\n"
         "<li><input type=\"checkbox\" checked=\"\" disabled=\"\" /> also "
         "done</li>\n"
         "</ul>\n"},
    {.name = "task_list_with_bold",
     .source = "- [ ] **important** task",
     .expected = "<ul>\n<li><input type=\"checkbox\" disabled=\"\" /> "
                 "<strong>important</strong> task</li>\n</ul>\n"},
    {.name = "task_list_with_link",
     .source = "- [x] see [docs](https://example.com)",
     .expected =
         "<ul>\n<li><input type=\"checkbox\" checked=\"\" disabled=\"\" /> "
         "see <a href=\"https://example.com\">docs</a></li>\n</ul>\n"},
    {.name = "task_list_with_code",
     .source = "- [ ] fix `bug`",
     .expected = "<ul>\n<li><input type=\"checkbox\" disabled=\"\" /> "
                 "fix <code>bug</code></li>\n</ul>\n"},
    {.name = "task_list_uppercase_marker",
     .source = "* [X] finished",
     .expected = "<ul>\n"
                 "<li><input type=\"checkbox\" checked=\"\" disabled=\"\" "
                 "/> finished</li>\n"
                 "</ul>\n"},
    {.name = "task_list_marker_needs_following_space",
     .source = "* [ ]pending",
     .expected = "<ul>\n"
                 "<li>[ ]pending</li>\n"
                 "</ul>\n"},
    {.name = "task_list_marker_with_other_character",
     .source = "* [-] partial\n* [x] complete",
     .expected = "<ul>\n"
                 "<li>[-] partial</li>\n"
                 "<li><input type=\"checkbox\" checked=\"\" disabled=\"\" "
                 "/> complete</li>\n"
                 "</ul>\n"},
    {.name = "task_list_nested",
     .source = "* [ ] parent\n  * [x] child\n    * [ ] grandchild",
     .expected =
         "<ul>\n"
         "<li><input type=\"checkbox\" disabled=\"\" /> parent\n"
         "<ul>\n"
         "<li><input type=\"checkbox\" checked=\"\" disabled=\"\" /> child\n"
         "<ul>\n"
         "<li><input type=\"checkbox\" disabled=\"\" /> grandchild</li>\n"
         "</ul>\n"
         "</li>\n"
         "</ul>\n"
         "</li>\n"
         "</ul>\n"},
    {.name = "task_list_in_ordered_list",
     .source = "1) [ ] first\n2) [X] second",
     .expected = "<ol>\n"
                 "<li><input type=\"checkbox\" disabled=\"\" /> first</li>\n"
                 "<li><input type=\"checkbox\" checked=\"\" disabled=\"\" /> "
                 "second</li>\n"
                 "</ol>\n"},
    {.name = "task_list_marker_not_at_item_start",
     .source = "* text [ ] later",
     .expected = "<ul>\n"
                 "<li>text [ ] later</li>\n"
                 "</ul>\n"},
    {.name = "task_list_marker_alone",
     .source = "* [x]",
     .expected = "<ul>\n"
                 "<li>[x]</li>\n"
                 "</ul>\n"},
    {.name = "task_list_in_loose_list",
     .source = "* [x] a\n\n* [ ] b",
     .expected = "<ul>\n"
                 "<li><input type=\"checkbox\" checked=\"\" disabled=\"\" /> \n"
                 "<p>a</p>\n"
                 "</li>\n"
                 "<li><input type=\"checkbox\" disabled=\"\" /> \n"
                 "<p>b</p>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "task_list_checked_state_comes_from_the_marker",
     .source = "- [ ] investigate [x]",
     .expected = "<ul>\n"
                 "<li><input type=\"checkbox\" disabled=\"\" /> "
                 "investigate [x]</li>\n"
                 "</ul>\n"},
    {.name = "task_list_tab_between_brackets_is_unchecked",
     .source = "- [\t] tab",
     .expected = "<ul>\n"
                 "<li><input type=\"checkbox\" disabled=\"\" /> tab</li>\n"
                 "</ul>\n"},
    {.name = "task_list_inside_blockquote",
     .source = "> - [x] quoted",
     .expected = "<blockquote>\n"
                 "<ul>\n"
                 "<li><input type=\"checkbox\" checked=\"\" disabled=\"\" "
                 "/> quoted</li>\n"
                 "</ul>\n"
                 "</blockquote>\n"},
    {.name = "task_list_marker_after_blank_item_start",
     .source = "-\n  [x] later",
     .expected = "<ul>\n"
                 "<li><input type=\"checkbox\" checked=\"\" disabled=\"\" "
                 "/> later</li>\n"
                 "</ul>\n"},
    {.name = "task_list_marker_in_second_paragraph",
     .source = "- a\n\n  [x] b",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>a</p>\n"
                 "<p>[x] b</p>\n"
                 "</li>\n"
                 "</ul>\n"},
    // GFM section 5.3 has the marker close immediately after the single
    // character between the brackets, so a longer run between them is no marker
    {.name = "task_list_marker_with_two_characters_between_the_brackets",
     .source = "- [xx] text",
     .expected = "<ul>\n<li>[xx] text</li>\n</ul>\n"}) {
  EXPECT_EQ(sourcemeta::core::markdown_to_html(test_case.source),
            test_case.expected);
}
