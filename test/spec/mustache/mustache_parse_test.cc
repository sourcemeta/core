#include <sourcemeta/core/mustache.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

#define EXPECT_MUSTACHE_TOKEN(mustache, index, expected_type,                  \
                              expected_standalone, expected_name,              \
                              expected_jump)                                   \
  EXPECT_TRUE((mustache).at(index).type ==                                     \
              sourcemeta::core::MustacheTokenType::expected_type);             \
  EXPECT_EQ((mustache).at(index).standalone, expected_standalone);             \
  EXPECT_EQ((mustache).at(index).name, expected_name);                         \
  EXPECT_EQ((mustache).at(index).jump, expected_jump)

#define EXPECT_MUSTACHE_LITERAL(mustache, index, expected_text)                \
  EXPECT_TRUE((mustache).at(index).type ==                                     \
              sourcemeta::core::MustacheTokenType::Literal);                   \
  EXPECT_EQ((mustache).text((mustache).at(index)), expected_text)

TEST(interpolation) {
  const sourcemeta::core::Mustache mustache{"Hello, {{subject}}!"};
  EXPECT_EQ(mustache.size(), 3);
  EXPECT_MUSTACHE_LITERAL(mustache, 0, "Hello, ");
  EXPECT_MUSTACHE_TOKEN(mustache, 1, Interpolation, false, 0, 0);
  EXPECT_MUSTACHE_LITERAL(mustache, 2, "!");
  EXPECT_EQ(mustache.names().size(), 1);
  EXPECT_EQ(mustache.name(mustache.names()[0]), "subject");
  EXPECT_EQ(mustache.names()[0].count, 1);
  EXPECT_FALSE(mustache.names()[0].implicit);
  EXPECT_EQ(mustache.segment(mustache.names()[0], 0), "subject");
}

struct MustacheParseSingleTagCase {
  std::string_view name;
  std::string_view source;
  sourcemeta::core::MustacheTokenType type;
  std::string_view tag_name;
};

TEST_TABLE(MustacheParseSingleTagCase,
           {.name = "interpolation_padding",
            .source = "{{  subject \t}}",
            .type = sourcemeta::core::MustacheTokenType::Interpolation,
            .tag_name = "subject"},
           {.name = "interpolation_newline_padding",
            .source = "{{\nsubject\n}}",
            .type = sourcemeta::core::MustacheTokenType::Interpolation,
            .tag_name = "subject"},
           {.name = "triple_mustache",
            .source = "{{{subject}}}",
            .type = sourcemeta::core::MustacheTokenType::InterpolationUnescaped,
            .tag_name = "subject"},
           {.name = "triple_mustache_padding",
            .source = "{{{ subject }}}",
            .type = sourcemeta::core::MustacheTokenType::InterpolationUnescaped,
            .tag_name = "subject"},
           {.name = "ampersand",
            .source = "{{&subject}}",
            .type = sourcemeta::core::MustacheTokenType::InterpolationUnescaped,
            .tag_name = "subject"},
           {.name = "ampersand_padding",
            .source = "{{& subject }}",
            .type = sourcemeta::core::MustacheTokenType::InterpolationUnescaped,
            .tag_name = "subject"},
           {.name = "symbols_in_name",
            .source = "{{a-b_c$d}}",
            .type = sourcemeta::core::MustacheTokenType::Interpolation,
            .tag_name = "a-b_c$d"},
           {.name = "set_delimiters_then_interpolation",
            .source = "{{=<% %>=}}<%a%>",
            .type = sourcemeta::core::MustacheTokenType::Interpolation,
            .tag_name = "a"},
           {.name = "set_delimiters_then_triple",
            .source = "{{=<% %>=}}<%{a}%>",
            .type = sourcemeta::core::MustacheTokenType::InterpolationUnescaped,
            .tag_name = "a"},
           {.name = "set_delimiters_padding",
            .source = "{{= <% %> =}}<%a%>",
            .type = sourcemeta::core::MustacheTokenType::Interpolation,
            .tag_name = "a"},
           {.name = "set_delimiters_standalone",
            .source = "  {{=[ ]=}}  \n[a]",
            .type = sourcemeta::core::MustacheTokenType::Interpolation,
            .tag_name = "a"},
           {.name = "comment_before_interpolation",
            .source = "{{! comment }}{{a}}",
            .type = sourcemeta::core::MustacheTokenType::Interpolation,
            .tag_name = "a"}) {
  const sourcemeta::core::Mustache mustache{test_case.source};
  EXPECT_TRUE(sourcemeta::core::Mustache::is_mustache(test_case.source));
  EXPECT_EQ(mustache.size(), 1);
  EXPECT_TRUE(mustache.at(0).type == test_case.type);
  EXPECT_FALSE(mustache.at(0).standalone);
  EXPECT_EQ(mustache.at(0).name, 0);
  EXPECT_EQ(mustache.at(0).jump, 0);
  EXPECT_EQ(mustache.names().size(), 1);
  EXPECT_EQ(mustache.name(mustache.names()[0]), test_case.tag_name);
}

