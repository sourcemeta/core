#include <sourcemeta/core/json.h>
#include <sourcemeta/core/mustache.h>
#include <sourcemeta/core/test.h>

#include <map>         // std::map
#include <string>      // std::string
#include <string_view> // std::string_view

using MustacheJSONBinding =
    sourcemeta::core::MustacheBinding<sourcemeta::core::MustacheJSONContext>;
using MustacheJSONOptions =
    sourcemeta::core::MustacheOptions<sourcemeta::core::MustacheJSONContext>;

static auto render_json(const std::string_view source,
                        const std::string_view data,
                        const MustacheJSONOptions &options = {})
    -> std::string {
  const sourcemeta::core::Mustache mustache{source};
  const auto document{sourcemeta::core::parse_json(data)};
  const MustacheJSONBinding binding{mustache};
  return binding.render(sourcemeta::core::MustacheJSONContext{document},
                        options);
}

static auto resolve_partials(
    const std::map<std::string, MustacheJSONBinding, std::less<>> &bindings)
    -> MustacheJSONOptions {
  MustacheJSONOptions options;
  options.partials =
      [&bindings](const std::string_view name) -> const MustacheJSONBinding * {
    const auto match{bindings.find(name)};
    return match == bindings.end() ? nullptr : &match->second;
  };

  return options;
}

struct MustacheJSONRenderCase {
  std::string_view name;
  std::string_view source;
  std::string_view data;
  std::string_view expected;
};

