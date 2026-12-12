#include <sourcemeta/core/json.h>
#include <sourcemeta/core/jsonpointer.h>
#include <sourcemeta/core/jsonschema.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

TEST(default_base_with_fragment) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References,
        document,
        sourcemeta::core::schema_walker,
        sourcemeta::core::schema_resolver,
        "",
        "",
        sourcemeta::core::SchemaFrame::IdentifierMode::Additional,
        {sourcemeta::core::EMPTY_WEAK_POINTER},
        "https://www.sourcemeta.com/test#fragment"};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(),
                 "The base must not contain a non-empty fragment");
    EXPECT_EQ(error.identifier(), "https://www.sourcemeta.com/test#fragment");
  }
}

TEST(default_base_with_colliding_anchors_across_paths) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "common": {
      "foo": { "$anchor": "same" },
      "bar": { "$anchor": "same" }
    }
  })JSON");

  // A frame keeps views into the paths it was given, so these have to outlive
  // it rather than be built inside the call
  const auto first{sourcemeta::core::to_pointer("/common/foo")};
  const auto second{sourcemeta::core::to_pointer("/common/bar")};
  const sourcemeta::core::SchemaFrame::Paths paths{
      sourcemeta::core::to_weak_pointer(first),
      sourcemeta::core::to_weak_pointer(second)};

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References,
        document,
        sourcemeta::core::schema_walker,
        sourcemeta::core::schema_resolver,
        "https://json-schema.org/draft/2020-12/schema",
        "",
        sourcemeta::core::SchemaFrame::IdentifierMode::Additional,
        paths,
        "https://www.sourcemeta.com/test"};
    FAIL();
  } catch (const sourcemeta::core::SchemaAnchorCollisionError &error) {
    EXPECT_STREQ(error.what(), "Schema anchor already exists");
    EXPECT_EQ(error.identifier(), "https://www.sourcemeta.com/test#same");
    EXPECT_EQ(sourcemeta::core::to_string(error.location()), "/common/bar");
    EXPECT_EQ(sourcemeta::core::to_string(error.other()), "/common/foo");
  }
}

TEST(draft0_id_override) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "id": "https://www.sourcemeta.com/schema",
    "$schema": "http://json-schema.org/draft-00/schema#",
    "items": { "id": "schema" }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(), "Schema identifier already exists");
  }
}

TEST(draft1_id_override) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "id": "https://www.sourcemeta.com/schema",
    "$schema": "http://json-schema.org/draft-01/schema#",
    "items": { "id": "schema" }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(), "Schema identifier already exists");
  }
}

TEST(draft2_id_override) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "id": "https://www.sourcemeta.com/schema",
    "$schema": "http://json-schema.org/draft-02/schema#",
    "items": { "id": "schema" }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(), "Schema identifier already exists");
  }
}

TEST(draft3_id_override) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "id": "https://www.sourcemeta.com/schema",
    "$schema": "http://json-schema.org/draft-03/schema#",
    "items": { "id": "schema" }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(), "Schema identifier already exists");
  }
}

TEST(draft3_id_fragment_invalid_whitespace) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "id": "#foo bar",
    "$schema": "http://json-schema.org/draft-03/schema#"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "id");
    EXPECT_EQ(error.value(), "#foo bar");
  } catch (...) {
    FAIL();
  }
}

TEST(draft3_non_string_id_throws) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "http://json-schema.org/draft-03/schema#",
    "type": "object",
    "properties": {
      "a": { "id": 42, "type": "string" }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "id");
    EXPECT_EQ(error.value(), "42");
  } catch (...) {
    FAIL();
  }
}

TEST(draft3_embedded_custom_metaschema_wrong_container) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://example.com/meta",
    "id": "https://example.com/schema",
    "$defs": {
      "https://example.com/meta": {
        "id": "https://example.com/meta",
        "$schema": "http://json-schema.org/draft-03/schema#",
        "type": "object"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaResolutionError &error) {
    EXPECT_EQ(error.identifier(), "https://example.com/meta");
    EXPECT_TRUE(error.location().empty());
    EXPECT_FALSE(error.fragment().has_value());
  } catch (...) {
    FAIL();
  }
}

TEST(draft3_embedded_custom_metaschema_wrong_id_keyword) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://example.com/meta",
    "id": "https://example.com/schema",
    "definitions": {
      "https://example.com/meta": {
        "$id": "https://example.com/meta",
        "$schema": "http://json-schema.org/draft-03/schema#",
        "type": "object"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaResolutionError &error) {
    EXPECT_EQ(error.identifier(), "https://example.com/meta");
    EXPECT_TRUE(error.location().empty());
    EXPECT_FALSE(error.fragment().has_value());
  } catch (...) {
    FAIL();
  }
}

TEST(draft3_top_level_id_absolute_with_non_empty_fragment) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "id": "https://www.sourcemeta.com/schema#foo",
    "$schema": "http://json-schema.org/draft-03/schema#"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(),
                 "Identifiers may only carry a fragment when they consist of "
                 "nothing else");
    EXPECT_EQ(error.identifier(), "https://www.sourcemeta.com/schema#foo");
  } catch (...) {
    FAIL();
  }
}

TEST(draft3_nested_id_absolute_with_non_empty_fragment) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "http://json-schema.org/draft-03/schema#",
    "properties": {
      "foo": {
        "id": "https://www.sourcemeta.com/nested#foo"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(),
                 "Identifiers may only carry a fragment when they consist of "
                 "nothing else");
    EXPECT_EQ(error.identifier(), "https://www.sourcemeta.com/nested#foo");
  } catch (...) {
    FAIL();
  }
}

TEST(draft3_nested_id_relative_with_non_empty_fragment) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "http://json-schema.org/draft-03/schema#",
    "properties": {
      "foo": {
        "id": "nested#foo"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(),
                 "Identifiers may only carry a fragment when they consist of "
                 "nothing else");
    EXPECT_EQ(error.identifier(), "nested#foo");
  } catch (...) {
    FAIL();
  }
}

TEST(draft4_id_override) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "id": "https://www.sourcemeta.com/schema",
    "$schema": "http://json-schema.org/draft-04/schema#",
    "items": { "id": "schema" }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(), "Schema identifier already exists");
  }
}

TEST(draft4_ref_with_invalid_type) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "http://json-schema.org/draft-04/schema#",
    "$ref": 123
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$ref");
    EXPECT_EQ(error.value(), "123");
  } catch (...) {
    FAIL();
  }
}

TEST(draft4_invalid_id_not_string) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "http://json-schema.org/draft-04/schema",
    "id": 123
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "id");
    EXPECT_EQ(error.value(), "123");
  } catch (...) {
    FAIL();
  }
}

TEST(draft4_id_fragment_invalid_whitespace) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "http://json-schema.org/draft-04/schema#",
    "definitions": {
      "foo": {
        "id": "#foo bar"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "id");
    EXPECT_EQ(error.value(), "#foo bar");
  } catch (...) {
    FAIL();
  }
}

TEST(draft4_id_fragment_invalid_angle_bracket) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "http://json-schema.org/draft-04/schema#",
    "definitions": {
      "foo": {
        "id": "#foo<bar"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "id");
    EXPECT_EQ(error.value(), "#foo<bar");
  } catch (...) {
    FAIL();
  }
}

TEST(draft4_embedded_custom_metaschema_wrong_id_keyword) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://example.com/meta",
    "id": "https://example.com/schema",
    "definitions": {
      "https://example.com/meta": {
        "$id": "https://example.com/meta",
        "$schema": "http://json-schema.org/draft-04/schema#",
        "type": "object"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaResolutionError &error) {
    EXPECT_EQ(error.identifier(), "https://example.com/meta");
    EXPECT_TRUE(error.location().empty());
    EXPECT_FALSE(error.fragment().has_value());
  } catch (...) {
    FAIL();
  }
}

TEST(draft4_top_level_id_absolute_with_non_empty_fragment) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "id": "https://www.sourcemeta.com/schema#foo",
    "$schema": "http://json-schema.org/draft-04/schema#"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(),
                 "Identifiers may only carry a fragment when they consist of "
                 "nothing else");
    EXPECT_EQ(error.identifier(), "https://www.sourcemeta.com/schema#foo");
  } catch (...) {
    FAIL();
  }
}

TEST(draft4_nested_id_absolute_with_non_empty_fragment) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "http://json-schema.org/draft-04/schema#",
    "definitions": {
      "foo": {
        "id": "https://www.sourcemeta.com/nested#foo"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(),
                 "Identifiers may only carry a fragment when they consist of "
                 "nothing else");
    EXPECT_EQ(error.identifier(), "https://www.sourcemeta.com/nested#foo");
  } catch (...) {
    FAIL();
  }
}