TEST(interpolation_is_never_standalone) {
  const sourcemeta::core::Mustache mustache{"  {{subject}}\n"};
  EXPECT_EQ(mustache.size(), 3);
  EXPECT_MUSTACHE_LITERAL(mustache, 0, "  ");
  EXPECT_MUSTACHE_TOKEN(mustache, 1, Interpolation, false, 0, 0);
  EXPECT_MUSTACHE_LITERAL(mustache, 2, "\n");
}

TEST(dotted_name) {
  const sourcemeta::core::Mustache mustache{"{{a.bc.d}}"};
  EXPECT_EQ(mustache.size(), 1);
  EXPECT_EQ(mustache.names().size(), 1);
  const auto &name{mustache.names()[0]};
  EXPECT_EQ(mustache.name(name), "a.bc.d");
  EXPECT_EQ(name.first, 0);
  EXPECT_EQ(name.count, 3);
  EXPECT_FALSE(name.implicit);
  EXPECT_EQ(mustache.segment(name, 0), "a");
  EXPECT_EQ(mustache.segment(name, 1), "bc");
  EXPECT_EQ(mustache.segment(name, 2), "d");
  EXPECT_EQ(mustache.segments().size(), 3);
}

TEST(implicit_iterator) {
  const sourcemeta::core::Mustache mustache{"{{.}}"};
  EXPECT_EQ(mustache.size(), 1);
  EXPECT_MUSTACHE_TOKEN(mustache, 0, Interpolation, false, 0, 0);
  const auto &name{mustache.names()[0]};
  EXPECT_EQ(mustache.name(name), ".");
  EXPECT_EQ(name.count, 0);
  EXPECT_TRUE(name.implicit);
  EXPECT_EQ(mustache.segments().size(), 0);
}

TEST(names_are_deduplicated) {
  const sourcemeta::core::Mustache mustache{"{{a}}{{b.c}}{{&a}}{{b.c}}"};
  EXPECT_EQ(mustache.size(), 4);
  EXPECT_MUSTACHE_TOKEN(mustache, 0, Interpolation, false, 0, 0);
  EXPECT_MUSTACHE_TOKEN(mustache, 1, Interpolation, false, 1, 0);
  EXPECT_MUSTACHE_TOKEN(mustache, 2, InterpolationUnescaped, false, 0, 0);
  EXPECT_MUSTACHE_TOKEN(mustache, 3, Interpolation, false, 1, 0);
  EXPECT_EQ(mustache.names().size(), 2);
  EXPECT_EQ(mustache.name(mustache.names()[0]), "a");
  EXPECT_EQ(mustache.name(mustache.names()[1]), "b.c");
  EXPECT_EQ(mustache.names()[1].first, 1);
  EXPECT_EQ(mustache.segments().size(), 3);
}

TEST(section) {
  const sourcemeta::core::Mustache mustache{"{{#a}}x{{/a}}"};
  EXPECT_EQ(mustache.size(), 3);
  EXPECT_MUSTACHE_TOKEN(mustache, 0, SectionBegin, false, 0, 3);
  EXPECT_MUSTACHE_LITERAL(mustache, 1, "x");
  EXPECT_MUSTACHE_TOKEN(mustache, 2, SectionEnd, false, 0, 0);
  EXPECT_EQ(mustache.names().size(), 1);
}

