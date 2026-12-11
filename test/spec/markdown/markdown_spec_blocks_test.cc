#include <sourcemeta/core/markdown.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

struct SpecBlock {
  std::string_view name;
  std::string_view source;
  std::string_view expected;
};

TEST_TABLE(
    SpecBlock,
    {.name = "example_1",
     .source = "\tfoo\tbaz\t\tbim\n",
     .expected = "<pre><code>foo\tbaz\t\tbim\n"
                 "</code></pre>\n"},
    {.name = "example_2",
     .source = "  \tfoo\tbaz\t\tbim\n",
     .expected = "<pre><code>foo\tbaz\t\tbim\n"
                 "</code></pre>\n"},
    {.name = "example_3",
     .source = "    a\ta\n"
               "    \xE1\xBD\x90\ta\n",
     .expected = "<pre><code>a\ta\n"
                 "\xE1\xBD\x90\ta\n"
                 "</code></pre>\n"},
    {.name = "example_4",
     .source = "  - foo\n"
               "\n"
               "\tbar\n",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>foo</p>\n"
                 "<p>bar</p>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "example_5",
     .source = "- foo\n"
               "\n"
               "\t\tbar\n",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>foo</p>\n"
                 "<pre><code>  bar\n"
                 "</code></pre>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "example_6",
     .source = ">\t\tfoo\n",
     .expected = "<blockquote>\n"
                 "<pre><code>  foo\n"
                 "</code></pre>\n"
                 "</blockquote>\n"},
    {.name = "example_7",
     .source = "-\t\tfoo\n",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<pre><code>  foo\n"
                 "</code></pre>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "example_8",
     .source = "    foo\n"
               "\tbar\n",
     .expected = "<pre><code>foo\n"
                 "bar\n"
                 "</code></pre>\n"},
    {.name = "example_9",
     .source = " - foo\n"
               "   - bar\n"
               "\t - baz\n",
     .expected = "<ul>\n"
                 "<li>foo\n"
                 "<ul>\n"
                 "<li>bar\n"
                 "<ul>\n"
                 "<li>baz</li>\n"
                 "</ul>\n"
                 "</li>\n"
                 "</ul>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "example_10", .source = "#\tFoo\n", .expected = "<h1>Foo</h1>\n"},
    {.name = "example_11", .source = "*\t*\t*\t\n", .expected = "<hr />\n"},
    {.name = "example_12",
     .source = "- `one\n"
               "- two`\n",
     .expected = "<ul>\n"
                 "<li>`one</li>\n"
                 "<li>two`</li>\n"
                 "</ul>\n"},
    {.name = "example_13",
     .source = "***\n"
               "---\n"
               "___\n",
     .expected = "<hr />\n"
                 "<hr />\n"
                 "<hr />\n"},
    {.name = "example_14", .source = "+++\n", .expected = "<p>+++</p>\n"},
    {.name = "example_15", .source = "===\n", .expected = "<p>===</p>\n"},
    {.name = "example_16",
     .source = "--\n"
               "**\n"
               "__\n",
     .expected = "<p>--\n"
                 "**\n"
                 "__</p>\n"},
    {.name = "example_17",
     .source = " ***\n"
               "  ***\n"
               "   ***\n",
     .expected = "<hr />\n"
                 "<hr />\n"
                 "<hr />\n"},
    {.name = "example_18",
     .source = "    ***\n",
     .expected = "<pre><code>***\n"
                 "</code></pre>\n"},
    {.name = "example_19",
     .source = "Foo\n"
               "    ***\n",
     .expected = "<p>Foo\n"
                 "***</p>\n"},
    {.name = "example_20",
     .source = "_____________________________________\n",
     .expected = "<hr />\n"},
    {.name = "example_21", .source = " - - -\n", .expected = "<hr />\n"},
    {.name = "example_22",
     .source = " **  * ** * ** * **\n",
     .expected = "<hr />\n"},
    {.name = "example_23",
     .source = "-     -      -      -\n",
     .expected = "<hr />\n"},
    {.name = "example_24", .source = "- - - -    \n", .expected = "<hr />\n"},
    {.name = "example_25",
     .source = "_ _ _ _ a\n"
               "\n"
               "a------\n"
               "\n"
               "---a---\n",
     .expected = "<p>_ _ _ _ a</p>\n"
                 "<p>a------</p>\n"
                 "<p>---a---</p>\n"},
    {.name = "example_26",
     .source = " *-*\n",
     .expected = "<p><em>-</em></p>\n"},
    {.name = "example_27",
     .source = "- foo\n"
               "***\n"
               "- bar\n",
     .expected = "<ul>\n"
                 "<li>foo</li>\n"
                 "</ul>\n"
                 "<hr />\n"
                 "<ul>\n"
                 "<li>bar</li>\n"
                 "</ul>\n"},
    {.name = "example_28",
     .source = "Foo\n"
               "***\n"
               "bar\n",
     .expected = "<p>Foo</p>\n"
                 "<hr />\n"
                 "<p>bar</p>\n"},
    {.name = "example_29",
     .source = "Foo\n"
               "---\n"
               "bar\n",
     .expected = "<h2>Foo</h2>\n"
                 "<p>bar</p>\n"},
    {.name = "example_30",
     .source = "* Foo\n"
               "* * *\n"
               "* Bar\n",
     .expected = "<ul>\n"
                 "<li>Foo</li>\n"
                 "</ul>\n"
                 "<hr />\n"
                 "<ul>\n"
                 "<li>Bar</li>\n"
                 "</ul>\n"},
    {.name = "example_31",
     .source = "- Foo\n"
               "- * * *\n",
     .expected = "<ul>\n"
                 "<li>Foo</li>\n"
                 "<li>\n"
                 "<hr />\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "example_32",
     .source = "# foo\n"
               "## foo\n"
               "### foo\n"
               "#### foo\n"
               "##### foo\n"
               "###### foo\n",
     .expected = "<h1>foo</h1>\n"
                 "<h2>foo</h2>\n"
                 "<h3>foo</h3>\n"
                 "<h4>foo</h4>\n"
                 "<h5>foo</h5>\n"
                 "<h6>foo</h6>\n"},
    {.name = "example_33",
     .source = "####### foo\n",
     .expected = "<p>####### foo</p>\n"},
    {.name = "example_34",
     .source = "#5 bolt\n"
               "\n"
               "#hashtag\n",
     .expected = "<p>#5 bolt</p>\n"
                 "<p>#hashtag</p>\n"},
    {.name = "example_35",
     .source = "\\## foo\n",
     .expected = "<p>## foo</p>\n"},
    {.name = "example_36",
     .source = "# foo *bar* \\*baz\\*\n",
     .expected = "<h1>foo <em>bar</em> *baz*</h1>\n"},
    {.name = "example_37",
     .source = "#                  foo                     \n",
     .expected = "<h1>foo</h1>\n"},
    {.name = "example_38",
     .source = " ### foo\n"
               "  ## foo\n"
               "   # foo\n",
     .expected = "<h3>foo</h3>\n"
                 "<h2>foo</h2>\n"
                 "<h1>foo</h1>\n"},
    {.name = "example_39",
     .source = "    # foo\n",
     .expected = "<pre><code># foo\n"
                 "</code></pre>\n"},
    {.name = "example_40",
     .source = "foo\n"
               "    # bar\n",
     .expected = "<p>foo\n"
                 "# bar</p>\n"},
    {.name = "example_41",
     .source = "## foo ##\n"
               "  ###   bar    ###\n",
     .expected = "<h2>foo</h2>\n"
                 "<h3>bar</h3>\n"},
    {.name = "example_42",
     .source = "# foo ##################################\n"
               "##### foo ##\n",
     .expected = "<h1>foo</h1>\n"
                 "<h5>foo</h5>\n"},
    {.name = "example_43",
     .source = "### foo ###     \n",
     .expected = "<h3>foo</h3>\n"},
    {.name = "example_44",
     .source = "### foo ### b\n",
     .expected = "<h3>foo ### b</h3>\n"},
    {.name = "example_45", .source = "# foo#\n", .expected = "<h1>foo#</h1>\n"},
    {.name = "example_46",
     .source = "### foo \\###\n"
               "## foo #\\##\n"
               "# foo \\#\n",
     .expected = "<h3>foo ###</h3>\n"
                 "<h2>foo ###</h2>\n"
                 "<h1>foo #</h1>\n"},
    {.name = "example_47",
     .source = "****\n"
               "## foo\n"
               "****\n",
     .expected = "<hr />\n"
                 "<h2>foo</h2>\n"
                 "<hr />\n"},
    {.name = "example_48",
     .source = "Foo bar\n"
               "# baz\n"
               "Bar foo\n",
     .expected = "<p>Foo bar</p>\n"
                 "<h1>baz</h1>\n"
                 "<p>Bar foo</p>\n"},
    {.name = "example_49",
     .source = "## \n"
               "#\n"
               "### ###\n",
     .expected = "<h2></h2>\n"
                 "<h1></h1>\n"
                 "<h3></h3>\n"},
    {.name = "example_50",
     .source = "Foo *bar*\n"
               "=========\n"
               "\n"
               "Foo *bar*\n"
               "---------\n",
     .expected = "<h1>Foo <em>bar</em></h1>\n"
                 "<h2>Foo <em>bar</em></h2>\n"},
    {.name = "example_51",
     .source = "Foo *bar\n"
               "baz*\n"
               "====\n",
     .expected = "<h1>Foo <em>bar\n"
                 "baz</em></h1>\n"},
    {.name = "example_52",
     .source = "  Foo *bar\n"
               "baz*\t\n"
               "====\n",
     .expected = "<h1>Foo <em>bar\n"
                 "baz</em></h1>\n"},
    {.name = "example_53",
     .source = "Foo\n"
               "-------------------------\n"
               "\n"
               "Foo\n"
               "=\n",
     .expected = "<h2>Foo</h2>\n"
                 "<h1>Foo</h1>\n"},
    {.name = "example_54",
     .source = "   Foo\n"
               "---\n"
               "\n"
               "  Foo\n"
               "-----\n"
               "\n"
               "  Foo\n"
               "  ===\n",
     .expected = "<h2>Foo</h2>\n"
                 "<h2>Foo</h2>\n"
                 "<h1>Foo</h1>\n"},
    {.name = "example_55",
     .source = "    Foo\n"
               "    ---\n"
               "\n"
               "    Foo\n"
               "---\n",
     .expected = "<pre><code>Foo\n"
                 "---\n"
                 "\n"
                 "Foo\n"
                 "</code></pre>\n"
                 "<hr />\n"},
    {.name = "example_56",
     .source = "Foo\n"
               "   ----      \n",
     .expected = "<h2>Foo</h2>\n"},
    {.name = "example_57",
     .source = "Foo\n"
               "    ---\n",
     .expected = "<p>Foo\n"
                 "---</p>\n"},
    {.name = "example_58",
     .source = "Foo\n"
               "= =\n"
               "\n"
               "Foo\n"
               "--- -\n",
     .expected = "<p>Foo\n"
                 "= =</p>\n"
                 "<p>Foo</p>\n"
                 "<hr />\n"},
    {.name = "example_59",
     .source = "Foo  \n"
               "-----\n",
     .expected = "<h2>Foo</h2>\n"},
    {.name = "example_60",
     .source = "Foo\\\n"
               "----\n",
     .expected = "<h2>Foo\\</h2>\n"},
    {.name = "example_61",
     .source = "`Foo\n"
               "----\n"
               "`\n"
               "\n"
               "<a title=\"a lot\n"
               "---\n"
               "of dashes\"/>\n",
     .expected = "<h2>`Foo</h2>\n"
                 "<p>`</p>\n"
                 "<h2>&lt;a title=&quot;a lot</h2>\n"
                 "<p>of dashes&quot;/&gt;</p>\n"},
    {.name = "example_62",
     .source = "> Foo\n"
               "---\n",
     .expected = "<blockquote>\n"
                 "<p>Foo</p>\n"
                 "</blockquote>\n"
                 "<hr />\n"},
    {.name = "example_63",
     .source = "> foo\n"
               "bar\n"
               "===\n",
     .expected = "<blockquote>\n"
                 "<p>foo\n"
                 "bar\n"
                 "===</p>\n"
                 "</blockquote>\n"},
    {.name = "example_64",
     .source = "- Foo\n"
               "---\n",
     .expected = "<ul>\n"
                 "<li>Foo</li>\n"
                 "</ul>\n"
                 "<hr />\n"},
    {.name = "example_65",
     .source = "Foo\n"
               "Bar\n"
               "---\n",
     .expected = "<h2>Foo\n"
                 "Bar</h2>\n"},
    {.name = "example_66",
     .source = "---\n"
               "Foo\n"
               "---\n"
               "Bar\n"
               "---\n"
               "Baz\n",
     .expected = "<hr />\n"
                 "<h2>Foo</h2>\n"
                 "<h2>Bar</h2>\n"
                 "<p>Baz</p>\n"},
    {.name = "example_67",
     .source = "\n"
               "====\n",
     .expected = "<p>====</p>\n"},
    {.name = "example_68",
     .source = "---\n"
               "---\n",
     .expected = "<hr />\n"
                 "<hr />\n"},
    {.name = "example_69",
     .source = "- foo\n"
               "-----\n",
     .expected = "<ul>\n"
                 "<li>foo</li>\n"
                 "</ul>\n"
                 "<hr />\n"},
    {.name = "example_70",
     .source = "    foo\n"
               "---\n",
     .expected = "<pre><code>foo\n"
                 "</code></pre>\n"
                 "<hr />\n"},
    {.name = "example_71",
     .source = "> foo\n"
               "-----\n",
     .expected = "<blockquote>\n"
                 "<p>foo</p>\n"
                 "</blockquote>\n"
                 "<hr />\n"},
    {.name = "example_72",
     .source = "\\> foo\n"
               "------\n",
     .expected = "<h2>&gt; foo</h2>\n"},
    {.name = "example_73",
     .source = "Foo\n"
               "\n"
               "bar\n"
               "---\n"
               "baz\n",
     .expected = "<p>Foo</p>\n"
                 "<h2>bar</h2>\n"
                 "<p>baz</p>\n"},
    {.name = "example_74",
     .source = "Foo\n"
               "bar\n"
               "\n"
               "---\n"
               "\n"
               "baz\n",
     .expected = "<p>Foo\n"
                 "bar</p>\n"
                 "<hr />\n"
                 "<p>baz</p>\n"},
    {.name = "example_75",
     .source = "Foo\n"
               "bar\n"
               "* * *\n"
               "baz\n",
     .expected = "<p>Foo\n"
                 "bar</p>\n"
                 "<hr />\n"
                 "<p>baz</p>\n"},
    {.name = "example_76",
     .source = "Foo\n"
               "bar\n"
               "\\---\n"
               "baz\n",
     .expected = "<p>Foo\n"
                 "bar\n"
                 "---\n"
                 "baz</p>\n"},
    {.name = "example_77",
     .source = "    a simple\n"
               "      indented code block\n",
     .expected = "<pre><code>a simple\n"
                 "  indented code block\n"
                 "</code></pre>\n"},
    {.name = "example_78",
     .source = "  - foo\n"
               "\n"
               "    bar\n",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>foo</p>\n"
                 "<p>bar</p>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "example_79",
     .source = "1.  foo\n"
               "\n"
               "    - bar\n",
     .expected = "<ol>\n"
                 "<li>\n"
                 "<p>foo</p>\n"
                 "<ul>\n"
                 "<li>bar</li>\n"
                 "</ul>\n"
                 "</li>\n"
                 "</ol>\n"},
    {.name = "example_80",
     .source = "    <a/>\n"
               "    *hi*\n"
               "\n"
               "    - one\n",
     .expected = "<pre><code>&lt;a/&gt;\n"
                 "*hi*\n"
                 "\n"
                 "- one\n"
                 "</code></pre>\n"},
    {.name = "example_81",
     .source = "    chunk1\n"
               "\n"
               "    chunk2\n"
               "  \n"
               " \n"
               " \n"
               "    chunk3\n",
     .expected = "<pre><code>chunk1\n"
                 "\n"
                 "chunk2\n"
                 "\n"
                 "\n"
                 "\n"
                 "chunk3\n"
                 "</code></pre>\n"},
    {.name = "example_82",
     .source = "    chunk1\n"
               "      \n"
               "      chunk2\n",
     .expected = "<pre><code>chunk1\n"
                 "  \n"
                 "  chunk2\n"
                 "</code></pre>\n"},
    {.name = "example_83",
     .source = "Foo\n"
               "    bar\n",
     .expected = "<p>Foo\n"
                 "bar</p>\n"},
    {.name = "example_84",
     .source = "    foo\n"
               "bar\n",
     .expected = "<pre><code>foo\n"
                 "</code></pre>\n"
                 "<p>bar</p>\n"},
    {.name = "example_85",
     .source = "# Heading\n"
               "    foo\n"
               "Heading\n"
               "------\n"
               "    foo\n"
               "----\n",
     .expected = "<h1>Heading</h1>\n"
                 "<pre><code>foo\n"
                 "</code></pre>\n"
                 "<h2>Heading</h2>\n"
                 "<pre><code>foo\n"
                 "</code></pre>\n"
                 "<hr />\n"},
    {.name = "example_86",
     .source = "        foo\n"
               "    bar\n",
     .expected = "<pre><code>    foo\n"
                 "bar\n"
                 "</code></pre>\n"},
    {.name = "example_87",
     .source = "\n"
               "    \n"
               "    foo\n"
               "    \n",
     .expected = "<pre><code>foo\n"
                 "</code></pre>\n"},
    {.name = "example_88",
     .source = "    foo  \n",
     .expected = "<pre><code>foo  \n"
                 "</code></pre>\n"},
    {.name = "example_89",
     .source = "```\n"
               "<\n"
               " >\n"
               "```\n",
     .expected = "<pre><code>&lt;\n"
                 " &gt;\n"
                 "</code></pre>\n"},
    {.name = "example_90",
     .source = "~~~\n"
               "<\n"
               " >\n"
               "~~~\n",
     .expected = "<pre><code>&lt;\n"
                 " &gt;\n"
                 "</code></pre>\n"},
    {.name = "example_91",
     .source = "``\n"
               "foo\n"
               "``\n",
     .expected = "<p><code>foo</code></p>\n"},
    {.name = "example_92",
     .source = "```\n"
               "aaa\n"
               "~~~\n"
               "```\n",
     .expected = "<pre><code>aaa\n"
                 "~~~\n"
                 "</code></pre>\n"},
    {.name = "example_93",
     .source = "~~~\n"
               "aaa\n"
               "```\n"
               "~~~\n",
     .expected = "<pre><code>aaa\n"
                 "```\n"
                 "</code></pre>\n"},
    {.name = "example_94",
     .source = "````\n"
               "aaa\n"
               "```\n"
               "``````\n",
     .expected = "<pre><code>aaa\n"
                 "```\n"
                 "</code></pre>\n"},
    {.name = "example_95",
     .source = "~~~~\n"
               "aaa\n"
               "~~~\n"
               "~~~~\n",
     .expected = "<pre><code>aaa\n"
                 "~~~\n"
                 "</code></pre>\n"},
    {.name = "example_96",
     .source = "```\n",
     .expected = "<pre><code></code></pre>\n"},
    {.name = "example_97",
     .source = "`````\n"
               "\n"
               "```\n"
               "aaa\n",
     .expected = "<pre><code>\n"
                 "```\n"
                 "aaa\n"
                 "</code></pre>\n"},
    {.name = "example_98",
     .source = "> ```\n"
               "> aaa\n"
               "\n"
               "bbb\n",
     .expected = "<blockquote>\n"
                 "<pre><code>aaa\n"
                 "</code></pre>\n"
                 "</blockquote>\n"
                 "<p>bbb</p>\n"},
    {.name = "example_99",
     .source = "```\n"
               "\n"
               "  \n"
               "```\n",
     .expected = "<pre><code>\n"
                 "  \n"
                 "</code></pre>\n"},
    {.name = "example_100",
     .source = "```\n"
               "```\n",
     .expected = "<pre><code></code></pre>\n"},
    {.name = "example_101",
     .source = " ```\n"
               " aaa\n"
               "aaa\n"
               "```\n",
     .expected = "<pre><code>aaa\n"
                 "aaa\n"
                 "</code></pre>\n"},
    {.name = "example_102",
     .source = "  ```\n"
               "aaa\n"
               "  aaa\n"
               "aaa\n"
               "  ```\n",
     .expected = "<pre><code>aaa\n"
                 "aaa\n"
                 "aaa\n"
                 "</code></pre>\n"},
    {.name = "example_103",
     .source = "   ```\n"
               "   aaa\n"
               "    aaa\n"
               "  aaa\n"
               "   ```\n",
     .expected = "<pre><code>aaa\n"
                 " aaa\n"
                 "aaa\n"
                 "</code></pre>\n"},
    {.name = "example_104",
     .source = "    ```\n"
               "    aaa\n"
               "    ```\n",
     .expected = "<pre><code>```\n"
                 "aaa\n"
                 "```\n"
                 "</code></pre>\n"},
    {.name = "example_105",
     .source = "```\n"
               "aaa\n"
               "  ```\n",
     .expected = "<pre><code>aaa\n"
                 "</code></pre>\n"},
    {.name = "example_106",
     .source = "   ```\n"
               "aaa\n"
               "  ```\n",
     .expected = "<pre><code>aaa\n"
                 "</code></pre>\n"},
    {.name = "example_107",
     .source = "```\n"
               "aaa\n"
               "    ```\n",
     .expected = "<pre><code>aaa\n"
                 "    ```\n"
                 "</code></pre>\n"},
    {.name = "example_108",
     .source = "``` ```\n"
               "aaa\n",
     .expected = "<p><code> </code>\n"
                 "aaa</p>\n"},
    {.name = "example_109",
     .source = "~~~~~~\n"
               "aaa\n"
               "~~~ ~~\n",
     .expected = "<pre><code>aaa\n"
                 "~~~ ~~\n"
                 "</code></pre>\n"},
    {.name = "example_110",
     .source = "foo\n"
               "```\n"
               "bar\n"
               "```\n"
               "baz\n",
     .expected = "<p>foo</p>\n"
                 "<pre><code>bar\n"
                 "</code></pre>\n"
                 "<p>baz</p>\n"},
    {.name = "example_111",
     .source = "foo\n"
               "---\n"
               "~~~\n"
               "bar\n"
               "~~~\n"
               "# baz\n",
     .expected = "<h2>foo</h2>\n"
                 "<pre><code>bar\n"
                 "</code></pre>\n"
                 "<h1>baz</h1>\n"},
    {.name = "example_112",
     .source = "```ruby\n"
               "def foo(x)\n"
               "  return 3\n"
               "end\n"
               "```\n",
     .expected = "<pre><code class=\"language-ruby\">def foo(x)\n"
                 "  return 3\n"
                 "end\n"
                 "</code></pre>\n"},
    {.name = "example_113",
     .source = "~~~~    ruby startline=3 $%@#$\n"
               "def foo(x)\n"
               "  return 3\n"
               "end\n"
               "~~~~~~~\n",
     .expected = "<pre><code class=\"language-ruby\">def foo(x)\n"
                 "  return 3\n"
                 "end\n"
                 "</code></pre>\n"},
    {.name = "example_114",
     .source = "````;\n"
               "````\n",
     .expected = "<pre><code class=\"language-;\"></code></pre>\n"},
    {.name = "example_115",
     .source = "``` aa ```\n"
               "foo\n",
     .expected = "<p><code>aa</code>\n"
                 "foo</p>\n"},
    {.name = "example_116",
     .source = "~~~ aa ``` ~~~\n"
               "foo\n"
               "~~~\n",
     .expected = "<pre><code class=\"language-aa\">foo\n"
                 "</code></pre>\n"},
    {.name = "example_117",
     .source = "```\n"
               "``` aaa\n"
               "```\n",
     .expected = "<pre><code>``` aaa\n"
                 "</code></pre>\n"},
    {.name = "example_118",
     .source = "<table><tr><td>\n"
               "<pre>\n"
               "**Hello**,\n"
               "\n"
               "_world_.\n"
               "</pre>\n"
               "</td></tr></table>\n",
     .expected = "<table><tr><td>\n"
                 "<pre>\n"
                 "**Hello**,\n"
                 "<p><em>world</em>.\n"
                 "</pre></p>\n"
                 "</td></tr></table>\n"},
    {.name = "example_119",
     .source = "<table>\n"
               "  <tr>\n"
               "    <td>\n"
               "           hi\n"
               "    </td>\n"
               "  </tr>\n"
               "</table>\n"
               "\n"
               "okay.\n",
     .expected = "<table>\n"
                 "  <tr>\n"
                 "    <td>\n"
                 "           hi\n"
                 "    </td>\n"
                 "  </tr>\n"
                 "</table>\n"
                 "<p>okay.</p>\n"},
    {.name = "example_120",
     .source = " <div>\n"
               "  *hello*\n"
               "         <foo><a>\n",
     .expected = " <div>\n"
                 "  *hello*\n"
                 "         <foo><a>\n"},
    {.name = "example_121",
     .source = "</div>\n"
               "*foo*\n",
     .expected = "</div>\n"
                 "*foo*\n"},
    {.name = "example_122",
     .source = "<DIV CLASS=\"foo\">\n"
               "\n"
               "*Markdown*\n"
               "\n"
               "</DIV>\n",
     .expected = "<DIV CLASS=\"foo\">\n"
                 "<p><em>Markdown</em></p>\n"
                 "</DIV>\n"},
    {.name = "example_123",
     .source = "<div id=\"foo\"\n"
               "  class=\"bar\">\n"
               "</div>\n",
     .expected = "<div id=\"foo\"\n"
                 "  class=\"bar\">\n"
                 "</div>\n"},
    {.name = "example_124",
     .source = "<div id=\"foo\" class=\"bar\n"
               "  baz\">\n"
               "</div>\n",
     .expected = "<div id=\"foo\" class=\"bar\n"
                 "  baz\">\n"
                 "</div>\n"},
    {.name = "example_125",
     .source = "<div>\n"
               "*foo*\n"
               "\n"
               "*bar*\n",
     .expected = "<div>\n"
                 "*foo*\n"
                 "<p><em>bar</em></p>\n"},
    {.name = "example_126",
     .source = "<div id=\"foo\"\n"
               "*hi*\n",
     .expected = "<div id=\"foo\"\n"
                 "*hi*\n"},
    {.name = "example_127",
     .source = "<div class\n"
               "foo\n",
     .expected = "<div class\n"
                 "foo\n"},
    {.name = "example_128",
     .source = "<div *?\?\?-&&&-<---\n"
               "*foo*\n",
     .expected = "<div *?\?\?-&&&-<---\n"
                 "*foo*\n"},
    {.name = "example_129",
     .source = "<div><a href=\"bar\">*foo*</a></div>\n",
     .expected = "<div><a href=\"bar\">*foo*</a></div>\n"},
    {.name = "example_130",
     .source = "<table><tr><td>\n"
               "foo\n"
               "</td></tr></table>\n",
     .expected = "<table><tr><td>\n"
                 "foo\n"
                 "</td></tr></table>\n"},
    {.name = "example_131",
     .source = "<div></div>\n"
               "``` c\n"
               "int x = 33;\n"
               "```\n",
     .expected = "<div></div>\n"
                 "``` c\n"
                 "int x = 33;\n"
                 "```\n"},
    {.name = "example_132",
     .source = "<a href=\"foo\">\n"
               "*bar*\n"
               "</a>\n",
     .expected = "<a href=\"foo\">\n"
                 "*bar*\n"
                 "</a>\n"},
    {.name = "example_133",
     .source = "<Warning>\n"
               "*bar*\n"
               "</Warning>\n",
     .expected = "<Warning>\n"
                 "*bar*\n"
                 "</Warning>\n"},
    {.name = "example_134",
     .source = "<i class=\"foo\">\n"
               "*bar*\n"
               "</i>\n",
     .expected = "<i class=\"foo\">\n"
                 "*bar*\n"
                 "</i>\n"},
    {.name = "example_135",
     .source = "</ins>\n"
               "*bar*\n",
     .expected = "</ins>\n"
                 "*bar*\n"},
    {.name = "example_136",
     .source = "<del>\n"
               "*foo*\n"
               "</del>\n",
     .expected = "<del>\n"
                 "*foo*\n"
                 "</del>\n"},
    {.name = "example_137",
     .source = "<del>\n"
               "\n"
               "*foo*\n"
               "\n"
               "</del>\n",
     .expected = "<del>\n"
                 "<p><em>foo</em></p>\n"
                 "</del>\n"},
    {.name = "example_138",
     .source = "<del>*foo*</del>\n",
     .expected = "<p><del><em>foo</em></del></p>\n"},
    {.name = "example_139",
     .source = "<pre language=\"haskell\"><code>\n"
               "import Text.HTML.TagSoup\n"
               "\n"
               "main :: IO ()\n"
               "main = print $ parseTags tags\n"
               "</code></pre>\n"
               "okay\n",
     .expected = "<pre language=\"haskell\"><code>\n"
                 "import Text.HTML.TagSoup\n"
                 "\n"
                 "main :: IO ()\n"
                 "main = print $ parseTags tags\n"
                 "</code></pre>\n"
                 "<p>okay</p>\n"},
    // GFM section 6.11 filters this tag, which this example of GFM section 4.6
    // does not account for
    {.name = "example_140",
     .source = "<script type=\"text/javascript\">\n"
               "// JavaScript example\n"
               "\n"
               "document.getElementById(\"demo\").innerHTML = \"Hello "
               "JavaScript!\";\n"
               "</script>\n"
               "okay\n",
     .expected = "&lt;script type=\"text/javascript\">\n"
                 "// JavaScript example\n"
                 "\n"
                 "document.getElementById(\"demo\").innerHTML = \"Hello "
                 "JavaScript!\";\n"
                 "&lt;/script>\n"
                 "<p>okay</p>\n"},
    // GFM section 6.11 filters this tag, which this example of GFM section 4.6
    // does not account for
    {.name = "example_141",
     .source = "<style\n"
               "  type=\"text/css\">\n"
               "h1 {color:red;}\n"
               "\n"
               "p {color:blue;}\n"
               "</style>\n"
               "okay\n",
     .expected = "&lt;style\n"
                 "  type=\"text/css\">\n"
                 "h1 {color:red;}\n"
                 "\n"
                 "p {color:blue;}\n"
                 "&lt;/style>\n"
                 "<p>okay</p>\n"},
    // GFM section 6.11 filters this tag, which this example of GFM section 4.6
    // does not account for
    {.name = "example_142",
     .source = "<style\n"
               "  type=\"text/css\">\n"
               "\n"
               "foo\n",
     .expected = "&lt;style\n"
                 "  type=\"text/css\">\n"
                 "\n"
                 "foo\n"},
    {.name = "example_143",
     .source = "> <div>\n"
               "> foo\n"
               "\n"
               "bar\n",
     .expected = "<blockquote>\n"
                 "<div>\n"
                 "foo\n"
                 "</blockquote>\n"
                 "<p>bar</p>\n"},
    {.name = "example_144",
     .source = "- <div>\n"
               "- foo\n",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<div>\n"
                 "</li>\n"
                 "<li>foo</li>\n"
                 "</ul>\n"},
    // GFM section 6.11 filters this tag, which this example of GFM section 4.6
    // does not account for
    {.name = "example_145",
     .source = "<style>p{color:red;}</style>\n"
               "*foo*\n",
     .expected = "&lt;style>p{color:red;}&lt;/style>\n"
                 "<p><em>foo</em></p>\n"},
    {.name = "example_146",
     .source = "<!-- foo -->*bar*\n"
               "*baz*\n",
     .expected = "<!-- foo -->*bar*\n"
                 "<p><em>baz</em></p>\n"},
    // GFM section 6.11 filters this tag, which this example of GFM section 4.6
    // does not account for
    {.name = "example_147",
     .source = "<script>\n"
               "foo\n"
               "</script>1. *bar*\n",
     .expected = "&lt;script>\n"
                 "foo\n"
                 "&lt;/script>1. *bar*\n"},
    {.name = "example_148",
     .source = "<!-- Foo\n"
               "\n"
               "bar\n"
               "   baz -->\n"
               "okay\n",
     .expected = "<!-- Foo\n"
                 "\n"
                 "bar\n"
                 "   baz -->\n"
                 "<p>okay</p>\n"},
    {.name = "example_149",
     .source = "<?php\n"
               "\n"
               "  echo '>';\n"
               "\n"
               "?>\n"
               "okay\n",
     .expected = "<?php\n"
                 "\n"
                 "  echo '>';\n"
                 "\n"
                 "?>\n"
                 "<p>okay</p>\n"},
    {.name = "example_150",
     .source = "<!DOCTYPE html>\n",
     .expected = "<!DOCTYPE html>\n"},
    {.name = "example_151",
     .source = "<![CDATA[\n"
               "function matchwo(a,b)\n"
               "{\n"
               "  if (a < b && a < 0) then {\n"
               "    return 1;\n"
               "\n"
               "  } else {\n"
               "\n"
               "    return 0;\n"
               "  }\n"
               "}\n"
               "]]>\n"
               "okay\n",
     .expected = "<![CDATA[\n"
                 "function matchwo(a,b)\n"
                 "{\n"
                 "  if (a < b && a < 0) then {\n"
                 "    return 1;\n"
                 "\n"
                 "  } else {\n"
                 "\n"
                 "    return 0;\n"
                 "  }\n"
                 "}\n"
                 "]]>\n"
                 "<p>okay</p>\n"},
    {.name = "example_152",
     .source = "  <!-- foo -->\n"
               "\n"
               "    <!-- foo -->\n",
     .expected = "  <!-- foo -->\n"
                 "<pre><code>&lt;!-- foo --&gt;\n"
                 "</code></pre>\n"},
    {.name = "example_153",
     .source = "  <div>\n"
               "\n"
               "    <div>\n",
     .expected = "  <div>\n"
                 "<pre><code>&lt;div&gt;\n"
                 "</code></pre>\n"},
    {.name = "example_154",
     .source = "Foo\n"
               "<div>\n"
               "bar\n"
               "</div>\n",
     .expected = "<p>Foo</p>\n"
                 "<div>\n"
                 "bar\n"
                 "</div>\n"},
    {.name = "example_155",
     .source = "<div>\n"
               "bar\n"
               "</div>\n"
               "*foo*\n",
     .expected = "<div>\n"
                 "bar\n"
                 "</div>\n"
                 "*foo*\n"},
    {.name = "example_156",
     .source = "Foo\n"
               "<a href=\"bar\">\n"
               "baz\n",
     .expected = "<p>Foo\n"
                 "<a href=\"bar\">\n"
                 "baz</p>\n"},
    {.name = "example_157",
     .source = "<div>\n"
               "\n"
               "*Emphasized* text.\n"
               "\n"
               "</div>\n",
     .expected = "<div>\n"
                 "<p><em>Emphasized</em> text.</p>\n"
                 "</div>\n"},
    {.name = "example_158",
     .source = "<div>\n"
               "*Emphasized* text.\n"
               "</div>\n",
     .expected = "<div>\n"
                 "*Emphasized* text.\n"
                 "</div>\n"},
    {.name = "example_159",
     .source = "<table>\n"
               "\n"
               "<tr>\n"
               "\n"
               "<td>\n"
               "Hi\n"
               "</td>\n"
               "\n"
               "</tr>\n"
               "\n"
               "</table>\n",
     .expected = "<table>\n"
                 "<tr>\n"
                 "<td>\n"
                 "Hi\n"
                 "</td>\n"
                 "</tr>\n"
                 "</table>\n"},
    {.name = "example_160",
     .source = "<table>\n"
               "\n"
               "  <tr>\n"
               "\n"
               "    <td>\n"
               "      Hi\n"
               "    </td>\n"
               "\n"
               "  </tr>\n"
               "\n"
               "</table>\n",
     .expected = "<table>\n"
                 "  <tr>\n"
                 "<pre><code>&lt;td&gt;\n"
                 "  Hi\n"
                 "&lt;/td&gt;\n"
                 "</code></pre>\n"
                 "  </tr>\n"
                 "</table>\n"},
    {.name = "example_161",
     .source = "[foo]: /url \"title\"\n"
               "\n"
               "[foo]\n",
     .expected = "<p><a href=\"/url\" title=\"title\">foo</a></p>\n"},
    {.name = "example_162",
     .source = "   [foo]: \n"
               "      /url  \n"
               "           'the title'  \n"
               "\n"
               "[foo]\n",
     .expected = "<p><a href=\"/url\" title=\"the title\">foo</a></p>\n"},
    {.name = "example_163",
     .source = "[Foo*bar\\]]:my_(url) 'title (with parens)'\n"
               "\n"
               "[Foo*bar\\]]\n",
     .expected = "<p><a href=\"my_(url)\" title=\"title (with "
                 "parens)\">Foo*bar]</a></p>\n"},
    {.name = "example_164",
     .source = "[Foo bar]:\n"
               "<my url>\n"
               "'title'\n"
               "\n"
               "[Foo bar]\n",
     .expected = "<p><a href=\"my%20url\" title=\"title\">Foo bar</a></p>\n"},
    {.name = "example_165",
     .source = "[foo]: /url '\n"
               "title\n"
               "line1\n"
               "line2\n"
               "'\n"
               "\n"
               "[foo]\n",
     .expected = "<p><a href=\"/url\" title=\"\n"
                 "title\n"
                 "line1\n"
                 "line2\n"
                 "\">foo</a></p>\n"},
    // The specification example renders the apostrophe as is, which is the same
    // HTML
    {.name = "example_166",
     .source = "[foo]: /url 'title\n"
               "\n"
               "with blank line'\n"
               "\n"
               "[foo]\n",
     .expected = "<p>[foo]: /url &#39;title</p>\n"
                 "<p>with blank line&#39;</p>\n"
                 "<p>[foo]</p>\n"},
    {.name = "example_167",
     .source = "[foo]:\n"
               "/url\n"
               "\n"
               "[foo]\n",
     .expected = "<p><a href=\"/url\">foo</a></p>\n"},
    {.name = "example_168",
     .source = "[foo]:\n"
               "\n"
               "[foo]\n",
     .expected = "<p>[foo]:</p>\n"
                 "<p>[foo]</p>\n"},
    {.name = "example_169",
     .source = "[foo]: <>\n"
               "\n"
               "[foo]\n",
     .expected = "<p><a href=\"\">foo</a></p>\n"},
    {.name = "example_170",
     .source = "[foo]: <bar>(baz)\n"
               "\n"
               "[foo]\n",
     .expected = "<p>[foo]: <bar>(baz)</p>\n"
                 "<p>[foo]</p>\n"},
    {.name = "example_171",
     .source = "[foo]: /url\\bar\\*baz \"foo\\\"bar\\baz\"\n"
               "\n"
               "[foo]\n",
     .expected = "<p><a href=\"/url%5Cbar*baz\" "
                 "title=\"foo&quot;bar\\baz\">foo</a></p>\n"},
    {.name = "example_172",
     .source = "[foo]\n"
               "\n"
               "[foo]: url\n",
     .expected = "<p><a href=\"url\">foo</a></p>\n"},
    {.name = "example_173",
     .source = "[foo]\n"
               "\n"
               "[foo]: first\n"
               "[foo]: second\n",
     .expected = "<p><a href=\"first\">foo</a></p>\n"},
    {.name = "example_174",
     .source = "[FOO]: /url\n"
               "\n"
               "[Foo]\n",
     .expected = "<p><a href=\"/url\">Foo</a></p>\n"},
    {.name = "example_175",
     .source = "[\xCE\x91\xCE\x93\xCE\xA9]: /\xCF\x86\xCE\xBF\xCF\x85\n"
               "\n"
               "[\xCE\xB1\xCE\xB3\xCF\x89]\n",
     .expected =
         "<p><a "
         "href=\"/%CF%86%CE%BF%CF%85\">\xCE\xB1\xCE\xB3\xCF\x89</a></p>\n"},
    {.name = "example_176", .source = "[foo]: /url\n", .expected = ""},
    {.name = "example_177",
     .source = "[\n"
               "foo\n"
               "]: /url\n"
               "bar\n",
     .expected = "<p>bar</p>\n"},
    {.name = "example_178",
     .source = "[foo]: /url \"title\" ok\n",
     .expected = "<p>[foo]: /url &quot;title&quot; ok</p>\n"},
    {.name = "example_179",
     .source = "[foo]: /url\n"
               "\"title\" ok\n",
     .expected = "<p>&quot;title&quot; ok</p>\n"},
    {.name = "example_180",
     .source = "    [foo]: /url \"title\"\n"
               "\n"
               "[foo]\n",
     .expected = "<pre><code>[foo]: /url &quot;title&quot;\n"
                 "</code></pre>\n"
                 "<p>[foo]</p>\n"},
    {.name = "example_181",
     .source = "```\n"
               "[foo]: /url\n"
               "```\n"
               "\n"
               "[foo]\n",
     .expected = "<pre><code>[foo]: /url\n"
                 "</code></pre>\n"
                 "<p>[foo]</p>\n"},
    {.name = "example_182",
     .source = "Foo\n"
               "[bar]: /baz\n"
               "\n"
               "[bar]\n",
     .expected = "<p>Foo\n"
                 "[bar]: /baz</p>\n"
                 "<p>[bar]</p>\n"},
    {.name = "example_183",
     .source = "# [Foo]\n"
               "[foo]: /url\n"
               "> bar\n",
     .expected = "<h1><a href=\"/url\">Foo</a></h1>\n"
                 "<blockquote>\n"
                 "<p>bar</p>\n"
                 "</blockquote>\n"},
    {.name = "example_184",
     .source = "[foo]: /url\n"
               "bar\n"
               "===\n"
               "[foo]\n",
     .expected = "<h1>bar</h1>\n"
                 "<p><a href=\"/url\">foo</a></p>\n"},
    {.name = "example_185",
     .source = "[foo]: /url\n"
               "===\n"
               "[foo]\n",
     .expected = "<p>===\n"
                 "<a href=\"/url\">foo</a></p>\n"},
    {.name = "example_186",
     .source = "[foo]: /foo-url \"foo\"\n"
               "[bar]: /bar-url\n"
               "  \"bar\"\n"
               "[baz]: /baz-url\n"
               "\n"
               "[foo],\n"
               "[bar],\n"
               "[baz]\n",
     .expected = "<p><a href=\"/foo-url\" title=\"foo\">foo</a>,\n"
                 "<a href=\"/bar-url\" title=\"bar\">bar</a>,\n"
                 "<a href=\"/baz-url\">baz</a></p>\n"},
    {.name = "example_187",
     .source = "[foo]\n"
               "\n"
               "> [foo]: /url\n",
     .expected = "<p><a href=\"/url\">foo</a></p>\n"
                 "<blockquote>\n"
                 "</blockquote>\n"},
    {.name = "example_188", .source = "[foo]: /url\n", .expected = ""},
    {.name = "example_189",
     .source = "aaa\n"
               "\n"
               "bbb\n",
     .expected = "<p>aaa</p>\n"
                 "<p>bbb</p>\n"},
    {.name = "example_190",
     .source = "aaa\n"
               "bbb\n"
               "\n"
               "ccc\n"
               "ddd\n",
     .expected = "<p>aaa\n"
                 "bbb</p>\n"
                 "<p>ccc\n"
                 "ddd</p>\n"},
    {.name = "example_191",
     .source = "aaa\n"
               "\n"
               "\n"
               "bbb\n",
     .expected = "<p>aaa</p>\n"
                 "<p>bbb</p>\n"},
    {.name = "example_192",
     .source = "  aaa\n"
               " bbb\n",
     .expected = "<p>aaa\n"
                 "bbb</p>\n"},
    {.name = "example_193",
     .source = "aaa\n"
               "             bbb\n"
               "                                       ccc\n",
     .expected = "<p>aaa\n"
                 "bbb\n"
                 "ccc</p>\n"},
    {.name = "example_194",
     .source = "   aaa\n"
               "bbb\n",
     .expected = "<p>aaa\n"
                 "bbb</p>\n"},
    {.name = "example_195",
     .source = "    aaa\n"
               "bbb\n",
     .expected = "<pre><code>aaa\n"
                 "</code></pre>\n"
                 "<p>bbb</p>\n"},
    {.name = "example_196",
     .source = "aaa     \n"
               "bbb     \n",
     .expected = "<p>aaa<br />\n"
                 "bbb</p>\n"},
    {.name = "example_197",
     .source = "  \n"
               "\n"
               "aaa\n"
               "  \n"
               "\n"
               "# aaa\n"
               "\n"
               "  \n",
     .expected = "<p>aaa</p>\n"
                 "<h1>aaa</h1>\n"},
    {.name = "example_198",
     .source = "| foo | bar |\n"
               "| --- | --- |\n"
               "| baz | bim |\n",
     .expected = "<table>\n"
                 "<thead>\n"
                 "<tr>\n"
                 "<th>foo</th>\n"
                 "<th>bar</th>\n"
                 "</tr>\n"
                 "</thead>\n"
                 "<tbody>\n"
                 "<tr>\n"
                 "<td>baz</td>\n"
                 "<td>bim</td>\n"
                 "</tr>\n"
                 "</tbody>\n"
                 "</table>\n"},
    {.name = "example_199",
     .source = "| abc | defghi |\n"
               ":-: | -----------:\n"
               "bar | baz\n",
     .expected = "<table>\n"
                 "<thead>\n"
                 "<tr>\n"
                 "<th align=\"center\">abc</th>\n"
                 "<th align=\"right\">defghi</th>\n"
                 "</tr>\n"
                 "</thead>\n"
                 "<tbody>\n"
                 "<tr>\n"
                 "<td align=\"center\">bar</td>\n"
                 "<td align=\"right\">baz</td>\n"
                 "</tr>\n"
                 "</tbody>\n"
                 "</table>\n"},
    {.name = "example_200",
     .source = "| f\\|oo  |\n"
               "| ------ |\n"
               "| b `\\|` az |\n"
               "| b **\\|** im |\n",
     .expected = "<table>\n"
                 "<thead>\n"
                 "<tr>\n"
                 "<th>f|oo</th>\n"
                 "</tr>\n"
                 "</thead>\n"
                 "<tbody>\n"
                 "<tr>\n"
                 "<td>b <code>|</code> az</td>\n"
                 "</tr>\n"
                 "<tr>\n"
                 "<td>b <strong>|</strong> im</td>\n"
                 "</tr>\n"
                 "</tbody>\n"
                 "</table>\n"},
    {.name = "example_201",
     .source = "| abc | def |\n"
               "| --- | --- |\n"
               "| bar | baz |\n"
               "> bar\n",
     .expected = "<table>\n"
                 "<thead>\n"
                 "<tr>\n"
                 "<th>abc</th>\n"
                 "<th>def</th>\n"
                 "</tr>\n"
                 "</thead>\n"
                 "<tbody>\n"
                 "<tr>\n"
                 "<td>bar</td>\n"
                 "<td>baz</td>\n"
                 "</tr>\n"
                 "</tbody>\n"
                 "</table>\n"
                 "<blockquote>\n"
                 "<p>bar</p>\n"
                 "</blockquote>\n"},
    {.name = "example_202",
     .source = "| abc | def |\n"
               "| --- | --- |\n"
               "| bar | baz |\n"
               "bar\n"
               "\n"
               "bar\n",
     .expected = "<table>\n"
                 "<thead>\n"
                 "<tr>\n"
                 "<th>abc</th>\n"
                 "<th>def</th>\n"
                 "</tr>\n"
                 "</thead>\n"
                 "<tbody>\n"
                 "<tr>\n"
                 "<td>bar</td>\n"
                 "<td>baz</td>\n"
                 "</tr>\n"
                 "<tr>\n"
                 "<td>bar</td>\n"
                 "<td></td>\n"
                 "</tr>\n"
                 "</tbody>\n"
                 "</table>\n"
                 "<p>bar</p>\n"},
    {.name = "example_203",
     .source = "| abc | def |\n"
               "| --- |\n"
               "| bar |\n",
     .expected = "<p>| abc | def |\n"
                 "| --- |\n"
                 "| bar |</p>\n"},
    {.name = "example_204",
     .source = "| abc | def |\n"
               "| --- | --- |\n"
               "| bar |\n"
               "| bar | baz | boo |\n",
     .expected = "<table>\n"
                 "<thead>\n"
                 "<tr>\n"
                 "<th>abc</th>\n"
                 "<th>def</th>\n"
                 "</tr>\n"
                 "</thead>\n"
                 "<tbody>\n"
                 "<tr>\n"
                 "<td>bar</td>\n"
                 "<td></td>\n"
                 "</tr>\n"
                 "<tr>\n"
                 "<td>bar</td>\n"
                 "<td>baz</td>\n"
                 "</tr>\n"
                 "</tbody>\n"
                 "</table>\n"},
    {.name = "example_205",
     .source = "| abc | def |\n"
               "| --- | --- |\n",
     .expected = "<table>\n"
                 "<thead>\n"
                 "<tr>\n"
                 "<th>abc</th>\n"
                 "<th>def</th>\n"
                 "</tr>\n"
                 "</thead>\n"
                 "</table>\n"},
    {.name = "example_206",
     .source = "> # Foo\n"
               "> bar\n"
               "> baz\n",
     .expected = "<blockquote>\n"
                 "<h1>Foo</h1>\n"
                 "<p>bar\n"
                 "baz</p>\n"
                 "</blockquote>\n"},
    {.name = "example_207",
     .source = "># Foo\n"
               ">bar\n"
               "> baz\n",
     .expected = "<blockquote>\n"
                 "<h1>Foo</h1>\n"
                 "<p>bar\n"
                 "baz</p>\n"
                 "</blockquote>\n"},
    {.name = "example_208",
     .source = "   > # Foo\n"
               "   > bar\n"
               " > baz\n",
     .expected = "<blockquote>\n"
                 "<h1>Foo</h1>\n"
                 "<p>bar\n"
                 "baz</p>\n"
                 "</blockquote>\n"},
    {.name = "example_209",
     .source = "    > # Foo\n"
               "    > bar\n"
               "    > baz\n",
     .expected = "<pre><code>&gt; # Foo\n"
                 "&gt; bar\n"
                 "&gt; baz\n"
                 "</code></pre>\n"},
    {.name = "example_210",
     .source = "> # Foo\n"
               "> bar\n"
               "baz\n",
     .expected = "<blockquote>\n"
                 "<h1>Foo</h1>\n"
                 "<p>bar\n"
                 "baz</p>\n"
                 "</blockquote>\n"},
    {.name = "example_211",
     .source = "> bar\n"
               "baz\n"
               "> foo\n",
     .expected = "<blockquote>\n"
                 "<p>bar\n"
                 "baz\n"
                 "foo</p>\n"
                 "</blockquote>\n"},
    {.name = "example_212",
     .source = "> foo\n"
               "---\n",
     .expected = "<blockquote>\n"
                 "<p>foo</p>\n"
                 "</blockquote>\n"
                 "<hr />\n"},
    {.name = "example_213",
     .source = "> - foo\n"
               "- bar\n",
     .expected = "<blockquote>\n"
                 "<ul>\n"
                 "<li>foo</li>\n"
                 "</ul>\n"
                 "</blockquote>\n"
                 "<ul>\n"
                 "<li>bar</li>\n"
                 "</ul>\n"},
    {.name = "example_214",
     .source = ">     foo\n"
               "    bar\n",
     .expected = "<blockquote>\n"
                 "<pre><code>foo\n"
                 "</code></pre>\n"
                 "</blockquote>\n"
                 "<pre><code>bar\n"
                 "</code></pre>\n"},
    {.name = "example_215",
     .source = "> ```\n"
               "foo\n"
               "```\n",
     .expected = "<blockquote>\n"
                 "<pre><code></code></pre>\n"
                 "</blockquote>\n"
                 "<p>foo</p>\n"
                 "<pre><code></code></pre>\n"},
    {.name = "example_216",
     .source = "> foo\n"
               "    - bar\n",
     .expected = "<blockquote>\n"
                 "<p>foo\n"
                 "- bar</p>\n"
                 "</blockquote>\n"},
    {.name = "example_217",
     .source = ">\n",
     .expected = "<blockquote>\n"
                 "</blockquote>\n"},
    {.name = "example_218",
     .source = ">\n"
               ">  \n"
               "> \n",
     .expected = "<blockquote>\n"
                 "</blockquote>\n"},
    {.name = "example_219",
     .source = ">\n"
               "> foo\n"
               ">  \n",
     .expected = "<blockquote>\n"
                 "<p>foo</p>\n"
                 "</blockquote>\n"},
    {.name = "example_220",
     .source = "> foo\n"
               "\n"
               "> bar\n",
     .expected = "<blockquote>\n"
                 "<p>foo</p>\n"
                 "</blockquote>\n"
                 "<blockquote>\n"
                 "<p>bar</p>\n"
                 "</blockquote>\n"},
    {.name = "example_221",
     .source = "> foo\n"
               "> bar\n",
     .expected = "<blockquote>\n"
                 "<p>foo\n"
                 "bar</p>\n"
                 "</blockquote>\n"},
    {.name = "example_222",
     .source = "> foo\n"
               ">\n"
               "> bar\n",
     .expected = "<blockquote>\n"
                 "<p>foo</p>\n"
                 "<p>bar</p>\n"
                 "</blockquote>\n"},
    {.name = "example_223",
     .source = "foo\n"
               "> bar\n",
     .expected = "<p>foo</p>\n"
                 "<blockquote>\n"
                 "<p>bar</p>\n"
                 "</blockquote>\n"},
    {.name = "example_224",
     .source = "> aaa\n"
               "***\n"
               "> bbb\n",
     .expected = "<blockquote>\n"
                 "<p>aaa</p>\n"
                 "</blockquote>\n"
                 "<hr />\n"
                 "<blockquote>\n"
                 "<p>bbb</p>\n"
                 "</blockquote>\n"},
    {.name = "example_225",
     .source = "> bar\n"
               "baz\n",
     .expected = "<blockquote>\n"
                 "<p>bar\n"
                 "baz</p>\n"
                 "</blockquote>\n"},
    {.name = "example_226",
     .source = "> bar\n"
               "\n"
               "baz\n",
     .expected = "<blockquote>\n"
                 "<p>bar</p>\n"
                 "</blockquote>\n"
                 "<p>baz</p>\n"},
    {.name = "example_227",
     .source = "> bar\n"
               ">\n"
               "baz\n",
     .expected = "<blockquote>\n"
                 "<p>bar</p>\n"
                 "</blockquote>\n"
                 "<p>baz</p>\n"},
    {.name = "example_228",
     .source = "> > > foo\n"
               "bar\n",
     .expected = "<blockquote>\n"
                 "<blockquote>\n"
                 "<blockquote>\n"
                 "<p>foo\n"
                 "bar</p>\n"
                 "</blockquote>\n"
                 "</blockquote>\n"
                 "</blockquote>\n"},
    {.name = "example_229",
     .source = ">>> foo\n"
               "> bar\n"
               ">>baz\n",
     .expected = "<blockquote>\n"
                 "<blockquote>\n"
                 "<blockquote>\n"
                 "<p>foo\n"
                 "bar\n"
                 "baz</p>\n"
                 "</blockquote>\n"
                 "</blockquote>\n"
                 "</blockquote>\n"},
    {.name = "example_230",
     .source = ">     code\n"
               "\n"
               ">    not code\n",
     .expected = "<blockquote>\n"
                 "<pre><code>code\n"
                 "</code></pre>\n"
                 "</blockquote>\n"
                 "<blockquote>\n"
                 "<p>not code</p>\n"
                 "</blockquote>\n"},
    {.name = "example_231",
     .source = "A paragraph\n"
               "with two lines.\n"
               "\n"
               "    indented code\n"
               "\n"
               "> A block quote.\n",
     .expected = "<p>A paragraph\n"
                 "with two lines.</p>\n"
                 "<pre><code>indented code\n"
                 "</code></pre>\n"
                 "<blockquote>\n"
                 "<p>A block quote.</p>\n"
                 "</blockquote>\n"},
    {.name = "example_232",
     .source = "1.  A paragraph\n"
               "    with two lines.\n"
               "\n"
               "        indented code\n"
               "\n"
               "    > A block quote.\n",
     .expected = "<ol>\n"
                 "<li>\n"
                 "<p>A paragraph\n"
                 "with two lines.</p>\n"
                 "<pre><code>indented code\n"
                 "</code></pre>\n"
                 "<blockquote>\n"
                 "<p>A block quote.</p>\n"
                 "</blockquote>\n"
                 "</li>\n"
                 "</ol>\n"},
    {.name = "example_233",
     .source = "- one\n"
               "\n"
               " two\n",
     .expected = "<ul>\n"
                 "<li>one</li>\n"
                 "</ul>\n"
                 "<p>two</p>\n"},
    {.name = "example_234",
     .source = "- one\n"
               "\n"
               "  two\n",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>one</p>\n"
                 "<p>two</p>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "example_235",
     .source = " -    one\n"
               "\n"
               "     two\n",
     .expected = "<ul>\n"
                 "<li>one</li>\n"
                 "</ul>\n"
                 "<pre><code> two\n"
                 "</code></pre>\n"},
    {.name = "example_236",
     .source = " -    one\n"
               "\n"
               "      two\n",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>one</p>\n"
                 "<p>two</p>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "example_237",
     .source = "   > > 1.  one\n"
               ">>\n"
               ">>     two\n",
     .expected = "<blockquote>\n"
                 "<blockquote>\n"
                 "<ol>\n"
                 "<li>\n"
                 "<p>one</p>\n"
                 "<p>two</p>\n"
                 "</li>\n"
                 "</ol>\n"
                 "</blockquote>\n"
                 "</blockquote>\n"},
    {.name = "example_238",
     .source = ">>- one\n"
               ">>\n"
               "  >  > two\n",
     .expected = "<blockquote>\n"
                 "<blockquote>\n"
                 "<ul>\n"
                 "<li>one</li>\n"
                 "</ul>\n"
                 "<p>two</p>\n"
                 "</blockquote>\n"
                 "</blockquote>\n"},
    {.name = "example_239",
     .source = "-one\n"
               "\n"
               "2.two\n",
     .expected = "<p>-one</p>\n"
                 "<p>2.two</p>\n"},
    {.name = "example_240",
     .source = "- foo\n"
               "\n"
               "\n"
               "  bar\n",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>foo</p>\n"
                 "<p>bar</p>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "example_241",
     .source = "1.  foo\n"
               "\n"
               "    ```\n"
               "    bar\n"
               "    ```\n"
               "\n"
               "    baz\n"
               "\n"
               "    > bam\n",
     .expected = "<ol>\n"
                 "<li>\n"
                 "<p>foo</p>\n"
                 "<pre><code>bar\n"
                 "</code></pre>\n"
                 "<p>baz</p>\n"
                 "<blockquote>\n"
                 "<p>bam</p>\n"
                 "</blockquote>\n"
                 "</li>\n"
                 "</ol>\n"},
    {.name = "example_242",
     .source = "- Foo\n"
               "\n"
               "      bar\n"
               "\n"
               "\n"
               "      baz\n",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>Foo</p>\n"
                 "<pre><code>bar\n"
                 "\n"
                 "\n"
                 "baz\n"
                 "</code></pre>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "example_243",
     .source = "123456789. ok\n",
     .expected = "<ol start=\"123456789\">\n"
                 "<li>ok</li>\n"
                 "</ol>\n"},
    {.name = "example_244",
     .source = "1234567890. not ok\n",
     .expected = "<p>1234567890. not ok</p>\n"},
    {.name = "example_245",
     .source = "0. ok\n",
     .expected = "<ol start=\"0\">\n"
                 "<li>ok</li>\n"
                 "</ol>\n"},
    {.name = "example_246",
     .source = "003. ok\n",
     .expected = "<ol start=\"3\">\n"
                 "<li>ok</li>\n"
                 "</ol>\n"},
    {.name = "example_247",
     .source = "-1. not ok\n",
     .expected = "<p>-1. not ok</p>\n"},
    {.name = "example_248",
     .source = "- foo\n"
               "\n"
               "      bar\n",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>foo</p>\n"
                 "<pre><code>bar\n"
                 "</code></pre>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "example_249",
     .source = "  10.  foo\n"
               "\n"
               "           bar\n",
     .expected = "<ol start=\"10\">\n"
                 "<li>\n"
                 "<p>foo</p>\n"
                 "<pre><code>bar\n"
                 "</code></pre>\n"
                 "</li>\n"
                 "</ol>\n"},
    {.name = "example_250",
     .source = "    indented code\n"
               "\n"
               "paragraph\n"
               "\n"
               "    more code\n",
     .expected = "<pre><code>indented code\n"
                 "</code></pre>\n"
                 "<p>paragraph</p>\n"
                 "<pre><code>more code\n"
                 "</code></pre>\n"},
    {.name = "example_251",
     .source = "1.     indented code\n"
               "\n"
               "   paragraph\n"
               "\n"
               "       more code\n",
     .expected = "<ol>\n"
                 "<li>\n"
                 "<pre><code>indented code\n"
                 "</code></pre>\n"
                 "<p>paragraph</p>\n"
                 "<pre><code>more code\n"
                 "</code></pre>\n"
                 "</li>\n"
                 "</ol>\n"},
    {.name = "example_252",
     .source = "1.      indented code\n"
               "\n"
               "   paragraph\n"
               "\n"
               "       more code\n",
     .expected = "<ol>\n"
                 "<li>\n"
                 "<pre><code> indented code\n"
                 "</code></pre>\n"
                 "<p>paragraph</p>\n"
                 "<pre><code>more code\n"
                 "</code></pre>\n"
                 "</li>\n"
                 "</ol>\n"},
    {.name = "example_253",
     .source = "   foo\n"
               "\n"
               "bar\n",
     .expected = "<p>foo</p>\n"
                 "<p>bar</p>\n"},
    {.name = "example_254",
     .source = "-    foo\n"
               "\n"
               "  bar\n",
     .expected = "<ul>\n"
                 "<li>foo</li>\n"
                 "</ul>\n"
                 "<p>bar</p>\n"},
    {.name = "example_255",
     .source = "-  foo\n"
               "\n"
               "   bar\n",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>foo</p>\n"
                 "<p>bar</p>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "example_256",
     .source = "-\n"
               "  foo\n"
               "-\n"
               "  ```\n"
               "  bar\n"
               "  ```\n"
               "-\n"
               "      baz\n",
     .expected = "<ul>\n"
                 "<li>foo</li>\n"
                 "<li>\n"
                 "<pre><code>bar\n"
                 "</code></pre>\n"
                 "</li>\n"
                 "<li>\n"
                 "<pre><code>baz\n"
                 "</code></pre>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "example_257",
     .source = "-   \n"
               "  foo\n",
     .expected = "<ul>\n"
                 "<li>foo</li>\n"
                 "</ul>\n"},
    {.name = "example_258",
     .source = "-\n"
               "\n"
               "  foo\n",
     .expected = "<ul>\n"
                 "<li></li>\n"
                 "</ul>\n"
                 "<p>foo</p>\n"},
    {.name = "example_259",
     .source = "- foo\n"
               "-\n"
               "- bar\n",
     .expected = "<ul>\n"
                 "<li>foo</li>\n"
                 "<li></li>\n"
                 "<li>bar</li>\n"
                 "</ul>\n"},
    {.name = "example_260",
     .source = "- foo\n"
               "-   \n"
               "- bar\n",
     .expected = "<ul>\n"
                 "<li>foo</li>\n"
                 "<li></li>\n"
                 "<li>bar</li>\n"
                 "</ul>\n"},
    {.name = "example_261",
     .source = "1. foo\n"
               "2.\n"
               "3. bar\n",
     .expected = "<ol>\n"
                 "<li>foo</li>\n"
                 "<li></li>\n"
                 "<li>bar</li>\n"
                 "</ol>\n"},
    {.name = "example_262",
     .source = "*\n",
     .expected = "<ul>\n"
                 "<li></li>\n"
                 "</ul>\n"},
    {.name = "example_263",
     .source = "foo\n"
               "*\n"
               "\n"
               "foo\n"
               "1.\n",
     .expected = "<p>foo\n"
                 "*</p>\n"
                 "<p>foo\n"
                 "1.</p>\n"},
    {.name = "example_264",
     .source = " 1.  A paragraph\n"
               "     with two lines.\n"
               "\n"
               "         indented code\n"
               "\n"
               "     > A block quote.\n",
     .expected = "<ol>\n"
                 "<li>\n"
                 "<p>A paragraph\n"
                 "with two lines.</p>\n"
                 "<pre><code>indented code\n"
                 "</code></pre>\n"
                 "<blockquote>\n"
                 "<p>A block quote.</p>\n"
                 "</blockquote>\n"
                 "</li>\n"
                 "</ol>\n"},
    {.name = "example_265",
     .source = "  1.  A paragraph\n"
               "      with two lines.\n"
               "\n"
               "          indented code\n"
               "\n"
               "      > A block quote.\n",
     .expected = "<ol>\n"
                 "<li>\n"
                 "<p>A paragraph\n"
                 "with two lines.</p>\n"
                 "<pre><code>indented code\n"
                 "</code></pre>\n"
                 "<blockquote>\n"
                 "<p>A block quote.</p>\n"
                 "</blockquote>\n"
                 "</li>\n"
                 "</ol>\n"},
    {.name = "example_266",
     .source = "   1.  A paragraph\n"
               "       with two lines.\n"
               "\n"
               "           indented code\n"
               "\n"
               "       > A block quote.\n",
     .expected = "<ol>\n"
                 "<li>\n"
                 "<p>A paragraph\n"
                 "with two lines.</p>\n"
                 "<pre><code>indented code\n"
                 "</code></pre>\n"
                 "<blockquote>\n"
                 "<p>A block quote.</p>\n"
                 "</blockquote>\n"
                 "</li>\n"
                 "</ol>\n"},
    {.name = "example_267",
     .source = "    1.  A paragraph\n"
               "        with two lines.\n"
               "\n"
               "            indented code\n"
               "\n"
               "        > A block quote.\n",
     .expected = "<pre><code>1.  A paragraph\n"
                 "    with two lines.\n"
                 "\n"
                 "        indented code\n"
                 "\n"
                 "    &gt; A block quote.\n"
                 "</code></pre>\n"},
    {.name = "example_268",
     .source = "  1.  A paragraph\n"
               "with two lines.\n"
               "\n"
               "          indented code\n"
               "\n"
               "      > A block quote.\n",
     .expected = "<ol>\n"
                 "<li>\n"
                 "<p>A paragraph\n"
                 "with two lines.</p>\n"
                 "<pre><code>indented code\n"
                 "</code></pre>\n"
                 "<blockquote>\n"
                 "<p>A block quote.</p>\n"
                 "</blockquote>\n"
                 "</li>\n"
                 "</ol>\n"},
    {.name = "example_269",
     .source = "  1.  A paragraph\n"
               "    with two lines.\n",
     .expected = "<ol>\n"
                 "<li>A paragraph\n"
                 "with two lines.</li>\n"
                 "</ol>\n"},
    {.name = "example_270",
     .source = "> 1. > Blockquote\n"
               "continued here.\n",
     .expected = "<blockquote>\n"
                 "<ol>\n"
                 "<li>\n"
                 "<blockquote>\n"
                 "<p>Blockquote\n"
                 "continued here.</p>\n"
                 "</blockquote>\n"
                 "</li>\n"
                 "</ol>\n"
                 "</blockquote>\n"},
    {.name = "example_271",
     .source = "> 1. > Blockquote\n"
               "> continued here.\n",
     .expected = "<blockquote>\n"
                 "<ol>\n"
                 "<li>\n"
                 "<blockquote>\n"
                 "<p>Blockquote\n"
                 "continued here.</p>\n"
                 "</blockquote>\n"
                 "</li>\n"
                 "</ol>\n"
                 "</blockquote>\n"},
    {.name = "example_272",
     .source = "- foo\n"
               "  - bar\n"
               "    - baz\n"
               "      - boo\n",
     .expected = "<ul>\n"
                 "<li>foo\n"
                 "<ul>\n"
                 "<li>bar\n"
                 "<ul>\n"
                 "<li>baz\n"
                 "<ul>\n"
                 "<li>boo</li>\n"
                 "</ul>\n"
                 "</li>\n"
                 "</ul>\n"
                 "</li>\n"
                 "</ul>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "example_273",
     .source = "- foo\n"
               " - bar\n"
               "  - baz\n"
               "   - boo\n",
     .expected = "<ul>\n"
                 "<li>foo</li>\n"
                 "<li>bar</li>\n"
                 "<li>baz</li>\n"
                 "<li>boo</li>\n"
                 "</ul>\n"},
    {.name = "example_274",
     .source = "10) foo\n"
               "    - bar\n",
     .expected = "<ol start=\"10\">\n"
                 "<li>foo\n"
                 "<ul>\n"
                 "<li>bar</li>\n"
                 "</ul>\n"
                 "</li>\n"
                 "</ol>\n"},
    {.name = "example_275",
     .source = "10) foo\n"
               "   - bar\n",
     .expected = "<ol start=\"10\">\n"
                 "<li>foo</li>\n"
                 "</ol>\n"
                 "<ul>\n"
                 "<li>bar</li>\n"
                 "</ul>\n"},
    {.name = "example_276",
     .source = "- - foo\n",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<ul>\n"
                 "<li>foo</li>\n"
                 "</ul>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "example_277",
     .source = "1. - 2. foo\n",
     .expected = "<ol>\n"
                 "<li>\n"
                 "<ul>\n"
                 "<li>\n"
                 "<ol start=\"2\">\n"
                 "<li>foo</li>\n"
                 "</ol>\n"
                 "</li>\n"
                 "</ul>\n"
                 "</li>\n"
                 "</ol>\n"},
    {.name = "example_278",
     .source = "- # Foo\n"
               "- Bar\n"
               "  ---\n"
               "  baz\n",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<h1>Foo</h1>\n"
                 "</li>\n"
                 "<li>\n"
                 "<h2>Bar</h2>\n"
                 "baz</li>\n"
                 "</ul>\n"},
    // The specification example renders the same checkbox with its attributes
    // in another order and without the slash of a void element
    {.name = "example_279",
     .source = "- [ ] foo\n"
               "- [x] bar\n",
     .expected =
         "<ul>\n"
         "<li><input type=\"checkbox\" disabled=\"\" /> foo</li>\n"
         "<li><input type=\"checkbox\" checked=\"\" disabled=\"\" /> bar</li>\n"
         "</ul>\n"},
    // The specification example renders the same checkbox with its attributes
    // in another order and without the slash of a void element
    {.name = "example_280",
     .source = "- [x] foo\n"
               "  - [ ] bar\n"
               "  - [x] baz\n"
               "- [ ] bim\n",
     .expected =
         "<ul>\n"
         "<li><input type=\"checkbox\" checked=\"\" disabled=\"\" /> foo\n"
         "<ul>\n"
         "<li><input type=\"checkbox\" disabled=\"\" /> bar</li>\n"
         "<li><input type=\"checkbox\" checked=\"\" disabled=\"\" /> baz</li>\n"
         "</ul>\n"
         "</li>\n"
         "<li><input type=\"checkbox\" disabled=\"\" /> bim</li>\n"
         "</ul>\n"},
    {.name = "example_281",
     .source = "- foo\n"
               "- bar\n"
               "+ baz\n",
     .expected = "<ul>\n"
                 "<li>foo</li>\n"
                 "<li>bar</li>\n"
                 "</ul>\n"
                 "<ul>\n"
                 "<li>baz</li>\n"
                 "</ul>\n"},
    {.name = "example_282",
     .source = "1. foo\n"
               "2. bar\n"
               "3) baz\n",
     .expected = "<ol>\n"
                 "<li>foo</li>\n"
                 "<li>bar</li>\n"
                 "</ol>\n"
                 "<ol start=\"3\">\n"
                 "<li>baz</li>\n"
                 "</ol>\n"},
    {.name = "example_283",
     .source = "Foo\n"
               "- bar\n"
               "- baz\n",
     .expected = "<p>Foo</p>\n"
                 "<ul>\n"
                 "<li>bar</li>\n"
                 "<li>baz</li>\n"
                 "</ul>\n"},
    {.name = "example_284",
     .source = "The number of windows in my house is\n"
               "14.  The number of doors is 6.\n",
     .expected = "<p>The number of windows in my house is\n"
                 "14.  The number of doors is 6.</p>\n"},
    {.name = "example_285",
     .source = "The number of windows in my house is\n"
               "1.  The number of doors is 6.\n",
     .expected = "<p>The number of windows in my house is</p>\n"
                 "<ol>\n"
                 "<li>The number of doors is 6.</li>\n"
                 "</ol>\n"},
    {.name = "example_286",
     .source = "- foo\n"
               "\n"
               "- bar\n"
               "\n"
               "\n"
               "- baz\n",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>foo</p>\n"
                 "</li>\n"
                 "<li>\n"
                 "<p>bar</p>\n"
                 "</li>\n"
                 "<li>\n"
                 "<p>baz</p>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "example_287",
     .source = "- foo\n"
               "  - bar\n"
               "    - baz\n"
               "\n"
               "\n"
               "      bim\n",
     .expected = "<ul>\n"
                 "<li>foo\n"
                 "<ul>\n"
                 "<li>bar\n"
                 "<ul>\n"
                 "<li>\n"
                 "<p>baz</p>\n"
                 "<p>bim</p>\n"
                 "</li>\n"
                 "</ul>\n"
                 "</li>\n"
                 "</ul>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "example_288",
     .source = "- foo\n"
               "- bar\n"
               "\n"
               "<!-- -->\n"
               "\n"
               "- baz\n"
               "- bim\n",
     .expected = "<ul>\n"
                 "<li>foo</li>\n"
                 "<li>bar</li>\n"
                 "</ul>\n"
                 "<!-- -->\n"
                 "<ul>\n"
                 "<li>baz</li>\n"
                 "<li>bim</li>\n"
                 "</ul>\n"},
    {.name = "example_289",
     .source = "-   foo\n"
               "\n"
               "    notcode\n"
               "\n"
               "-   foo\n"
               "\n"
               "<!-- -->\n"
               "\n"
               "    code\n",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>foo</p>\n"
                 "<p>notcode</p>\n"
                 "</li>\n"
                 "<li>\n"
                 "<p>foo</p>\n"
                 "</li>\n"
                 "</ul>\n"
                 "<!-- -->\n"
                 "<pre><code>code\n"
                 "</code></pre>\n"},
    {.name = "example_290",
     .source = "- a\n"
               " - b\n"
               "  - c\n"
               "   - d\n"
               "  - e\n"
               " - f\n"
               "- g\n",
     .expected = "<ul>\n"
                 "<li>a</li>\n"
                 "<li>b</li>\n"
                 "<li>c</li>\n"
                 "<li>d</li>\n"
                 "<li>e</li>\n"
                 "<li>f</li>\n"
                 "<li>g</li>\n"
                 "</ul>\n"},
    {.name = "example_291",
     .source = "1. a\n"
               "\n"
               "  2. b\n"
               "\n"
               "   3. c\n",
     .expected = "<ol>\n"
                 "<li>\n"
                 "<p>a</p>\n"
                 "</li>\n"
                 "<li>\n"
                 "<p>b</p>\n"
                 "</li>\n"
                 "<li>\n"
                 "<p>c</p>\n"
                 "</li>\n"
                 "</ol>\n"},
    {.name = "example_292",
     .source = "- a\n"
               " - b\n"
               "  - c\n"
               "   - d\n"
               "    - e\n",
     .expected = "<ul>\n"
                 "<li>a</li>\n"
                 "<li>b</li>\n"
                 "<li>c</li>\n"
                 "<li>d\n"
                 "- e</li>\n"
                 "</ul>\n"},
    {.name = "example_293",
     .source = "1. a\n"
               "\n"
               "  2. b\n"
               "\n"
               "    3. c\n",
     .expected = "<ol>\n"
                 "<li>\n"
                 "<p>a</p>\n"
                 "</li>\n"
                 "<li>\n"
                 "<p>b</p>\n"
                 "</li>\n"
                 "</ol>\n"
                 "<pre><code>3. c\n"
                 "</code></pre>\n"},
    {.name = "example_294",
     .source = "- a\n"
               "- b\n"
               "\n"
               "- c\n",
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
    {.name = "example_295",
     .source = "* a\n"
               "*\n"
               "\n"
               "* c\n",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>a</p>\n"
                 "</li>\n"
                 "<li></li>\n"
                 "<li>\n"
                 "<p>c</p>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "example_296",
     .source = "- a\n"
               "- b\n"
               "\n"
               "  c\n"
               "- d\n",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>a</p>\n"
                 "</li>\n"
                 "<li>\n"
                 "<p>b</p>\n"
                 "<p>c</p>\n"
                 "</li>\n"
                 "<li>\n"
                 "<p>d</p>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "example_297",
     .source = "- a\n"
               "- b\n"
               "\n"
               "  [ref]: /url\n"
               "- d\n",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>a</p>\n"
                 "</li>\n"
                 "<li>\n"
                 "<p>b</p>\n"
                 "</li>\n"
                 "<li>\n"
                 "<p>d</p>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "example_298",
     .source = "- a\n"
               "- ```\n"
               "  b\n"
               "\n"
               "\n"
               "  ```\n"
               "- c\n",
     .expected = "<ul>\n"
                 "<li>a</li>\n"
                 "<li>\n"
                 "<pre><code>b\n"
                 "\n"
                 "\n"
                 "</code></pre>\n"
                 "</li>\n"
                 "<li>c</li>\n"
                 "</ul>\n"},
    {.name = "example_299",
     .source = "- a\n"
               "  - b\n"
               "\n"
               "    c\n"
               "- d\n",
     .expected = "<ul>\n"
                 "<li>a\n"
                 "<ul>\n"
                 "<li>\n"
                 "<p>b</p>\n"
                 "<p>c</p>\n"
                 "</li>\n"
                 "</ul>\n"
                 "</li>\n"
                 "<li>d</li>\n"
                 "</ul>\n"},
    {.name = "example_300",
     .source = "* a\n"
               "  > b\n"
               "  >\n"
               "* c\n",
     .expected = "<ul>\n"
                 "<li>a\n"
                 "<blockquote>\n"
                 "<p>b</p>\n"
                 "</blockquote>\n"
                 "</li>\n"
                 "<li>c</li>\n"
                 "</ul>\n"},
    {.name = "example_301",
     .source = "- a\n"
               "  > b\n"
               "  ```\n"
               "  c\n"
               "  ```\n"
               "- d\n",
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
    {.name = "example_302",
     .source = "- a\n",
     .expected = "<ul>\n"
                 "<li>a</li>\n"
                 "</ul>\n"},
    {.name = "example_303",
     .source = "- a\n"
               "  - b\n",
     .expected = "<ul>\n"
                 "<li>a\n"
                 "<ul>\n"
                 "<li>b</li>\n"
                 "</ul>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "example_304",
     .source = "1. ```\n"
               "   foo\n"
               "   ```\n"
               "\n"
               "   bar\n",
     .expected = "<ol>\n"
                 "<li>\n"
                 "<pre><code>foo\n"
                 "</code></pre>\n"
                 "<p>bar</p>\n"
                 "</li>\n"
                 "</ol>\n"},
    {.name = "example_305",
     .source = "* foo\n"
               "  * bar\n"
               "\n"
               "  baz\n",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>foo</p>\n"
                 "<ul>\n"
                 "<li>bar</li>\n"
                 "</ul>\n"
                 "<p>baz</p>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "example_306",
     .source = "- a\n"
               "  - b\n"
               "  - c\n"
               "\n"
               "- d\n"
               "  - e\n"
               "  - f\n",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<p>a</p>\n"
                 "<ul>\n"
                 "<li>b</li>\n"
                 "<li>c</li>\n"
                 "</ul>\n"
                 "</li>\n"
                 "<li>\n"
                 "<p>d</p>\n"
                 "<ul>\n"
                 "<li>e</li>\n"
                 "<li>f</li>\n"
                 "</ul>\n"
                 "</li>\n"
                 "</ul>\n"},
    {.name = "example_307",
     .source = "`hi`lo`\n",
     .expected = "<p><code>hi</code>lo`</p>\n"}) {
  EXPECT_EQ(sourcemeta::core::markdown_to_html(test_case.source, false),
            test_case.expected);
}
