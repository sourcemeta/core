#include <sourcemeta/core/mustache.h>
#include <sourcemeta/core/test.h>

#include <array>       // std::array
#include <string>      // std::string
#include <string_view> // std::string_view

using MustacheFlatOptions =
    sourcemeta::core::MustacheOptions<sourcemeta::core::MustacheFlatContext>;

static constexpr std::array<std::string_view, 5> FLAT_NAMES{
    {"subject", "markup", "empty", "subject", "a.b"}};
static constexpr std::array<std::string_view, 5> FLAT_VALUES{
    {"world", "<b>&'\"</b>", "", "shadowed", "dotted"}};

static auto render_flat(const std::string_view source,
                        const MustacheFlatOptions &options = {})
    -> std::string {
  const sourcemeta::core::Mustache mustache{source};
  const sourcemeta::core::MustacheBinding<sourcemeta::core::MustacheFlatContext>
      binding{mustache};
  return binding.render(
      sourcemeta::core::MustacheFlatContext{FLAT_NAMES, FLAT_VALUES}, options);
}

struct MustacheFlatRenderCase {
  std::string_view name;
  std::string_view source;
  std::string_view expected;
};

TEST_TABLE(
    MustacheFlatRenderCase,
    {.name = "interpolation",
     .source = "Hello, {{subject}}!",
     .expected = "Hello, world!"},
    {.name = "first_definition_wins",
     .source = "{{subject}}",
     .expected = "world"},
    {.name = "escaped",
     .source = "{{markup}}",
     .expected = "&lt;b&gt;&amp;&#39;&quot;&lt;/b&gt;"},
    {.name = "triple", .source = "{{{markup}}}", .expected = "<b>&'\"</b>"},
    {.name = "ampersand", .source = "{{&markup}}", .expected = "<b>&'\"</b>"},
    {.name = "missing", .source = "({{missing}})", .expected = "()"},
    {.name = "empty_value", .source = "({{empty}})", .expected = "()"},
    {.name = "section_with_value",
     .source = "{{#subject}}yes {{subject}}{{/subject}}",
     .expected = "yes world"},
    {.name = "section_with_empty_value",
     .source = "({{#empty}}yes{{/empty}})",
     .expected = "()"},
    {.name = "section_with_missing_value",
     .source = "({{#missing}}yes{{/missing}})",
     .expected = "()"},
    {.name = "inverted_with_value",
     .source = "({{^subject}}no{{/subject}})",
     .expected = "()"},
    {.name = "inverted_with_empty_value",
     .source = "{{^empty}}no{{/empty}}",
     .expected = "no"},
    {.name = "inverted_with_missing_value",
     .source = "{{^missing}}no{{/missing}}",
     .expected = "no"},
    {.name = "implicit_iterator_in_section",
     .source = "{{#subject}}{{.}}{{/subject}}",
     .expected = "world"},
    {.name = "implicit_iterator_at_root",
     .source = "({{.}})",
     .expected = "()"},
    {.name = "dotted_name_is_never_a_single_key",
     .source = "({{a.b}})",
     .expected = "()"},
    {.name = "dotted_name_through_a_value",
     .source = "({{subject.length}})",
     .expected = "()"}) {
  EXPECT_EQ(render_flat(test_case.source), test_case.expected);
}

TEST(strict_missing) {
  MustacheFlatOptions options;
  options.missing = sourcemeta::core::MustacheMissingPolicy::Error;
  try {
    [[maybe_unused]] const auto result{
        render_flat("{{subject}} {{subjet}}", options)};
    FAIL();
  } catch (const sourcemeta::core::MustacheRenderError &error) {
    EXPECT_EQ(error.name(), "subjet");
  }
}

TEST(strict_accepts_empty_values) {
  MustacheFlatOptions options;
  options.missing = sourcemeta::core::MustacheMissingPolicy::Error;
  EXPECT_EQ(render_flat("({{empty}}{{^empty}}x{{/empty}})", options), "(x)");
}

TEST(no_names) {
  const sourcemeta::core::Mustache mustache{"({{a}})"};
  EXPECT_EQ(sourcemeta::core::mustache_render(
                mustache, sourcemeta::core::MustacheFlatContext{{}, {}}),
            "()");
}
