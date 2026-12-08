#include <sourcemeta/core/json.h>
#include <sourcemeta/core/jsonpointer.h>
#include <sourcemeta/core/jsonschema.h>
#include <sourcemeta/core/test.h>
#include <sourcemeta/core/uri.h>

#include <stdexcept>   // std::runtime_error
#include <string_view> // std::string_view

// The fixture suite cannot express a resolver or a callback of the caller's
// that throws, and what these pin is that such an error arrives as it was
// thrown. This operation reaches for the resolver of its own accord, inside
// handlers that translate failures of its own making, so an error of the
// caller's that spells the same as one of those is the case that tells them
// apart
// Refusing to answer for the dialect that a remote declares is what puts the
// error inside the lookup that decides whether what was just fetched can be
// read
static auto resolution_throwing_resolver(std::string_view identifier)
    -> sourcemeta::core::SchemaResolverResult {
  if (identifier == "https://www.sourcemeta.com/remote") {
    return sourcemeta::core::parse_json(R"JSON({
      "$schema": "https://www.sourcemeta.com/custom-dialect",
      "$id": "https://www.sourcemeta.com/remote",
      "type": "string"
    })JSON");
  }

  if (identifier == "https://www.sourcemeta.com/custom-dialect") {
    throw sourcemeta::core::SchemaResolutionError(
        "The caller could not reach this one",
        "https://www.sourcemeta.com/custom-dialect");
  }

  return sourcemeta::core::schema_resolver(identifier);
}

static auto base_dialect_throwing_resolver(std::string_view identifier)
    -> sourcemeta::core::SchemaResolverResult {
  if (identifier == "https://www.sourcemeta.com/remote") {
    return sourcemeta::core::parse_json(R"JSON({
      "$schema": "https://www.sourcemeta.com/custom-dialect",
      "$id": "https://www.sourcemeta.com/remote",
      "type": "string"
    })JSON");
  }

  if (identifier == "https://www.sourcemeta.com/custom-dialect") {
    throw sourcemeta::core::SchemaUnknownBaseDialectError();
  }

  return sourcemeta::core::schema_resolver(identifier);
}

static auto uri_throwing_resolver(std::string_view identifier)
    -> sourcemeta::core::SchemaResolverResult {
  if (identifier == "https://www.sourcemeta.com/remote") {
    return sourcemeta::core::parse_json(R"JSON({
      "$schema": "https://www.sourcemeta.com/custom-dialect",
      "$id": "https://www.sourcemeta.com/remote",
      "type": "string"
    })JSON");
  }

  if (identifier == "https://www.sourcemeta.com/custom-dialect") {
    throw sourcemeta::core::URIParseError(7);
  }

  return sourcemeta::core::schema_resolver(identifier);
}

static auto keyword_throwing_resolver(std::string_view identifier)
    -> sourcemeta::core::SchemaResolverResult {
  if (identifier == "https://www.sourcemeta.com/remote") {
    return sourcemeta::core::parse_json(R"JSON({
      "$schema": "https://www.sourcemeta.com/custom-dialect",
      "$id": "https://www.sourcemeta.com/remote",
      "type": "string"
    })JSON");
  }

  if (identifier == "https://www.sourcemeta.com/custom-dialect") {
    throw sourcemeta::core::SchemaKeywordError(
        "A keyword error of the caller's own", "x-caller", "42");
  }

  return sourcemeta::core::schema_resolver(identifier);
}

TEST(a_resolution_error_of_the_callers_own_is_unchanged) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://www.sourcemeta.com/entry",
    "items": { "$ref": "https://www.sourcemeta.com/remote" }
  })JSON")};

  try {
    sourcemeta::core::schema_dependencies(
        document, sourcemeta::core::schema_walker, resolution_throwing_resolver,
        [](const auto &) -> void {});
    FAIL();
  } catch (const sourcemeta::core::SchemaResolutionError &error) {
    EXPECT_STREQ(error.what(), "The caller could not reach this one");
    EXPECT_EQ(error.identifier(), "https://www.sourcemeta.com/custom-dialect");
    EXPECT_TRUE(error.location().empty());
    EXPECT_FALSE(error.fragment().has_value());
  }
}

TEST(a_base_dialect_error_of_the_callers_own_is_unchanged) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://www.sourcemeta.com/entry",
    "items": { "$ref": "https://www.sourcemeta.com/remote" }
  })JSON")};

  try {
    sourcemeta::core::schema_dependencies(
        document, sourcemeta::core::schema_walker,
        base_dialect_throwing_resolver, [](const auto &) -> void {});
    FAIL();
  } catch (const sourcemeta::core::SchemaUnknownBaseDialectError &error) {
    EXPECT_STREQ(error.what(),
                 "Could not determine the base dialect of the schema");
  }
}

TEST(a_keyword_error_of_the_callers_own_is_unchanged) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://www.sourcemeta.com/entry",
    "items": { "$ref": "https://www.sourcemeta.com/remote" }
  })JSON")};

  try {
    sourcemeta::core::schema_dependencies(
        document, sourcemeta::core::schema_walker, keyword_throwing_resolver,
        [](const auto &) -> void {});
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_STREQ(error.what(), "A keyword error of the caller's own");
    EXPECT_EQ(error.keyword(), "x-caller");
    EXPECT_EQ(error.value(), "42");
  }
}

// Reading a URI is something this operation does of its own accord, so a
// parse error of the caller's is one more that spells the same as one of its
// own
TEST(a_uri_parse_error_of_the_callers_own_is_unchanged) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://www.sourcemeta.com/entry",
    "items": { "$ref": "https://www.sourcemeta.com/remote" }
  })JSON")};

  try {
    sourcemeta::core::schema_dependencies(
        document, sourcemeta::core::schema_walker, uri_throwing_resolver,
        [](const auto &) -> void {});
    FAIL();
  } catch (const sourcemeta::core::URIParseError &error) {
    EXPECT_EQ(error.column(), 7);
  }
}

// Nothing the callback throws is an error of this operation's own making, so
// the boundary that marks the caller's components has to let an exception of
// any kind through rather than only the classes it knows
TEST(an_exception_the_callback_throws_is_unchanged) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://www.sourcemeta.com/entry",
    "items": { "$ref": "http://json-schema.org/draft-07/schema" }
  })JSON")};

  try {
    sourcemeta::core::schema_dependencies(
        document, sourcemeta::core::schema_walker,
        sourcemeta::core::schema_resolver, [](const auto &) -> void {
          throw std::runtime_error{"the caller wants out"};
        });
    FAIL();
  } catch (const std::runtime_error &error) {
    EXPECT_STREQ(error.what(), "the caller wants out");
  }
}