TEST(inverted_section) {
  const sourcemeta::core::Mustache mustache{"{{^a}}x{{/a}}"};
  EXPECT_EQ(mustache.size(), 3);
  EXPECT_MUSTACHE_TOKEN(mustache, 0, InvertedBegin, false, 0, 3);
  EXPECT_MUSTACHE_LITERAL(mustache, 1, "x");
  EXPECT_MUSTACHE_TOKEN(mustache, 2, SectionEnd, false, 0, 0);
}

TEST(empty_section) {
  const sourcemeta::core::Mustache mustache{"{{#a}}{{/a}}"};
  EXPECT_EQ(mustache.size(), 2);
  EXPECT_MUSTACHE_TOKEN(mustache, 0, SectionBegin, false, 0, 2);
  EXPECT_MUSTACHE_TOKEN(mustache, 1, SectionEnd, false, 0, 0);
}

TEST(nested_sections) {
  const sourcemeta::core::Mustache mustache{
      "{{#a}}{{^b}}{{c}}{{/b}}{{#c}}{{/c}}{{/a}}"};
  EXPECT_EQ(mustache.size(), 7);
  EXPECT_MUSTACHE_TOKEN(mustache, 0, SectionBegin, false, 0, 7);
  EXPECT_MUSTACHE_TOKEN(mustache, 1, InvertedBegin, false, 1, 4);
  EXPECT_MUSTACHE_TOKEN(mustache, 2, Interpolation, false, 2, 0);
  EXPECT_MUSTACHE_TOKEN(mustache, 3, SectionEnd, false, 1, 1);
  EXPECT_MUSTACHE_TOKEN(mustache, 4, SectionBegin, false, 2, 6);
  EXPECT_MUSTACHE_TOKEN(mustache, 5, SectionEnd, false, 2, 4);
  EXPECT_MUSTACHE_TOKEN(mustache, 6, SectionEnd, false, 0, 0);
}

TEST(standalone_section_lines) {
  const sourcemeta::core::Mustache mustache{"a\n  {{#b}}\t\nc\n{{/b}}\nd"};
  EXPECT_EQ(mustache.size(), 5);
  EXPECT_MUSTACHE_LITERAL(mustache, 0, "a\n");
  EXPECT_MUSTACHE_TOKEN(mustache, 1, SectionBegin, true, 0, 4);
  EXPECT_MUSTACHE_LITERAL(mustache, 2, "c\n");
  EXPECT_MUSTACHE_TOKEN(mustache, 3, SectionEnd, true, 0, 1);
  EXPECT_MUSTACHE_LITERAL(mustache, 4, "d");
}

TEST(standalone_crlf) {
  const sourcemeta::core::Mustache mustache{"a\r\n{{#b}}\r\n{{/b}}\r\nc"};
  EXPECT_EQ(mustache.size(), 4);
  EXPECT_MUSTACHE_LITERAL(mustache, 0, "a\r\n");
  EXPECT_MUSTACHE_TOKEN(mustache, 1, SectionBegin, true, 0, 3);
  EXPECT_MUSTACHE_TOKEN(mustache, 2, SectionEnd, true, 0, 1);
  EXPECT_MUSTACHE_LITERAL(mustache, 3, "c");
}

TEST(standalone_at_end_without_newline) {
  const sourcemeta::core::Mustache mustache{"a\n  {{! comment }}  "};
  EXPECT_EQ(mustache.size(), 1);
  EXPECT_MUSTACHE_LITERAL(mustache, 0, "a\n");
}

TEST(two_tags_on_a_line_are_not_standalone) {
  const sourcemeta::core::Mustache mustache{"{{#a}}{{/a}}\n"};
  EXPECT_EQ(mustache.size(), 3);
  EXPECT_MUSTACHE_TOKEN(mustache, 0, SectionBegin, false, 0, 2);
  EXPECT_MUSTACHE_TOKEN(mustache, 1, SectionEnd, false, 0, 0);
  EXPECT_MUSTACHE_LITERAL(mustache, 2, "\n");
}

TEST(tag_after_multiline_comment_is_not_standalone) {
  const sourcemeta::core::Mustache mustache{"{{!\n}} {{#a}}\n{{/a}}"};
  EXPECT_EQ(mustache.size(), 4);
  EXPECT_MUSTACHE_LITERAL(mustache, 0, " ");
  EXPECT_MUSTACHE_TOKEN(mustache, 1, SectionBegin, false, 0, 4);
  EXPECT_MUSTACHE_LITERAL(mustache, 2, "\n");
  EXPECT_MUSTACHE_TOKEN(mustache, 3, SectionEnd, true, 0, 1);
}