TEST(draft3_root_id_fragment_invalid_whitespace_root_mode) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "id": "#foo bar",
    "$schema": "http://json-schema.org/draft-03/schema#"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::Root, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_STREQ(error.what(), "The identifier is not a valid URI");
    EXPECT_EQ(error.keyword(), "id");
    EXPECT_EQ(error.value(), "#foo bar");
  } catch (...) {
    FAIL();
  }
}

TEST(draft4_nested_id_relative_with_non_empty_fragment) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "http://json-schema.org/draft-04/schema#",
    "definitions": {
      "foo": {
        "id": "nested#foo"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(),
                 "Identifiers may only carry a fragment when they consist of "
                 "nothing else");
    EXPECT_EQ(error.identifier(), "nested#foo");
  } catch (...) {
    FAIL();
  }
}

TEST(draft4_root_id_fragment_invalid_whitespace) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "id": "#foo bar",
    "$schema": "http://json-schema.org/draft-04/schema#"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_STREQ(error.what(), "The identifier is not a valid URI");
    EXPECT_EQ(error.keyword(), "id");
    EXPECT_EQ(error.value(), "#foo bar");
  } catch (...) {
    FAIL();
  }
}

TEST(draft4_root_id_fragment_invalid_whitespace_root_mode) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "id": "#foo bar",
    "$schema": "http://json-schema.org/draft-04/schema#"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::Root, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_STREQ(error.what(), "The identifier is not a valid URI");
    EXPECT_EQ(error.keyword(), "id");
    EXPECT_EQ(error.value(), "#foo bar");
  } catch (...) {
    FAIL();
  }
}

TEST(draft6_id_override) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://www.sourcemeta.com/schema",
    "$schema": "http://json-schema.org/draft-06/schema#",
    "items": { "$id": "schema" }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(), "Schema identifier already exists");
  }
}

TEST(draft6_id_fragment_invalid_leading_digit) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "http://json-schema.org/draft-06/schema#",
    "definitions": {
      "foo": {
        "$id": "#1foo"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$id");
    EXPECT_EQ(error.value(), "#1foo");
  } catch (...) {
    FAIL();
  }
}

TEST(draft6_id_fragment_invalid_punctuation) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "http://json-schema.org/draft-06/schema#",
    "definitions": {
      "foo": {
        "$id": "#foo!"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$id");
    EXPECT_EQ(error.value(), "#foo!");
  } catch (...) {
    FAIL();
  }
}

TEST(draft6_id_fragment_invalid_leading_underscore) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "http://json-schema.org/draft-06/schema#",
    "definitions": {
      "foo": {
        "$id": "#_foo"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$id");
    EXPECT_EQ(error.value(), "#_foo");
  } catch (...) {
    FAIL();
  }
}

TEST(draft6_embedded_custom_metaschema_wrong_container) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://example.com/meta",
    "$id": "https://example.com/schema",
    "$defs": {
      "https://example.com/meta": {
        "$id": "https://example.com/meta",
        "$schema": "http://json-schema.org/draft-06/schema#",
        "type": "object"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaResolutionError &error) {
    EXPECT_EQ(error.identifier(), "https://example.com/meta");
    EXPECT_TRUE(error.location().empty());
    EXPECT_FALSE(error.fragment().has_value());
  } catch (...) {
    FAIL();
  }
}

TEST(draft6_embedded_custom_metaschema_wrong_id_keyword) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://example.com/meta",
    "$id": "https://example.com/schema",
    "definitions": {
      "https://example.com/meta": {
        "id": "https://example.com/meta",
        "$schema": "http://json-schema.org/draft-06/schema#",
        "type": "object"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaResolutionError &error) {
    EXPECT_EQ(error.identifier(), "https://example.com/meta");
    EXPECT_TRUE(error.location().empty());
    EXPECT_FALSE(error.fragment().has_value());
  } catch (...) {
    FAIL();
  }
}

TEST(draft6_top_level_id_absolute_with_non_empty_fragment) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://www.sourcemeta.com/schema#foo",
    "$schema": "http://json-schema.org/draft-06/schema#"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(),
                 "Identifiers may only carry a fragment when they consist of "
                 "nothing else");
    EXPECT_EQ(error.identifier(), "https://www.sourcemeta.com/schema#foo");
  } catch (...) {
    FAIL();
  }
}

TEST(draft6_nested_id_absolute_with_non_empty_fragment) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "http://json-schema.org/draft-06/schema#",
    "definitions": {
      "foo": {
        "$id": "https://www.sourcemeta.com/nested#foo"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(),
                 "Identifiers may only carry a fragment when they consist of "
                 "nothing else");
    EXPECT_EQ(error.identifier(), "https://www.sourcemeta.com/nested#foo");
  } catch (...) {
    FAIL();
  }
}

TEST(draft6_nested_id_relative_with_non_empty_fragment) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "http://json-schema.org/draft-06/schema#",
    "definitions": {
      "foo": {
        "$id": "nested#foo"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(),
                 "Identifiers may only carry a fragment when they consist of "
                 "nothing else");
    EXPECT_EQ(error.identifier(), "nested#foo");
  } catch (...) {
    FAIL();
  }
}

TEST(draft6_root_id_fragment_invalid_leading_digit) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "#1foo",
    "$schema": "http://json-schema.org/draft-06/schema#"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_STREQ(error.what(), "Invalid anchor value");
    EXPECT_EQ(error.keyword(), "$id");
    EXPECT_EQ(error.value(), "#1foo");
  } catch (...) {
    FAIL();
  }
}

TEST(draft6_root_id_fragment_invalid_leading_digit_root_mode) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "#1foo",
    "$schema": "http://json-schema.org/draft-06/schema#"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::Root, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_STREQ(error.what(), "Invalid anchor value");
    EXPECT_EQ(error.keyword(), "$id");
    EXPECT_EQ(error.value(), "#1foo");
  } catch (...) {
    FAIL();
  }
}

TEST(draft6_root_id_json_pointer_fragment) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "#/definitions/foo",
    "$schema": "http://json-schema.org/draft-06/schema#"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_STREQ(error.what(), "Invalid anchor value");
    EXPECT_EQ(error.keyword(), "$id");
    EXPECT_EQ(error.value(), "#/definitions/foo");
  } catch (...) {
    FAIL();
  }
}

TEST(draft6_root_id_json_pointer_fragment_root_mode) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "#/definitions/foo",
    "$schema": "http://json-schema.org/draft-06/schema#"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::Root, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_STREQ(error.what(), "Invalid anchor value");
    EXPECT_EQ(error.keyword(), "$id");
    EXPECT_EQ(error.value(), "#/definitions/foo");
  } catch (...) {
    FAIL();
  }
}

TEST(draft7_id_override) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://www.sourcemeta.com/schema",
    "$schema": "http://json-schema.org/draft-07/schema#",
    "items": { "$id": "schema" }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(), "Schema identifier already exists");
  }
}

TEST(draft7_id_fragment_invalid_leading_digit) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "http://json-schema.org/draft-07/schema#",
    "definitions": {
      "foo": {
        "$id": "#1foo"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$id");
    EXPECT_EQ(error.value(), "#1foo");
  } catch (...) {
    FAIL();
  }
}

TEST(draft7_id_fragment_invalid_punctuation) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "http://json-schema.org/draft-07/schema#",
    "definitions": {
      "foo": {
        "$id": "#foo!"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$id");
    EXPECT_EQ(error.value(), "#foo!");
  } catch (...) {
    FAIL();
  }
}

TEST(draft7_id_fragment_invalid_at_sign) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "http://json-schema.org/draft-07/schema#",
    "definitions": {
      "foo": {
        "$id": "#foo@bar"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$id");
    EXPECT_EQ(error.value(), "#foo@bar");
  } catch (...) {
    FAIL();
  }
}

TEST(draft7_id_fragment_invalid_leading_underscore) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "http://json-schema.org/draft-07/schema#",
    "definitions": {
      "foo": {
        "$id": "#_foo"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$id");
    EXPECT_EQ(error.value(), "#_foo");
  } catch (...) {
    FAIL();
  }
}

TEST(draft7_embedded_custom_metaschema_wrong_container) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://example.com/meta",
    "$id": "https://example.com/schema",
    "$defs": {
      "https://example.com/meta": {
        "$id": "https://example.com/meta",
        "$schema": "http://json-schema.org/draft-07/schema#",
        "type": "object"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaResolutionError &error) {
    EXPECT_EQ(error.identifier(), "https://example.com/meta");
    EXPECT_TRUE(error.location().empty());
    EXPECT_FALSE(error.fragment().has_value());
  } catch (...) {
    FAIL();
  }
}

