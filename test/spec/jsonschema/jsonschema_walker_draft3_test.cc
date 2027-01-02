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
static const sourcemeta::core::SchemaVocabularies VOCABULARIES_DRAFT3{
    {"http://json-schema.org/draft-03/schema#", true}};

static const sourcemeta::core::SchemaVocabularies
    VOCABULARIES_DRAFT3_HYPERSCHEMA{
        {"http://json-schema.org/draft-03/hyper-schema#", true}};

// NOLINTEND(cert-err58-cpp,bugprone-throwing-static-initialization)
TEST(schema) {
  const auto &result{
      sourcemeta::core::schema_walker("$schema", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(id) {
  const auto &result{
      sourcemeta::core::schema_walker("id", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(ref) {
  const auto &result{
      sourcemeta::core::schema_walker("$ref", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Reference);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(definitions) {
  const auto &result{
      sourcemeta::core::schema_walker("definitions", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::LocationMembers);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_definitions) {
  const auto &result{sourcemeta::core::schema_walker(
      "definitions", VOCABULARIES_DRAFT3_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::LocationMembers);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(items) {
  const auto &result{
      sourcemeta::core::schema_walker("items", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::
                             ApplicatorValueOrElementsTraverseAnyItemOrItem);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Array}));
}

TEST(additionalItems) {
  const auto &result{
      sourcemeta::core::schema_walker("additionalItems", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(
      result.type,
      sourcemeta::core::SchemaKeywordType::ApplicatorValueTraverseSomeItem);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"items"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Array}));
}

TEST(properties) {
  const auto &result{
      sourcemeta::core::schema_walker("properties", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::
                             ApplicatorMembersTraversePropertyStatic);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Object}));
}

TEST(patternProperties) {
  const auto &result{sourcemeta::core::schema_walker("patternProperties",
                                                     VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::
                             ApplicatorMembersTraversePropertyRegex);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Object}));
}

TEST(dependencies) {
  const auto &result{
      sourcemeta::core::schema_walker("dependencies", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type,
            sourcemeta::core::SchemaKeywordType::ApplicatorMembersInPlaceSome);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Object}));
}

TEST(additionalProperties) {
  const auto &result{sourcemeta::core::schema_walker("additionalProperties",
                                                     VOCABULARIES_DRAFT3)};
  EXPECT_EQ(
      result.type,
      sourcemeta::core::SchemaKeywordType::ApplicatorValueTraverseSomeProperty);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(
      result.dependencies,
      std::to_array<std::string_view>({"properties", "patternProperties"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Object}));
}

TEST(type) {
  const auto &result{
      sourcemeta::core::schema_walker("type", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type,
            sourcemeta::core::SchemaKeywordType::ApplicatorElementsInPlaceSome);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(enum) {
  const auto &result{
      sourcemeta::core::schema_walker("enum", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(maximum) {
  const auto &result{
      sourcemeta::core::schema_walker("maximum", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  const auto instances =
      sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Integer,
                                  sourcemeta::core::JSON::Type::Real});
  EXPECT_EQ(result.instances, instances);
}

TEST(minimum) {
  const auto &result{
      sourcemeta::core::schema_walker("minimum", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  const auto instances =
      sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Integer,
                                  sourcemeta::core::JSON::Type::Real});
  EXPECT_EQ(result.instances, instances);
}

TEST(exclusiveMaximum) {
  const auto &result{
      sourcemeta::core::schema_walker("exclusiveMaximum", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  const auto instances =
      sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Integer,
                                  sourcemeta::core::JSON::Type::Real});
  EXPECT_EQ(result.instances, instances);
}

TEST(exclusiveMinimum) {
  const auto &result{
      sourcemeta::core::schema_walker("exclusiveMinimum", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  const auto instances =
      sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Integer,
                                  sourcemeta::core::JSON::Type::Real});
  EXPECT_EQ(result.instances, instances);
}

TEST(maxLength) {
  const auto &result{
      sourcemeta::core::schema_walker("maxLength", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::String}));
}

TEST(minLength) {
  const auto &result{
      sourcemeta::core::schema_walker("minLength", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::String}));
}

TEST(pattern) {
  const auto &result{
      sourcemeta::core::schema_walker("pattern", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::String}));
}

TEST(maxItems) {
  const auto &result{
      sourcemeta::core::schema_walker("maxItems", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Array}));
}

TEST(minItems) {
  const auto &result{
      sourcemeta::core::schema_walker("minItems", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Array}));
}

TEST(uniqueItems) {
  const auto &result{
      sourcemeta::core::schema_walker("uniqueItems", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Array}));
}

TEST(required) {
  const auto &result{
      sourcemeta::core::schema_walker("required", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Object}));
}