TEST(comment_produces_no_token) {
  const sourcemeta::core::Mustache mustache{"a{{! b }}c"};
  EXPECT_EQ(mustache.size(), 2);
  EXPECT_MUSTACHE_LITERAL(mustache, 0, "a");
  EXPECT_MUSTACHE_LITERAL(mustache, 1, "c");
  EXPECT_EQ(mustache.names().size(), 0);
}

TEST(comment_ends_at_first_closing_delimiter) {
  const sourcemeta::core::Mustache mustache{"{{! {{a}} }}b"};
  EXPECT_EQ(mustache.size(), 1);
  EXPECT_MUSTACHE_LITERAL(mustache, 0, " }}b");
}

TEST(partial_inline) {
  const sourcemeta::core::Mustache mustache{"a {{> header }} b"};
  EXPECT_EQ(mustache.size(), 3);
  EXPECT_MUSTACHE_LITERAL(mustache, 0, "a ");
  EXPECT_MUSTACHE_TOKEN(mustache, 1, Partial, false, 0, 0);
  EXPECT_EQ(mustache.at(1).length, 0);
  EXPECT_EQ(mustache.text(mustache.at(1)), "");
  EXPECT_MUSTACHE_LITERAL(mustache, 2, " b");
  EXPECT_EQ(mustache.partials().size(), 1);
  EXPECT_EQ(mustache.partial(0), "header");
  EXPECT_EQ(mustache.names().size(), 0);
}

TEST(partial_standalone_indentation) {
  const sourcemeta::core::Mustache mustache{"x\n \t{{>p}}\ny"};
  EXPECT_EQ(mustache.size(), 3);
  EXPECT_MUSTACHE_LITERAL(mustache, 0, "x\n");
  EXPECT_MUSTACHE_TOKEN(mustache, 1, Partial, true, 0, 0);
  EXPECT_EQ(mustache.text(mustache.at(1)), " \t");
  EXPECT_MUSTACHE_LITERAL(mustache, 2, "y");
}

TEST(partials_are_deduplicated) {
  const sourcemeta::core::Mustache mustache{"{{>a}}{{>b}}{{>a}}"};
  EXPECT_EQ(mustache.size(), 3);
  EXPECT_MUSTACHE_TOKEN(mustache, 0, Partial, false, 0, 0);
  EXPECT_MUSTACHE_TOKEN(mustache, 1, Partial, false, 1, 0);
  EXPECT_MUSTACHE_TOKEN(mustache, 2, Partial, false, 0, 0);
  EXPECT_EQ(mustache.partials().size(), 2);
  EXPECT_EQ(mustache.partial(0), "a");
  EXPECT_EQ(mustache.partial(1), "b");
}

TEST(partial_name_is_not_split) {
  const sourcemeta::core::Mustache mustache{"{{>a.b}}"};
  EXPECT_EQ(mustache.partial(0), "a.b");
  EXPECT_EQ(mustache.segments().size(), 0);
}

TEST(set_delimiters) {
  const sourcemeta::core::Mustache mustache{"{{=<% %>=}}<%a%>{{b}}"};
  EXPECT_EQ(mustache.size(), 2);
  EXPECT_MUSTACHE_TOKEN(mustache, 0, Interpolation, false, 0, 0);
  EXPECT_MUSTACHE_LITERAL(mustache, 1, "{{b}}");
  EXPECT_EQ(mustache.name(mustache.names()[0]), "a");
}

TEST(set_delimiters_back) {
  const sourcemeta::core::Mustache mustache{"{{=| |=}}|a||={{ }}=|{{b}}"};
  EXPECT_EQ(mustache.size(), 2);
  EXPECT_MUSTACHE_TOKEN(mustache, 0, Interpolation, false, 0, 0);
  EXPECT_MUSTACHE_TOKEN(mustache, 1, Interpolation, false, 1, 0);
  EXPECT_EQ(mustache.name(mustache.names()[1]), "b");
}

TEST(single_brace_is_literal) {
  const sourcemeta::core::Mustache mustache{"{a} }} {"};
  EXPECT_EQ(mustache.size(), 1);
  EXPECT_MUSTACHE_LITERAL(mustache, 0, "{a} }} {");
}