TEST(draft7_top_level_id_absolute_with_non_empty_fragment) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://www.sourcemeta.com/schema#foo",
    "$schema": "http://json-schema.org/draft-07/schema#"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(),
                 "Identifiers may only carry a fragment when they consist of "
                 "nothing else");
    EXPECT_EQ(error.identifier(), "https://www.sourcemeta.com/schema#foo");
  } catch (...) {
    FAIL();
  }
}

TEST(draft7_nested_id_absolute_with_non_empty_fragment) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "http://json-schema.org/draft-07/schema#",
    "definitions": {
      "foo": {
        "$id": "https://www.sourcemeta.com/nested#foo"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(),
                 "Identifiers may only carry a fragment when they consist of "
                 "nothing else");
    EXPECT_EQ(error.identifier(), "https://www.sourcemeta.com/nested#foo");
  } catch (...) {
    FAIL();
  }
}

TEST(draft7_nested_id_relative_with_non_empty_fragment) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "http://json-schema.org/draft-07/schema#",
    "definitions": {
      "foo": {
        "$id": "nested#foo"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(),
                 "Identifiers may only carry a fragment when they consist of "
                 "nothing else");
    EXPECT_EQ(error.identifier(), "nested#foo");
  } catch (...) {
    FAIL();
  }
}

TEST(2019_09_id_override) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://www.sourcemeta.com/schema",
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "items": { "$id": "schema" }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(), "Schema identifier already exists");
  }
}

TEST(2019_09_static_anchor_override) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://www.sourcemeta.com/schema",
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "$anchor": "foo",
    "items": { "$anchor": "foo" }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (sourcemeta::core::SchemaAnchorCollisionError &error) {
    EXPECT_EQ(error.identifier(), "https://www.sourcemeta.com/schema#foo");
    EXPECT_EQ(sourcemeta::core::to_string(error.location()), "/items");
    EXPECT_EQ(sourcemeta::core::to_string(error.other()), "");
  } catch (...) {
    FAIL();
  }
}

TEST(2019_09_location_independent_identifier_anonymous) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "$defs": {
      "foo": {
        "$id": "#foo"
      },
      "bar": {
        "$ref": "#foo"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_EQ(error.identifier(), "#foo");
  } catch (...) {
    FAIL();
  }
}

TEST(2019_09_recursive_anchor_conflict) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://www.sourcemeta.com/schema",
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "$recursiveAnchor": true,
    "items": {
      "$recursiveAnchor": true
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (sourcemeta::core::SchemaAnchorCollisionError &error) {
    EXPECT_EQ(error.identifier(), "https://www.sourcemeta.com/schema");
    EXPECT_EQ(sourcemeta::core::to_string(error.location()), "/items");
    EXPECT_EQ(sourcemeta::core::to_string(error.other()), "");
  } catch (...) {
    FAIL();
  }
}

TEST(2019_09_invalid_recursive_ref) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://www.sourcemeta.com/schema",
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "$recursiveRef": "nested#"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaReferenceError &error) {
    EXPECT_EQ(error.identifier(), "https://www.sourcemeta.com/schema");
    EXPECT_EQ(sourcemeta::core::to_string(error.location()), "/$recursiveRef");
  } catch (...) {
    FAIL();
  }
}

TEST(2019_09_invalid_recursive_anchor_not_boolean) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "$recursiveAnchor": "foo"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$recursiveAnchor");
    EXPECT_EQ(error.value(), "\"foo\"");
  } catch (...) {
    FAIL();
  }
}

TEST(2019_09_invalid_recursive_ref_not_string) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "$recursiveRef": 123
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$recursiveRef");
    EXPECT_EQ(error.value(), "123");
  } catch (...) {
    FAIL();
  }
}

TEST(2019_09_anchor_with_invalid_format_empty) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "$anchor": ""
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$anchor");
    EXPECT_EQ(error.value(), "");
  } catch (...) {
    FAIL();
  }
}

TEST(2019_09_anchor_with_invalid_format_leading_digit) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "$anchor": "1foo"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$anchor");
    EXPECT_EQ(error.value(), "1foo");
  } catch (...) {
    FAIL();
  }
}

TEST(2019_09_anchor_with_invalid_format_leading_underscore) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "$anchor": "_foo"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$anchor");
    EXPECT_EQ(error.value(), "_foo");
  } catch (...) {
    FAIL();
  }
}

TEST(2019_09_anchor_with_invalid_format_whitespace) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "$anchor": "foo bar"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$anchor");
    EXPECT_EQ(error.value(), "foo bar");
  } catch (...) {
    FAIL();
  }
}

TEST(2019_09_anchor_with_invalid_format_punctuation) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "$anchor": "foo!bar"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$anchor");
    EXPECT_EQ(error.value(), "foo!bar");
  } catch (...) {
    FAIL();
  }
}

TEST(2019_09_top_level_id_absolute_with_non_empty_fragment) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://www.sourcemeta.com/schema#foo",
    "$schema": "https://json-schema.org/draft/2019-09/schema"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(),
                 "Identifiers must not contain non-empty fragments");
    EXPECT_EQ(error.identifier(), "https://www.sourcemeta.com/schema#foo");
  } catch (...) {
    FAIL();
  }
}

TEST(2019_09_nested_id_absolute_with_non_empty_fragment) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://www.sourcemeta.com/schema",
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "$defs": {
      "foo": {
        "$id": "https://www.sourcemeta.com/nested#foo"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(),
                 "Identifiers must not contain non-empty fragments");
    EXPECT_EQ(error.identifier(), "https://www.sourcemeta.com/nested#foo");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_id_override) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://www.sourcemeta.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "items": { "$id": "schema" }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(), "Schema identifier already exists");
  }
}

TEST(2020_12_static_anchor_override) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://www.sourcemeta.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$anchor": "foo",
    "items": { "$anchor": "foo" }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (sourcemeta::core::SchemaAnchorCollisionError &error) {
    EXPECT_EQ(error.identifier(), "https://www.sourcemeta.com/schema#foo");
    EXPECT_EQ(sourcemeta::core::to_string(error.location()), "/items");
    EXPECT_EQ(sourcemeta::core::to_string(error.other()), "");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_dynamic_anchor_same_on_schema_resource) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://www.sourcemeta.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$dynamicAnchor": "foo",
    "items": {
      "$dynamicAnchor": "foo"
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (sourcemeta::core::SchemaAnchorCollisionError &error) {
    EXPECT_EQ(error.identifier(), "https://www.sourcemeta.com/schema#foo");
    EXPECT_EQ(sourcemeta::core::to_string(error.location()), "/items");
    EXPECT_EQ(sourcemeta::core::to_string(error.other()), "");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_static_anchor_then_dynamic_anchor_same_on_schema_resource) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://www.sourcemeta.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": {
        "$anchor": "test"
      },
      "bar": {
        "$dynamicAnchor": "test"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (sourcemeta::core::SchemaAnchorCollisionError &error) {
    EXPECT_EQ(error.identifier(), "https://www.sourcemeta.com/schema#test");
    EXPECT_EQ(sourcemeta::core::to_string(error.location()), "/$defs/bar");
    EXPECT_EQ(sourcemeta::core::to_string(error.other()), "/$defs/foo");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_dynamic_anchor_then_static_anchor_same_on_schema_resource) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://www.sourcemeta.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "bar": {
        "$dynamicAnchor": "test"
      },
      "foo": {
        "$anchor": "test"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (sourcemeta::core::SchemaAnchorCollisionError &error) {
    EXPECT_EQ(error.identifier(), "https://www.sourcemeta.com/schema#test");
    EXPECT_EQ(sourcemeta::core::to_string(error.location()), "/$defs/foo");
    EXPECT_EQ(sourcemeta::core::to_string(error.other()), "/$defs/bar");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_root_static_anchor_then_nested_dynamic_anchor) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://www.sourcemeta.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$anchor": "test",
    "items": {
      "$dynamicAnchor": "test"
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (sourcemeta::core::SchemaAnchorCollisionError &error) {
    EXPECT_EQ(error.identifier(), "https://www.sourcemeta.com/schema#test");
    EXPECT_EQ(sourcemeta::core::to_string(error.location()), "/items");
    EXPECT_EQ(sourcemeta::core::to_string(error.other()), "");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_root_dynamic_anchor_then_nested_static_anchor) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://www.sourcemeta.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$dynamicAnchor": "test",
    "items": {
      "$anchor": "test"
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (sourcemeta::core::SchemaAnchorCollisionError &error) {
    EXPECT_EQ(error.identifier(), "https://www.sourcemeta.com/schema#test");
    EXPECT_EQ(sourcemeta::core::to_string(error.location()), "/items");
    EXPECT_EQ(sourcemeta::core::to_string(error.other()), "");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_static_anchor_then_dynamic_anchor_same_without_id) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": {
        "$anchor": "test"
      },
      "bar": {
        "$dynamicAnchor": "test"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (sourcemeta::core::SchemaAnchorCollisionError &error) {
    EXPECT_EQ(error.identifier(), "#test");
    EXPECT_EQ(sourcemeta::core::to_string(error.location()), "/$defs/bar");
    EXPECT_EQ(sourcemeta::core::to_string(error.other()), "/$defs/foo");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_dynamic_anchor_then_static_anchor_same_without_id) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "bar": {
        "$dynamicAnchor": "test"
      },
      "foo": {
        "$anchor": "test"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (sourcemeta::core::SchemaAnchorCollisionError &error) {
    EXPECT_EQ(error.identifier(), "#test");
    EXPECT_EQ(sourcemeta::core::to_string(error.location()), "/$defs/foo");
    EXPECT_EQ(sourcemeta::core::to_string(error.other()), "/$defs/bar");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_location_independent_identifier_anonymous) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": {
        "$id": "#foo"
      },
      "bar": {
        "$ref": "#foo"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_EQ(error.identifier(), "#foo");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_multiple_nested_no_base_dialect) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "wrapper": {
      "$ref": "#/common/test"
    },
    "common": {
      "test": {
        "$ref": "#/common/with-id"
      },
      "with-id": {
        "$id": "https://www.sourcemeta.com/schema",
        "$schema": "https://json-schema.org/draft/2020-12/schema",
        "type": "string"
      }
    }
  })JSON");

  const sourcemeta::core::Pointer path1{"wrapper"};
  const sourcemeta::core::Pointer path2{"common", "test"};
  const sourcemeta::core::Pointer path3{"common", "with-id"};

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References,
        document,
        sourcemeta::core::schema_walker,
        sourcemeta::core::schema_resolver,
        "",
        "",
        sourcemeta::core::SchemaFrame::IdentifierMode::Additional,
        {sourcemeta::core::to_weak_pointer(path1),
         sourcemeta::core::to_weak_pointer(path2),
         sourcemeta::core::to_weak_pointer(path3)}};
    FAIL();
  } catch (const sourcemeta::core::SchemaUnknownBaseDialectError &error) {
    EXPECT_STREQ(error.what(),
                 "Could not determine the base dialect of the schema");
  }
}