TEST_TABLE(
    MustacheJSONRenderCase,
    {.name = "string",
     .source = "Hello, {{subject}}!",
     .data = R"({ "subject": "world" })",
     .expected = "Hello, world!"},
    {.name = "escaping_every_special_character",
     .source = "{{value}}",
     .data = R"({ "value": "<a href=\"x\">'&'</a>\u00a0" })",
     .expected = "&lt;a href=&quot;x&quot;&gt;&#39;&amp;&#39;&lt;/a&gt;&nbsp;"},
    {.name = "triple_does_not_escape",
     .source = "{{{value}}}",
     .data = R"({ "value": "<b>&</b>" })",
     .expected = "<b>&</b>"},
    {.name = "ampersand_does_not_escape",
     .source = "{{&value}}",
     .data = R"({ "value": "<b>&</b>" })",
     .expected = "<b>&</b>"},
    {.name = "positive_integer",
     .source = "{{value}}",
     .data = R"({ "value": 85 })",
     .expected = "85"},
    {.name = "negative_integer",
     .source = "{{value}}",
     .data = R"({ "value": -9223372036854775808 })",
     .expected = "-9223372036854775808"},
    {.name = "zero",
     .source = "{{value}}",
     .data = R"({ "value": 0 })",
     .expected = "0"},
    {.name = "real",
     .source = "{{value}}",
     .data = R"({ "value": 1.21 })",
     .expected = "1.21"},
    {.name = "negative_real",
     .source = "{{value}}",
     .data = R"({ "value": -0.5 })",
     .expected = "-0.5"},
    {.name = "real_exponent",
     .source = "{{value}}",
     .data = R"({ "value": 1e300 })",
     .expected = "1e+300"},
    {.name = "decimal",
     .source = "{{value}}",
     .data = R"({ "value": 123456789012345678901234567890 })",
     .expected = "123456789012345678901234567890"},
    {.name = "true",
     .source = "{{value}}",
     .data = R"({ "value": true })",
     .expected = "true"},
    {.name = "false",
     .source = "{{value}}",
     .data = R"({ "value": false })",
     .expected = "false"},
    {.name = "null",
     .source = "({{value}})",
     .data = R"({ "value": null })",
     .expected = "()"},
    {.name = "array_interpolates_empty",
     .source = "({{value}})",
     .data = R"({ "value": [ 1, 2 ] })",
     .expected = "()"},
    {.name = "object_interpolates_empty",
     .source = "({{value}})",
     .data = R"({ "value": { "a": 1 } })",
     .expected = "()"},
    {.name = "missing",
     .source = "({{value}})",
     .data = R"({})",
     .expected = "()"},
    {.name = "root_is_not_an_object",
     .source = "({{value}}{{.}})",
     .data = R"("text")",
     .expected = "(text)"},
    {.name = "dotted",
     .source = "{{a.b.c}}",
     .data = R"({ "a": { "b": { "c": "deep" } } })",
     .expected = "deep"},
    {.name = "dotted_through_a_string",
     .source = "({{a.b}})",
     .data = R"({ "a": "text" })",
     .expected = "()"},
    {.name = "dotted_through_an_array",
     .source = "({{a.0}})",
     .data = R"({ "a": [ "x" ] })",
     .expected = "()"},
    {.name = "section_true",
     .source = "{{#value}}yes{{/value}}",
     .data = R"({ "value": true })",
     .expected = "yes"},
    {.name = "section_false",
     .source = "({{#value}}yes{{/value}})",
     .data = R"({ "value": false })",
     .expected = "()"},
    {.name = "section_null",
     .source = "({{#value}}yes{{/value}})",
     .data = R"({ "value": null })",
     .expected = "()"},
    {.name = "section_missing",
     .source = "({{#value}}yes{{/value}})",
     .data = R"({})",
     .expected = "()"},
    {.name = "section_zero_is_truthy",
     .source = "{{#value}}({{.}}){{/value}}",
     .data = R"({ "value": 0 })",
     .expected = "(0)"},
    {.name = "section_empty_string_is_truthy",
     .source = "{{#value}}yes{{/value}}",
     .data = R"({ "value": "" })",
     .expected = "yes"},
    {.name = "section_empty_object_is_truthy",
     .source = "{{#value}}yes{{/value}}",
     .data = R"({ "value": {} })",
     .expected = "yes"},
    {.name = "section_empty_list",
     .source = "({{#value}}yes{{/value}})",
     .data = R"({ "value": [] })",
     .expected = "()"},
    {.name = "section_list_of_objects",
     .source = "{{#items}}<{{name}}>{{/items}}",
     .data = R"({ "items": [ { "name": "a" }, { "name": "b" } ] })",
     .expected = "<a><b>"},
    {.name = "section_list_of_scalars",
     .source = "{{#items}}<{{.}}>{{/items}}",
     .data = R"({ "items": [ 1, "two", true, null ] })",
     .expected = "<1><two><true><>"},
    {.name = "section_list_of_lists",
     .source = "{{#items}}[{{#.}}{{.}}{{/.}}]{{/items}}",
     .data = R"({ "items": [ [ 1, 2 ], [], [ 3 ] ] })",
     .expected = "[12][][3]"},
    {.name = "section_object_pushes_context",
     .source = "{{#person}}{{name}} {{age}}{{/person}}",
     .data = R"({ "person": { "name": "Joe" }, "age": 30 })",
     .expected = "Joe 30"},
    {.name = "section_inner_name_shadows_outer",
     .source = "{{#inner}}{{name}}{{/inner}} {{name}}",
     .data = R"({ "name": "outer", "inner": { "name": "inner" } })",
     .expected = "inner outer"},
    {.name = "section_dotted",
     .source = "{{#a.b}}{{c}}{{/a.b}}",
     .data = R"({ "a": { "b": { "c": "deep" } } })",
     .expected = "deep"},
    {.name = "section_loops_many_times",
     .source = "{{#items}}{{#flag}}+{{/flag}}{{^flag}}-{{/flag}}{{/items}}",
     .data = R"({ "items": [ { "flag": true }, { "flag": false }, {} ] })",
     .expected = "+--"},
    {.name = "section_nested_lists_deeper_than_the_inline_stack",
     .source = "{{#a}}{{#a}}{{#a}}{{#a}}{{#a}}{{#a}}{{#a}}{{#a}}{{#a}}{{#a}}"
               "{{#a}}{{#a}}{{#a}}{{#a}}{{#a}}{{#a}}{{#a}}{{#a}}{{v}}{{/a}}"
               "{{/a}}{{/a}}{{/a}}{{/a}}{{/a}}{{/a}}{{/a}}{{/a}}{{/a}}{{/a}}"
               "{{/a}}{{/a}}{{/a}}{{/a}}{{/a}}{{/a}}{{/a}}",
     .data = R"({ "a": [ 1 ], "v": "x" })",
     .expected = "x"},
    {.name = "inverted_false",
     .source = "{{^value}}no{{/value}}",
     .data = R"({ "value": false })",
     .expected = "no"},
    {.name = "inverted_null",
     .source = "{{^value}}no{{/value}}",
     .data = R"({ "value": null })",
     .expected = "no"},
    {.name = "inverted_missing",
     .source = "{{^value}}no{{/value}}",
     .data = R"({})",
     .expected = "no"},
    {.name = "inverted_empty_list",
     .source = "{{^value}}no{{/value}}",
     .data = R"({ "value": [] })",
     .expected = "no"},
    {.name = "inverted_does_not_push_context",
     .source = "{{^value}}{{.}}{{/value}}",
     .data = R"({ "value": [] })",
     .expected = ""},
    {.name = "inverted_non_empty_list",
     .source = "({{^value}}no{{/value}})",
     .data = R"({ "value": [ 1 ] })",
     .expected = "()"},
    {.name = "inverted_zero",
     .source = "({{^value}}no{{/value}})",
     .data = R"({ "value": 0 })",
     .expected = "()"},
    {.name = "inverted_inside_list",
     .source = "{{#items}}{{^.}}empty{{/.}}{{/items}}",
     .data = R"({ "items": [ [], [ 1 ], [] ] })",
     .expected = "emptyempty"},
    {.name = "standalone_lines_removed",
     .source = "<ul>\n  {{#items}}\n  <li>{{.}}</li>\n  {{/items}}\n</ul>\n",
     .data = R"({ "items": [ "a", "b" ] })",
     .expected = "<ul>\n  <li>a</li>\n  <li>b</li>\n</ul>\n"}) {
  EXPECT_EQ(render_json(test_case.source, test_case.data), test_case.expected);
}

