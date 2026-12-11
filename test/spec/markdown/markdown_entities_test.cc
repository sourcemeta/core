#include <sourcemeta/core/markdown.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

struct Entity {
  std::string_view name;
  std::string_view source;
  std::string_view expected;
};

TEST_TABLE(
    Entity,
    {.name = "html_entity_named",
     .source = "&copy; 2025",
     .expected = "<p>\xC2\xA9 2025</p>\n"},
    {.name = "html_entity_numeric",
     .source = "&#169; 2025",
     .expected = "<p>\xC2\xA9 2025</p>\n"},
    {.name = "entity_named_references",
     .source = "&lt; &gt; &quot; &apos; &euro; &hellip;\n&rightarrow; "
               "&NotNestedLessLess; &bigstar;",
     .expected = "<p>&lt; &gt; &quot; &#39; \xe2\x82\xac \xe2\x80\xa6\n"
                 "\xe2\x86\x92 \xe2\xaa\xa1\xcc\xb8 \xe2\x98\x85</p>\n"},
    {.name = "entity_decimal_references",
     .source = "&#65; &#8364; &#128512;",
     .expected = "<p>A \xe2\x82\xac \xf0\x9f\x98\x80</p>\n"},
    {.name = "entity_hexadecimal_references",
     .source = "&#x41; &#X20AC; &#x1F600;",
     .expected = "<p>A \xe2\x82\xac \xf0\x9f\x98\x80</p>\n"},
    {.name = "entity_invalid_references_are_literal",
     .source =
         "&euro &y; &#z; &#xz;\n&#12345678;\n&#x1234567;\n&NotARealEntity;",
     .expected = "<p>&amp;euro &amp;y; &amp;#z; &amp;#xz;\n"
                 "&amp;#12345678;\n"
                 "&amp;#x1234567;\n"
                 "&amp;NotARealEntity;</p>\n"},
    {.name = "entity_without_semicolon_is_literal",
     .source = "&amp",
     .expected = "<p>&amp;amp</p>\n"},
    {.name = "entity_unknown_name_is_literal",
     .source = "&notreal;",
     .expected = "<p>&amp;notreal;</p>\n"},
    {.name = "entity_code_point_beyond_unicode_range",
     .source = "&#x110000;",
     .expected = "<p>\xef\xbf\xbd</p>\n"},
    {.name = "entity_surrogate_code_point",
     .source = "&#56320;",
     .expected = "<p>\xef\xbf\xbd</p>\n"},
    {.name = "entity_in_link_destination_and_title",
     .source = "[docs](/caf&eacute; 'caf&eacute;')",
     .expected =
         "<p><a href=\"/caf%C3%A9\" title=\"caf\xc3\xa9\">docs</a></p>\n"},
    {.name = "entity_in_reference_definition",
     .source = "[docs]\n\n[docs]: /caf&eacute; 'caf&eacute;'",
     .expected =
         "<p><a href=\"/caf%C3%A9\" title=\"caf\xc3\xa9\">docs</a></p>\n"},
    {.name = "entity_inside_code_span_is_literal",
     .source = "`&eacute;`",
     .expected = "<p><code>&amp;eacute;</code></p>\n"},
    {.name = "entity_inside_indented_code_is_literal",
     .source = "    &eacute;&amp;",
     .expected = "<pre><code>&amp;eacute;&amp;amp;\n"
                 "</code></pre>\n"},
    {.name = "entity_cannot_create_emphasis",
     .source = "&#95;word&#95;",
     .expected = "<p>_word_</p>\n"},
    {.name = "entity_cannot_create_list",
     .source = "&#45; item",
     .expected = "<p>- item</p>\n"},
    {.name = "entity_newline_is_not_line_break",
     .source = "one&#xA;two",
     .expected = "<p>one\n"
                 "two</p>\n"},
    {.name = "entity_tabs_are_not_indentation",
     .source = "&#x9;&#x9;code",
     .expected = "<p>\t\tcode</p>\n"},
    {.name = "entity_quotes_do_not_delimit_link_title",
     .source = "[docs](/manual &#34;Title&#34;)",
     .expected = "<p>[docs](/manual &quot;Title&quot;)</p>\n"},
    {.name = "entity_nonentities",
     .source = "&nbsp &x; &#; "
               "&#x;\n&#87654321;\n&#abcdef0;\n&ThisIsNotDefined; &hi?;",
     .expected = "<p>&amp;nbsp &amp;x; &amp;#; &amp;#x;\n"
                 "&amp;#87654321;\n"
                 "&amp;#abcdef0;\n"
                 "&amp;ThisIsNotDefined; &amp;hi?;</p>\n"},
    {.name = "entity_seven_decimal_digits_and_six_hexadecimal_digits",
     .source = "&#0000065; &#x000041;",
     .expected = "<p>A A</p>\n"},
    // Two entity references in a row decode into the string store rather than
    // into the input, and the store hands out adjacent runs, so the two
    // literals look like one contiguous view without being part of the document
    // content. Merging them by extending the first over the second is only
    // sound inside the content
    {.name = "two_adjacent_entities_merge_into_one_text_node",
     .source = "&copy;&copy;",
     .expected = "<p>\xc2\xa9\xc2\xa9</p>\n"}) {
  EXPECT_EQ(sourcemeta::core::markdown_to_html(test_case.source),
            test_case.expected);
}