TEST(2020_12_multiple_nested_same_id) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "common": {
      "foo": {
        "$id": "https://www.sourcemeta.com/schema",
        "$schema": "https://json-schema.org/draft/2020-12/schema"
      },
      "bar": {
        "$id": "https://www.sourcemeta.com/schema",
        "$schema": "https://json-schema.org/draft/2020-12/schema"
      }
    }
  })JSON");

  const sourcemeta::core::Pointer path1{"common", "foo"};
  const sourcemeta::core::Pointer path2{"common", "bar"};

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References,
        document,
        sourcemeta::core::schema_walker,
        sourcemeta::core::schema_resolver,
        "",
        "",
        sourcemeta::core::SchemaFrame::IdentifierMode::Additional,
        {sourcemeta::core::to_weak_pointer(path1),
         sourcemeta::core::to_weak_pointer(path2)}};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(), "Schema identifier already exists");
  }
}

TEST(2020_12_multiple_nested_same_anonymous_anchors) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "common": {
      "foo": {
        "$anchor": "test"
      },
      "bar": {
        "$anchor": "test"
      }
    }
  })JSON");

  const sourcemeta::core::Pointer path1{"common", "foo"};
  const sourcemeta::core::Pointer path2{"common", "bar"};

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References,
        document,
        sourcemeta::core::schema_walker,
        sourcemeta::core::schema_resolver,
        "https://json-schema.org/draft/2020-12/schema",
        "",
        sourcemeta::core::SchemaFrame::IdentifierMode::Additional,
        {sourcemeta::core::to_weak_pointer(path1),
         sourcemeta::core::to_weak_pointer(path2)}};
    FAIL();
  } catch (sourcemeta::core::SchemaAnchorCollisionError &error) {
    EXPECT_EQ(error.identifier(), "#test");
    EXPECT_EQ(sourcemeta::core::to_string(error.location()), "/common/bar");
    EXPECT_EQ(sourcemeta::core::to_string(error.other()), "/common/foo");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_dynamic_ref_with_invalid_type) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$dynamicRef": 123
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$dynamicRef");
    EXPECT_EQ(error.value(), "123");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_nested_invalid_schema_keyword) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "properties": {
      "nested": {
        "$schema": 123
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$schema");
    EXPECT_EQ(error.value(), "123");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_invalid_id_not_string) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": 123
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$id");
    EXPECT_EQ(error.value(), "123");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_invalid_id_not_uri) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "not a valid uri"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$id");
    EXPECT_EQ(error.value(), "not a valid uri");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_nested_invalid_schema_not_uri) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "properties": {
      "nested": {
        "$schema": "not a valid uri"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$schema");
    EXPECT_EQ(error.value(), "not a valid uri");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_invalid_ref_not_string) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$ref": 123
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$ref");
    EXPECT_EQ(error.value(), "123");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_invalid_ref_not_uri) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$ref": "not a valid uri"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$ref");
    EXPECT_EQ(error.value(), "not a valid uri");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_invalid_dynamic_ref_not_string) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$dynamicRef": 123
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$dynamicRef");
    EXPECT_EQ(error.value(), "123");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_invalid_dynamic_ref_not_uri) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$dynamicRef": "not a valid uri"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$dynamicRef");
    EXPECT_EQ(error.value(), "not a valid uri");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_anchor_with_invalid_format_empty) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$anchor": ""
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$anchor");
    EXPECT_EQ(error.value(), "");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_anchor_with_invalid_format_leading_digit) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$anchor": "1foo"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$anchor");
    EXPECT_EQ(error.value(), "1foo");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_anchor_with_invalid_format_leading_hyphen) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$anchor": "-foo"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$anchor");
    EXPECT_EQ(error.value(), "-foo");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_anchor_with_invalid_format_whitespace) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$anchor": "foo bar"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$anchor");
    EXPECT_EQ(error.value(), "foo bar");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_anchor_with_invalid_format_punctuation) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$anchor": "foo!bar"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$anchor");
    EXPECT_EQ(error.value(), "foo!bar");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_anchor_with_invalid_format_colon) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$anchor": "foo:bar"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$anchor");
    EXPECT_EQ(error.value(), "foo:bar");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_dynamic_anchor_with_invalid_format_empty) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$dynamicAnchor": ""
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$dynamicAnchor");
    EXPECT_EQ(error.value(), "");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_dynamic_anchor_with_invalid_format_leading_digit) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$dynamicAnchor": "1foo"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$dynamicAnchor");
    EXPECT_EQ(error.value(), "1foo");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_dynamic_anchor_with_invalid_format_colon) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$dynamicAnchor": "foo:bar"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$dynamicAnchor");
    EXPECT_EQ(error.value(), "foo:bar");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_top_level_id_absolute_with_non_empty_fragment) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://www.sourcemeta.com/schema#foo",
    "$schema": "https://json-schema.org/draft/2020-12/schema"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(),
                 "Identifiers must not contain non-empty fragments");
    EXPECT_EQ(error.identifier(), "https://www.sourcemeta.com/schema#foo");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_nested_id_absolute_with_non_empty_fragment) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://www.sourcemeta.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": {
        "$id": "https://www.sourcemeta.com/nested#foo"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(),
                 "Identifiers must not contain non-empty fragments");
    EXPECT_EQ(error.identifier(), "https://www.sourcemeta.com/nested#foo");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_embedded_custom_metaschema_self_descriptive) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://example.com/meta",
    "$id": "https://example.com/schema",
    "$defs": {
      "https://example.com/meta": {
        "$id": "https://example.com/meta",
        "$schema": "https://example.com/meta",
        "type": "object"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaUnknownBaseDialectError &error) {
    EXPECT_STREQ(error.what(),
                 "Could not determine the base dialect of the schema");
  }
}