TEST(appends_to_an_existing_output) {
  const sourcemeta::core::Mustache mustache{"{{a}}!"};
  const auto document{sourcemeta::core::parse_json(R"({ "a": "x" })")};
  const MustacheJSONBinding binding{mustache};
  std::string output{"prefix:"};
  binding.render(sourcemeta::core::MustacheJSONContext{document}, output);
  binding.render(sourcemeta::core::MustacheJSONContext{document}, output);
  EXPECT_EQ(output, "prefix:x!x!");
}

TEST(binding_renders_different_documents) {
  const sourcemeta::core::Mustache mustache{"{{#a}}{{b}}{{/a}}"};
  const MustacheJSONBinding binding{mustache};
  const auto first{sourcemeta::core::parse_json(R"({ "a": { "b": 1 } })")};
  const auto second{
      sourcemeta::core::parse_json(R"({ "a": [ { "b": 2 }, { "b": 3 } ] })")};
  EXPECT_EQ(binding.render(sourcemeta::core::MustacheJSONContext{first}), "1");
  EXPECT_EQ(binding.render(sourcemeta::core::MustacheJSONContext{second}),
            "23");
  EXPECT_TRUE(&binding.source() == &mustache);
}

TEST(free_function) {
  const sourcemeta::core::Mustache mustache{"Hello, {{subject}}!"};
  const auto document{
      sourcemeta::core::parse_json(R"({ "subject": "world" })")};
  EXPECT_EQ(sourcemeta::core::mustache_render(
                mustache, sourcemeta::core::MustacheJSONContext{document}),
            "Hello, world!");
}

TEST(write_number_integer) {
  std::string output{"x"};
  sourcemeta::core::mustache_write_number(sourcemeta::core::JSON{-42}, output);
  EXPECT_EQ(output, "x-42");
}

TEST(write_number_real) {
  std::string output;
  sourcemeta::core::mustache_write_number(sourcemeta::core::JSON{0.1}, output);
  EXPECT_EQ(output, "0.1");
}

TEST(write_number_integral_real) {
  std::string output;
  sourcemeta::core::mustache_write_number(sourcemeta::core::JSON{2.0}, output);
  EXPECT_EQ(output, "2");
}

