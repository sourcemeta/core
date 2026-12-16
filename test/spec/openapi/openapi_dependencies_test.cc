#include <sourcemeta/core/json.h>
#include <sourcemeta/core/openapi.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

// The fixture suite answers from a table and reports a name it has nothing for
// by answering with nothing, so what it cannot express is a resolver of the
// caller's that raises instead

static auto raising_schema_resolver(std::string_view identifier)
    -> sourcemeta::core::SchemaResolverResult {
  if (identifier == "https://www.sourcemeta.com/mid.json") {
    return sourcemeta::core::parse_json(R"JSON({
      "$schema": "https://json-schema.org/draft/2020-12/schema",
      "$id": "https://www.sourcemeta.com/mid.json",
      "$ref": "https://www.sourcemeta.com/absent.json"
    })JSON");
  }

  if (identifier == "https://www.sourcemeta.com/absent.json") {
    throw sourcemeta::core::SchemaResolutionError{
        "Nothing answers for this schema",
        "https://www.sourcemeta.com/absent.json"};
  }

  return sourcemeta::core::schema_resolver(identifier);
}

static auto no_descriptions(std::string_view)
    -> sourcemeta::core::OpenAPIResolverResult {
  return std::nullopt;
}

TEST(a_resolution_error_the_resolver_raises_arrives_as_it_was_raised) {
  const auto document = sourcemeta::core::parse_json(R"JSON({
    "openapi": "3.1.1",
    "info": { "title": "Example", "version": "1.0.0" },
    "components": {
      "schemas": { "Pet": { "$ref": "https://www.sourcemeta.com/mid.json" } }
    }
  })JSON");

  sourcemeta::core::OpenAPIDependencyOptions options;
  options.max_locations = 100;

  try {
    [[maybe_unused]] const auto locations{
        sourcemeta::core::openapi_dependencies(
            document, sourcemeta::core::schema_walker, raising_schema_resolver,
            no_descriptions, [](const auto &) -> void {}, options)};
    FAIL();
  } catch (const sourcemeta::core::SchemaResolutionError &error) {
    EXPECT_EQ(error.identifier(), "https://www.sourcemeta.com/absent.json");
    EXPECT_EQ(std::string_view{error.what()},
              "Nothing answers for this schema");
  }
}