TEST(2020_12_embedded_custom_metaschema_missing) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://example.com/meta",
    "$id": "https://example.com/schema",
    "$defs": {
      "https://example.com/other": {
        "$id": "https://example.com/other",
        "$schema": "https://json-schema.org/draft/2020-12/schema",
        "type": "object"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaResolutionError &error) {
    EXPECT_EQ(error.identifier(), "https://example.com/meta");
    EXPECT_TRUE(error.location().empty());
    EXPECT_FALSE(error.fragment().has_value());
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_embedded_custom_metaschema_wrong_id_keyword) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://example.com/meta",
    "$id": "https://example.com/schema",
    "$defs": {
      "https://example.com/meta": {
        "id": "https://example.com/meta",
        "$schema": "https://json-schema.org/draft/2020-12/schema",
        "$vocabulary": {
          "https://json-schema.org/draft/2020-12/vocab/core": true
        },
        "type": "object"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaResolutionError &error) {
    EXPECT_EQ(error.identifier(), "https://example.com/meta");
    EXPECT_TRUE(error.location().empty());
    EXPECT_FALSE(error.fragment().has_value());
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_embedded_custom_metaschema_cyclic) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://example.com/meta-a",
    "$id": "https://example.com/schema",
    "$defs": {
      "https://example.com/meta-a": {
        "$id": "https://example.com/meta-a",
        "$schema": "https://example.com/meta-b",
        "type": "object"
      },
      "https://example.com/meta-b": {
        "$id": "https://example.com/meta-b",
        "$schema": "https://example.com/meta-a",
        "type": "object"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaUnknownBaseDialectError &error) {
    EXPECT_STREQ(error.what(),
                 "Could not determine the base dialect of the schema");
  }
}

TEST(2020_12_embedded_custom_metaschema_relative_dialect) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "meta",
    "$id": "https://example.com/schema",
    "$defs": {
      "meta": {
        "$id": "meta",
        "$schema": "https://json-schema.org/draft/2020-12/schema",
        "$vocabulary": {
          "https://json-schema.org/draft/2020-12/vocab/core": true
        },
        "type": "object"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (
      const sourcemeta::core::SchemaRelativeMetaschemaResolutionError &error) {
    EXPECT_EQ(error.identifier(), "meta");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_embedded_custom_metaschema_outside_container) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://example.com/meta",
    "$id": "https://example.com/schema",
    "additionalProperties": {
      "$id": "https://example.com/meta",
      "$schema": "https://json-schema.org/draft/2020-12/schema",
      "type": "object"
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaResolutionError &error) {
    EXPECT_EQ(error.identifier(), "https://example.com/meta");
    EXPECT_TRUE(error.location().empty());
    EXPECT_FALSE(error.fragment().has_value());
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_embedded_custom_metaschema_nested_in_subschema) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://example.com/meta",
    "$id": "https://example.com/schema",
    "$defs": {
      "wrapper": {
        "additionalProperties": {
          "$id": "https://example.com/meta",
          "$schema": "https://json-schema.org/draft/2020-12/schema",
          "type": "object"
        }
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaResolutionError &error) {
    EXPECT_EQ(error.identifier(), "https://example.com/meta");
    EXPECT_TRUE(error.location().empty());
    EXPECT_FALSE(error.fragment().has_value());
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_embedded_custom_metaschema_conflicting_resources) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://example.com/schema",
    "properties": {
      "foo": {
        "$id": "https://example.com/foo",
        "$schema": "https://example.com/meta",
        "$defs": {
          "https://example.com/meta": {
            "$id": "https://example.com/meta",
            "$schema": "https://json-schema.org/draft/2020-12/schema",
            "type": "object"
          }
        }
      },
      "bar": {
        "$id": "https://example.com/bar",
        "$schema": "https://example.com/meta",
        "$defs": {
          "https://example.com/meta": {
            "$id": "https://example.com/meta",
            "$schema": "https://json-schema.org/draft/2020-12/schema",
            "type": "string"
          }
        }
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_EQ(error.identifier(), "https://example.com/meta");
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_embedded_custom_metaschema_nested_inside_instance_data) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://example.com/schema",
    "properties": {
      "foo": {
        "$id": "https://example.com/foo",
        "$schema": "https://example.com/meta",
        "const": {
          "$defs": {
            "https://example.com/meta": {
              "$id": "https://example.com/meta",
              "$schema": "https://json-schema.org/draft/2020-12/schema",
              "type": "object"
            }
          }
        }
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaResolutionError &error) {
    EXPECT_EQ(error.identifier(), "https://example.com/meta");
    EXPECT_TRUE(error.location().empty());
    EXPECT_FALSE(error.fragment().has_value());
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_embedded_custom_metaschema_nested_in_sibling) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://example.com/schema",
    "properties": {
      "foo": {
        "$id": "https://example.com/foo",
        "$schema": "https://example.com/meta"
      },
      "bar": {
        "$id": "https://example.com/bar",
        "$schema": "https://example.com/meta",
        "$defs": {
          "https://example.com/meta": {
            "$id": "https://example.com/meta",
            "$schema": "https://json-schema.org/draft/2020-12/schema",
            "type": "object"
          }
        }
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaResolutionError &error) {
    EXPECT_EQ(error.identifier(), "https://example.com/meta");
    EXPECT_TRUE(error.location().empty());
    EXPECT_FALSE(error.fragment().has_value());
  } catch (...) {
    FAIL();
  }
}

// A meta-schema is looked for in the schema that reads under it and nowhere
// else, so one carried by a resource enclosing that schema is not found. This
// is a deliberate narrowing rather than a gap: the specification gives
// `$schema` no resolution procedure at all and leaves an unrecognised
// meta-schema implementation-defined, per JSON Schema 2020-12 Core section
// 8.1.2.1, so where the search reaches is this implementation's own choice.
// Reaching outwards would also find what the sibling case above refuses
TEST(2020_12_embedded_custom_metaschema_nested_in_enclosing_resource) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://example.com/schema",
    "$defs": {
      "outer": {
        "$id": "https://example.com/outer",
        "$schema": "https://json-schema.org/draft/2020-12/schema",
        "$defs": {
          "https://example.com/meta": {
            "$id": "https://example.com/meta",
            "$schema": "https://json-schema.org/draft/2020-12/schema",
            "type": "object"
          },
          "inner": {
            "$id": "https://example.com/inner",
            "$schema": "https://example.com/meta"
          }
        }
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaResolutionError &error) {
    EXPECT_EQ(error.identifier(), "https://example.com/meta");
    EXPECT_TRUE(error.location().empty());
    EXPECT_FALSE(error.fragment().has_value());
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_embedded_custom_metaschema_boolean) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://example.com/meta",
    "$id": "https://example.com/schema",
    "$defs": {
      "https://example.com/meta": true
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaResolutionError &error) {
    EXPECT_EQ(error.identifier(), "https://example.com/meta");
    EXPECT_TRUE(error.location().empty());
    EXPECT_FALSE(error.fragment().has_value());
  } catch (...) {
    FAIL();
  }
}

TEST(2020_12_embedded_custom_metaschema_missing_dialect) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://example.com/meta",
    "$id": "https://example.com/schema",
    "$defs": {
      "https://example.com/meta": {
        "$id": "https://example.com/meta",
        "type": "object"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaUnknownBaseDialectError &error) {
    EXPECT_STREQ(error.what(),
                 "Could not determine the base dialect of the schema");
  }
}

TEST(2020_12_embedded_custom_metaschema_non_string_dialect) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://example.com/meta",
    "$id": "https://example.com/schema",
    "$defs": {
      "https://example.com/meta": {
        "$id": "https://example.com/meta",
        "$schema": 1,
        "type": "object"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaUnknownBaseDialectError &error) {
    EXPECT_STREQ(error.what(),
                 "Could not determine the base dialect of the schema");
  }
}

TEST(no_dialect) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "type": "string"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaUnknownBaseDialectError &error) {
    EXPECT_STREQ(error.what(),
                 "Could not determine the base dialect of the schema");
  }
}

TEST(self_referencing_metaschema) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://example.com/self",
    "$id": "https://example.com/self"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker,
        [&document](std::string_view identifier)
            -> sourcemeta::core::SchemaResolverResult {
          if (identifier == "https://example.com/self") {
            // The value outlives this call and goes back by reference, so there
            // is no move to be had
            // NOLINTNEXTLINE(performance-no-automatic-move)
            return document;
          }

          return sourcemeta::core::schema_resolver(identifier);
        }};
    FAIL();
  } catch (const sourcemeta::core::SchemaUnknownBaseDialectError &error) {
    EXPECT_STREQ(error.what(),
                 "Could not determine the base dialect of the schema");
  }
}

TEST(indirect_metaschema_cycle) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://example.com/b",
    "$id": "https://example.com/a"
  })JSON");

  const sourcemeta::core::JSON other = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://example.com/a",
    "$id": "https://example.com/b"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker,
        [&document, &other](std::string_view identifier)
            -> sourcemeta::core::SchemaResolverResult {
          if (identifier == "https://example.com/a") {
            // The value outlives this call and goes back by reference, so there
            // is no move to be had
            // NOLINTNEXTLINE(performance-no-automatic-move)
            return document;
          }
          if (identifier == "https://example.com/b") {
            // The value outlives this call and goes back by reference, so there
            // is no move to be had
            // NOLINTNEXTLINE(performance-no-automatic-move)
            return other;
          }

          return sourcemeta::core::schema_resolver(identifier);
        }};
    FAIL();
  } catch (const sourcemeta::core::SchemaUnknownBaseDialectError &error) {
    EXPECT_STREQ(error.what(),
                 "Could not determine the base dialect of the schema");
  }
}

