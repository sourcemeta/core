#include <sourcemeta/core/mustache.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

static constexpr auto
feature_bit(const sourcemeta::core::MustacheFeature feature)
    -> unsigned long long {
  return 1ULL << static_cast<unsigned long long>(feature);
}

struct MustacheFeaturesCase {
  std::string_view name;
  std::string_view source;
  unsigned long long expected;
};

TEST_TABLE(
    MustacheFeaturesCase, {.name = "empty", .source = "", .expected = 0},
    {.name = "literal",
     .source = "text",
     .expected = feature_bit(sourcemeta::core::MustacheFeature::Literal)},
    {.name = "interpolation",
     .source = "{{a}}",
     .expected = feature_bit(sourcemeta::core::MustacheFeature::Interpolation)},
    {.name = "triple",
     .source = "{{{a}}}",
     .expected = feature_bit(
         sourcemeta::core::MustacheFeature::InterpolationUnescaped)},
    {.name = "ampersand",
     .source = "{{&a}}",
     .expected = feature_bit(
         sourcemeta::core::MustacheFeature::InterpolationUnescaped)},
    {.name = "dotted_name",
     .source = "{{a.b}}",
     .expected = feature_bit(sourcemeta::core::MustacheFeature::Interpolation) |
                 feature_bit(sourcemeta::core::MustacheFeature::DottedName)},
    {.name = "dotted_name_in_section",
     .source = "{{#a.b}}{{/a.b}}",
     .expected = feature_bit(sourcemeta::core::MustacheFeature::Section) |
                 feature_bit(sourcemeta::core::MustacheFeature::DottedName)},
    {.name = "implicit_iterator",
     .source = "{{.}}",
     .expected =
         feature_bit(sourcemeta::core::MustacheFeature::Interpolation) |
         feature_bit(sourcemeta::core::MustacheFeature::ImplicitIterator)},
    {.name = "section",
     .source = "{{#a}}{{/a}}",
     .expected = feature_bit(sourcemeta::core::MustacheFeature::Section)},
    {.name = "inverted_section",
     .source = "{{^a}}{{/a}}",
     .expected =
         feature_bit(sourcemeta::core::MustacheFeature::InvertedSection)},
    {.name = "comment",
     .source = "{{! a }}",
     .expected = feature_bit(sourcemeta::core::MustacheFeature::Comment)},
    {.name = "delimiters",
     .source = "{{=<% %>=}}",
     .expected = feature_bit(sourcemeta::core::MustacheFeature::Delimiters)},
    {.name = "partial",
     .source = "{{>a}}",
     .expected = feature_bit(sourcemeta::core::MustacheFeature::Partial)},
    {.name = "blaze_profile",
     .source = "The {{&subject}} {{#plural}}are{{/plural}}{{^plural}}is"
               "{{/plural}} invalid",
     .expected =
         feature_bit(sourcemeta::core::MustacheFeature::Literal) |
         feature_bit(
             sourcemeta::core::MustacheFeature::InterpolationUnescaped) |
         feature_bit(sourcemeta::core::MustacheFeature::Section) |
         feature_bit(sourcemeta::core::MustacheFeature::InvertedSection)}) {
  const sourcemeta::core::Mustache mustache{test_case.source};
  EXPECT_EQ(mustache.features().to_ullong(), test_case.expected);
}
