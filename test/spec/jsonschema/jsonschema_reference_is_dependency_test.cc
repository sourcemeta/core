#include <sourcemeta/core/jsonpointer.h>
#include <sourcemeta/core/jsonschema.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

static auto is_dependency(const sourcemeta::core::Pointer &pointer,
                          const std::string_view destination) -> bool {
  return sourcemeta::core::schema_reference_is_dependency(
      sourcemeta::core::to_weak_pointer(pointer), destination);
}

TEST(reference_is_dependency_declares_an_official_dialect) {
  const sourcemeta::core::Pointer pointer{"$schema"};
  EXPECT_FALSE(
      is_dependency(pointer, "https://json-schema.org/draft/2020-12/schema"));
  EXPECT_FALSE(
      is_dependency(pointer, "https://json-schema.org/draft/2019-09/schema"));
  EXPECT_FALSE(
      is_dependency(pointer, "http://json-schema.org/draft-07/schema#"));
  EXPECT_FALSE(
      is_dependency(pointer, "http://json-schema.org/draft-04/schema#"));
}

TEST(reference_is_dependency_declares_a_dialect_of_another_specification) {
  const sourcemeta::core::Pointer pointer{"$schema"};
  EXPECT_TRUE(
      is_dependency(pointer, "https://spec.openapis.org/oas/3.1/dialect/base"));
  EXPECT_TRUE(
      is_dependency(pointer, "https://spec.openapis.org/oas/3.1/meta/base"));
  EXPECT_TRUE(is_dependency(
      pointer, "https://spec.openapis.org/oas/3.2/dialect/2025-09-17"));
  EXPECT_TRUE(is_dependency(
      pointer, "tag:spec.openapis.org,2024-10-18:oas/3.0/dialect"));
}

TEST(reference_is_dependency_declares_an_unknown_dialect) {
  const sourcemeta::core::Pointer pointer{"$schema"};
  EXPECT_TRUE(is_dependency(pointer, "https://example.com/dialect"));
  EXPECT_TRUE(is_dependency(pointer, "http://json-schema.org/draft-99/schema"));
  EXPECT_TRUE(is_dependency(pointer, ""));
}

TEST(reference_is_dependency_names_an_official_dialect_by_reference) {
  const sourcemeta::core::Pointer pointer{"$ref"};
  EXPECT_TRUE(
      is_dependency(pointer, "https://json-schema.org/draft/2020-12/schema"));
  EXPECT_TRUE(is_dependency(
      pointer, "https://json-schema.org/draft/2020-12/meta/validation"));
  EXPECT_TRUE(
      is_dependency(pointer, "http://json-schema.org/draft-07/schema#"));
}

TEST(reference_is_dependency_names_a_schema_by_reference) {
  EXPECT_TRUE(is_dependency(sourcemeta::core::Pointer{"$ref"},
                            "https://example.com/foo"));
  EXPECT_TRUE(is_dependency(sourcemeta::core::Pointer{"$dynamicRef"},
                            "https://example.com/foo"));
  EXPECT_TRUE(is_dependency(sourcemeta::core::Pointer{"$recursiveRef"},
                            "https://example.com/foo"));
}

TEST(reference_is_dependency_declares_a_dialect_of_a_nested_resource) {
  const sourcemeta::core::Pointer pointer{"$defs", "nested", "$schema"};
  EXPECT_FALSE(
      is_dependency(pointer, "https://json-schema.org/draft/2020-12/schema"));
  EXPECT_TRUE(
      is_dependency(pointer, "https://spec.openapis.org/oas/3.1/dialect/base"));
}

TEST(reference_is_dependency_names_a_dialect_from_a_property_called_schema) {
  const sourcemeta::core::Pointer pointer{"properties", "$schema", "$ref"};
  EXPECT_TRUE(
      is_dependency(pointer, "https://json-schema.org/draft/2020-12/schema"));
}

TEST(reference_is_dependency_at_a_position_that_declares_nothing) {
  EXPECT_TRUE(is_dependency(sourcemeta::core::Pointer{},
                            "https://json-schema.org/draft/2020-12/schema"));
  EXPECT_TRUE(is_dependency(sourcemeta::core::Pointer{"allOf", 0},
                            "https://json-schema.org/draft/2020-12/schema"));
}