TEST(invalid_schema_not_string) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": 123
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$schema");
    EXPECT_EQ(error.value(), "123");
  } catch (...) {
    FAIL();
  }
}

TEST(invalid_schema_not_uri) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "not a valid uri"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$schema");
    EXPECT_EQ(error.value(), "not a valid uri");
  } catch (...) {
    FAIL();
  }
}

TEST(override_unresolvable_throws) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "x-sourcemeta-dialect-override-subschema":
      "https://example.com/does-not-exist"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::Locations, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaResolutionError &error) {
    EXPECT_STREQ(error.what(),
                 "Could not resolve the metaschema of the schema");
    EXPECT_TRUE(error.location().empty());
    EXPECT_FALSE(error.fragment().has_value());
  }
}

TEST(override_surfaces_after_2019_09_upgrade) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "$defs": {
      "bar": { "type": "string" }
    },
    "properties": {
      "foo": {
        "$ref": "#/$defs/bar",
        "x-sourcemeta-dialect-override-subschema":
          "https://example.com/does-not-exist"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::Locations, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaResolutionError &error) {
    EXPECT_STREQ(error.what(),
                 "Could not resolve the metaschema of the schema");
    EXPECT_TRUE(error.location().empty());
    EXPECT_FALSE(error.fragment().has_value());
  }
}

TEST(root_mode_identifier_with_non_empty_fragment) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com#foo",
    "$schema": "https://json-schema.org/draft/2020-12/schema"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::Root, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(),
                 "Identifiers must not contain non-empty fragments");
    EXPECT_EQ(error.identifier(), "https://example.com/#foo");
  }
}

TEST(draft7_root_id_fragment_invalid_leading_digit_root_mode) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "#1foo",
    "$schema": "http://json-schema.org/draft-07/schema#"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::Root, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_STREQ(error.what(), "Invalid anchor value");
    EXPECT_EQ(error.keyword(), "$id");
    EXPECT_EQ(error.value(), "#1foo");
  } catch (...) {
    FAIL();
  }
}

TEST(identifier_that_is_not_a_valid_uri) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://example.com/schema",
    "$defs": {
      "inner": { "$id": "//[::44.1" }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_STREQ(error.what(), "The identifier is not a valid URI");
    EXPECT_EQ(error.keyword(), "$id");
    EXPECT_EQ(error.value(), "//[::44.1");
  } catch (...) {
    FAIL();
  }
}

TEST(openapi_3_0_refuses_a_dialect_it_cannot_declare) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "tag:spec.openapis.org,2024-10-18:oas/3.0/dialect",
    "type": "string",
    "nullable": true
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaDialectImpossibleError &error) {
    EXPECT_EQ(error.keyword(), "$schema");
    EXPECT_EQ(error.dialect(),
              "tag:spec.openapis.org,2024-10-18:oas/3.0/dialect");
    EXPECT_EQ(sourcemeta::core::to_string(error.location()), "");
    EXPECT_STREQ(error.what(),
                 "The dialect that this schema declares does not define the "
                 "keyword that declares it");
  } catch (...) {
    FAIL();
  }
}

TEST(openapi_3_0_refuses_the_declaration_of_the_other_release_too) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "tag:spec.openapis.org,2021-09-28:oas/3.0/dialect",
    "type": "string"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaDialectImpossibleError &error) {
    EXPECT_EQ(error.keyword(), "$schema");
    EXPECT_EQ(error.dialect(),
              "tag:spec.openapis.org,2021-09-28:oas/3.0/dialect");
    EXPECT_EQ(sourcemeta::core::to_string(error.location()), "");
    EXPECT_STREQ(error.what(),
                 "The dialect that this schema declares does not define the "
                 "keyword that declares it");
  } catch (...) {
    FAIL();
  }
}

TEST(openapi_3_0_refuses_a_declaration_nested_in_a_subschema) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "properties": {
      "pet": {
        "$schema": "tag:spec.openapis.org,2024-10-18:oas/3.0/dialect",
        "type": "string"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaDialectImpossibleError &error) {
    EXPECT_EQ(error.keyword(), "$schema");
    EXPECT_EQ(error.dialect(),
              "tag:spec.openapis.org,2024-10-18:oas/3.0/dialect");
    EXPECT_EQ(sourcemeta::core::to_string(error.location()), "/properties/pet");
    EXPECT_STREQ(error.what(),
                 "The dialect that this schema declares does not define the "
                 "keyword that declares it");
  } catch (...) {
    FAIL();
  }
}

TEST(openapi_3_0_refuses_a_declaration_on_a_subschema_that_opens_a_resource) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "pet": {
        "$id": "https://example.com/pet",
        "$schema": "tag:spec.openapis.org,2024-10-18:oas/3.0/dialect",
        "type": "string"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaDialectImpossibleError &error) {
    EXPECT_EQ(error.keyword(), "$schema");
    EXPECT_EQ(error.dialect(),
              "tag:spec.openapis.org,2024-10-18:oas/3.0/dialect");
    EXPECT_EQ(sourcemeta::core::to_string(error.location()), "/$defs/pet");
    EXPECT_STREQ(error.what(),
                 "The dialect that this schema declares does not define the "
                 "keyword that declares it");
  } catch (...) {
    FAIL();
  }
}

TEST(openapi_3_0_refuses_a_declaration_inside_the_reserved_location) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "x-definitions": {
      "pet": {
        "$schema": "tag:spec.openapis.org,2024-10-18:oas/3.0/dialect",
        "type": "string"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver,
        "tag:spec.openapis.org,2024-10-18:oas/3.0/dialect"};
    FAIL();
  } catch (const sourcemeta::core::SchemaDialectImpossibleError &error) {
    EXPECT_EQ(error.keyword(), "$schema");
    EXPECT_EQ(error.dialect(),
              "tag:spec.openapis.org,2024-10-18:oas/3.0/dialect");
    EXPECT_EQ(sourcemeta::core::to_string(error.location()),
              "/x-definitions/pet");
    EXPECT_STREQ(error.what(),
                 "The dialect that this schema declares does not define the "
                 "keyword that declares it");
  } catch (...) {
    FAIL();
  }
}

TEST(a_metaschema_outside_the_selected_schema_is_out_of_scope) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$defs": {
      "https://example.com/meta": {
        "$id": "https://example.com/meta",
        "$schema": "https://json-schema.org/draft/2020-12/schema",
        "$vocabulary": {
          "https://json-schema.org/draft/2020-12/vocab/core": true
        }
      }
    },
    "selected": {
      "$id": "https://example.com/selected",
      "$schema": "https://example.com/meta"
    }
  })JSON");

  const sourcemeta::core::Pointer selected{"selected"};

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References,
        document,
        sourcemeta::core::schema_walker,
        sourcemeta::core::schema_resolver,
        "https://json-schema.org/draft/2020-12/schema",
        "",
        sourcemeta::core::SchemaFrame::IdentifierMode::Additional,
        {sourcemeta::core::to_weak_pointer(selected)}};
    FAIL();
  } catch (const sourcemeta::core::SchemaResolutionError &error) {
    EXPECT_EQ(error.identifier(), "https://example.com/meta");
    EXPECT_STREQ(error.what(),
                 "Could not resolve the metaschema of the schema");
    EXPECT_TRUE(error.location().empty());
    EXPECT_FALSE(error.fragment().has_value());
  } catch (...) {
    FAIL();
  }
}