struct MustacheJSONStrictCase {
  std::string_view name;
  std::string_view source;
  std::string_view data;
  std::string_view missing;
};

TEST_TABLE(MustacheJSONStrictCase,
           {.name = "strict_interpolation",
            .source = "{{a}} {{missing}}",
            .data = R"({ "a": 1 })",
            .missing = "missing"},
           {.name = "strict_unescaped",
            .source = "{{{missing}}}",
            .data = R"({})",
            .missing = "missing"},
           {.name = "strict_section",
            .source = "{{#missing}}x{{/missing}}",
            .data = R"({})",
            .missing = "missing"},
           {.name = "strict_inverted",
            .source = "{{^missing}}x{{/missing}}",
            .data = R"({})",
            .missing = "missing"},
           {.name = "strict_dotted_first_segment",
            .source = "{{missing.b}}",
            .data = R"({})",
            .missing = "missing.b"},
           {.name = "strict_dotted_broken_chain",
            .source = "{{a.missing}}",
            .data = R"({ "a": {} })",
            .missing = "a.missing"},
           {.name = "strict_dotted_through_a_scalar",
            .source = "{{a.b}}",
            .data = R"({ "a": 1 })",
            .missing = "a.b"},
           {.name = "strict_inside_a_section",
            .source = "{{#a}}{{missing}}{{/a}}",
            .data = R"({ "a": [ {} ] })",
            .missing = "missing"},
           {.name = "strict_partial",
            .source = "{{>missing}}",
            .data = R"({})",
            .missing = "missing"}) {
  MustacheJSONOptions options;
  options.missing = sourcemeta::core::MustacheMissingPolicy::Error;
  try {
    [[maybe_unused]] const auto result{
        render_json(test_case.source, test_case.data, options)};
    FAIL();
  } catch (const sourcemeta::core::MustacheRenderError &error) {
    EXPECT_EQ(error.name(), test_case.missing);
  }
}

TEST(strict_message) {
  MustacheJSONOptions options;
  options.missing = sourcemeta::core::MustacheMissingPolicy::Error;
  EXPECT_THROW(render_json("{{missing}}", R"({})", options),
               sourcemeta::core::MustacheRenderError,
               "The template references a name the context does not define");
}

TEST(strict_partial_message) {
  MustacheJSONOptions options;
  options.missing = sourcemeta::core::MustacheMissingPolicy::Error;
  EXPECT_THROW(render_json("{{>missing}}", R"({})", options),
               sourcemeta::core::MustacheRenderError,
               "The template includes a partial that does not exist");
}

TEST(strict_accepts_null_and_false) {
  MustacheJSONOptions options;
  options.missing = sourcemeta::core::MustacheMissingPolicy::Error;
  EXPECT_EQ(render_json("({{a}}{{#b}}x{{/b}}{{^b}}y{{/b}})",
                        R"({ "a": null, "b": false })", options),
            "(y)");
}

TEST(partials_without_resolver_render_empty) {
  EXPECT_EQ(render_json("({{>header}})", R"({})"), "()");
}

TEST(partials_see_the_context_stack) {
  const sourcemeta::core::Mustache item{"<{{name}}:{{title}}>"};
  std::map<std::string, MustacheJSONBinding, std::less<>> bindings;
  bindings.emplace("item", item);
  EXPECT_EQ(render_json("{{#items}}{{>item}}{{/items}}",
                        R"({ "title": "t", "items": [ { "name": "a" },
                                                      { "name": "b" } ] })",
                        resolve_partials(bindings)),
            "<a:t><b:t>");
}

TEST(partial_delimiters_do_not_leak) {
  const sourcemeta::core::Mustache inner{"{{=[ ]=}}[a]"};
  std::map<std::string, MustacheJSONBinding, std::less<>> bindings;
  bindings.emplace("inner", inner);
  EXPECT_EQ(render_json("{{>inner}}{{a}}[a]", R"({ "a": 1 })",
                        resolve_partials(bindings)),
            "11[a]");
}

