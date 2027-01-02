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
static const sourcemeta::core::SchemaVocabularies VOCABULARIES_DRAFT2{
    {"http://json-schema.org/draft-02/schema#", true}};

static const sourcemeta::core::SchemaVocabularies
    VOCABULARIES_DRAFT2_HYPERSCHEMA{
        {"http://json-schema.org/draft-02/hyper-schema#", true}};

// NOLINTEND(cert-err58-cpp,bugprone-throwing-static-initialization)
TEST(schema) {
  const auto &result{
      sourcemeta::core::schema_walker("$schema", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(id) {
  const auto &result{
      sourcemeta::core::schema_walker("id", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(ref) {
  const auto &result{
      sourcemeta::core::schema_walker("$ref", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Reference);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(items) {
  const auto &result{
      sourcemeta::core::schema_walker("items", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::
                             ApplicatorValueOrElementsTraverseAnyItemOrItem);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Array}));
}

TEST(properties) {
  const auto &result{
      sourcemeta::core::schema_walker("properties", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::
                             ApplicatorMembersTraversePropertyStatic);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Object}));
}

TEST(additionalProperties) {
  const auto &result{sourcemeta::core::schema_walker("additionalProperties",
                                                     VOCABULARIES_DRAFT2)};
  EXPECT_EQ(
      result.type,
      sourcemeta::core::SchemaKeywordType::ApplicatorValueTraverseSomeProperty);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
  EXPECT_TRUE(std::ranges::equal(
      result.dependencies, std::to_array<std::string_view>({"properties"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Object}));
}

TEST(type) {
  const auto &result{
      sourcemeta::core::schema_walker("type", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type,
            sourcemeta::core::SchemaKeywordType::ApplicatorElementsInPlaceSome);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(enum) {
  const auto &result{
      sourcemeta::core::schema_walker("enum", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(maximum) {
  const auto &result{
      sourcemeta::core::schema_walker("maximum", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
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
      sourcemeta::core::schema_walker("minimum", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  const auto instances =
      sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Integer,
                                  sourcemeta::core::JSON::Type::Real});
  EXPECT_EQ(result.instances, instances);
}

TEST(maximumCanEqual) {
  const auto &result{
      sourcemeta::core::schema_walker("maximumCanEqual", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  const auto instances =
      sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Integer,
                                  sourcemeta::core::JSON::Type::Real});
  EXPECT_EQ(result.instances, instances);
}

TEST(minimumCanEqual) {
  const auto &result{
      sourcemeta::core::schema_walker("minimumCanEqual", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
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
      sourcemeta::core::schema_walker("maxLength", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::String}));
}

TEST(minLength) {
  const auto &result{
      sourcemeta::core::schema_walker("minLength", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::String}));
}

TEST(pattern) {
  const auto &result{
      sourcemeta::core::schema_walker("pattern", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::String}));
}

TEST(maxItems) {
  const auto &result{
      sourcemeta::core::schema_walker("maxItems", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Array}));
}

TEST(minItems) {
  const auto &result{
      sourcemeta::core::schema_walker("minItems", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Array}));
}

TEST(uniqueItems) {
  const auto &result{
      sourcemeta::core::schema_walker("uniqueItems", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Array}));
}

TEST(requires) {
  const auto &result{
      sourcemeta::core::schema_walker("requires", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type,
            sourcemeta::core::SchemaKeywordType::ApplicatorValueTraverseParent);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Object}));
}

TEST(optional) {
  const auto &result{
      sourcemeta::core::schema_walker("optional", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Object}));
}

TEST(format) {
  const auto &result{
      sourcemeta::core::schema_walker("format", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::String}));
}

TEST(title) {
  const auto &result{
      sourcemeta::core::schema_walker("title", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Comment);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(description) {
  const auto &result{
      sourcemeta::core::schema_walker("description", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Comment);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(default) {
  const auto &result{
      sourcemeta::core::schema_walker("default", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Comment);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(divisibleBy) {
  const auto &result{
      sourcemeta::core::schema_walker("divisibleBy", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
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
      sourcemeta::core::schema_walker("disallow", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(extends) {
  const auto &result{
      sourcemeta::core::schema_walker("extends", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(
      result.type,
      sourcemeta::core::SchemaKeywordType::ApplicatorValueOrElementsInPlace);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(contentEncoding) {
  const auto &result{
      sourcemeta::core::schema_walker("contentEncoding", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Comment);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::String}));
}

TEST(hyperschema_links) {
  const auto &result{sourcemeta::core::schema_walker(
      "links", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type,
            sourcemeta::core::SchemaKeywordType::ApplicatorElementsInPlace);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_fragmentResolution) {
  const auto &result{sourcemeta::core::schema_walker(
      "fragmentResolution", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_root) {
  const auto &result{
      sourcemeta::core::schema_walker("root", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_readonly) {
  const auto &result{sourcemeta::core::schema_walker(
      "readonly", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_pathStart) {
  const auto &result{sourcemeta::core::schema_walker(
      "pathStart", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_mediaType) {
  const auto &result{sourcemeta::core::schema_walker(
      "mediaType", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_alternate) {
  const auto &result{sourcemeta::core::schema_walker(
      "alternate", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type,
            sourcemeta::core::SchemaKeywordType::ApplicatorElementsInPlace);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_href) {
  const auto &result{
      sourcemeta::core::schema_walker("href", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_rel) {
  const auto &result{
      sourcemeta::core::schema_walker("rel", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_method) {
  const auto &result{sourcemeta::core::schema_walker(
      "method", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_enctype) {
  const auto &result{sourcemeta::core::schema_walker(
      "enctype", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_schema) {
  const auto &result{sourcemeta::core::schema_walker(
      "$schema", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_id) {
  const auto &result{
      sourcemeta::core::schema_walker("id", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_ref) {
  const auto &result{
      sourcemeta::core::schema_walker("$ref", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Reference);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(result.dependencies.empty());
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_items) {
  const auto &result{sourcemeta::core::schema_walker(
      "items", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::
                             ApplicatorValueOrElementsTraverseAnyItemOrItem);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Array}));
}

TEST(hyperschema_properties) {
  const auto &result{sourcemeta::core::schema_walker(
      "properties", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::
                             ApplicatorMembersTraversePropertyStatic);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Object}));
}

TEST(hyperschema_additionalProperties) {
  const auto &result{sourcemeta::core::schema_walker(
      "additionalProperties", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(
      result.type,
      sourcemeta::core::SchemaKeywordType::ApplicatorValueTraverseSomeProperty);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(
      result.dependencies, std::to_array<std::string_view>({"properties"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Object}));
}

TEST(hyperschema_type) {
  const auto &result{
      sourcemeta::core::schema_walker("type", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type,
            sourcemeta::core::SchemaKeywordType::ApplicatorElementsInPlaceSome);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_enum) {
  const auto &result{
      sourcemeta::core::schema_walker("enum", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_maximum) {
  const auto &result{sourcemeta::core::schema_walker(
      "maximum", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  const auto instances =
      sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Integer,
                                  sourcemeta::core::JSON::Type::Real});
  EXPECT_EQ(result.instances, instances);
}

TEST(hyperschema_minimum) {
  const auto &result{sourcemeta::core::schema_walker(
      "minimum", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  const auto instances =
      sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Integer,
                                  sourcemeta::core::JSON::Type::Real});
  EXPECT_EQ(result.instances, instances);
}

TEST(hyperschema_maximumCanEqual) {
  const auto &result{sourcemeta::core::schema_walker(
      "maximumCanEqual", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  const auto instances =
      sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Integer,
                                  sourcemeta::core::JSON::Type::Real});
  EXPECT_EQ(result.instances, instances);
}

TEST(hyperschema_minimumCanEqual) {
  const auto &result{sourcemeta::core::schema_walker(
      "minimumCanEqual", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  const auto instances =
      sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Integer,
                                  sourcemeta::core::JSON::Type::Real});
  EXPECT_EQ(result.instances, instances);
}

TEST(hyperschema_maxLength) {
  const auto &result{sourcemeta::core::schema_walker(
      "maxLength", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::String}));
}

TEST(hyperschema_minLength) {
  const auto &result{sourcemeta::core::schema_walker(
      "minLength", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::String}));
}

TEST(hyperschema_pattern) {
  const auto &result{sourcemeta::core::schema_walker(
      "pattern", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::String}));
}

TEST(hyperschema_maxItems) {
  const auto &result{sourcemeta::core::schema_walker(
      "maxItems", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Array}));
}

TEST(hyperschema_minItems) {
  const auto &result{sourcemeta::core::schema_walker(
      "minItems", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Array}));
}

TEST(hyperschema_uniqueItems) {
  const auto &result{sourcemeta::core::schema_walker(
      "uniqueItems", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Array}));
}

TEST(hyperschema_requires) {
  const auto &result{sourcemeta::core::schema_walker(
      "requires", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type,
            sourcemeta::core::SchemaKeywordType::ApplicatorValueTraverseParent);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Object}));
}

TEST(hyperschema_optional) {
  const auto &result{sourcemeta::core::schema_walker(
      "optional", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Object}));
}

TEST(hyperschema_format) {
  const auto &result{sourcemeta::core::schema_walker(
      "format", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Other);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::String}));
}

TEST(hyperschema_title) {
  const auto &result{sourcemeta::core::schema_walker(
      "title", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Comment);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_description) {
  const auto &result{sourcemeta::core::schema_walker(
      "description", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Comment);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_default) {
  const auto &result{sourcemeta::core::schema_walker(
      "default", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Comment);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_divisibleBy) {
  const auto &result{sourcemeta::core::schema_walker(
      "divisibleBy", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  const auto instances =
      sourcemeta::core::make_set({sourcemeta::core::JSON::Type::Integer,
                                  sourcemeta::core::JSON::Type::Real});
  EXPECT_EQ(result.instances, instances);
}

TEST(hyperschema_disallow) {
  const auto &result{sourcemeta::core::schema_walker(
      "disallow", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Assertion);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_extends) {
  const auto &result{sourcemeta::core::schema_walker(
      "extends", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(
      result.type,
      sourcemeta::core::SchemaKeywordType::ApplicatorValueOrElementsInPlace);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_contentEncoding) {
  const auto &result{sourcemeta::core::schema_walker(
      "contentEncoding", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Comment);
  EXPECT_TRUE(result.vocabulary.has_value());
  EXPECT_VOCABULARY_KNOWN(result.vocabulary.value(), JSON_SCHEMA_DRAFT_2_HYPER);
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_EQ(result.instances,
            sourcemeta::core::make_set({sourcemeta::core::JSON::Type::String}));
}

TEST(hyperschema_fragmentResolution_without_hyperschema) {
  const auto &result{sourcemeta::core::schema_walker("fragmentResolution",
                                                     VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_root_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("root", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_readonly_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("readonly", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_pathStart_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("pathStart", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_mediaType_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("mediaType", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_alternate_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("alternate", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_href_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("href", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_rel_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("rel", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_method_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("method", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_enctype_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("enctype", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_targetSchema_without_hyperschema) {
  const auto &result{
      sourcemeta::core::schema_walker("targetSchema", VOCABULARIES_DRAFT2)};
  EXPECT_EQ(result.type, sourcemeta::core::SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}

TEST(hyperschema_unknown_keyword) {
  using namespace sourcemeta::core;
  const auto &result{
      schema_walker("somethingUnknown", VOCABULARIES_DRAFT2_HYPERSCHEMA)};
  EXPECT_EQ(result.type, SchemaKeywordType::Unknown);
  EXPECT_FALSE(result.vocabulary.has_value());
  EXPECT_TRUE(std::ranges::equal(result.dependencies,
                                 std::to_array<std::string_view>({"$ref"})));
  EXPECT_TRUE(result.order_dependencies.empty());
  EXPECT_TRUE(result.instances.none());
}