TEST(a_metaschema_carried_by_another_selected_path_is_out_of_scope) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "a": {
      "$id": "https://example.com/a",
      "$schema": "https://example.com/meta",
      "$defs": {
        "https://example.com/meta": {
          "$id": "https://example.com/meta",
          "$schema": "https://json-schema.org/draft/2020-12/schema",
          "$vocabulary": {
            "https://json-schema.org/draft/2020-12/vocab/core": true
          }
        }
      }
    },
    "b": {
      "$id": "https://example.com/b",
      "$schema": "https://example.com/meta"
    }
  })JSON");

  const sourcemeta::core::Pointer first{"a"};
  const sourcemeta::core::Pointer second{"b"};

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References,
        document,
        sourcemeta::core::schema_walker,
        sourcemeta::core::schema_resolver,
        "https://json-schema.org/draft/2020-12/schema",
        "",
        sourcemeta::core::SchemaFrame::IdentifierMode::Additional,
        {sourcemeta::core::to_weak_pointer(first),
         sourcemeta::core::to_weak_pointer(second)}};
    FAIL();
  } catch (const sourcemeta::core::SchemaResolutionError &error) {
    EXPECT_EQ(error.identifier(), "https://example.com/meta");
    EXPECT_TRUE(error.location().empty());
    EXPECT_FALSE(error.fragment().has_value());
  } catch (...) {
    FAIL();
  }
}

// JSON Schema 2020-12 Section 8.2.2 gives the anchor production as
// "^[A-Za-z_][-A-Za-z0-9._]*$", so the first character may be a letter or an
// underscore and nothing else
TEST(anchor_2020_12_starting_with_a_digit) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$anchor": "1foo"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_STREQ(error.what(), "Invalid anchor value");
    EXPECT_EQ(error.keyword(), "$anchor");
    EXPECT_EQ(error.value(), "1foo");
  } catch (...) {
    FAIL();
  }
}

// Every character the production admits after the first is accepted, and the
// tilde sits above them all so it closes the run
TEST(anchor_2020_12_holding_every_admitted_character_then_one_that_is_not) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$anchor": "aA1_.~"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_STREQ(error.what(), "Invalid anchor value");
    EXPECT_EQ(error.keyword(), "$anchor");
    EXPECT_EQ(error.value(), "aA1_.~");
  } catch (...) {
    FAIL();
  }
}

// The dynamic anchor of the same revision is held to the same production
TEST(dynamic_anchor_2020_12_starting_with_a_digit) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$dynamicAnchor": "1foo"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_STREQ(error.what(), "Invalid dynamic anchor value");
    EXPECT_EQ(error.keyword(), "$dynamicAnchor");
    EXPECT_EQ(error.value(), "1foo");
  } catch (...) {
    FAIL();
  }
}

// JSON Schema 2019-09 Section 8.2.3 gives the anchor production as
// "^[A-Za-z][-A-Za-z0-9.:_]*$", so it opens with a letter alone and admits a
// colon after it
TEST(anchor_2019_09_starting_with_an_underscore) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "$anchor": "_foo"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_STREQ(error.what(), "Invalid anchor value");
    EXPECT_EQ(error.keyword(), "$anchor");
    EXPECT_EQ(error.value(), "_foo");
  } catch (...) {
    FAIL();
  }
}

TEST(anchor_2019_09_starting_above_the_letters) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "$anchor": "~foo"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_STREQ(error.what(), "Invalid anchor value");
    EXPECT_EQ(error.keyword(), "$anchor");
    EXPECT_EQ(error.value(), "~foo");
  } catch (...) {
    FAIL();
  }
}

TEST(anchor_2019_09_holding_every_admitted_character_then_one_that_is_not) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "$anchor": "aA1-_.:~"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_STREQ(error.what(), "Invalid anchor value");
    EXPECT_EQ(error.keyword(), "$anchor");
    EXPECT_EQ(error.value(), "aA1-_.:~");
  } catch (...) {
    FAIL();
  }
}

// Draft 7 spells a plain name fragment inside the identifier, and holds it to
// the same production the later revision gives the anchor
TEST(draft7_identifier_fragment_holding_a_character_that_is_not_admitted) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "http://json-schema.org/draft-07/schema#",
    "$id": "#aA1-_.:~"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_STREQ(error.what(), "Invalid anchor value");
    EXPECT_EQ(error.keyword(), "$id");
    EXPECT_EQ(error.value(), "#aA1-_.:~");
  } catch (...) {
    FAIL();
  }
}

// JSON Schema 2020-12 Section 8.2.2 writes a plain name as
// `[A-Za-z_][A-Za-z0-9._-]*`, so a first character above the letters it admits
// opens no anchor
TEST(anchor_with_a_first_character_above_the_letters) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$anchor": "{foo",
    "$schema": "https://json-schema.org/draft/2020-12/schema"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_STREQ(error.what(), "Invalid anchor value");
    EXPECT_EQ(error.keyword(), "$anchor");
    EXPECT_EQ(error.value(), "{foo");
  } catch (...) {
    FAIL();
  }
}

// RFC 3986 Section 5.1 keeps a fragment out of a base URI, and a fragment that
// is empty states nothing, so one spelled with nothing after the number sign
// leaves the base meaning what it would without it
TEST(default_base_with_an_empty_fragment_is_accepted) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema"
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References,
      document,
      sourcemeta::core::schema_walker,
      sourcemeta::core::schema_resolver,
      "",
      "",
      sourcemeta::core::SchemaFrame::IdentifierMode::Additional,
      {sourcemeta::core::EMPTY_WEAK_POINTER},
      "https://www.sourcemeta.com/test#"};

  EXPECT_TRUE(frame.traverse("https://www.sourcemeta.com/test").has_value());
}

// An identifier states the same thing with an empty fragment as without one
TEST(root_identifier_with_an_empty_fragment_is_accepted) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://www.sourcemeta.com/schema#"
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_TRUE(frame.traverse("https://www.sourcemeta.com/schema").has_value());
}

// JSON Schema 2020-12 Section 8.2.2 writes an anchor as a string, so a value
// of any other kind names no anchor at all
TEST(anchor_that_is_not_a_string_names_nothing) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "$anchor": 5
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_FALSE(frame.traverse("#5").has_value());
}

TEST(root_identifier_with_an_empty_fragment_is_accepted_in_root_mode) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://www.sourcemeta.com/schema#"
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Root, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_TRUE(frame.traverse("https://www.sourcemeta.com/schema").has_value());
}

// The older drafts spell an anchor as an identifier of nothing but a fragment,
// so one that carries a fragment on top of everything else is neither
TEST(draft7_root_identifier_with_a_fragment_in_root_mode) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "http://json-schema.org/draft-07/schema#",
    "$id": "https://www.sourcemeta.com/schema#foo"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::Root, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(),
                 "Identifiers may only carry a fragment when they consist of "
                 "nothing else");
    EXPECT_EQ(error.identifier(), "https://www.sourcemeta.com/schema#foo");
  } catch (...) {
    FAIL();
  }
}

// The later drafts leave no room for a fragment in an identifier at all
TEST(root_identifier_with_a_fragment_in_root_mode) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://www.sourcemeta.com/schema#foo"
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::Root, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(),
                 "Identifiers must not contain non-empty fragments");
    EXPECT_EQ(error.identifier(), "https://www.sourcemeta.com/schema#foo");
  } catch (...) {
    FAIL();
  }
}

// The dialect a subschema declares is read as a URI so that it can be resolved
// against the one in force, so a value that is no URI names no dialect
TEST(subschema_dialect_that_is_not_a_uri) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "inner": {
        "$schema": "http://example.com:99999999999/"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$schema");
    EXPECT_EQ(error.value(), "http://example.com:99999999999/");
  } catch (...) {
    FAIL();
  }
}

// A dialect is a URI, so one that cannot be parsed as such is refused where it
// is read rather than carried as far as whatever would resolve it
TEST(embedded_resource_whose_dialect_is_unparseable) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://example.com/schema",
    "$defs": {
      "embedded": {
        "$id": "https://example.com/embedded",
        "$schema": "http://[vA.123456"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_EQ(error.keyword(), "$schema");
    EXPECT_EQ(error.value(), "http://[vA.123456");
    EXPECT_STREQ(error.what(), "The dialect is not a valid URI");
  } catch (...) {
    FAIL();
  }
}

// Framing only the given paths leaves the document itself unregistered, so
// there is no root to read a meta-schema off of
TEST(metaschema_of_a_frame_that_never_registered_the_document) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "wrapper": {
      "$schema": "https://json-schema.org/draft/2020-12/schema",
      "type": "string"
    }
  })JSON");

  const sourcemeta::core::Pointer wrapper{"wrapper"};
  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References,
      document,
      sourcemeta::core::schema_walker,
      sourcemeta::core::schema_resolver,
      "",
      "",
      sourcemeta::core::SchemaFrame::IdentifierMode::Additional,
      {sourcemeta::core::to_weak_pointer(wrapper)}};

  try {
    [[maybe_unused]] const auto &metaschema{
        frame.metaschema(sourcemeta::core::schema_resolver)};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(), "The schema has no root location");
  } catch (...) {
    FAIL();
  }
}