TEST(format) {
  const auto &result{
      sourcemeta::core::schema_walker("format", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::String}));
}

TEST(title) {
  const auto &result{
      sourcemeta::core::schema_walker("title", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Comment);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(description) {
  const auto &result{
      sourcemeta::core::schema_walker("description", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Comment);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(default) {
  const auto &result{
      sourcemeta::core::schema_walker("default", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Comment);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(divisibleBy) {
  const auto &result{
      sourcemeta::core::schema_walker("divisibleBy", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  const auto instances =
      sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Integer,
                                  sourcemeta::core::JSON::Type::Real});
  EXPECT_EQ(result.instances, instances);
}

TEST(disallow) {
  const auto &result{
      sourcemeta::core::schema_walker("disallow", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(
      result.type,
      sourcemeta::core::SchemaKeywordType::ApplicatorElementsInPlaceSomeNegate);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(extends) {
  const auto &result{
      sourcemeta::core::schema_walker("extends", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(
      result.type,
      sourcemeta::core::SchemaKeywordType::ApplicatorValueOrElementsInPlace);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_links) {
  const auto &result{sourcemeta::core::schema_walker(
      "links", VOCABULARIES_DRAFT3_HYPERSCHEMA)};
  EXPECT_EQ(result.type,
            sourcemeta::core::SchemaKeywordType::ApplicatorElementsInPlace);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_fragmentResolution) {
  const auto &result{sourcemeta::core::schema_walker(
      "fragmentResolution", VOCABULARIES_DRAFT3_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_root) {
  const auto &result{
      sourcemeta::core::schema_walker("root", VOCABULARIES_DRAFT3_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_readonly) {
  const auto &result{sourcemeta::core::schema_walker(
      "readonly", VOCABULARIES_DRAFT3_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_contentEncoding) {
  const auto &result{sourcemeta::core::schema_walker(
      "contentEncoding", VOCABULARIES_DRAFT3_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_pathStart) {
  const auto &result{sourcemeta::core::schema_walker(
      "pathStart", VOCABULARIES_DRAFT3_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_mediaType) {
  const auto &result{sourcemeta::core::schema_walker(
      "mediaType", VOCABULARIES_DRAFT3_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_href) {
  const auto &result{
      sourcemeta::core::schema_walker("href", VOCABULARIES_DRAFT3_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3_HYPER);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_rel) {
  const auto &result{
      sourcemeta::core::schema_walker("rel", VOCABULARIES_DRAFT3_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3_HYPER);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_method) {
  const auto &result{sourcemeta::core::schema_walker(
      "method", VOCABULARIES_DRAFT3_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3_HYPER);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_enctype) {
  const auto &result{sourcemeta::core::schema_walker(
      "enctype", VOCABULARIES_DRAFT3_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3_HYPER);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_targetSchema) {
  const auto &result{sourcemeta::core::schema_walker(
      "targetSchema", VOCABULARIES_DRAFT3_HYPERSCHEMA)};
  EXPECT_EQ(result.type,
            sourcemeta::core::SchemaKeywordType::ApplicatorValueInPlaceOther);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_3_HYPER);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_links_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("links", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_fragmentResolution_without_hyperschema) {
  const auto &result{sourcemeta::core::schema_walker("fragmentResolution",
                                                     VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_root_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("root", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_readonly_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("readonly", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_contentEncoding_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("contentEncoding", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_pathStart_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("pathStart", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_mediaType_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("mediaType", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_href_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("href", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_rel_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("rel", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_method_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("method", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_enctype_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("enctype", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_targetSchema_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("targetSchema", VOCABULARIES_DRAFT3)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}