TEST(partial_recursion_past_maximum_depth) {
  const sourcemeta::core::Mustache loop{"x{{>loop}}"};
  std::map<std::string, MustacheJSONBinding, std::less<>> bindings;
  bindings.emplace("loop", loop);
  auto options{resolve_partials(bindings)};
  options.max_depth = 3;
  try {
    [[maybe_unused]] const auto result{
        render_json("{{>loop}}", R"({})", options)};
    FAIL();
  } catch (const sourcemeta::core::MustacheRenderError &error) {
    EXPECT_STREQ(error.what(),
                 "The partials include one another past the maximum depth");
    EXPECT_EQ(error.name(), "loop");
  }
}

TEST(partial_recursion_within_maximum_depth) {
  const sourcemeta::core::Mustache node{
      "{{name}}{{#children}}({{>node}}){{/children}}"};
  std::map<std::string, MustacheJSONBinding, std::less<>> bindings;
  bindings.emplace("node", node);
  EXPECT_EQ(render_json("{{>node}}",
                        R"({ "name": "a", "children": [
                          { "name": "b", "children": [ { "name": "c", "children": [] } ] },
                          { "name": "d", "children": [] } ] })",
                        resolve_partials(bindings)),
            "a(b(c))(d)");
}

TEST(partial_indentation_skips_empty_lines) {
  const sourcemeta::core::Mustache partial{"a\n\nb\r\n\r\nc\n"};
  std::map<std::string, MustacheJSONBinding, std::less<>> bindings;
  bindings.emplace("partial", partial);
  EXPECT_EQ(
      render_json("  {{>partial}}\nend", R"({})", resolve_partials(bindings)),
      "  a\n\n  b\r\n\r\n  c\nend");
}

TEST(partial_indentation_before_a_tag_line) {
  const sourcemeta::core::Mustache partial{"{{a}}\n{{#b}}\n{{c}}{{/b}}\n"};
  std::map<std::string, MustacheJSONBinding, std::less<>> bindings;
  bindings.emplace("partial", partial);
  EXPECT_EQ(render_json("  {{>partial}}\n", R"({ "a": 1, "b": true, "c": 2 })",
                        resolve_partials(bindings)),
            "  1\n  2\n");
}

TEST(partial_indentation_on_an_empty_interpolation_line) {
  const sourcemeta::core::Mustache partial{"{{missing}}\nx"};
  std::map<std::string, MustacheJSONBinding, std::less<>> bindings;
  bindings.emplace("partial", partial);
  EXPECT_EQ(render_json("  {{>partial}}", R"({})", resolve_partials(bindings)),
            "  \n  x");
}

TEST(partial_indentation_accumulates) {
  const sourcemeta::core::Mustache outer{"o\n  {{>inner}}\no\n"};
  const sourcemeta::core::Mustache inner{"i\ni\n"};
  std::map<std::string, MustacheJSONBinding, std::less<>> bindings;
  bindings.emplace("outer", outer);
  bindings.emplace("inner", inner);
  EXPECT_EQ(render_json("  {{>outer}}\n", R"({})", resolve_partials(bindings)),
            "  o\n    i\n    i\n  o\n");
}

TEST(partial_inline_inside_indented_partial_is_not_indented) {
  const sourcemeta::core::Mustache outer{"o {{>inner}}\n"};
  const sourcemeta::core::Mustache inner{"i\ni"};
  std::map<std::string, MustacheJSONBinding, std::less<>> bindings;
  bindings.emplace("outer", outer);
  bindings.emplace("inner", inner);
  EXPECT_EQ(render_json("  {{>outer}}\n", R"({})", resolve_partials(bindings)),
            "  o i\ni\n");
}

TEST(partial_indentation_resumes_after_return) {
  const sourcemeta::core::Mustache outer{"{{>inner}}\nafter\n"};
  const sourcemeta::core::Mustache inner{"i\n"};
  std::map<std::string, MustacheJSONBinding, std::less<>> bindings;
  bindings.emplace("outer", outer);
  bindings.emplace("inner", inner);
  EXPECT_EQ(render_json("  {{>outer}}\n", R"({})", resolve_partials(bindings)),
            "  i\n  after\n");
}
