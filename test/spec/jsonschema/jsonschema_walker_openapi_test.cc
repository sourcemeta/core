#include <sourcemeta/core/jsonschema.h>
#include <sourcemeta/core/test.h>

#include <algorithm>   // std::ranges::equal
#include <array>       // std::to_array
#include <string_view> // std::string_view
#include <variant>     // std::holds_alternative, std::get

#define EXPECT_VOCABULARY_KNOWN(vocabulary_value, expected_known)              \
  EXPECT_TRUE(                                                                 \
      std::holds_alternative<sourcemeta::core::SchemaVocabularies::Known>(     \
          (vocabulary_value)));                                                \
  EXPECT_EQ(std::get<sourcemeta::core::SchemaVocabularies::Known>(             \
                (vocabulary_value)),                                           \
            sourcemeta::core::SchemaVocabularies::Known::expected_known)

// NOLINTBEGIN(cert-err58-cpp,bugprone-throwing-static-initialization)
static const sourcemeta::core::SchemaVocabularies VOCABULARIES_OPENAPI_3_1{
    {"https://json-schema.org/draft/2020-12/vocab/core", true},
    {"https://spec.openapis.org/oas/3.1/vocab/base", true}};

static const sourcemeta::core::SchemaVocabularies VOCABULARIES_OPENAPI_3_2{
    {"https://json-schema.org/draft/2020-12/vocab/core", true},
    {"https://spec.openapis.org/oas/3.2/vocab/base", true}};

static const sourcemeta::core::SchemaVocabularies
    VOCABULARIES_OPENAPI_3_1_FORMAT_ANNOTATION{
        {"https://json-schema.org/draft/2020-12/vocab/core", true},
        {"https://json-schema.org/draft/2020-12/vocab/format-annotation", true},
        {"https://spec.openapis.org/oas/3.1/vocab/base", true}};

static const sourcemeta::core::SchemaVocabularies
    VOCABULARIES_OPENAPI_3_1_FORMAT_ASSERTION{
        {"https://json-schema.org/draft/2020-12/vocab/core", true},
        {"https://json-schema.org/draft/2020-12/vocab/format-assertion", true},
        {"https://spec.openapis.org/oas/3.1/vocab/base", true}};

static const sourcemeta::core::SchemaVocabularies
    VOCABULARIES_OPENAPI_3_2_FORMAT_ANNOTATION{
        {"https://json-schema.org/draft/2020-12/vocab/core", true},
        {"https://json-schema.org/draft/2020-12/vocab/format-annotation", true},
        {"https://spec.openapis.org/oas/3.2/vocab/base", true}};

static const sourcemeta::core::SchemaVocabularies
    VOCABULARIES_OPENAPI_3_2_FORMAT_ASSERTION{
        {"https://json-schema.org/draft/2020-12/vocab/core", true},
        {"https://json-schema.org/draft/2020-12/vocab/format-assertion", true},
        {"https://spec.openapis.org/oas/3.2/vocab/base", true}};

static const sourcemeta::core::SchemaVocabularies VOCABULARIES_OPENAPI_3_0{
    {"tag:spec.openapis.org,2017:oas/3.0/vocab/base", true}};

static const sourcemeta::core::SchemaVocabularies VOCABULARIES_2020_12_CORE{
    {"https://json-schema.org/draft/2020-12/vocab/core", true}};