// A document may carry the meta-schema it declares, and settling a base
// dialect then walks from that copy to whatever it declares in turn. A copy
// that names itself as its own dialect ends that walk nowhere
TEST(embedded_metaschema_that_declares_itself) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://example.com/meta",
    "$id": "https://example.com/schema",
    "$defs": {
      "meta": {
        "$id": "https://example.com/meta",
        "$schema": "https://example.com/meta"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaUnknownBaseDialectError &error) {
    EXPECT_STREQ(error.what(),
                 "Could not determine the base dialect of the schema");
  } catch (...) {
    FAIL();
  }
}

TEST(embedded_metaschema_relative_identifier_under_a_different_base) {
  // The identifier resolves against this document's base, which names a
  // different resource than the one the meta-schema asks for
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://example.com/meta",
    "$id": "https://elsewhere.com/schema",
    "type": "string",
    "definitions": {
      "m": {
        "$id": "meta",
        "$schema": "http://json-schema.org/draft-07/schema#",
        "type": "object"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaResolutionError &error) {
    EXPECT_STREQ(error.what(),
                 "Could not resolve the metaschema of the schema");
    EXPECT_EQ(error.identifier(), "https://example.com/meta");
    EXPECT_TRUE(error.location().empty());
    EXPECT_FALSE(error.fragment().has_value());
  } catch (...) {
    FAIL();
  }
}

TEST(embedded_metaschema_empty_identifier_declares_no_resource) {
  // An empty identifier declares no resource, so it does not name the
  // meta-schema merely by resolving to the base it sits under
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://example.com/meta",
    "$id": "https://example.com/meta",
    "definitions": {
      "m": {
        "$id": "",
        "$schema": "http://json-schema.org/draft-07/schema#",
        "type": "object"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaResolutionError &error) {
    EXPECT_STREQ(error.what(),
                 "Could not resolve the metaschema of the schema");
    EXPECT_EQ(error.identifier(), "https://example.com/meta");
    EXPECT_TRUE(error.location().empty());
    EXPECT_FALSE(error.fragment().has_value());
  } catch (...) {
    FAIL();
  }
}

TEST(embedded_metaschema_fragment_identifier_declares_no_resource) {
  // An empty fragment is dropped on canonicalisation, so this spelling would
  // otherwise resolve to the base and answer for it
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://example.com/meta",
    "$id": "https://example.com/meta",
    "definitions": {
      "m": {
        "$id": "#",
        "$schema": "http://json-schema.org/draft-07/schema#",
        "type": "object"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaResolutionError &error) {
    EXPECT_STREQ(error.what(),
                 "Could not resolve the metaschema of the schema");
    EXPECT_EQ(error.identifier(), "https://example.com/meta");
    EXPECT_TRUE(error.location().empty());
    EXPECT_FALSE(error.fragment().has_value());
  } catch (...) {
    FAIL();
  }
}

TEST(embedded_metaschema_relative_base_is_not_resolved) {
  // The base is itself relative, and this layer is handed a single document
  // rather than the chain of bases above it, so there is nothing to anchor
  // against and the identifier is left unresolved
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://example.com/nested/meta",
    "$id": "nested/",
    "definitions": {
      "m": {
        "$id": "meta",
        "$schema": "http://json-schema.org/draft-07/schema#",
        "type": "object"
      }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaResolutionError &error) {
    EXPECT_STREQ(error.what(),
                 "Could not resolve the metaschema of the schema");
    EXPECT_EQ(error.identifier(), "https://example.com/nested/meta");
    EXPECT_TRUE(error.location().empty());
    EXPECT_FALSE(error.fragment().has_value());
  } catch (...) {
    FAIL();
  }
}

// JSON Schema 2020-12 Section 8.2.2 holds the opening character of an anchor
// to a letter or an underscore, which a digit is neither of
TEST(an_anchor_that_opens_with_a_digit) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://example.com/anchors",
    "$defs": { "one": { "$anchor": "1foo" } }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_STREQ(error.what(), "Invalid anchor value");
    EXPECT_EQ(error.keyword(), "$anchor");
    EXPECT_EQ(error.value(), "1foo");
  } catch (...) {
    FAIL();
  }
}

// The characters an anchor may carry past the first are letters, digits, the
// hyphen, the underscore, and the period, and nothing else
TEST(an_anchor_that_carries_a_character_of_no_class) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://example.com/anchors",
    "$defs": { "one": { "$anchor": "a!b" } }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_STREQ(error.what(), "Invalid anchor value");
    EXPECT_EQ(error.keyword(), "$anchor");
    EXPECT_EQ(error.value(), "a!b");
  } catch (...) {
    FAIL();
  }
}

TEST(a_2019_09_anchor_that_carries_a_character_of_no_class) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "$id": "https://example.com/anchors",
    "$defs": { "one": { "$anchor": "a!b" } }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_STREQ(error.what(), "Invalid anchor value");
    EXPECT_EQ(error.keyword(), "$anchor");
    EXPECT_EQ(error.value(), "a!b");
  } catch (...) {
    FAIL();
  }
}

// Two resources of the same identifier name one place twice, which leaves
// every reference to it naming two schemas at once
TEST(two_subschemas_that_declare_the_same_identifier) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://example.com/root",
    "$defs": {
      "one": { "$id": "https://example.com/same" },
      "two": { "$id": "https://example.com/same" }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaFrameError &error) {
    EXPECT_STREQ(error.what(), "Schema identifier already exists");
  } catch (...) {
    FAIL();
  }
}

// A dialect is named by a URI, and framing writes down a reference to the one
// every schema names, so a name that reads as no URI is nothing to write down
TEST(a_subschema_whose_dialect_is_no_uri) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://example.com/root",
    "$defs": {
      "one": { "$schema": "http://[" }
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_STREQ(error.what(), "The dialect is not a valid URI");
    EXPECT_EQ(error.keyword(), "$schema");
    EXPECT_EQ(error.value(), "http://[");
  } catch (...) {
    FAIL();
  }
}

// The letters an anchor may open with are the two alphabetic ranges, and the
// characters between them are of neither, which the underscore of 2020-12 is
// the one exception to
TEST(an_anchor_that_opens_between_the_two_letter_ranges) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://example.com/anchors",
    "$defs": { "one": { "$anchor": "[foo" } }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_STREQ(error.what(), "Invalid anchor value");
    EXPECT_EQ(error.keyword(), "$anchor");
    EXPECT_EQ(error.value(), "[foo");
  } catch (...) {
    FAIL();
  }
}

TEST(an_anchor_that_carries_a_character_between_the_two_letter_ranges) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://example.com/anchors",
    "$defs": { "one": { "$anchor": "a[b" } }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_STREQ(error.what(), "Invalid anchor value");
    EXPECT_EQ(error.keyword(), "$anchor");
    EXPECT_EQ(error.value(), "a[b");
  } catch (...) {
    FAIL();
  }
}

TEST(a_2019_09_anchor_that_carries_a_character_between_the_letter_ranges) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "$id": "https://example.com/anchors",
    "$defs": { "one": { "$anchor": "a[b" } }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_STREQ(error.what(), "Invalid anchor value");
    EXPECT_EQ(error.keyword(), "$anchor");
    EXPECT_EQ(error.value(), "a[b");
  } catch (...) {
    FAIL();
  }
}

// A dialect the resolver answers for settles the base dialect without the name
// it answers to having to read as a URI, which the pass that reads references
// then has to turn down, since a reference is resolved against a base and a
// name that is no URI states none
TEST(dialect_that_resolves_without_reading_as_a_uri) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "http://[",
    "$id": "https://example.com/root"
  })JSON");

  const sourcemeta::core::JSON metaschema =
      sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$vocabulary": {
      "https://json-schema.org/draft/2020-12/vocab/core": true
    }
  })JSON");

  try {
    [[maybe_unused]] const sourcemeta::core::SchemaFrame frame{
        sourcemeta::core::SchemaFrame::Mode::References, document,
        sourcemeta::core::schema_walker,
        [&metaschema](std::string_view identifier)
            -> sourcemeta::core::SchemaResolverResult {
          if (identifier == "http://[") {
            // The value outlives this call and goes back by reference, so there
            // is no move to be had
            // NOLINTNEXTLINE(performance-no-automatic-move)
            return metaschema;
          }

          return sourcemeta::core::schema_resolver(identifier);
        }};
    FAIL();
  } catch (const sourcemeta::core::SchemaKeywordError &error) {
    EXPECT_STREQ(error.what(), "The dialect is not a valid URI");
    EXPECT_EQ(error.keyword(), "$schema");
    EXPECT_EQ(error.value(), "http://[");
  } catch (...) {
    FAIL();
  }
}
