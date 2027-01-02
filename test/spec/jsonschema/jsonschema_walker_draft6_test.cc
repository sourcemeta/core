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
static const sourcemeta::core::SchemaVocabularies VOCABULARIES_DRAFT6{
    {"http://json-schema.org/draft-06/schema#", true}};

static const sourcemeta::core::SchemaVocabularies
    VOCABULARIES_DRAFT6_HYPERSCHEMA{
        {"http://json-schema.org/draft-06/hyper-schema#", true}};

// NOLINTEND(cert-err58-cpp,bugprone-throwing-static-initialization)
TEST(schema) {
  const auto &result{
      sourcemeta::core::schema_walker("$schema", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(id) {
  const auto &result{
      sourcemeta::core::schema_walker("$id", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(ref) {
  const auto &result{
      sourcemeta::core::schema_walker("$ref", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Reference);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(definitions) {
  const auto &result{
      sourcemeta::core::schema_walker("definitions", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::LocationMembers);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(allOf) {
  const auto &result{
      sourcemeta::core::schema_walker("allOf", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type,
            sourcemeta::core::SchemaKeywordType::ApplicatorElementsInPlace);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(anyOf) {
  const auto &result{
      sourcemeta::core::schema_walker("anyOf", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type,
            sourcemeta::core::SchemaKeywordType::ApplicatorElementsInPlaceSome);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(oneOf) {
  const auto &result{
      sourcemeta::core::schema_walker("oneOf", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type,
            sourcemeta::core::SchemaKeywordType::ApplicatorElementsInPlaceSome);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(not) {
  const auto &result{
      sourcemeta::core::schema_walker("not", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type,
            sourcemeta::core::SchemaKeywordType::ApplicatorValueInPlaceNegate);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(items) {
  const auto &result{
      sourcemeta::core::schema_walker("items", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::
                             ApplicatorValueOrElementsTraverseAnyItemOrItem);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Array}));
}

TEST(additionalItems) {
  const auto &result{
      sourcemeta::core::schema_walker("additionalItems", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(
      result.type,
      sourcemeta::core::SchemaKeywordType::ApplicatorValueTraverseSomeItem);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"items"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Array}));
}

TEST(contains) {
  const auto &result{
      sourcemeta::core::schema_walker("contains", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(
      result.type,
      sourcemeta::core::SchemaKeywordType::ApplicatorValueTraverseAnyItem);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Array}));
}

TEST(properties) {
  const auto &result{
      sourcemeta::core::schema_walker("properties", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::
                             ApplicatorMembersTraversePropertyStatic);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(
      std::ranges::equal(result.order_dependencies,
                         std::to_array<std::string_view>({"required"})));
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Object}));
}

TEST(patternProperties) {
  const auto &result{sourcemeta::core::schema_walker("patternProperties",
                                                     VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::
                             ApplicatorMembersTraversePropertyRegex);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Object}));
}

TEST(dependencies) {
  const auto &result{
      sourcemeta::core::schema_walker("dependencies", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type,
            sourcemeta::core::SchemaKeywordType::ApplicatorMembersInPlaceSome);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Object}));
}

TEST(additionalProperties) {
  const auto &result{sourcemeta::core::schema_walker("additionalProperties",
                                                     VOCABULARIES_DRAFT6)};
  EXPECT_EQ(
      result.type,
      sourcemeta::core::SchemaKeywordType::ApplicatorValueTraverseSomeProperty);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(
      result.dependencies,
      std::to_array<std::string_view>({"properties", "patternProperties"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Object}));
}

TEST(propertyNames) {
  const auto &result{
      sourcemeta::core::schema_walker("propertyNames", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::
                             ApplicatorValueTraverseAnyPropertyKey);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Object}));
}

TEST(type) {
  const auto &result{
      sourcemeta::core::schema_walker("type", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(
      std::ranges::equal(result.order_dependencies,
                         std::to_array<std::string_view>({"properties"})));
  EXPECT_TRUE(result.instances.none());
}

TEST(enum) {
  const auto &result{
      sourcemeta::core::schema_walker("enum", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(const) {
  const auto &result{
      sourcemeta::core::schema_walker("const", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(multipleOf) {
  const auto &result{
      sourcemeta::core::schema_walker("multipleOf", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  const auto instances =
      sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Integer,
                                  sourcemeta::core::JSON::Type::Real});
  EXPECT_EQ(result.instances, instances);
}

TEST(maximum) {
  const auto &result{
      sourcemeta::core::schema_walker("maximum", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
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
      sourcemeta::core::schema_walker("minimum", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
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
      sourcemeta::core::schema_walker("exclusiveMaximum", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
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
      sourcemeta::core::schema_walker("exclusiveMinimum", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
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
      sourcemeta::core::schema_walker("maxLength", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::String}));
}

TEST(minLength) {
  const auto &result{
      sourcemeta::core::schema_walker("minLength", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::String}));
}

TEST(pattern) {
  const auto &result{
      sourcemeta::core::schema_walker("pattern", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::String}));
}

TEST(maxItems) {
  const auto &result{
      sourcemeta::core::schema_walker("maxItems", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Array}));
}

TEST(minItems) {
  const auto &result{
      sourcemeta::core::schema_walker("minItems", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Array}));
}

TEST(uniqueItems) {
  const auto &result{
      sourcemeta::core::schema_walker("uniqueItems", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Array}));
}

TEST(maxProperties) {
  const auto &result{
      sourcemeta::core::schema_walker("maxProperties", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Object}));
}

TEST(minProperties) {
  const auto &result{
      sourcemeta::core::schema_walker("minProperties", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Object}));
}

TEST(required) {
  const auto &result{
      sourcemeta::core::schema_walker("required", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Object}));
}

TEST(format) {
  const auto &result{
      sourcemeta::core::schema_walker("format", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::String}));
}

TEST(title) {
  const auto &result{
      sourcemeta::core::schema_walker("title", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Comment);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(description) {
  const auto &result{
      sourcemeta::core::schema_walker("description", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Comment);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(default) {
  const auto &result{
      sourcemeta::core::schema_walker("default", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Comment);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(examples) {
  const auto &result{
      sourcemeta::core::schema_walker("examples", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Comment);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_links) {
  const auto &result{sourcemeta::core::schema_walker(
      "links", VOCABULARIES_DRAFT6_HYPERSCHEMA)};
  EXPECT_EQ(result.type,
            sourcemeta::core::SchemaKeywordType::ApplicatorElementsInPlace);
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_href) {
  const auto &result{
      sourcemeta::core::schema_walker("href", VOCABULARIES_DRAFT6_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6_HYPER);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_rel) {
  const auto &result{
      sourcemeta::core::schema_walker("rel", VOCABULARIES_DRAFT6_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6_HYPER);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_mediaType) {
  const auto &result{sourcemeta::core::schema_walker(
      "mediaType", VOCABULARIES_DRAFT6_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6_HYPER);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_submissionEncType) {
  const auto &result{sourcemeta::core::schema_walker(
      "submissionEncType", VOCABULARIES_DRAFT6_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6_HYPER);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_base) {
  const auto &result{
      sourcemeta::core::schema_walker("base", VOCABULARIES_DRAFT6_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_media) {
  const auto &result{sourcemeta::core::schema_walker(
      "media", VOCABULARIES_DRAFT6_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_readOnly) {
  const auto &result{sourcemeta::core::schema_walker(
      "readOnly", VOCABULARIES_DRAFT6_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Comment);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_hrefSchema) {
  const auto &result{sourcemeta::core::schema_walker(
      "hrefSchema", VOCABULARIES_DRAFT6_HYPERSCHEMA)};
  EXPECT_EQ(result.type,
            sourcemeta::core::SchemaKeywordType::ApplicatorValueInPlaceOther);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6_HYPER);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_targetSchema) {
  const auto &result{sourcemeta::core::schema_walker(
      "targetSchema", VOCABULARIES_DRAFT6_HYPERSCHEMA)};
  EXPECT_EQ(result.type,
            sourcemeta::core::SchemaKeywordType::ApplicatorValueInPlaceOther);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6_HYPER);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_submissionSchema) {
  const auto &result{sourcemeta::core::schema_walker(
      "submissionSchema", VOCABULARIES_DRAFT6_HYPERSCHEMA)};
  EXPECT_EQ(result.type,
            sourcemeta::core::SchemaKeywordType::ApplicatorValueInPlaceOther);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_6_HYPER);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_links_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("links", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_href_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("href", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_rel_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("rel", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_mediaType_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("mediaType", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_submissionEncType_without_hyperschema) {
  const auto &result{sourcemeta::core::schema_walker("submissionEncType",
                                                     VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_base_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("base", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_media_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("media", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_readOnly_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("readOnly", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_hrefSchema_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("hrefSchema", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_targetSchema_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("targetSchema", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_submissionSchema_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("submissionSchema", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(draft7_comment) {
  const auto &result{
      sourcemeta::core::schema_walker("$comment", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(draft7_contentEncoding) {
  const auto &result{
      sourcemeta::core::schema_walker("contentEncoding", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(draft7_contentMediaType) {
  const auto &result{
      sourcemeta::core::schema_walker("contentMediaType", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(draft7_writeOnly) {
  const auto &result{
      sourcemeta::core::schema_walker("writeOnly", VOCABULARIES_DRAFT6)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(draft7_comment_with_hyperschema) {
  const auto &result{sourcemeta::core::schema_walker(
      "$comment", VOCABULARIES_DRAFT6_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(draft7_contentEncoding_with_hyperschema) {
  const auto &result{sourcemeta::core::schema_walker(
      "contentEncoding", VOCABULARIES_DRAFT6_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(draft7_contentMediaType_with_hyperschema) {
  const auto &result{sourcemeta::core::schema_walker(
      "contentMediaType", VOCABULARIES_DRAFT6_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(draft7_writeOnly_with_hyperschema) {
  const auto &result{sourcemeta::core::schema_walker(
      "writeOnly", VOCABULARIES_DRAFT6_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}