// NOLINTEND(cert-err58-cpp,bugprone-throwing-static-initialization)
TEST(openapi_3_1_discriminator) {
  const auto &result{sourcemeta::core::schema_walker("discriminator",
                                                     VOCABULARIES_OPENAPI_3_1)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_1_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_1_discriminator_without_vocabulary) {
  const auto &result{sourcemeta::core::schema_walker(
      "discriminator", VOCABULARIES_2020_12_CORE)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_1_xml) {
  const auto &result{
      sourcemeta::core::schema_walker("xml", VOCABULARIES_OPENAPI_3_1)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_1_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_1_xml_without_vocabulary) {
  const auto &result{
      sourcemeta::core::schema_walker("xml", VOCABULARIES_2020_12_CORE)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_1_externalDocs) {
  const auto &result{sourcemeta::core::schema_walker("externalDocs",
                                                     VOCABULARIES_OPENAPI_3_1)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_1_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_1_externalDocs_without_vocabulary) {
  const auto &result{sourcemeta::core::schema_walker(
      "externalDocs", VOCABULARIES_2020_12_CORE)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_1_example) {
  const auto &result{
      sourcemeta::core::schema_walker("example", VOCABULARIES_OPENAPI_3_1)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_1_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_1_example_without_vocabulary) {
  const auto &result{
      sourcemeta::core::schema_walker("example", VOCABULARIES_2020_12_CORE)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_1_format_annotation) {
  const auto &result{sourcemeta::core::schema_walker(
      "format", VOCABULARIES_OPENAPI_3_1_FORMAT_ANNOTATION)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Annotation);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(),
                          JSON_SCHEMA_2020_12_FORMAT_ANNOTATION);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_1_format_assertion) {
  const auto &result{sourcemeta::core::schema_walker(
      "format", VOCABULARIES_OPENAPI_3_1_FORMAT_ASSERTION)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(),
                          JSON_SCHEMA_2020_12_FORMAT_ASSERTION);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_1_format_without_format_vocabulary) {
  const auto &result{
      sourcemeta::core::schema_walker("format", VOCABULARIES_OPENAPI_3_1)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_2_discriminator) {
  const auto &result{sourcemeta::core::schema_walker("discriminator",
                                                     VOCABULARIES_OPENAPI_3_2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_2_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_2_discriminator_without_vocabulary) {
  const auto &result{sourcemeta::core::schema_walker(
      "discriminator", VOCABULARIES_2020_12_CORE)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_2_xml) {
  const auto &result{
      sourcemeta::core::schema_walker("xml", VOCABULARIES_OPENAPI_3_2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_2_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_2_xml_without_vocabulary) {
  const auto &result{
      sourcemeta::core::schema_walker("xml", VOCABULARIES_2020_12_CORE)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_2_externalDocs) {
  const auto &result{sourcemeta::core::schema_walker("externalDocs",
                                                     VOCABULARIES_OPENAPI_3_2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_2_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_2_externalDocs_without_vocabulary) {
  const auto &result{sourcemeta::core::schema_walker(
      "externalDocs", VOCABULARIES_2020_12_CORE)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_2_example) {
  const auto &result{
      sourcemeta::core::schema_walker("example", VOCABULARIES_OPENAPI_3_2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_2_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_2_example_without_vocabulary) {
  const auto &result{
      sourcemeta::core::schema_walker("example", VOCABULARIES_2020_12_CORE)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_2_format_annotation) {
  const auto &result{sourcemeta::core::schema_walker(
      "format", VOCABULARIES_OPENAPI_3_2_FORMAT_ANNOTATION)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Annotation);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(),
                          JSON_SCHEMA_2020_12_FORMAT_ANNOTATION);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_2_format_assertion) {
  const auto &result{sourcemeta::core::schema_walker(
      "format", VOCABULARIES_OPENAPI_3_2_FORMAT_ASSERTION)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(),
                          JSON_SCHEMA_2020_12_FORMAT_ASSERTION);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_2_format_without_format_vocabulary) {
  const auto &result{
      sourcemeta::core::schema_walker("format", VOCABULARIES_OPENAPI_3_2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_title) {
  const auto &result{
      sourcemeta::core::schema_walker("title", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Comment);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_description) {
  const auto &result{
      sourcemeta::core::schema_walker("description", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Comment);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_default) {
  const auto &result{
      sourcemeta::core::schema_walker("default", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Comment);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_deprecated) {
  const auto &result{
      sourcemeta::core::schema_walker("deprecated", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Comment);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_readOnly) {
  const auto &result{
      sourcemeta::core::schema_walker("readOnly", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Comment);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_writeOnly) {
  const auto &result{
      sourcemeta::core::schema_walker("writeOnly", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Comment);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_multipleOf) {
  const auto &result{
      sourcemeta::core::schema_walker("multipleOf", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Integer,
                                        sourcemeta::core::JSON::Type::Real}));
}

TEST(openapi_3_0_maximum) {
  const auto &result{
      sourcemeta::core::schema_walker("maximum", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Integer,
                                        sourcemeta::core::JSON::Type::Real}));
}

TEST(openapi_3_0_exclusiveMaximum) {
  const auto &result{sourcemeta::core::schema_walker("exclusiveMaximum",
                                                     VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Integer,
                                        sourcemeta::core::JSON::Type::Real}));
}

TEST(openapi_3_0_minimum) {
  const auto &result{
      sourcemeta::core::schema_walker("minimum", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Integer,
                                        sourcemeta::core::JSON::Type::Real}));
}

TEST(openapi_3_0_exclusiveMinimum) {
  const auto &result{sourcemeta::core::schema_walker("exclusiveMinimum",
                                                     VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Integer,
                                        sourcemeta::core::JSON::Type::Real}));
}

TEST(openapi_3_0_maxLength) {
  const auto &result{
      sourcemeta::core::schema_walker("maxLength", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::String}));
}

TEST(openapi_3_0_minLength) {
  const auto &result{
      sourcemeta::core::schema_walker("minLength", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::String}));
}

TEST(openapi_3_0_pattern) {
  const auto &result{
      sourcemeta::core::schema_walker("pattern", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::String}));
}

TEST(openapi_3_0_maxItems) {
  const auto &result{
      sourcemeta::core::schema_walker("maxItems", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Array}));
}

TEST(openapi_3_0_minItems) {
  const auto &result{
      sourcemeta::core::schema_walker("minItems", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Array}));
}

TEST(openapi_3_0_uniqueItems) {
  const auto &result{
      sourcemeta::core::schema_walker("uniqueItems", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Array}));
}

TEST(openapi_3_0_maxProperties) {
  const auto &result{sourcemeta::core::schema_walker("maxProperties",
                                                     VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Object}));
}

TEST(openapi_3_0_minProperties) {
  const auto &result{sourcemeta::core::schema_walker("minProperties",
                                                     VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Object}));
}

TEST(openapi_3_0_required) {
  const auto &result{
      sourcemeta::core::schema_walker("required", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Object}));
}

TEST(openapi_3_0_enum) {
  const auto &result{
      sourcemeta::core::schema_walker("enum", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_nullable) {
  const auto &result{
      sourcemeta::core::schema_walker("nullable", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"type"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_not) {
  const auto &result{
      sourcemeta::core::schema_walker("not", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type,
            sourcemeta::core::SchemaKeywordType::ApplicatorValueInPlaceNegate);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_allOf) {
  const auto &result{
      sourcemeta::core::schema_walker("allOf", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type,
            sourcemeta::core::SchemaKeywordType::ApplicatorElementsInPlace);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_anyOf) {
  const auto &result{
      sourcemeta::core::schema_walker("anyOf", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type,
            sourcemeta::core::SchemaKeywordType::ApplicatorElementsInPlaceSome);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_oneOf) {
  const auto &result{
      sourcemeta::core::schema_walker("oneOf", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type,
            sourcemeta::core::SchemaKeywordType::ApplicatorElementsInPlaceSome);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_items) {
  const auto &result{
      sourcemeta::core::schema_walker("items", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(
      result.type,
      sourcemeta::core::SchemaKeywordType::ApplicatorValueTraverseAnyItem);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Array}));
}

TEST(openapi_3_0_discriminator) {
  const auto &result{sourcemeta::core::schema_walker("discriminator",
                                                     VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_example) {
  const auto &result{
      sourcemeta::core::schema_walker("example", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_externalDocs) {
  const auto &result{sourcemeta::core::schema_walker("externalDocs",
                                                     VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_xml) {
  const auto &result{
      sourcemeta::core::schema_walker("xml", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_format) {
  const auto &result{
      sourcemeta::core::schema_walker("format", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_dollar_ref) {
  const auto &result{
      sourcemeta::core::schema_walker("$ref", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Reference);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_x_definitions) {
  const auto &result{sourcemeta::core::schema_walker("x-definitions",
                                                     VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::LocationMembers);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_type) {
  const auto &result{
      sourcemeta::core::schema_walker("type", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(
      std::ranges::equal(result.order_dependencies,
                         std::to_array<std::string_view>({"properties"})));
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_properties) {
  const auto &result{
      sourcemeta::core::schema_walker("properties", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::
                             ApplicatorMembersTraversePropertyStatic);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(
      std::ranges::equal(result.order_dependencies,
                         std::to_array<std::string_view>({"required"})));
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Object}));
}

TEST(openapi_3_0_additionalProperties_defers_to_static_names_only) {
  const auto &result{sourcemeta::core::schema_walker("additionalProperties",
                                                     VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(
      result.type,
      sourcemeta::core::SchemaKeywordType::ApplicatorValueTraverseSomeProperty);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), OPENAPI_3_0_BASE);
  EXPECT_TRUE(std::ranges::equal(
      result.dependencies, std::to_array<std::string_view>({"properties"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Object}));
}

TEST(openapi_3_0_deprecated_without_vocabulary) {
  const auto &result{
      sourcemeta::core::schema_walker("deprecated", VOCABULARIES_2020_12_CORE)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_readOnly_without_vocabulary) {
  const auto &result{
      sourcemeta::core::schema_walker("readOnly", VOCABULARIES_2020_12_CORE)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_writeOnly_without_vocabulary) {
  const auto &result{
      sourcemeta::core::schema_walker("writeOnly", VOCABULARIES_2020_12_CORE)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_nullable_without_vocabulary) {
  const auto &result{
      sourcemeta::core::schema_walker("nullable", VOCABULARIES_2020_12_CORE)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_discriminator_without_vocabulary) {
  const auto &result{sourcemeta::core::schema_walker(
      "discriminator", VOCABULARIES_2020_12_CORE)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_example_without_vocabulary) {
  const auto &result{
      sourcemeta::core::schema_walker("example", VOCABULARIES_2020_12_CORE)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_externalDocs_without_vocabulary) {
  const auto &result{sourcemeta::core::schema_walker(
      "externalDocs", VOCABULARIES_2020_12_CORE)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_xml_without_vocabulary) {
  const auto &result{
      sourcemeta::core::schema_walker("xml", VOCABULARIES_2020_12_CORE)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_x_definitions_without_vocabulary) {
  const auto &result{sourcemeta::core::schema_walker(
      "x-definitions", VOCABULARIES_2020_12_CORE)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(openapi_3_0_rejects_patternProperties) {
  const auto &result{sourcemeta::core::schema_walker("patternProperties",
                                                     VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_dependencies) {
  const auto &result{sourcemeta::core::schema_walker("dependencies",
                                                     VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_additionalItems) {
  const auto &result{sourcemeta::core::schema_walker("additionalItems",
                                                     VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_definitions) {
  const auto &result{
      sourcemeta::core::schema_walker("definitions", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_id) {
  const auto &result{
      sourcemeta::core::schema_walker("id", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_dollar_schema) {
  const auto &result{
      sourcemeta::core::schema_walker("$schema", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_dollar_defs) {
  const auto &result{
      sourcemeta::core::schema_walker("$defs", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_dollar_id) {
  const auto &result{
      sourcemeta::core::schema_walker("$id", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_dollar_anchor) {
  const auto &result{
      sourcemeta::core::schema_walker("$anchor", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_dollar_comment) {
  const auto &result{
      sourcemeta::core::schema_walker("$comment", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_const) {
  const auto &result{
      sourcemeta::core::schema_walker("const", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_contains) {
  const auto &result{
      sourcemeta::core::schema_walker("contains", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_if) {
  const auto &result{
      sourcemeta::core::schema_walker("if", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_then) {
  const auto &result{
      sourcemeta::core::schema_walker("then", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_else) {
  const auto &result{
      sourcemeta::core::schema_walker("else", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_propertyNames) {
  const auto &result{sourcemeta::core::schema_walker("propertyNames",
                                                     VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_unevaluatedProperties) {
  const auto &result{sourcemeta::core::schema_walker("unevaluatedProperties",
                                                     VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_unevaluatedItems) {
  const auto &result{sourcemeta::core::schema_walker("unevaluatedItems",
                                                     VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_examples) {
  const auto &result{
      sourcemeta::core::schema_walker("examples", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_contentEncoding) {
  const auto &result{sourcemeta::core::schema_walker("contentEncoding",
                                                     VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_contentMediaType) {
  const auto &result{sourcemeta::core::schema_walker("contentMediaType",
                                                     VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_contentSchema) {
  const auto &result{sourcemeta::core::schema_walker("contentSchema",
                                                     VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_prefixItems) {
  const auto &result{
      sourcemeta::core::schema_walker("prefixItems", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_maxContains) {
  const auto &result{
      sourcemeta::core::schema_walker("maxContains", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_minContains) {
  const auto &result{
      sourcemeta::core::schema_walker("minContains", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_divisibleBy) {
  const auto &result{
      sourcemeta::core::schema_walker("divisibleBy", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_extends) {
  const auto &result{
      sourcemeta::core::schema_walker("extends", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_disallow) {
  const auto &result{
      sourcemeta::core::schema_walker("disallow", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_links) {
  const auto &result{
      sourcemeta::core::schema_walker("links", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_media) {
  const auto &result{
      sourcemeta::core::schema_walker("media", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_pathStart) {
  const auto &result{
      sourcemeta::core::schema_walker("pathStart", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_dollar_vocabulary) {
  const auto &result{
      sourcemeta::core::schema_walker("$vocabulary", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_dollar_dynamicRef) {
  const auto &result{
      sourcemeta::core::schema_walker("$dynamicRef", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_dollar_dynamicAnchor) {
  const auto &result{sourcemeta::core::schema_walker("$dynamicAnchor",
                                                     VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_dependentSchemas) {
  const auto &result{sourcemeta::core::schema_walker("dependentSchemas",
                                                     VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_dependentRequired) {
  const auto &result{sourcemeta::core::schema_walker("dependentRequired",
                                                     VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_dollar_recursiveRef) {
  const auto &result{sourcemeta::core::schema_walker("$recursiveRef",
                                                     VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_dollar_recursiveAnchor) {
  const auto &result{sourcemeta::core::schema_walker("$recursiveAnchor",
                                                     VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_maximumCanEqual) {
  const auto &result{sourcemeta::core::schema_walker("maximumCanEqual",
                                                     VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_minimumCanEqual) {
  const auto &result{sourcemeta::core::schema_walker("minimumCanEqual",
                                                     VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_requires) {
  const auto &result{
      sourcemeta::core::schema_walker("requires", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_optional) {
  const auto &result{
      sourcemeta::core::schema_walker("optional", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_maxDecimal) {
  const auto &result{
      sourcemeta::core::schema_walker("maxDecimal", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_x_foo) {
  const auto &result{
      sourcemeta::core::schema_walker("x-foo", VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}

TEST(openapi_3_0_rejects_x_definitions_extra) {
  const auto &result{sourcemeta::core::schema_walker("x-definitions-extra",
                                                     VOCABULARIES_OPENAPI_3_0)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
}
