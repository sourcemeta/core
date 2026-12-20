#include <sourcemeta/core/json.h>
#include <sourcemeta/core/jsonpointer.h>
#include <sourcemeta/core/jsonschema.h>
#include <sourcemeta/core/test.h>

#include <cstddef>     // std::size_t
#include <optional>    // std::optional, std::nullopt
#include <string>      // std::string
#include <string_view> // std::string_view
#include <vector>      // std::vector

#define EXPECT_VOCABULARY_REQUIRED(vocabularies, expected_known)               \
  EXPECT_TRUE(                                                                 \
      (vocabularies)                                                           \
          .contains(                                                           \
              sourcemeta::core::SchemaVocabularies::Known::expected_known));   \
  EXPECT_TRUE(                                                                 \
      (vocabularies)                                                           \
          .get(sourcemeta::core::SchemaVocabularies::Known::expected_known)    \
          .value())

#define EXPECT_OPTIONAL_POINTER(optional_value, expected_optional)             \
  if (std::optional<std::string>{expected_optional}.has_value()) {             \
    EXPECT_TRUE((optional_value).has_value());                                 \
    EXPECT_EQ(sourcemeta::core::to_string((optional_value).value()),           \
              std::optional<std::string>{expected_optional}.value());          \
  } else {                                                                     \
    EXPECT_FALSE((optional_value).has_value());                                \
  }

#define TO_POINTER(pointer_string)                                             \
  sourcemeta::core::to_pointer((pointer_string))

#define EXPECT_FRAME(frame, expected_type, reference, root_id,                 \
                     expected_pointer, expected_dialect,                       \
                     expected_base_dialect, expected_base,                     \
                     expected_relative_pointer, expected_parent,               \
                     expected_property_name, expected_orphan)                  \
  EXPECT_TRUE((frame).location((expected_type), (reference)).has_value());     \
  EXPECT_EQ((frame).root(), (root_id));                                        \
  EXPECT_EQ(                                                                   \
      sourcemeta::core::to_string((frame)                                      \
                                      .location((expected_type), (reference))  \
                                      .value()                                 \
                                      .get()                                   \
                                      .pointer),                               \
      (expected_pointer));                                                     \
  EXPECT_EQ(                                                                   \
      (frame).location((expected_type), (reference)).value().get().dialect,    \
      (expected_dialect));                                                     \
  EXPECT_EQ((frame).location((expected_type), (reference)).value().get().base, \
            (expected_base));                                                  \
  EXPECT_TRUE((frame)                                                          \
                  .traverse((frame)                                            \
                                .location((expected_type), (reference))        \
                                .value()                                       \
                                .get()                                         \
                                .base)                                         \
                  .has_value());                                               \
  EXPECT_EQ((frame)                                                            \
                .location((expected_type), (reference))                        \
                .value()                                                       \
                .get()                                                         \
                .base_dialect,                                                 \
            sourcemeta::core::SchemaBaseDialect::expected_base_dialect);       \
  EXPECT_EQ(                                                                   \
      sourcemeta::core::to_string((frame).relative_instance_location(          \
          (frame).location((expected_type), (reference)).value().get())),      \
      (expected_relative_pointer));                                            \
  EXPECT_OPTIONAL_POINTER(                                                     \
      (frame).location((expected_type), (reference)).value().get().parent,     \
      expected_parent);                                                        \
  EXPECT_EQ((frame)                                                            \
                .location((expected_type), (reference))                        \
                .value()                                                       \
                .get()                                                         \
                .property_name,                                                \
            (expected_property_name));                                         \
  EXPECT_EQ(                                                                   \
      (frame).location((expected_type), (reference)).value().get().orphan,     \
      (expected_orphan));

#define EXPECT_FRAME_STATIC(                                                   \
    frame, reference, root_id, expected_pointer, expected_dialect,             \
    expected_base_dialect, expected_base, expected_relative_pointer,           \
    expected_parent, expected_property_name, expected_orphan)                  \
  EXPECT_FRAME(frame, sourcemeta::core::SchemaReferenceType::Static,           \
               reference, root_id, expected_pointer, expected_dialect,         \
               expected_base_dialect, expected_base,                           \
               expected_relative_pointer, expected_parent,                     \
               expected_property_name, expected_orphan)

#define EXPECT_FRAME_STATIC_RESOURCE(                                          \
    frame, reference, root_id, expected_pointer, expected_dialect,             \
    expected_base_dialect, expected_base, expected_relative_pointer,           \
    expected_parent, expected_property_name, expected_orphan)                  \
  EXPECT_FRAME_STATIC(frame, reference, root_id, expected_pointer,             \
                      expected_dialect, expected_base_dialect, expected_base,  \
                      expected_relative_pointer, expected_parent,              \
                      expected_property_name, expected_orphan)                 \
  EXPECT_EQ((frame)                                                            \
                .location(sourcemeta::core::SchemaReferenceType::Static,       \
                          (reference))                                         \
                .value()                                                       \
                .get()                                                         \
                .type,                                                         \
            sourcemeta::core::SchemaFrame::LocationType::Resource);

#define EXPECT_FRAME_STATIC_POINTER(                                           \
    frame, reference, root_id, expected_pointer, expected_dialect,             \
    expected_base_dialect, expected_base, expected_relative_pointer,           \
    expected_parent, expected_property_name, expected_orphan)                  \
  EXPECT_FRAME_STATIC(frame, reference, root_id, expected_pointer,             \
                      expected_dialect, expected_base_dialect, expected_base,  \
                      expected_relative_pointer, expected_parent,              \
                      expected_property_name, expected_orphan)                 \
  EXPECT_EQ((frame)                                                            \
                .location(sourcemeta::core::SchemaReferenceType::Static,       \
                          (reference))                                         \
                .value()                                                       \
                .get()                                                         \
                .type,                                                         \
            sourcemeta::core::SchemaFrame::LocationType::Pointer);

#define EXPECT_FRAME_STATIC_SUBSCHEMA(                                         \
    frame, reference, root_id, expected_pointer, expected_dialect,             \
    expected_base_dialect, expected_base, expected_relative_pointer,           \
    expected_parent, expected_property_name, expected_orphan)                  \
  EXPECT_FRAME_STATIC(frame, reference, root_id, expected_pointer,             \
                      expected_dialect, expected_base_dialect, expected_base,  \
                      expected_relative_pointer, expected_parent,              \
                      expected_property_name, expected_orphan)                 \
  EXPECT_EQ((frame)                                                            \
                .location(sourcemeta::core::SchemaReferenceType::Static,       \
                          (reference))                                         \
                .value()                                                       \
                .get()                                                         \
                .type,                                                         \
            sourcemeta::core::SchemaFrame::LocationType::Subschema);

#define EXPECT_REFERENCE(frame, expected_type, expected_pointer, expected_uri, \
                         expected_base, expected_fragment, expected_original)  \
  {                                                                            \
    const auto __ref_pointer{TO_POINTER(expected_pointer)};                    \
    const auto __ref_entry{(frame).reference(                                  \
        expected_type, sourcemeta::core::to_weak_pointer(__ref_pointer))};     \
    EXPECT_TRUE(__ref_entry.has_value());                                      \
    EXPECT_EQ(__ref_entry->get().destination, (expected_uri));                 \
    EXPECT_EQ(__ref_entry->get().base, (expected_base));                       \
    EXPECT_EQ(__ref_entry->get().fragment, (expected_fragment));               \
    EXPECT_EQ(__ref_entry->get().original, (expected_original));               \
  }

#define EXPECT_STATIC_REFERENCE(frame, expected_pointer, expected_uri,         \
                                expected_base, expected_fragment,              \
                                expected_original)                             \
  EXPECT_REFERENCE(frame, sourcemeta::core::SchemaReferenceType::Static,       \
                   expected_pointer, expected_uri, expected_base,              \
                   expected_fragment, expected_original)

static auto metaschema_test_resolver(std::string_view identifier)
    -> sourcemeta::core::SchemaResolverResult {
  if (identifier == "https://example.com/meta") {
    return sourcemeta::core::parse_json(R"JSON({
      "$id": "https://example.com/meta",
      "$schema": "https://json-schema.org/draft/2020-12/schema"
    })JSON");
  }

  if (identifier == "meta") {
    return sourcemeta::core::parse_json(R"JSON({
      "$schema": "https://json-schema.org/draft/2020-12/schema"
    })JSON");
  }

  if (identifier == "https://example.com/two-cores") {
    return sourcemeta::core::parse_json(R"JSON({
      "$id": "https://example.com/two-cores",
      "$schema": "https://json-schema.org/draft/2020-12/schema",
      "$vocabulary": {
        "https://json-schema.org/draft/2020-12/vocab/core": true,
        "https://json-schema.org/draft/2019-09/vocab/core": true
      }
    })JSON");
  }

  return sourcemeta::core::schema_resolver(identifier);
}

struct LocationUriIs {
  std::string_view expected;

  auto operator()(const sourcemeta::core::SchemaReferenceType,
                  const std::string_view uri,
                  const sourcemeta::core::SchemaFrame::Location &) const
      -> bool {
    return uri == this->expected;
  }
};

// What this looks at is whichever of its members is set, which is what lets
// every reference search below read off one instantiation
struct ReferenceMatches {
  std::optional<sourcemeta::core::SchemaReferenceType> type{};
  std::string_view origin{};
  std::string_view destination{};
  bool otherwise{false};

  auto
  operator()(const sourcemeta::core::SchemaReferenceType reference_type,
             const sourcemeta::core::WeakPointer &written_at,
             const sourcemeta::core::SchemaFrame::Reference &reference) const
      -> bool {
    if (this->type.has_value()) {
      return reference_type == this->type.value();
    }

    if (!this->origin.empty()) {
      return sourcemeta::core::to_string(written_at) == this->origin;
    }

    if (!this->destination.empty()) {
      return reference.destination == this->destination;
    }

    return this->otherwise;
  }
};

struct AnchorUriIs {
  std::string_view expected;

  auto operator()(const std::string_view uri,
                  const sourcemeta::core::SchemaFrame::Location &) const
      -> bool {
    return uri == this->expected;
  }
};

struct LocationPointerIs {
  std::string_view expected;

  auto operator()(const sourcemeta::core::SchemaFrame::Location &location) const
      -> bool {
    return sourcemeta::core::to_string(location.pointer) == this->expected;
  }
};

TEST(to_json_mode_references_with_tracking) {
  sourcemeta::core::PointerPositionTracker tracker;
  sourcemeta::core::JSON document{nullptr};
  sourcemeta::core::parse_json(R"JSON({
    "$id": "https://www.sourcemeta.com/test",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "properties": {
      "foo": {
        "$ref": "bar"
      },
      "bar": {
        "id": "bar",
        "$schema": "http://json-schema.org/draft-04/schema#",
        "type": "string"
      }
    }
  })JSON",
                               document, std::ref(tracker));

  sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const auto result{frame.to_json(sourcemeta::core::schema_resolver, tracker)};

  const auto expected = sourcemeta::core::parse_json(R"JSON(
  {
    "mode": "references",
    "locations": {
      "static": {
        "https://www.sourcemeta.com/bar": {
          "parent": "",
          "type": "resource",
          "root": "https://www.sourcemeta.com/test",
          "base": "https://www.sourcemeta.com/bar",
          "pointer": "/properties/bar",
          "position": [ 8, 7, 12, 7 ],
          "relativePointer": "",
          "dialect": "http://json-schema.org/draft-04/schema#",
          "baseDialect": "http://json-schema.org/draft-04/schema#",
          "propertyName": false,
          "orphan": false,
          "hasReferencesTo": true,
          "hasReferencesThrough": true,
          "vocabularies": {
            "http://json-schema.org/draft-04/schema#": true
          }
        },
        "https://www.sourcemeta.com/test": {
          "parent": null,
          "type": "resource",
          "root": "https://www.sourcemeta.com/test",
          "base": "https://www.sourcemeta.com/test",
          "pointer": "",
          "position": [ 1, 1, 14, 3 ],
          "relativePointer": "",
          "dialect": "https://json-schema.org/draft/2020-12/schema",
          "baseDialect": "https://json-schema.org/draft/2020-12/schema",
          "propertyName": false,
          "orphan": false,
          "hasReferencesTo": false,
          "hasReferencesThrough": true,
          "vocabularies": {
            "https://json-schema.org/draft/2020-12/vocab/core": true,
            "https://json-schema.org/draft/2020-12/vocab/applicator": true,
            "https://json-schema.org/draft/2020-12/vocab/unevaluated": true,
            "https://json-schema.org/draft/2020-12/vocab/validation": true,
            "https://json-schema.org/draft/2020-12/vocab/meta-data": true,
            "https://json-schema.org/draft/2020-12/vocab/format-annotation": true,
            "https://json-schema.org/draft/2020-12/vocab/content": true
          }
        },
        "https://www.sourcemeta.com/test#/properties/bar": {
          "parent": "",
          "type": "subschema",
          "root": "https://www.sourcemeta.com/test",
          "base": "https://www.sourcemeta.com/bar",
          "pointer": "/properties/bar",
          "position": [ 8, 7, 12, 7 ],
          "relativePointer": "",
          "dialect": "http://json-schema.org/draft-04/schema#",
          "baseDialect": "http://json-schema.org/draft-04/schema#",
          "propertyName": false,
          "orphan": false,
          "hasReferencesTo": true,
          "hasReferencesThrough": true,
          "vocabularies": {
            "http://json-schema.org/draft-04/schema#": true
          }
        },
        "https://www.sourcemeta.com/test#/properties/foo": {
          "parent": "",
          "type": "subschema",
          "root": "https://www.sourcemeta.com/test",
          "base": "https://www.sourcemeta.com/test",
          "pointer": "/properties/foo",
          "position": [ 5, 7, 7, 7 ],
          "relativePointer": "/properties/foo",
          "dialect": "https://json-schema.org/draft/2020-12/schema",
          "baseDialect": "https://json-schema.org/draft/2020-12/schema",
          "propertyName": false,
          "orphan": false,
          "hasReferencesTo": false,
          "hasReferencesThrough": false,
          "vocabularies": {
            "https://json-schema.org/draft/2020-12/vocab/core": true,
            "https://json-schema.org/draft/2020-12/vocab/applicator": true,
            "https://json-schema.org/draft/2020-12/vocab/unevaluated": true,
            "https://json-schema.org/draft/2020-12/vocab/validation": true,
            "https://json-schema.org/draft/2020-12/vocab/meta-data": true,
            "https://json-schema.org/draft/2020-12/vocab/format-annotation": true,
            "https://json-schema.org/draft/2020-12/vocab/content": true
          }
        }
      },
      "dynamic": {}
    },
    "references": [
      {
        "type": "static",
        "origin": "/$schema",
        "position": [ 3, 5, 3, 61 ],
        "original": "https://json-schema.org/draft/2020-12/schema",
        "destination": "https://json-schema.org/draft/2020-12/schema",
        "base": "https://json-schema.org/draft/2020-12/schema",
        "fragment": null
      },
      {
        "type": "static",
        "origin": "/properties/bar/$schema",
        "position": [ 10, 9, 10, 60 ],
        "original": "http://json-schema.org/draft-04/schema#",
        "destination": "http://json-schema.org/draft-04/schema",
        "base": "http://json-schema.org/draft-04/schema",
        "fragment": null
      },
      {
        "type": "static",
        "origin": "/properties/foo/$ref",
        "position": [ 6, 9, 6, 21 ],
        "original": "bar",
        "destination": "https://www.sourcemeta.com/bar",
        "base": "https://www.sourcemeta.com/bar",
        "fragment": null
      }
    ]
  }
  )JSON");

  EXPECT_EQ(result, expected);
}

TEST(to_json_mode_references_with_tracking_empty) {
  sourcemeta::core::PointerPositionTracker tracker;

  // Note we purposely don't pass the tracker to the document
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://www.sourcemeta.com/test",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "properties": {
      "foo": {
        "$ref": "bar"
      },
      "bar": {
        "id": "bar",
        "$schema": "http://json-schema.org/draft-04/schema#",
        "type": "string"
      }
    }
  })JSON");

  sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const auto result{frame.to_json(sourcemeta::core::schema_resolver, tracker)};

  const auto expected = sourcemeta::core::parse_json(R"JSON(
  {
    "mode": "references",
    "locations": {
      "static": {
        "https://www.sourcemeta.com/bar": {
          "parent": "",
          "type": "resource",
          "root": "https://www.sourcemeta.com/test",
          "base": "https://www.sourcemeta.com/bar",
          "pointer": "/properties/bar",
          "position": null,
          "relativePointer": "",
          "dialect": "http://json-schema.org/draft-04/schema#",
          "baseDialect": "http://json-schema.org/draft-04/schema#",
          "propertyName": false,
          "orphan": false,
          "hasReferencesTo": true,
          "hasReferencesThrough": true,
          "vocabularies": {
            "http://json-schema.org/draft-04/schema#": true
          }
        },
        "https://www.sourcemeta.com/test": {
          "parent": null,
          "type": "resource",
          "root": "https://www.sourcemeta.com/test",
          "base": "https://www.sourcemeta.com/test",
          "pointer": "",
          "position": null,
          "relativePointer": "",
          "dialect": "https://json-schema.org/draft/2020-12/schema",
          "baseDialect": "https://json-schema.org/draft/2020-12/schema",
          "propertyName": false,
          "orphan": false,
          "hasReferencesTo": false,
          "hasReferencesThrough": true,
          "vocabularies": {
            "https://json-schema.org/draft/2020-12/vocab/core": true,
            "https://json-schema.org/draft/2020-12/vocab/applicator": true,
            "https://json-schema.org/draft/2020-12/vocab/unevaluated": true,
            "https://json-schema.org/draft/2020-12/vocab/validation": true,
            "https://json-schema.org/draft/2020-12/vocab/meta-data": true,
            "https://json-schema.org/draft/2020-12/vocab/format-annotation": true,
            "https://json-schema.org/draft/2020-12/vocab/content": true
          }
        },
        "https://www.sourcemeta.com/test#/properties/bar": {
          "parent": "",
          "type": "subschema",
          "root": "https://www.sourcemeta.com/test",
          "base": "https://www.sourcemeta.com/bar",
          "pointer": "/properties/bar",
          "position": null,
          "relativePointer": "",
          "dialect": "http://json-schema.org/draft-04/schema#",
          "baseDialect": "http://json-schema.org/draft-04/schema#",
          "propertyName": false,
          "orphan": false,
          "hasReferencesTo": true,
          "hasReferencesThrough": true,
          "vocabularies": {
            "http://json-schema.org/draft-04/schema#": true
          }
        },
        "https://www.sourcemeta.com/test#/properties/foo": {
          "parent": "",
          "type": "subschema",
          "root": "https://www.sourcemeta.com/test",
          "base": "https://www.sourcemeta.com/test",
          "pointer": "/properties/foo",
          "position": null,
          "relativePointer": "/properties/foo",
          "dialect": "https://json-schema.org/draft/2020-12/schema",
          "baseDialect": "https://json-schema.org/draft/2020-12/schema",
          "propertyName": false,
          "orphan": false,
          "hasReferencesTo": false,
          "hasReferencesThrough": false,
          "vocabularies": {
            "https://json-schema.org/draft/2020-12/vocab/core": true,
            "https://json-schema.org/draft/2020-12/vocab/applicator": true,
            "https://json-schema.org/draft/2020-12/vocab/unevaluated": true,
            "https://json-schema.org/draft/2020-12/vocab/validation": true,
            "https://json-schema.org/draft/2020-12/vocab/meta-data": true,
            "https://json-schema.org/draft/2020-12/vocab/format-annotation": true,
            "https://json-schema.org/draft/2020-12/vocab/content": true
          }
        }
      },
      "dynamic": {}
    },
    "references": [
      {
        "type": "static",
        "origin": "/$schema",
        "position": null,
        "original": "https://json-schema.org/draft/2020-12/schema",
        "destination": "https://json-schema.org/draft/2020-12/schema",
        "base": "https://json-schema.org/draft/2020-12/schema",
        "fragment": null
      },
      {
        "type": "static",
        "origin": "/properties/bar/$schema",
        "position": null,
        "original": "http://json-schema.org/draft-04/schema#",
        "destination": "http://json-schema.org/draft-04/schema",
        "base": "http://json-schema.org/draft-04/schema",
        "fragment": null
      },
      {
        "type": "static",
        "origin": "/properties/foo/$ref",
        "position": null,
        "original": "bar",
        "destination": "https://www.sourcemeta.com/bar",
        "base": "https://www.sourcemeta.com/bar",
        "fragment": null
      }
    ]
  }
  )JSON");

  EXPECT_EQ(result, expected);
}

// NOLINTNEXTLINE(google-readability-function-size,readability-function-size,readability-function-size)
TEST(embedded_custom_metaschema_across_two_frames) {
  const sourcemeta::core::JSON document_a =
      sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://example.com/meta",
    "$id": "https://example.com/schema",
    "type": "string",
    "$defs": {
      "https://example.com/meta": {
        "$id": "https://example.com/meta",
        "$schema": "https://json-schema.org/draft/2020-12/schema",
        "$vocabulary": {
          "https://json-schema.org/draft/2020-12/vocab/core": true,
          "https://json-schema.org/draft/2020-12/vocab/validation": true
        },
        "type": "object"
      }
    }
  })JSON");

  const sourcemeta::core::JSON document_b =
      sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://example.com/meta",
    "$id": "https://example.com/schema",
    "type": "string",
    "$defs": {
      "https://example.com/meta": {
        "$id": "https://example.com/meta",
        "$schema": "https://json-schema.org/draft/2020-12/schema",
        "$vocabulary": {
          "https://json-schema.org/draft/2020-12/vocab/core": true,
          "https://json-schema.org/draft/2020-12/vocab/applicator": true
        },
        "type": "object"
      }
    }
  })JSON");

  [[maybe_unused]] const sourcemeta::core::SchemaFrame frame_a{
      sourcemeta::core::SchemaFrame::Mode::References, document_a,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
  // This one takes a full inventory of the locations, pointers included
  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Pointers, document_b,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_EQ(frame.location_count(), 19);

  EXPECT_FRAME_STATIC_RESOURCE(
      frame, "https://example.com/schema", "https://example.com/schema", "",
      "https://example.com/meta", JSON_SCHEMA_2020_12,
      "https://example.com/schema", "", std::nullopt, false, false);
  EXPECT_FRAME_STATIC_RESOURCE(
      frame, "https://example.com/meta", "https://example.com/schema",
      "/$defs/https:~1~1example.com~1meta",
      "https://json-schema.org/draft/2020-12/schema", JSON_SCHEMA_2020_12,
      "https://example.com/meta", "", "", false, true);

  EXPECT_FRAME_STATIC_POINTER(frame, "https://example.com/schema#/$schema",
                              "https://example.com/schema", "/$schema",
                              "https://example.com/meta", JSON_SCHEMA_2020_12,
                              "https://example.com/schema", "/$schema", "",
                              false, false);
  EXPECT_FRAME_STATIC_POINTER(
      frame, "https://example.com/schema#/$id", "https://example.com/schema",
      "/$id", "https://example.com/meta", JSON_SCHEMA_2020_12,
      "https://example.com/schema", "/$id", "", false, false);
  EXPECT_FRAME_STATIC_POINTER(
      frame, "https://example.com/schema#/type", "https://example.com/schema",
      "/type", "https://example.com/meta", JSON_SCHEMA_2020_12,
      "https://example.com/schema", "/type", "", false, false);
  EXPECT_FRAME_STATIC_POINTER(
      frame, "https://example.com/schema#/$defs", "https://example.com/schema",
      "/$defs", "https://example.com/meta", JSON_SCHEMA_2020_12,
      "https://example.com/schema", "/$defs", "", false, false);
  EXPECT_FRAME_STATIC_SUBSCHEMA(
      frame, "https://example.com/schema#/$defs/https:~1~1example.com~1meta",
      "https://example.com/schema", "/$defs/https:~1~1example.com~1meta",
      "https://json-schema.org/draft/2020-12/schema", JSON_SCHEMA_2020_12,
      "https://example.com/meta", "", "", false, true);
  EXPECT_FRAME_STATIC_POINTER(
      frame,
      "https://example.com/schema#/$defs/https:~1~1example.com~1meta/$id",
      "https://example.com/schema", "/$defs/https:~1~1example.com~1meta/$id",
      "https://json-schema.org/draft/2020-12/schema", JSON_SCHEMA_2020_12,
      "https://example.com/meta", "/$id", "/$defs/https:~1~1example.com~1meta",
      false, true);
  EXPECT_FRAME_STATIC_POINTER(
      frame,
      "https://example.com/schema#/$defs/https:~1~1example.com~1meta/$schema",
      "https://example.com/schema",
      "/$defs/https:~1~1example.com~1meta/$schema",
      "https://json-schema.org/draft/2020-12/schema", JSON_SCHEMA_2020_12,
      "https://example.com/meta", "/$schema",
      "/$defs/https:~1~1example.com~1meta", false, true);
  EXPECT_FRAME_STATIC_POINTER(
      frame,
      "https://example.com/schema#/$defs/https:~1~1example.com~1meta/"
      "$vocabulary",
      "https://example.com/schema",
      "/$defs/https:~1~1example.com~1meta/$vocabulary",
      "https://json-schema.org/draft/2020-12/schema", JSON_SCHEMA_2020_12,
      "https://example.com/meta", "/$vocabulary",
      "/$defs/https:~1~1example.com~1meta", false, true);
  EXPECT_FRAME_STATIC_POINTER(
      frame,
      "https://example.com/schema#/$defs/https:~1~1example.com~1meta/"
      "$vocabulary/https:~1~1json-schema.org~1draft~12020-12~1vocab~1core",
      "https://example.com/schema",
      "/$defs/https:~1~1example.com~1meta/$vocabulary/"
      "https:~1~1json-schema.org~1draft~12020-12~1vocab~1core",
      "https://json-schema.org/draft/2020-12/schema", JSON_SCHEMA_2020_12,
      "https://example.com/meta",
      "/$vocabulary/https:~1~1json-schema.org~1draft~12020-12~1vocab~1core",
      "/$defs/https:~1~1example.com~1meta", false, true);
  EXPECT_FRAME_STATIC_POINTER(
      frame,
      "https://example.com/schema#/$defs/https:~1~1example.com~1meta/"
      "$vocabulary/"
      "https:~1~1json-schema.org~1draft~12020-12~1vocab~1applicator",
      "https://example.com/schema",
      "/$defs/https:~1~1example.com~1meta/$vocabulary/"
      "https:~1~1json-schema.org~1draft~12020-12~1vocab~1applicator",
      "https://json-schema.org/draft/2020-12/schema", JSON_SCHEMA_2020_12,
      "https://example.com/meta",
      "/$vocabulary/"
      "https:~1~1json-schema.org~1draft~12020-12~1vocab~1applicator",
      "/$defs/https:~1~1example.com~1meta", false, true);
  EXPECT_FRAME_STATIC_POINTER(
      frame,
      "https://example.com/schema#/$defs/https:~1~1example.com~1meta/type",
      "https://example.com/schema", "/$defs/https:~1~1example.com~1meta/type",
      "https://json-schema.org/draft/2020-12/schema", JSON_SCHEMA_2020_12,
      "https://example.com/meta", "/type", "/$defs/https:~1~1example.com~1meta",
      false, true);
  EXPECT_FRAME_STATIC_POINTER(
      frame, "https://example.com/meta#/$id", "https://example.com/schema",
      "/$defs/https:~1~1example.com~1meta/$id",
      "https://json-schema.org/draft/2020-12/schema", JSON_SCHEMA_2020_12,
      "https://example.com/meta", "/$id", "/$defs/https:~1~1example.com~1meta",
      false, true);
  EXPECT_FRAME_STATIC_POINTER(
      frame, "https://example.com/meta#/$schema", "https://example.com/schema",
      "/$defs/https:~1~1example.com~1meta/$schema",
      "https://json-schema.org/draft/2020-12/schema", JSON_SCHEMA_2020_12,
      "https://example.com/meta", "/$schema",
      "/$defs/https:~1~1example.com~1meta", false, true);
  EXPECT_FRAME_STATIC_POINTER(
      frame, "https://example.com/meta#/$vocabulary",
      "https://example.com/schema",
      "/$defs/https:~1~1example.com~1meta/$vocabulary",
      "https://json-schema.org/draft/2020-12/schema", JSON_SCHEMA_2020_12,
      "https://example.com/meta", "/$vocabulary",
      "/$defs/https:~1~1example.com~1meta", false, true);
  EXPECT_FRAME_STATIC_POINTER(
      frame,
      "https://example.com/meta#/$vocabulary/"
      "https:~1~1json-schema.org~1draft~12020-12~1vocab~1core",
      "https://example.com/schema",
      "/$defs/https:~1~1example.com~1meta/$vocabulary/"
      "https:~1~1json-schema.org~1draft~12020-12~1vocab~1core",
      "https://json-schema.org/draft/2020-12/schema", JSON_SCHEMA_2020_12,
      "https://example.com/meta",
      "/$vocabulary/https:~1~1json-schema.org~1draft~12020-12~1vocab~1core",
      "/$defs/https:~1~1example.com~1meta", false, true);
  EXPECT_FRAME_STATIC_POINTER(
      frame,
      "https://example.com/meta#/$vocabulary/"
      "https:~1~1json-schema.org~1draft~12020-12~1vocab~1applicator",
      "https://example.com/schema",
      "/$defs/https:~1~1example.com~1meta/$vocabulary/"
      "https:~1~1json-schema.org~1draft~12020-12~1vocab~1applicator",
      "https://json-schema.org/draft/2020-12/schema", JSON_SCHEMA_2020_12,
      "https://example.com/meta",
      "/$vocabulary/"
      "https:~1~1json-schema.org~1draft~12020-12~1vocab~1applicator",
      "/$defs/https:~1~1example.com~1meta", false, true);
  EXPECT_FRAME_STATIC_POINTER(
      frame, "https://example.com/meta#/type", "https://example.com/schema",
      "/$defs/https:~1~1example.com~1meta/type",
      "https://json-schema.org/draft/2020-12/schema", JSON_SCHEMA_2020_12,
      "https://example.com/meta", "/type", "/$defs/https:~1~1example.com~1meta",
      false, true);

  EXPECT_EQ(frame.reference_count(), 2);

  EXPECT_STATIC_REFERENCE(frame, "/$schema", "https://example.com/meta",
                          "https://example.com/meta", std::nullopt,
                          "https://example.com/meta");
  EXPECT_STATIC_REFERENCE(frame, "/$defs/https:~1~1example.com~1meta/$schema",
                          "https://json-schema.org/draft/2020-12/schema",
                          "https://json-schema.org/draft/2020-12/schema",
                          std::nullopt,
                          "https://json-schema.org/draft/2020-12/schema");

  const auto root_location{frame.traverse("https://example.com/schema")};
  EXPECT_TRUE(root_location.has_value());
  const auto root_vocabularies{frame.vocabularies(
      root_location->get(), sourcemeta::core::schema_resolver)};
  EXPECT_EQ(root_vocabularies.size(), 2);
  EXPECT_VOCABULARY_REQUIRED(root_vocabularies, JSON_SCHEMA_2020_12_CORE);
  EXPECT_VOCABULARY_REQUIRED(root_vocabularies, JSON_SCHEMA_2020_12_APPLICATOR);
  EXPECT_FALSE(
      root_vocabularies.contains(sourcemeta::core::SchemaVocabularies::Known::
                                     JSON_SCHEMA_2020_12_VALIDATION));
}

TEST(accessors_location_count) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": { "$anchor": "static-anchor", "type": "string" },
      "bar": { "$dynamicAnchor": "dynamic-anchor", "type": "number" },
      "baz": {
        "$id": "nested",
        "properties": {
          "deep": { "$ref": "https://example.com/schema#/$defs/foo" }
        }
      }
    },
    "properties": {
      "one": { "$ref": "#/$defs/foo" },
      "two": { "$dynamicRef": "#dynamic-anchor" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_EQ(frame.location_count(), 12);
}

TEST(accessors_reference_count) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": { "$anchor": "static-anchor", "type": "string" },
      "bar": { "$dynamicAnchor": "dynamic-anchor", "type": "number" },
      "baz": {
        "$id": "nested",
        "properties": {
          "deep": { "$ref": "https://example.com/schema#/$defs/foo" }
        }
      }
    },
    "properties": {
      "one": { "$ref": "#/$defs/foo" },
      "two": { "$dynamicRef": "#dynamic-anchor" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_EQ(frame.reference_count(), 4);
}

TEST(materialised_reference_target_with_percent_encoded_token) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "properties": {
      "a b": { "type": "string" },
      "other": { "$ref": "#/properties/a%20b/type" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  // The target is a keyword value rather than a schema, so only materialising
  // it puts it on the frame, and its fragment has to be decoded to get there
  const auto target{
      frame.location(sourcemeta::core::SchemaReferenceType::Static,
                     "https://example.com/schema#/properties/a%20b/type")};
  EXPECT_TRUE(target.has_value());
  EXPECT_EQ(sourcemeta::core::to_string(target.value().get().pointer),
            "/properties/a b/type");
}

// JSON Schema 2020-12 section 8.2.3.2 defers resolution to evaluation time
// only where the fragment is one that declaring a dynamic anchor could have
// created, and a JSON Pointer is never one of those
TEST(materialised_dynamic_reference_target_under_an_unknown_keyword) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$dynamicRef": "#/example",
    "example": { "type": "string" }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_FALSE(frame.has_dynamic_references());
  EXPECT_STATIC_REFERENCE(
      frame, "/$dynamicRef", "https://example.com/schema#/example",
      "https://example.com/schema", "/example", "#/example");
  const auto target{
      frame.location(sourcemeta::core::SchemaReferenceType::Static,
                     "https://example.com/schema#/example")};
  EXPECT_TRUE(target.has_value());
  EXPECT_EQ(sourcemeta::core::to_string(target.value().get().pointer),
            "/example");
}

TEST(accessors_has_dynamic_references) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "a": { "$id": "one", "$dynamicAnchor": "shared" },
      "b": { "$id": "two", "$dynamicAnchor": "shared" }
    },
    "properties": { "value": { "$dynamicRef": "#shared" } }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_TRUE(frame.has_dynamic_references());
  EXPECT_TRUE(frame.any_reference(ReferenceMatches{
      .type = sourcemeta::core::SchemaReferenceType::Dynamic}));
}

TEST(accessors_has_dynamic_references_after_static_rewrite) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": { "a": { "$dynamicAnchor": "only" } },
    "properties": { "value": { "$dynamicRef": "#only" } }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_FALSE(frame.has_dynamic_references());
}

TEST(accessors_has_dynamic_references_without_any) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "properties": { "one": { "$ref": "#" } }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_FALSE(frame.has_dynamic_references());
}

TEST(accessors_root_location_anonymous_with_default_base) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "items": { "type": "string" }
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
      "https://example.com/document"};

  EXPECT_TRUE(frame.root().empty());

  const auto result{frame.root_location()};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(sourcemeta::core::to_string(result.value().get().pointer), "");
  EXPECT_EQ(result.value().get().type,
            sourcemeta::core::SchemaFrame::LocationType::Subschema);
  EXPECT_EQ(result.value().get().base, "https://example.com/document");

  const auto by_uri{
      frame.location(sourcemeta::core::SchemaReferenceType::Static,
                     "https://example.com/document")};
  EXPECT_TRUE(by_uri.has_value());
  EXPECT_EQ(sourcemeta::core::to_string(by_uri.value().get().pointer), "");
}

TEST(accessors_root_location_with_identifier_and_default_base) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "other",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "items": { "type": "string" }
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
      "https://example.com/document"};

  EXPECT_EQ(frame.root(), "https://example.com/other");

  const auto result{frame.root_location()};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(sourcemeta::core::to_string(result.value().get().pointer), "");
  EXPECT_EQ(result.value().get().type,
            sourcemeta::core::SchemaFrame::LocationType::Resource);
  EXPECT_EQ(result.value().get().base, "https://example.com/other");
}

TEST(accessors_root_location_with_fragment_only_identifier) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "#tag",
    "$schema": "http://json-schema.org/draft-06/schema#",
    "type": "string"
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Root, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_TRUE(frame.root().empty());

  const auto result{frame.root_location()};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(sourcemeta::core::to_string(result.value().get().pointer), "");
  EXPECT_EQ(result.value().get().type,
            sourcemeta::core::SchemaFrame::LocationType::Subschema);
  EXPECT_TRUE(result.value().get().base.empty());
}

TEST(accessors_root_location_with_fragment_only_identifier_and_default_base) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "#tag",
    "$schema": "http://json-schema.org/draft-06/schema#",
    "type": "string"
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
      "https://example.com/document"};

  EXPECT_TRUE(frame.root().empty());

  const auto result{frame.root_location()};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(sourcemeta::core::to_string(result.value().get().pointer), "");
  EXPECT_EQ(result.value().get().type,
            sourcemeta::core::SchemaFrame::LocationType::Subschema);
  EXPECT_EQ(result.value().get().base, "https://example.com/document");

  const auto anchor{
      frame.location(sourcemeta::core::SchemaReferenceType::Static,
                     "https://example.com/document#tag")};
  EXPECT_TRUE(anchor.has_value());
  EXPECT_EQ(anchor.value().get().type,
            sourcemeta::core::SchemaFrame::LocationType::Anchor);
  EXPECT_EQ(sourcemeta::core::to_string(anchor.value().get().pointer), "");
}

TEST(accessors_root_location_with_fragment_only_identifier_and_default_id) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "#tag",
    "$schema": "http://json-schema.org/draft-06/schema#",
    "type": "string"
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References,
      document,
      sourcemeta::core::schema_walker,
      sourcemeta::core::schema_resolver,
      "",
      "https://example.com/name",
      sourcemeta::core::SchemaFrame::IdentifierMode::Additional,
      {sourcemeta::core::EMPTY_WEAK_POINTER},
      ""};

  EXPECT_EQ(frame.root(), "https://example.com/name");

  const auto result{frame.root_location()};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(sourcemeta::core::to_string(result.value().get().pointer), "");
  EXPECT_EQ(result.value().get().type,
            sourcemeta::core::SchemaFrame::LocationType::Resource);
  EXPECT_EQ(result.value().get().base, "https://example.com/name");

  const auto anchor{
      frame.location(sourcemeta::core::SchemaReferenceType::Static,
                     "https://example.com/name#tag")};
  EXPECT_TRUE(anchor.has_value());
  EXPECT_EQ(anchor.value().get().type,
            sourcemeta::core::SchemaFrame::LocationType::Anchor);
  EXPECT_EQ(sourcemeta::core::to_string(anchor.value().get().pointer), "");
}

TEST(
    accessors_root_location_with_fragment_only_identifier_and_fallback_default_id) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "#tag",
    "$schema": "http://json-schema.org/draft-06/schema#",
    "type": "string"
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References,
      document,
      sourcemeta::core::schema_walker,
      sourcemeta::core::schema_resolver,
      "",
      "https://example.com/name",
      sourcemeta::core::SchemaFrame::IdentifierMode::Fallback,
      {sourcemeta::core::EMPTY_WEAK_POINTER},
      ""};

  EXPECT_EQ(frame.root(), "https://example.com/name");

  const auto result{frame.root_location()};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(sourcemeta::core::to_string(result.value().get().pointer), "");
  EXPECT_EQ(result.value().get().type,
            sourcemeta::core::SchemaFrame::LocationType::Resource);
  EXPECT_EQ(result.value().get().base, "https://example.com/name");

  const auto anchor{
      frame.location(sourcemeta::core::SchemaReferenceType::Static,
                     "https://example.com/name#tag")};
  EXPECT_TRUE(anchor.has_value());
  EXPECT_EQ(anchor.value().get().type,
            sourcemeta::core::SchemaFrame::LocationType::Anchor);
  EXPECT_EQ(sourcemeta::core::to_string(anchor.value().get().pointer), "");
}

TEST(accessors_location_by_uri) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": { "$anchor": "static-anchor", "type": "string" },
      "bar": { "$dynamicAnchor": "dynamic-anchor", "type": "number" },
      "baz": {
        "$id": "nested",
        "properties": {
          "deep": { "$ref": "https://example.com/schema#/$defs/foo" }
        }
      }
    },
    "properties": {
      "one": { "$ref": "#/$defs/foo" },
      "two": { "$dynamicRef": "#dynamic-anchor" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const auto result{
      frame.location(sourcemeta::core::SchemaReferenceType::Static,
                     "https://example.com/schema#static-anchor")};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(sourcemeta::core::to_string(result.value().get().pointer),
            "/$defs/foo");
  EXPECT_EQ(result.value().get().type,
            sourcemeta::core::SchemaFrame::LocationType::Anchor);
}

TEST(accessors_location_by_uri_wrong_type) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": { "$anchor": "static-anchor", "type": "string" },
      "bar": { "$dynamicAnchor": "dynamic-anchor", "type": "number" },
      "baz": {
        "$id": "nested",
        "properties": {
          "deep": { "$ref": "https://example.com/schema#/$defs/foo" }
        }
      }
    },
    "properties": {
      "one": { "$ref": "#/$defs/foo" },
      "two": { "$dynamicRef": "#dynamic-anchor" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_FALSE(frame
                   .location(sourcemeta::core::SchemaReferenceType::Dynamic,
                             "https://example.com/schema#static-anchor")
                   .has_value());
}

TEST(accessors_location_by_uri_unknown) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": { "$anchor": "static-anchor", "type": "string" },
      "bar": { "$dynamicAnchor": "dynamic-anchor", "type": "number" },
      "baz": {
        "$id": "nested",
        "properties": {
          "deep": { "$ref": "https://example.com/schema#/$defs/foo" }
        }
      }
    },
    "properties": {
      "one": { "$ref": "#/$defs/foo" },
      "two": { "$dynamicRef": "#dynamic-anchor" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_FALSE(frame
                   .location(sourcemeta::core::SchemaReferenceType::Static,
                             "https://example.com/nowhere")
                   .has_value());
}

TEST(accessors_for_each_subschema) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": { "$anchor": "static-anchor", "type": "string" },
      "bar": { "$dynamicAnchor": "dynamic-anchor", "type": "number" },
      "baz": {
        "$id": "nested",
        "properties": {
          "deep": { "$ref": "https://example.com/schema#/$defs/foo" }
        }
      }
    },
    "properties": {
      "one": { "$ref": "#/$defs/foo" },
      "two": { "$dynamicRef": "#dynamic-anchor" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  std::vector<std::string> pointers;
  frame.for_each_subschema(
      [&pointers](const sourcemeta::core::SchemaFrame::Location &location) {
        pointers.push_back(sourcemeta::core::to_string(location.pointer));
      });

  EXPECT_EQ(pointers.size(), 9);
  EXPECT_EQ(pointers.at(0), "/$defs/baz");
  EXPECT_EQ(pointers.at(1), "/$defs/baz/properties/deep");
  EXPECT_EQ(pointers.at(2), "");
  EXPECT_EQ(pointers.at(3), "/$defs/bar");
  EXPECT_EQ(pointers.at(4), "/$defs/baz");
  EXPECT_EQ(pointers.at(5), "/$defs/baz/properties/deep");
  EXPECT_EQ(pointers.at(6), "/$defs/foo");
  EXPECT_EQ(pointers.at(7), "/properties/one");
  EXPECT_EQ(pointers.at(8), "/properties/two");
}

TEST(accessors_for_each_subschema_under) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": { "$anchor": "static-anchor", "type": "string" },
      "bar": { "$dynamicAnchor": "dynamic-anchor", "type": "number" },
      "baz": {
        "$id": "nested",
        "properties": {
          "deep": { "$ref": "https://example.com/schema#/$defs/foo" }
        }
      }
    },
    "properties": {
      "one": { "$ref": "#/$defs/foo" },
      "two": { "$dynamicRef": "#dynamic-anchor" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const sourcemeta::core::Pointer base{"$defs"};
  std::vector<std::string> pointers;
  frame.for_each_subschema_under(
      sourcemeta::core::to_weak_pointer(base),
      [&pointers](const sourcemeta::core::SchemaFrame::Location &location) {
        pointers.push_back(sourcemeta::core::to_string(location.pointer));
      });

  EXPECT_EQ(pointers.size(), 6);
  EXPECT_EQ(pointers.at(0), "/$defs/baz");
  EXPECT_EQ(pointers.at(1), "/$defs/baz/properties/deep");
  EXPECT_EQ(pointers.at(2), "/$defs/bar");
  EXPECT_EQ(pointers.at(3), "/$defs/baz");
  EXPECT_EQ(pointers.at(4), "/$defs/baz/properties/deep");
  EXPECT_EQ(pointers.at(5), "/$defs/foo");
}

// Reading a frame hands each entry to a predicate, and the type of that
// predicate is what each of these searches is written out for, so one type
// shared by every case below is what makes the arms each case takes add up
TEST(accessors_any_subschema) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": { "$anchor": "static-anchor", "type": "string" },
      "bar": { "$dynamicAnchor": "dynamic-anchor", "type": "number" },
      "baz": {
        "$id": "nested",
        "properties": {
          "deep": { "$ref": "https://example.com/schema#/$defs/foo" }
        }
      }
    },
    "properties": {
      "one": { "$ref": "#/$defs/foo" },
      "two": { "$dynamicRef": "#dynamic-anchor" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_TRUE(frame.any_subschema(LocationPointerIs{"/properties/two"}));
  EXPECT_FALSE(frame.any_subschema(LocationPointerIs{"/nowhere"}));
  // A resource is a schema of the document as much as a subschema is, and the
  // one the document declares at its top is the first of them
  EXPECT_TRUE(frame.any_subschema(LocationPointerIs{""}));
}

TEST(accessors_any_subschema_under) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": { "$anchor": "static-anchor", "type": "string" },
      "bar": { "$dynamicAnchor": "dynamic-anchor", "type": "number" },
      "baz": {
        "$id": "nested",
        "properties": {
          "deep": { "$ref": "https://example.com/schema#/$defs/foo" }
        }
      }
    },
    "properties": {
      "one": { "$ref": "#/$defs/foo" },
      "two": { "$dynamicRef": "#dynamic-anchor" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const sourcemeta::core::Pointer properties{"properties"};
  const sourcemeta::core::Pointer definitions{"$defs"};
  EXPECT_TRUE(
      frame.any_subschema_under(sourcemeta::core::to_weak_pointer(properties),
                                LocationPointerIs{"/properties/one"}));
  EXPECT_FALSE(
      frame.any_subschema_under(sourcemeta::core::to_weak_pointer(definitions),
                                LocationPointerIs{"/properties/one"}));
  // A resource below the place asked about answers as much as a subschema
  // does, while the place itself is not below itself
  const sourcemeta::core::Pointer nested{"$defs", "baz"};
  EXPECT_TRUE(
      frame.any_subschema_under(sourcemeta::core::to_weak_pointer(definitions),
                                LocationPointerIs{"/$defs/baz"}));
  EXPECT_FALSE(
      frame.any_subschema_under(sourcemeta::core::to_weak_pointer(nested),
                                LocationPointerIs{"/$defs/baz"}));
}

TEST(accessors_for_each_anchor_static) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": { "$anchor": "static-anchor", "type": "string" },
      "bar": { "$dynamicAnchor": "dynamic-anchor", "type": "number" },
      "baz": {
        "$id": "nested",
        "properties": {
          "deep": { "$ref": "https://example.com/schema#/$defs/foo" }
        }
      }
    },
    "properties": {
      "one": { "$ref": "#/$defs/foo" },
      "two": { "$dynamicRef": "#dynamic-anchor" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  std::vector<std::string> uris;
  frame.for_each_anchor(
      sourcemeta::core::SchemaReferenceType::Static,
      [&uris](const std::string_view uri,
              const sourcemeta::core::SchemaFrame::Location &) {
        uris.emplace_back(uri);
      });

  EXPECT_EQ(uris.size(), 2);
  EXPECT_EQ(uris.at(0), "https://example.com/schema#dynamic-anchor");
  EXPECT_EQ(uris.at(1), "https://example.com/schema#static-anchor");
}

// The dialect a document declares is a reference like any other, and framing
// resolves one it is given to read the vocabularies rather than to file it
// somewhere, so a document naming a dialect it does not carry has that
// reference standing unresolved beside whatever else does
TEST(accessors_for_each_unresolved_reference) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "properties": {
      "one": { "$ref": "#/$defs/absent" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  std::vector<sourcemeta::core::Pointer> origins;
  std::vector<std::string> destinations;
  frame.for_each_unresolved_reference(
      [&origins, &destinations](
          const sourcemeta::core::WeakPointer &pointer,
          const sourcemeta::core::SchemaFrame::Reference &reference) -> void {
        origins.push_back(sourcemeta::core::to_pointer(pointer));
        destinations.emplace_back(reference.destination);
      });

  EXPECT_EQ(origins.size(), 2);
  EXPECT_EQ(origins.at(0), (sourcemeta::core::Pointer{"$schema"}));
  EXPECT_EQ(origins.at(1),
            (sourcemeta::core::Pointer{"properties", "one", "$ref"}));
  EXPECT_EQ(destinations.size(), 2);
  EXPECT_EQ(destinations.at(0), "https://json-schema.org/draft/2020-12/schema");
  EXPECT_EQ(destinations.at(1), "https://example.com/schema#/$defs/absent");
  EXPECT_FALSE(frame.standalone());
}

TEST(accessors_for_each_anchor_dynamic) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": { "$anchor": "static-anchor", "type": "string" },
      "bar": { "$dynamicAnchor": "dynamic-anchor", "type": "number" },
      "baz": {
        "$id": "nested",
        "properties": {
          "deep": { "$ref": "https://example.com/schema#/$defs/foo" }
        }
      }
    },
    "properties": {
      "one": { "$ref": "#/$defs/foo" },
      "two": { "$dynamicRef": "#dynamic-anchor" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  std::vector<std::string> uris;
  std::vector<std::string> pointers;
  frame.for_each_anchor(
      sourcemeta::core::SchemaReferenceType::Dynamic,
      [&uris,
       &pointers](const std::string_view uri,
                  const sourcemeta::core::SchemaFrame::Location &location) {
        uris.emplace_back(uri);
        pointers.push_back(sourcemeta::core::to_string(location.pointer));
      });

  EXPECT_EQ(uris.size(), 1);
  EXPECT_EQ(uris.at(0), "https://example.com/schema#dynamic-anchor");
  EXPECT_EQ(pointers.size(), 1);
  EXPECT_EQ(pointers.at(0), "/$defs/bar");
}

TEST(accessors_any_anchor) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": { "$anchor": "static-anchor", "type": "string" },
      "bar": { "$dynamicAnchor": "dynamic-anchor", "type": "number" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_TRUE(frame.any_anchor(
      sourcemeta::core::SchemaReferenceType::Dynamic,
      AnchorUriIs{"https://example.com/schema#dynamic-anchor"}));
  EXPECT_FALSE(frame.any_anchor(
      sourcemeta::core::SchemaReferenceType::Dynamic,
      AnchorUriIs{"https://example.com/schema#static-anchor"}));
  EXPECT_TRUE(frame.any_anchor(
      sourcemeta::core::SchemaReferenceType::Static,
      AnchorUriIs{"https://example.com/schema#static-anchor"}));
}

TEST(accessors_for_each_resource) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": { "$anchor": "static-anchor", "type": "string" },
      "bar": { "$dynamicAnchor": "dynamic-anchor", "type": "number" },
      "baz": {
        "$id": "nested",
        "properties": {
          "deep": { "$ref": "https://example.com/schema#/$defs/foo" }
        }
      }
    },
    "properties": {
      "one": { "$ref": "#/$defs/foo" },
      "two": { "$dynamicRef": "#dynamic-anchor" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  std::vector<std::string> uris;
  std::vector<std::string> pointers;
  frame.for_each_resource(
      [&uris,
       &pointers](const std::string_view uri,
                  const sourcemeta::core::SchemaFrame::Location &location) {
        uris.emplace_back(uri);
        pointers.push_back(sourcemeta::core::to_string(location.pointer));
      });

  EXPECT_EQ(uris.size(), 2);
  EXPECT_EQ(uris.at(0), "https://example.com/nested");
  EXPECT_EQ(pointers.at(0), "/$defs/baz");
  EXPECT_EQ(uris.at(1), "https://example.com/schema");
  EXPECT_EQ(pointers.at(1), "");
}

TEST(accessors_for_each_location) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": { "$anchor": "static-anchor", "type": "string" },
      "bar": { "$dynamicAnchor": "dynamic-anchor", "type": "number" },
      "baz": {
        "$id": "nested",
        "properties": {
          "deep": { "$ref": "https://example.com/schema#/$defs/foo" }
        }
      }
    },
    "properties": {
      "one": { "$ref": "#/$defs/foo" },
      "two": { "$dynamicRef": "#dynamic-anchor" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  std::size_t visited{0};
  std::size_t dynamic{0};
  frame.for_each_location(
      [&visited, &dynamic](const sourcemeta::core::SchemaReferenceType type,
                           const std::string_view,
                           const sourcemeta::core::SchemaFrame::Location &) {
        visited += 1;
        if (type == sourcemeta::core::SchemaReferenceType::Dynamic) {
          dynamic += 1;
        }
      });

  EXPECT_EQ(visited, frame.location_count());
  EXPECT_EQ(visited, 12);
  EXPECT_EQ(dynamic, 1);
}

TEST(accessors_any_location) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": { "$anchor": "static-anchor", "type": "string" },
      "bar": { "$dynamicAnchor": "dynamic-anchor", "type": "number" },
      "baz": {
        "$id": "nested",
        "properties": {
          "deep": { "$ref": "https://example.com/schema#/$defs/foo" }
        }
      }
    },
    "properties": {
      "one": { "$ref": "#/$defs/foo" },
      "two": { "$dynamicRef": "#dynamic-anchor" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_TRUE(frame.any_location(
      LocationUriIs{"https://example.com/nested#/properties/deep"}));
  EXPECT_FALSE(
      frame.any_location(LocationUriIs{"https://example.com/nowhere"}));
}

TEST(accessors_for_each_reference) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": { "$anchor": "static-anchor", "type": "string" },
      "bar": { "$dynamicAnchor": "dynamic-anchor", "type": "number" },
      "baz": {
        "$id": "nested",
        "properties": {
          "deep": { "$ref": "https://example.com/schema#/$defs/foo" }
        }
      }
    },
    "properties": {
      "one": { "$ref": "#/$defs/foo" },
      "two": { "$dynamicRef": "#dynamic-anchor" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  std::vector<std::string> origins;
  std::vector<sourcemeta::core::SchemaReferenceType> types;
  frame.for_each_reference(
      [&origins, &types](const sourcemeta::core::SchemaReferenceType type,
                         const sourcemeta::core::WeakPointer &origin,
                         const sourcemeta::core::SchemaFrame::Reference &) {
        origins.push_back(sourcemeta::core::to_string(origin));
        types.push_back(type);
      });

  EXPECT_EQ(origins.size(), 4);
  EXPECT_EQ(types.size(), 4);
  std::size_t dynamic_references{0};
  for (const auto type : types) {
    if (type == sourcemeta::core::SchemaReferenceType::Dynamic) {
      dynamic_references += 1;
    }
  }

  EXPECT_EQ(dynamic_references, 0);
  EXPECT_FALSE(frame.has_dynamic_references());
  EXPECT_EQ(origins.at(0), "/$defs/baz/properties/deep/$ref");
  EXPECT_EQ(origins.at(1), "/$schema");
  EXPECT_EQ(origins.at(2), "/properties/one/$ref");
  EXPECT_EQ(origins.at(3), "/properties/two/$dynamicRef");
}

TEST(accessors_any_reference) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": { "$anchor": "static-anchor", "type": "string" },
      "bar": { "$dynamicAnchor": "dynamic-anchor", "type": "number" },
      "baz": {
        "$id": "nested",
        "properties": {
          "deep": { "$ref": "https://example.com/schema#/$defs/foo" }
        }
      }
    },
    "properties": {
      "one": { "$ref": "#/$defs/foo" },
      "two": { "$dynamicRef": "#dynamic-anchor" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_TRUE(
      frame.any_reference(ReferenceMatches{.origin = "/properties/one/$ref"}));
  EXPECT_FALSE(frame.any_reference(
      ReferenceMatches{.destination = "https://example.com/nowhere"}));
}

TEST(accessors_for_each_reference_from) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": { "$anchor": "static-anchor", "type": "string" },
      "bar": { "$dynamicAnchor": "dynamic-anchor", "type": "number" },
      "baz": {
        "$id": "nested",
        "properties": {
          "deep": { "$ref": "https://example.com/schema#/$defs/foo" }
        }
      }
    },
    "properties": {
      "one": { "$ref": "#/$defs/foo" },
      "two": { "$dynamicRef": "#dynamic-anchor" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const sourcemeta::core::Pointer properties{"properties"};
  std::vector<std::string> origins;
  frame.for_each_reference_from(
      sourcemeta::core::to_weak_pointer(properties),
      [&origins](const sourcemeta::core::SchemaReferenceType,
                 const sourcemeta::core::WeakPointer &origin,
                 const sourcemeta::core::SchemaFrame::Reference &) {
        origins.push_back(sourcemeta::core::to_string(origin));
      });

  EXPECT_EQ(origins.size(), 2);
  EXPECT_EQ(origins.at(0), "/properties/one/$ref");
  EXPECT_EQ(origins.at(1), "/properties/two/$dynamicRef");
}

TEST(accessors_any_reference_from) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": { "$anchor": "static-anchor", "type": "string" },
      "bar": { "$dynamicAnchor": "dynamic-anchor", "type": "number" },
      "baz": {
        "$id": "nested",
        "properties": {
          "deep": { "$ref": "https://example.com/schema#/$defs/foo" }
        }
      }
    },
    "properties": {
      "one": { "$ref": "#/$defs/foo" },
      "two": { "$dynamicRef": "#dynamic-anchor" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const sourcemeta::core::Pointer definitions{"$defs"};
  const sourcemeta::core::Pointer nowhere{"nowhere"};
  EXPECT_TRUE(
      frame.any_reference_from(sourcemeta::core::to_weak_pointer(definitions),
                               ReferenceMatches{.otherwise = true}));
  EXPECT_FALSE(
      frame.any_reference_from(sourcemeta::core::to_weak_pointer(nowhere),
                               ReferenceMatches{.otherwise = true}));
}

// A predicate that turns every reference down is how the search reports none
// even where the pointer does hold some
TEST(accessors_any_reference_from_with_a_predicate_that_declines) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": { "foo": { "type": "string" } },
    "properties": { "one": { "$ref": "#/$defs/foo" } }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const sourcemeta::core::Pointer properties{"properties"};
  EXPECT_FALSE(
      frame.any_reference_from(sourcemeta::core::to_weak_pointer(properties),
                               ReferenceMatches{.otherwise = false}));
}

TEST(accessors_any_reference_into_with_a_predicate_that_declines) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": { "foo": { "type": "string" } },
    "properties": { "one": { "$ref": "#/$defs/foo" } }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const sourcemeta::core::Pointer definitions{"$defs"};
  EXPECT_TRUE(
      frame.any_reference_into(sourcemeta::core::to_weak_pointer(definitions),
                               ReferenceMatches{.otherwise = true}));
  EXPECT_FALSE(
      frame.any_reference_into(sourcemeta::core::to_weak_pointer(definitions),
                               ReferenceMatches{.otherwise = false}));
}

TEST(accessors_for_each_reference_into) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": { "$anchor": "static-anchor", "type": "string" },
      "bar": { "$dynamicAnchor": "dynamic-anchor", "type": "number" },
      "baz": {
        "$id": "nested",
        "properties": {
          "deep": { "$ref": "https://example.com/schema#/$defs/foo" }
        }
      }
    },
    "properties": {
      "one": { "$ref": "#/$defs/foo" },
      "two": { "$dynamicRef": "#dynamic-anchor" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const sourcemeta::core::Pointer target{"$defs", "foo"};
  std::vector<std::string> origins;
  frame.for_each_reference_into(
      sourcemeta::core::to_weak_pointer(target),
      [&origins](const sourcemeta::core::SchemaReferenceType,
                 const sourcemeta::core::WeakPointer &origin,
                 const sourcemeta::core::SchemaFrame::Reference &) {
        origins.push_back(sourcemeta::core::to_string(origin));
      });

  EXPECT_EQ(origins.size(), 2);
  EXPECT_EQ(origins.at(0), "/$defs/baz/properties/deep/$ref");
  EXPECT_EQ(origins.at(1), "/properties/one/$ref");
}

TEST(accessors_any_reference_into) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": { "$anchor": "static-anchor", "type": "string" },
      "bar": { "$dynamicAnchor": "dynamic-anchor", "type": "number" },
      "baz": {
        "$id": "nested",
        "properties": {
          "deep": { "$ref": "https://example.com/schema#/$defs/foo" }
        }
      }
    },
    "properties": {
      "one": { "$ref": "#/$defs/foo" },
      "two": { "$dynamicRef": "#dynamic-anchor" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const sourcemeta::core::Pointer bar{"$defs", "bar"};
  const sourcemeta::core::Pointer one{"properties", "one"};
  EXPECT_TRUE(frame.any_reference_into(
      sourcemeta::core::to_weak_pointer(bar),
      ReferenceMatches{.origin = "/properties/two/$dynamicRef"}));
  EXPECT_FALSE(frame.any_reference_into(sourcemeta::core::to_weak_pointer(one),
                                        ReferenceMatches{.otherwise = true}));
}

TEST(accessors_has_references_to) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": { "type": "string" },
      "bar": { "$dynamicAnchor": "dynamic-anchor", "type": "number" },
      "baz": { "type": "boolean" }
    },
    "properties": {
      "one": { "$ref": "#/$defs/foo" },
      "two": { "$dynamicRef": "#dynamic-anchor" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const sourcemeta::core::Pointer foo{"$defs", "foo"};
  const sourcemeta::core::Pointer bar{"$defs", "bar"};
  const sourcemeta::core::Pointer baz{"$defs", "baz"};
  EXPECT_TRUE(frame.has_references_to(sourcemeta::core::to_weak_pointer(foo)));
  EXPECT_TRUE(frame.has_references_to(sourcemeta::core::to_weak_pointer(bar)));
  EXPECT_FALSE(frame.has_references_to(sourcemeta::core::to_weak_pointer(baz)));
}

TEST(accessors_has_references_through) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": { "type": "string" },
      "bar": { "$dynamicAnchor": "dynamic-anchor", "type": "number" },
      "baz": { "type": "boolean" }
    },
    "properties": {
      "one": { "$ref": "#/$defs/foo" },
      "two": { "$dynamicRef": "#dynamic-anchor" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const sourcemeta::core::Pointer definitions{"$defs"};
  const sourcemeta::core::Pointer properties{"properties"};
  EXPECT_TRUE(frame.has_references_through(
      sourcemeta::core::to_weak_pointer(definitions)));
  EXPECT_FALSE(frame.has_references_through(
      sourcemeta::core::to_weak_pointer(properties)));
}

TEST(accessors_has_references_through_with_tail) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": { "items": { "type": "string" } },
      "bar": { "type": "boolean" },
      "baz": { "type": "integer" }
    },
    "properties": {
      "one": { "$ref": "#/$defs/foo/items" },
      "two": { "$ref": "#/$defs/bar" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const sourcemeta::core::Pointer definitions{"$defs"};
  const sourcemeta::core::Pointer properties{"properties"};
  const sourcemeta::core::Pointer foo{"$defs", "foo"};
  const sourcemeta::core::Pointer bar{"$defs", "bar"};
  const sourcemeta::core::JSON::String items{"items"};
  const sourcemeta::core::JSON::String type{"type"};
  const sourcemeta::core::JSON::String one{"one"};
  const sourcemeta::core::JSON::String foo_name{"foo"};
  const sourcemeta::core::JSON::String bar_name{"bar"};
  const sourcemeta::core::JSON::String baz_name{"baz"};
  const sourcemeta::core::WeakPointer::Token items_token{std::cref(items)};
  const sourcemeta::core::WeakPointer::Token type_token{std::cref(type)};
  const sourcemeta::core::WeakPointer::Token one_token{std::cref(one)};
  const sourcemeta::core::WeakPointer::Token foo_token{std::cref(foo_name)};
  const sourcemeta::core::WeakPointer::Token bar_token{std::cref(bar_name)};
  const sourcemeta::core::WeakPointer::Token baz_token{std::cref(baz_name)};
  EXPECT_TRUE(frame.has_references_through(
      sourcemeta::core::to_weak_pointer(foo), items_token));
  EXPECT_FALSE(frame.has_references_through(
      sourcemeta::core::to_weak_pointer(foo), type_token));
  EXPECT_FALSE(frame.has_references_through(
      sourcemeta::core::to_weak_pointer(bar), type_token));
  EXPECT_TRUE(frame.has_references_through(
      sourcemeta::core::to_weak_pointer(definitions), foo_token));
  EXPECT_TRUE(frame.has_references_through(
      sourcemeta::core::to_weak_pointer(definitions), bar_token));
  EXPECT_FALSE(frame.has_references_through(
      sourcemeta::core::to_weak_pointer(definitions), baz_token));
  EXPECT_FALSE(frame.has_references_through(
      sourcemeta::core::to_weak_pointer(properties), one_token));
}

// A `$dynamicRef` stays dynamic only when more than one `$dynamicAnchor` of
// the same name is in play, as a single candidate is rewritten into a static
// reference. The root carries the anchor too, so the reference satisfies the
// bookending requirement of JSON Schema 2020-12 Section 8.2.3.2 as well
TEST(accessors_has_references_to_dynamic) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$dynamicAnchor": "shared",
    "$defs": {
      "a": { "$id": "one", "$dynamicAnchor": "shared" },
      "b": { "$id": "two", "$dynamicAnchor": "shared" },
      "c": { "$id": "three", "$dynamicAnchor": "unrelated" },
      "d": { "$id": "four", "$dynamicAnchor": "unrelated" }
    },
    "properties": { "value": { "$dynamicRef": "#shared" } }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const sourcemeta::core::Pointer root;
  const sourcemeta::core::Pointer first{"$defs", "a"};
  const sourcemeta::core::Pointer second{"$defs", "b"};
  const sourcemeta::core::Pointer third{"$defs", "c"};
  const sourcemeta::core::Pointer fourth{"$defs", "d"};
  const sourcemeta::core::Pointer value{"properties", "value"};
  EXPECT_TRUE(frame.has_references_to(sourcemeta::core::to_weak_pointer(root)));
  EXPECT_TRUE(
      frame.has_references_to(sourcemeta::core::to_weak_pointer(first)));
  EXPECT_TRUE(
      frame.has_references_to(sourcemeta::core::to_weak_pointer(second)));
  EXPECT_FALSE(
      frame.has_references_to(sourcemeta::core::to_weak_pointer(third)));
  EXPECT_FALSE(
      frame.has_references_to(sourcemeta::core::to_weak_pointer(fourth)));
  EXPECT_FALSE(
      frame.has_references_to(sourcemeta::core::to_weak_pointer(value)));
}

TEST(accessors_has_references_through_dynamic) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$dynamicAnchor": "shared",
    "$defs": {
      "a": { "$id": "one", "$dynamicAnchor": "shared" },
      "b": { "$id": "two", "$dynamicAnchor": "shared" }
    },
    "items": { "$id": "three", "$dynamicAnchor": "unrelated" },
    "properties": { "value": { "$dynamicRef": "#shared" } }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const sourcemeta::core::Pointer definitions{"$defs"};
  const sourcemeta::core::Pointer items{"items"};
  EXPECT_TRUE(frame.has_references_through(
      sourcemeta::core::to_weak_pointer(definitions)));
  EXPECT_FALSE(
      frame.has_references_through(sourcemeta::core::to_weak_pointer(items)));
}

TEST(accessors_has_references_through_with_tail_dynamic) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$dynamicAnchor": "shared",
    "$defs": {
      "a": { "$id": "one", "$dynamicAnchor": "shared" },
      "b": { "$id": "two", "$dynamicAnchor": "shared" }
    },
    "properties": { "value": { "$dynamicRef": "#shared" } }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const sourcemeta::core::Pointer definitions{"$defs"};
  const sourcemeta::core::Pointer properties{"properties"};
  const sourcemeta::core::Pointer first{"$defs", "a"};
  const sourcemeta::core::JSON::String anchor{"$dynamicAnchor"};
  const sourcemeta::core::JSON::String value{"value"};
  const sourcemeta::core::JSON::String definitions_name{"$defs"};
  const sourcemeta::core::JSON::String first_name{"a"};
  const sourcemeta::core::JSON::String missing_name{"c"};
  const sourcemeta::core::WeakPointer::Token anchor_token{std::cref(anchor)};
  const sourcemeta::core::WeakPointer::Token value_token{std::cref(value)};
  const sourcemeta::core::WeakPointer::Token definitions_token{
      std::cref(definitions_name)};
  const sourcemeta::core::WeakPointer::Token first_token{std::cref(first_name)};
  const sourcemeta::core::WeakPointer::Token missing_token{
      std::cref(missing_name)};
  EXPECT_TRUE(frame.has_references_through(
      sourcemeta::core::to_weak_pointer(definitions), first_token));
  EXPECT_FALSE(frame.has_references_through(
      sourcemeta::core::to_weak_pointer(definitions), missing_token));
  EXPECT_FALSE(frame.has_references_through(
      sourcemeta::core::to_weak_pointer(first), anchor_token));
  EXPECT_TRUE(frame.has_references_through(sourcemeta::core::EMPTY_WEAK_POINTER,
                                           definitions_token));
  EXPECT_FALSE(frame.has_references_through(
      sourcemeta::core::to_weak_pointer(properties), value_token));
}

// A `$recursiveRef` names no anchor, as JSON Schema 2019-09 Section 8.2.4.2.2
// settles its target by looking for a `$recursiveAnchor` of true rather than
// for a name, and framing records such an anchor under the empty name
// See
// https://json-schema.org/draft/2019-09/draft-handrews-json-schema-02#rfc.section.8.2.4.2.2
TEST(accessors_has_references_to_recursive) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "$recursiveAnchor": true,
    "$defs": {
      "a": { "$id": "one", "$recursiveAnchor": true },
      "b": { "$id": "two" },
      "c": {
        "$id": "https://example.com/three",
        "$schema": "https://json-schema.org/draft/2020-12/schema",
        "$dynamicAnchor": "shared"
      }
    },
    "properties": { "value": { "$recursiveRef": "#" } }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_REFERENCE(frame, sourcemeta::core::SchemaReferenceType::Dynamic,
                   "/properties/value/$recursiveRef",
                   "https://example.com/schema", "https://example.com/schema",
                   std::nullopt, "#");

  const sourcemeta::core::Pointer root;
  const sourcemeta::core::Pointer first{"$defs", "a"};
  const sourcemeta::core::Pointer second{"$defs", "b"};
  const sourcemeta::core::Pointer third{"$defs", "c"};
  const sourcemeta::core::Pointer value{"properties", "value"};
  EXPECT_TRUE(frame.has_references_to(sourcemeta::core::to_weak_pointer(root)));
  EXPECT_TRUE(
      frame.has_references_to(sourcemeta::core::to_weak_pointer(first)));
  EXPECT_FALSE(
      frame.has_references_to(sourcemeta::core::to_weak_pointer(second)));
  EXPECT_FALSE(
      frame.has_references_to(sourcemeta::core::to_weak_pointer(third)));
  EXPECT_FALSE(
      frame.has_references_to(sourcemeta::core::to_weak_pointer(value)));
}

TEST(accessors_has_references_through_recursive) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "$recursiveAnchor": true,
    "$defs": {
      "a": { "$id": "one", "$recursiveAnchor": true }
    },
    "items": {
      "$id": "https://example.com/two",
      "$schema": "https://json-schema.org/draft/2020-12/schema",
      "$dynamicAnchor": "shared"
    },
    "properties": { "value": { "$recursiveRef": "#" } }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const sourcemeta::core::Pointer definitions{"$defs"};
  const sourcemeta::core::Pointer items{"items"};
  EXPECT_TRUE(frame.has_references_through(
      sourcemeta::core::to_weak_pointer(definitions)));
  EXPECT_FALSE(
      frame.has_references_through(sourcemeta::core::to_weak_pointer(items)));
}

TEST(accessors_has_references_through_with_tail_recursive) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "$recursiveAnchor": true,
    "$defs": {
      "a": { "$id": "one", "$recursiveAnchor": true }
    },
    "items": {
      "$id": "https://example.com/two",
      "$schema": "https://json-schema.org/draft/2020-12/schema",
      "$dynamicAnchor": "shared"
    },
    "properties": { "value": { "$recursiveRef": "#" } }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const sourcemeta::core::Pointer definitions{"$defs"};
  const sourcemeta::core::Pointer first{"$defs", "a"};
  const sourcemeta::core::JSON::String anchor{"$recursiveAnchor"};
  const sourcemeta::core::JSON::String definitions_name{"$defs"};
  const sourcemeta::core::JSON::String items_name{"items"};
  const sourcemeta::core::JSON::String first_name{"a"};
  const sourcemeta::core::JSON::String missing_name{"b"};
  const sourcemeta::core::WeakPointer::Token anchor_token{std::cref(anchor)};
  const sourcemeta::core::WeakPointer::Token definitions_token{
      std::cref(definitions_name)};
  const sourcemeta::core::WeakPointer::Token items_token{std::cref(items_name)};
  const sourcemeta::core::WeakPointer::Token first_token{std::cref(first_name)};
  const sourcemeta::core::WeakPointer::Token missing_token{
      std::cref(missing_name)};
  EXPECT_TRUE(frame.has_references_through(
      sourcemeta::core::to_weak_pointer(definitions), first_token));
  EXPECT_FALSE(frame.has_references_through(
      sourcemeta::core::to_weak_pointer(definitions), missing_token));
  EXPECT_FALSE(frame.has_references_through(
      sourcemeta::core::to_weak_pointer(first), anchor_token));
  EXPECT_TRUE(frame.has_references_through(sourcemeta::core::EMPTY_WEAK_POINTER,
                                           definitions_token));
  EXPECT_FALSE(frame.has_references_through(
      sourcemeta::core::EMPTY_WEAK_POINTER, items_token));
}

// A recursive anchor carries no name, so the URI that names it is the base URI
// of the resource it marks rather than a fragment of it. Where the caller
// hands framing an identifier of its own, the resource answers to two names,
// and each of them already holds a location
TEST(recursive_anchor_of_a_resource_the_caller_names_too) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "$recursiveAnchor": true
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Locations,
      document,
      sourcemeta::core::schema_walker,
      sourcemeta::core::schema_resolver,
      "",
      "https://example.com/default"};

  EXPECT_EQ(frame.location_count(), 3);
  EXPECT_TRUE(frame
                  .location(sourcemeta::core::SchemaReferenceType::Static,
                            "https://example.com/schema")
                  .has_value());
  EXPECT_TRUE(frame
                  .location(sourcemeta::core::SchemaReferenceType::Static,
                            "https://example.com/default")
                  .has_value());
  EXPECT_TRUE(frame
                  .location(sourcemeta::core::SchemaReferenceType::Dynamic,
                            "https://example.com/schema")
                  .has_value());
  EXPECT_FALSE(frame
                   .location(sourcemeta::core::SchemaReferenceType::Dynamic,
                             "https://example.com/default")
                   .has_value());
}

// The frame reports what a reference reaches both through its accessors and
// through its JSON representation, so the two have to agree on which places a
// reference that names no anchor reaches
TEST(to_json_agrees_with_the_accessors_on_a_recursive_reference) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "$recursiveAnchor": true,
    "$defs": {
      "a": { "$id": "one", "$recursiveAnchor": true },
      "c": {
        "$id": "https://example.com/three",
        "$schema": "https://json-schema.org/draft/2020-12/schema",
        "$dynamicAnchor": "shared"
      }
    },
    "properties": { "value": { "$recursiveRef": "#" } }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const auto result{frame.to_json(sourcemeta::core::schema_resolver)};
  const auto &reported{result.at("locations").at("static")};

  const sourcemeta::core::Pointer root;
  const sourcemeta::core::Pointer first{"$defs", "a"};
  const sourcemeta::core::Pointer third{"$defs", "c"};

  EXPECT_TRUE(reported.at("https://example.com/schema")
                  .at("hasReferencesTo")
                  .to_boolean());
  EXPECT_EQ(reported.at("https://example.com/schema")
                .at("hasReferencesTo")
                .to_boolean(),
            frame.has_references_to(sourcemeta::core::to_weak_pointer(root)));

  EXPECT_TRUE(reported.at("https://example.com/one")
                  .at("hasReferencesTo")
                  .to_boolean());
  EXPECT_EQ(
      reported.at("https://example.com/one").at("hasReferencesTo").to_boolean(),
      frame.has_references_to(sourcemeta::core::to_weak_pointer(first)));

  EXPECT_FALSE(reported.at("https://example.com/three")
                   .at("hasReferencesTo")
                   .to_boolean());
  EXPECT_EQ(reported.at("https://example.com/three")
                .at("hasReferencesTo")
                .to_boolean(),
            frame.has_references_to(sourcemeta::core::to_weak_pointer(third)));

  EXPECT_FALSE(reported.at("https://example.com/three")
                   .at("hasReferencesThrough")
                   .to_boolean());
  EXPECT_EQ(
      reported.at("https://example.com/three")
          .at("hasReferencesThrough")
          .to_boolean(),
      frame.has_references_through(sourcemeta::core::to_weak_pointer(third)));
}

TEST(accessors_traverse_pointer_with_type) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "bar": { "$dynamicAnchor": "dynamic-anchor", "type": "number" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const sourcemeta::core::Pointer bar{"$defs", "bar"};
  const sourcemeta::core::Pointer missing{"$defs", "missing"};

  const auto anchor{
      frame.traverse(sourcemeta::core::to_weak_pointer(bar),
                     sourcemeta::core::SchemaFrame::LocationType::Anchor)};
  EXPECT_TRUE(anchor.has_value());
  EXPECT_EQ(anchor.value().get().type,
            sourcemeta::core::SchemaFrame::LocationType::Anchor);
  EXPECT_EQ(sourcemeta::core::to_string(anchor.value().get().pointer),
            "/$defs/bar");

  const auto subschema{
      frame.traverse(sourcemeta::core::to_weak_pointer(bar),
                     sourcemeta::core::SchemaFrame::LocationType::Subschema)};
  EXPECT_TRUE(subschema.has_value());
  EXPECT_EQ(subschema.value().get().type,
            sourcemeta::core::SchemaFrame::LocationType::Subschema);
  EXPECT_EQ(sourcemeta::core::to_string(subschema.value().get().pointer),
            "/$defs/bar");

  EXPECT_FALSE(
      frame
          .traverse(sourcemeta::core::to_weak_pointer(bar),
                    sourcemeta::core::SchemaFrame::LocationType::Resource)
          .has_value());
  EXPECT_FALSE(
      frame
          .traverse(sourcemeta::core::to_weak_pointer(missing),
                    sourcemeta::core::SchemaFrame::LocationType::Subschema)
          .has_value());
}

TEST(accessors_uri_for_pointer) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": { "type": "string" },
      "bar": { "$dynamicAnchor": "dynamic-anchor", "type": "number" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const sourcemeta::core::Pointer foo{"$defs", "foo"};
  const sourcemeta::core::Pointer bar{"$defs", "bar"};
  const sourcemeta::core::Pointer missing{"$defs", "missing"};

  const auto root{frame.uri(sourcemeta::core::EMPTY_WEAK_POINTER)};
  EXPECT_TRUE(root.has_value());
  EXPECT_EQ(root.value().get(), "https://example.com/schema");

  const auto foo_uri{frame.uri(sourcemeta::core::to_weak_pointer(foo))};
  EXPECT_TRUE(foo_uri.has_value());
  EXPECT_EQ(foo_uri.value().get(), "https://example.com/schema#/$defs/foo");

  const auto bar_uri{frame.uri(sourcemeta::core::to_weak_pointer(bar))};
  EXPECT_TRUE(bar_uri.has_value());
  EXPECT_EQ(bar_uri.value().get(), "https://example.com/schema#dynamic-anchor");

  EXPECT_FALSE(
      frame.uri(sourcemeta::core::to_weak_pointer(missing)).has_value());
}

TEST(accessors_dereference_static) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": { "type": "string" }
    },
    "properties": {
      "one": { "$ref": "#/$defs/foo" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const sourcemeta::core::Pointer one{"properties", "one"};
  const sourcemeta::core::Pointer reference{"$ref"};

  const auto &location{
      frame.traverse(sourcemeta::core::to_weak_pointer(one)).value().get()};
  const auto result{frame.dereference(
      location, sourcemeta::core::to_weak_pointer(reference))};
  EXPECT_EQ(result.first, sourcemeta::core::SchemaReferenceType::Static);
  EXPECT_TRUE(result.second.has_value());
  EXPECT_EQ(sourcemeta::core::to_string(result.second.value().get().pointer),
            "/$defs/foo");

  const auto no_reference{frame.dereference(location)};
  EXPECT_EQ(no_reference.first, sourcemeta::core::SchemaReferenceType::Static);
  EXPECT_FALSE(no_reference.second.has_value());
}

TEST(accessors_dereference_dynamic) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "$recursiveAnchor": true,
    "additionalItems": {
      "$recursiveRef": "#"
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const sourcemeta::core::Pointer additional_items{"additionalItems"};
  const sourcemeta::core::Pointer reference{"$recursiveRef"};

  const auto &location{
      frame.traverse(sourcemeta::core::to_weak_pointer(additional_items))
          .value()
          .get()};
  const auto result{frame.dereference(
      location, sourcemeta::core::to_weak_pointer(reference))};
  EXPECT_EQ(result.first, sourcemeta::core::SchemaReferenceType::Dynamic);
  EXPECT_FALSE(result.second.has_value());
}

TEST(accessors_dereference_static_external_unresolved) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "type": "array",
    "$ref": "https://example.com/tuple",
    "unevaluatedItems": false
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const sourcemeta::core::Pointer root;
  const sourcemeta::core::Pointer reference{"$ref"};

  const auto &location{
      frame.traverse(sourcemeta::core::to_weak_pointer(root)).value().get()};
  const auto result{frame.dereference(
      location, sourcemeta::core::to_weak_pointer(reference))};
  EXPECT_EQ(result.first, sourcemeta::core::SchemaReferenceType::Static);
  EXPECT_FALSE(result.second.has_value());
}

TEST(accessors_uri_and_traverse_relative_to_a_location) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "foo": { "type": "string" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const auto &root{frame.traverse("https://example.com/schema").value().get()};
  const sourcemeta::core::Pointer relative{"$defs", "foo"};
  EXPECT_EQ(frame.uri(root, sourcemeta::core::to_weak_pointer(relative)),
            "https://example.com/schema#/$defs/foo");

  const auto destination{
      frame.traverse(root, sourcemeta::core::to_weak_pointer(relative))};
  EXPECT_TRUE(destination.has_value());
  EXPECT_EQ(destination.value().get().type,
            sourcemeta::core::SchemaFrame::LocationType::Subschema);
  EXPECT_EQ(sourcemeta::core::to_string(destination.value().get().pointer),
            "/$defs/foo");
}

// Reaching past a location that holds no such place used to walk off the end
// of the table it looks in, which a release build does not catch. An anonymous
// schema settles its own name differently from the one its places are filed
// under, so asking it for the place it stands at is enough to get there.
TEST(accessors_traverse_from_a_location_that_leads_nowhere) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "type": "string"
  })JSON");
  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Locations, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const auto &root{frame.traverse("").value().get()};
  const auto destination{
      frame.traverse(root, sourcemeta::core::EMPTY_WEAK_POINTER)};
  EXPECT_TRUE(destination.has_value());

  const sourcemeta::core::Pointer absent{"nope"};
  const auto missing{
      frame.traverse(root, sourcemeta::core::to_weak_pointer(absent))};
  EXPECT_FALSE(missing.has_value());
}

TEST(accessors_metaschema_from_resolver) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://example.com/meta",
    "type": "string"
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, metaschema_test_resolver};

  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/meta",
    "$schema": "https://json-schema.org/draft/2020-12/schema"
  })JSON")};

  EXPECT_EQ(frame.metaschema(metaschema_test_resolver), expected);
}

TEST(accessors_metaschema_embedded) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://example.com/meta",
    "$id": "https://example.com/schema",
    "type": "string",
    "$defs": {
      "https://example.com/meta": {
        "$id": "https://example.com/meta",
        "$schema": "https://json-schema.org/draft/2020-12/schema",
        "$vocabulary": {
          "https://json-schema.org/draft/2020-12/vocab/core": true,
          "https://json-schema.org/draft/2020-12/vocab/validation": true
        },
        "type": "object"
      }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/meta",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$vocabulary": {
      "https://json-schema.org/draft/2020-12/vocab/core": true,
      "https://json-schema.org/draft/2020-12/vocab/validation": true
    },
    "type": "object"
  })JSON")};

  EXPECT_EQ(frame.metaschema(sourcemeta::core::schema_resolver), expected);
}

// A dialect that stands relative is no dialect any specification admits, so
// one that nobody hands over is refused as that rather than as a fetch that
// did not land
TEST(accessors_metaschema_of_a_relative_dialect) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "meta",
    "type": "string"
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, metaschema_test_resolver};

  try {
    [[maybe_unused]] const auto &metaschema{
        frame.metaschema(sourcemeta::core::schema_resolver)};
    FAIL();
  } catch (
      const sourcemeta::core::SchemaRelativeMetaschemaResolutionError &error) {
    EXPECT_EQ(error.identifier(), "meta");
    EXPECT_STREQ(error.what(),
                 "Relative meta-schema URIs are not valid according to the "
                 "JSON Schema specification");
  }
}

// What a dialect declares is read with the resolver handed over at that
// moment rather than the one the document was framed with
TEST(accessors_vocabularies_of_a_dialect_the_handed_resolver_does_not_know) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://example.com/meta",
    "type": "string"
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, metaschema_test_resolver};

  try {
    [[maybe_unused]] const auto &vocabularies{
        frame.vocabularies(frame.root_location().value().get(),
                           sourcemeta::core::schema_resolver)};
    FAIL();
  } catch (const sourcemeta::core::SchemaResolutionError &error) {
    EXPECT_EQ(error.identifier(), "https://example.com/meta");
    EXPECT_STREQ(error.what(),
                 "Could not resolve the metaschema of the schema");
    EXPECT_TRUE(error.location().empty());
    EXPECT_FALSE(error.fragment().has_value());
  }
}

TEST(accessors_metaschema_unresolvable) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://example.com/meta",
    "type": "string"
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, metaschema_test_resolver};

  try {
    [[maybe_unused]] const auto &metaschema{
        frame.metaschema(sourcemeta::core::schema_resolver)};
    FAIL();
  } catch (const sourcemeta::core::SchemaResolutionError &error) {
    EXPECT_EQ(error.identifier(), "https://example.com/meta");
    EXPECT_STREQ(error.what(),
                 "Could not resolve the metaschema of the schema");
    EXPECT_TRUE(error.location().empty());
    EXPECT_FALSE(error.fragment().has_value());
  }
}

// Asking for a reference at a position the document never held leaves nothing
// to hand back
TEST(reference_at_a_pointer_the_document_does_not_hold) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema"
  })JSON")};
  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
  const auto pointer{sourcemeta::core::Pointer{"nope"}};
  EXPECT_FALSE(frame
                   .reference(sourcemeta::core::SchemaReferenceType::Static,
                              sourcemeta::core::to_weak_pointer(pointer))
                   .has_value());
}

// A dialect may draw on the core vocabulary of more than one revision, and
// both spell the plain anchor the same way, so the name it declares is
// recorded once rather than once per vocabulary that named it
TEST(anchor_of_a_dialect_drawing_on_two_core_vocabularies) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://example.com/two-cores",
    "$anchor": "x"
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Locations, document,
      sourcemeta::core::schema_walker, metaschema_test_resolver};

  EXPECT_TRUE(frame.traverse("https://example.com/schema#x").has_value());
  EXPECT_EQ(frame.location_count(), 2);
}

TEST(mode_reads_back_what_the_frame_was_given) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema"
  })JSON")};

  sourcemeta::core::SchemaFrame references{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
  EXPECT_EQ(references.mode(), sourcemeta::core::SchemaFrame::Mode::References);

  sourcemeta::core::SchemaFrame locations{
      sourcemeta::core::SchemaFrame::Mode::Locations, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};
  EXPECT_EQ(locations.mode(), sourcemeta::core::SchemaFrame::Mode::Locations);
}

// RFC 6901 Section 6 only asks for the characters that the fragment rule of
// RFC 3986 disallows to be percent-encoded, and `:` is not one of them, so a
// pointer has one spelling with it encoded and one without. Resolving a
// reference reads the fragment back as a pointer, which settles the two on one
// spelling, and a URI handed over from anywhere else is settled the same way
TEST(traverse_a_pointer_fragment_that_percent_encodes_a_reserved_character) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://example.com/escaped",
    "$ref": "#/$defs/a%3Ab",
    "$defs": { "a:b": { "type": "string" } }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_EQ(sourcemeta::core::to_string(
                frame.traverse("https://example.com/escaped#/$defs/a:b")
                    .value()
                    .get()
                    .pointer),
            "/$defs/a:b");
  EXPECT_EQ(sourcemeta::core::to_string(
                frame.traverse("https://example.com/escaped#/$defs/a%3Ab")
                    .value()
                    .get()
                    .pointer),
            "/$defs/a:b");
  EXPECT_EQ(sourcemeta::core::to_string(
                frame.traverse("https://example.com/escaped#/$defs/a%3ab")
                    .value()
                    .get()
                    .pointer),
            "/$defs/a:b");
}

// Reference resolution lowercases the scheme and the host and takes out a
// default port, so a URI that names a location only once that has happened
// names it here too
TEST(traverse_a_uri_that_is_not_normalised) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://example.com/schema",
    "$defs": { "foo": { "$anchor": "bar" } }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Locations, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_EQ(sourcemeta::core::to_string(
                frame.traverse("HTTPS://EXAMPLE.COM:443/schema#bar")
                    .value()
                    .get()
                    .pointer),
            "/$defs/foo");
  EXPECT_EQ(sourcemeta::core::to_string(
                frame.traverse("https://example.com/./schema#bar")
                    .value()
                    .get()
                    .pointer),
            "/$defs/foo");
}

TEST(traverse_a_uri_that_does_not_parse) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://example.com/schema"
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Locations, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_FALSE(frame.traverse("http://[").has_value());
}

// Asking for a location of a given kind is the same question asked of the
// same places as asking for one of either kind, so a URI that comes from
// outside framing is settled the same way before the lookup gives up on it
TEST(location_of_a_pointer_fragment_that_percent_encodes_a_reserved_character) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://example.com/escaped",
    "$ref": "#/$defs/a%3Ab",
    "$defs": { "a:b": { "type": "string" } }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_EQ(sourcemeta::core::to_string(
                frame
                    .location(sourcemeta::core::SchemaReferenceType::Static,
                              "https://example.com/escaped#/$defs/a:b")
                    .value()
                    .get()
                    .pointer),
            "/$defs/a:b");
  EXPECT_EQ(sourcemeta::core::to_string(
                frame
                    .location(sourcemeta::core::SchemaReferenceType::Static,
                              "https://example.com/escaped#/$defs/a%3Ab")
                    .value()
                    .get()
                    .pointer),
            "/$defs/a:b");
  EXPECT_EQ(sourcemeta::core::to_string(
                frame
                    .location(sourcemeta::core::SchemaReferenceType::Static,
                              "https://example.com/escaped#/$defs/a%3ab")
                    .value()
                    .get()
                    .pointer),
            "/$defs/a:b");
  EXPECT_FALSE(frame
                   .location(sourcemeta::core::SchemaReferenceType::Dynamic,
                             "https://example.com/escaped#/$defs/a%3Ab")
                   .has_value());
}

TEST(location_of_a_uri_that_is_not_normalised) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://example.com/schema",
    "$defs": {
      "foo": { "$anchor": "bar" },
      "baz": { "$dynamicAnchor": "qux" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Locations, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_EQ(sourcemeta::core::to_string(
                frame
                    .location(sourcemeta::core::SchemaReferenceType::Static,
                              "HTTPS://EXAMPLE.COM:443/schema#bar")
                    .value()
                    .get()
                    .pointer),
            "/$defs/foo");
  EXPECT_EQ(sourcemeta::core::to_string(
                frame
                    .location(sourcemeta::core::SchemaReferenceType::Static,
                              "https://example.com/./schema#bar")
                    .value()
                    .get()
                    .pointer),
            "/$defs/foo");
  EXPECT_EQ(sourcemeta::core::to_string(
                frame
                    .location(sourcemeta::core::SchemaReferenceType::Dynamic,
                              "HTTPS://EXAMPLE.COM:443/schema#qux")
                    .value()
                    .get()
                    .pointer),
            "/$defs/baz");
  EXPECT_EQ(sourcemeta::core::to_string(
                frame
                    .location(sourcemeta::core::SchemaReferenceType::Static,
                              "HTTPS://EXAMPLE.COM:443/schema#qux")
                    .value()
                    .get()
                    .pointer),
            "/$defs/baz");
  EXPECT_FALSE(frame
                   .location(sourcemeta::core::SchemaReferenceType::Dynamic,
                             "HTTPS://EXAMPLE.COM:443/schema#bar")
                   .has_value());
  EXPECT_FALSE(frame
                   .location(sourcemeta::core::SchemaReferenceType::Dynamic,
                             "https://example.com/schema#bar")
                   .has_value());
}

TEST(location_of_a_uri_that_does_not_parse) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://example.com/schema"
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Locations, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_FALSE(
      frame.location(sourcemeta::core::SchemaReferenceType::Static, "http://[")
          .has_value());
}

// RFC 3986 Section 2.2 keeps a percent-encoded slash from standing in for the
// one that RFC 6901 Section 3 puts in front of every reference token, so the
// two spellings below name two different places
TEST(location_of_a_pointer_fragment_that_percent_encodes_a_delimiter) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://example.com/slash",
    "$defs": {
      "a/b": { "type": "string" },
      "a": { "b": { "type": "number" } }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Pointers, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_EQ(sourcemeta::core::to_string(
                frame.traverse("https://example.com/slash#/$defs/a~1b")
                    .value()
                    .get()
                    .pointer),
            "/$defs/a~1b");
  EXPECT_EQ(sourcemeta::core::to_string(
                frame.traverse("https://example.com/slash#/$defs/a/b")
                    .value()
                    .get()
                    .pointer),
            "/$defs/a/b");
  EXPECT_FALSE(
      frame.traverse("https://example.com/slash#/$defs/a%2Fb").has_value());
  EXPECT_FALSE(frame
                   .location(sourcemeta::core::SchemaReferenceType::Static,
                             "https://example.com/slash#/$defs/a%2Fb")
                   .has_value());
}

// An applicator keyword says where subschemas sit only where its value is of
// the shape the keyword takes. A value of any other shape holds no subschema,
// however much it looks like a place one would sit
TEST(applicator_keywords_whose_values_are_of_the_wrong_shape) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://example.com/shapes",
    "prefixItems": 5,
    "allOf": 5,
    "anyOf": 5,
    "oneOf": 5,
    "properties": 5,
    "patternProperties": 5,
    "dependentSchemas": 5
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Locations, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_TRUE(frame.traverse("https://example.com/shapes").has_value());
  EXPECT_FALSE(
      frame.traverse("https://example.com/shapes#/prefixItems/0").has_value());
  EXPECT_FALSE(
      frame.traverse("https://example.com/shapes#/allOf/0").has_value());
  EXPECT_FALSE(
      frame.traverse("https://example.com/shapes#/anyOf/0").has_value());
  EXPECT_FALSE(
      frame.traverse("https://example.com/shapes#/oneOf/0").has_value());
  EXPECT_FALSE(
      frame.traverse("https://example.com/shapes#/properties").has_value());
  EXPECT_FALSE(frame.traverse("https://example.com/shapes#/patternProperties")
                   .has_value());
  EXPECT_FALSE(frame.traverse("https://example.com/shapes#/dependentSchemas")
                   .has_value());
}

// Draft 7 and older leave nothing beside a reference read, which takes the
// identifier of the schema that makes it with them. The hyper-schema dialects
// of those drafts read a reference the same way
// See
// https://json-schema.org/draft-07/draft-handrews-json-schema-01#rfc.section.8.3
TEST(a_reference_beside_an_identifier_under_draft7_hyper) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/hyper-7",
    "$schema": "http://json-schema.org/draft-07/hyper-schema#",
    "$ref": "#/definitions/string",
    "definitions": { "string": { "type": "string" } }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Locations, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_TRUE(frame.root().empty());
  EXPECT_FALSE(frame.traverse("https://example.com/hyper-7").has_value());
}

TEST(a_reference_beside_an_identifier_under_draft6_hyper) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/hyper-6",
    "$schema": "http://json-schema.org/draft-06/hyper-schema#",
    "$ref": "#/definitions/string",
    "definitions": { "string": { "type": "string" } }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Locations, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_TRUE(frame.root().empty());
  EXPECT_FALSE(frame.traverse("https://example.com/hyper-6").has_value());
}

// Draft 4 and Draft 3 introduce an identifier with `id` rather than with
// `$id`, and a reference takes that one with it just the same
TEST(a_reference_beside_an_identifier_under_draft4_hyper) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "id": "https://example.com/hyper-4",
    "$schema": "http://json-schema.org/draft-04/hyper-schema#",
    "$ref": "#/definitions/string",
    "definitions": { "string": { "type": "string" } }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Locations, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_TRUE(frame.root().empty());
  EXPECT_FALSE(frame.traverse("https://example.com/hyper-4").has_value());
}

TEST(a_reference_beside_an_identifier_under_draft3_hyper) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "id": "https://example.com/hyper-3",
    "$schema": "http://json-schema.org/draft-03/hyper-schema#",
    "$ref": "#/definitions/string",
    "definitions": { "string": { "type": "string" } }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Locations, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_TRUE(frame.root().empty());
  EXPECT_FALSE(frame.traverse("https://example.com/hyper-3").has_value());
}

// RFC 9535 is not what spells an anchor out: JSON Schema 2020-12 Section
// 8.2.2 holds the name to a letter or an underscore followed by letters,
// digits, hyphens, underscores, and periods
TEST(an_anchor_that_opens_with_an_underscore) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://example.com/anchors",
    "$defs": { "one": { "$anchor": "_private" } }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Locations, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_TRUE(
      frame.traverse("https://example.com/anchors#_private").has_value());
}

TEST(an_anchor_that_carries_an_underscore) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://example.com/anchors",
    "$defs": { "one": { "$anchor": "a_b" } }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Locations, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_TRUE(frame.traverse("https://example.com/anchors#a_b").has_value());
}

// 2019-09 Section 8.2.3 spells an anchor the same way but for the opening
// character, which it holds to a letter
TEST(a_2019_09_anchor_that_carries_an_underscore) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "$id": "https://example.com/anchors",
    "$defs": { "one": { "$anchor": "a_b" } }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Locations, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_TRUE(frame.traverse("https://example.com/anchors#a_b").has_value());
}

// 2019-09 Section 8.2.4.2.2 gives the recursive anchor its meaning without a
// name of its own, so what it names is the resource it sits in, which the
// frame knows under the spelling of that resource
TEST(a_recursive_anchor_names_the_resource_it_sits_in) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2019-09/schema",
    "$id": "https://example.com/recursive",
    "$recursiveAnchor": true,
    "additionalItems": { "$recursiveRef": "#" }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Pointers, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_TRUE(frame.traverse("https://example.com/recursive").has_value());
  EXPECT_TRUE(frame.traverse("https://example.com/recursive#").has_value());
  EXPECT_TRUE(frame
                  .location(sourcemeta::core::SchemaReferenceType::Dynamic,
                            "https://example.com/recursive")
                  .has_value());
}

// A fragment is all that Draft 7 and older let an identifier be when it names
// an anchor, which introduces no resource of its own. The name the caller
// supplied is then what identifies the document, and the fragment goes on
// naming an anchor within it
TEST(a_root_anchor_identifier_beside_a_name_the_caller_supplied) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "#root",
    "$schema": "http://json-schema.org/draft-07/schema#"
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Locations,
      document,
      sourcemeta::core::schema_walker,
      sourcemeta::core::schema_resolver,
      "",
      "https://example.com/supplied"};

  EXPECT_EQ(frame.root(), "https://example.com/supplied");
  EXPECT_TRUE(frame.traverse("https://example.com/supplied").has_value());
  EXPECT_TRUE(frame.traverse("https://example.com/supplied#root").has_value());
}

// Nothing of the document names it, so the name the caller supplied is the
// only one it answers to
TEST(no_root_identifier_beside_a_name_the_caller_supplied) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "http://json-schema.org/draft-07/schema#",
    "definitions": { "one": { "type": "string" } }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Locations,
      document,
      sourcemeta::core::schema_walker,
      sourcemeta::core::schema_resolver,
      "",
      "https://example.com/supplied"};

  EXPECT_EQ(frame.root(), "https://example.com/supplied");
  EXPECT_TRUE(frame.traverse("https://example.com/supplied").has_value());
  EXPECT_TRUE(frame.traverse("https://example.com/supplied#/definitions/one")
                  .has_value());
}

// 2020-12 Section 8.2.3.2 leaves a dynamic reference that names no anchor
// behaving as a plain one, so what it reaches is the resource it names rather
// than any dynamic anchor within it
TEST(accessors_of_a_dynamic_reference_without_a_fragment) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "bar": { "$dynamicAnchor": "dynamic-anchor", "type": "number" }
    },
    "properties": {
      "two": { "$dynamicRef": "https://example.com/schema" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const sourcemeta::core::Pointer bar{"$defs", "bar"};
  const sourcemeta::core::Pointer root;
  const sourcemeta::core::Pointer reference{"properties", "two", "$dynamicRef"};
  EXPECT_FALSE(frame.has_references_to(sourcemeta::core::to_weak_pointer(bar)));
  EXPECT_TRUE(frame.has_references_to(sourcemeta::core::to_weak_pointer(root)));
  EXPECT_TRUE(frame
                  .reference(sourcemeta::core::SchemaReferenceType::Static,
                             sourcemeta::core::to_weak_pointer(reference))
                  .has_value());
}

// A document the caller names as well as naming itself is known by two names,
// and an anchor within it answers to one fragment of each
TEST(an_anchor_within_a_document_that_answers_to_two_names) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/own",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": { "one": { "$anchor": "named", "type": "string" } }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Locations,
      document,
      sourcemeta::core::schema_walker,
      sourcemeta::core::schema_resolver,
      "",
      "https://example.com/supplied"};

  EXPECT_EQ(frame.root(), "https://example.com/own");
  EXPECT_TRUE(frame.traverse("https://example.com/own#named").has_value());
  EXPECT_TRUE(frame.traverse("https://example.com/supplied#named").has_value());
}

// Draft 3 lets a schema say what an instance must not be, over one schema or
// a list of them, and a value of any other shape holds neither
TEST(a_draft3_disallow_whose_value_is_of_the_wrong_shape) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "http://json-schema.org/draft-03/schema#",
    "id": "https://example.com/shapes",
    "disallow": 5
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Locations, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_TRUE(frame.traverse("https://example.com/shapes").has_value());
  EXPECT_FALSE(
      frame.traverse("https://example.com/shapes#/disallow/0").has_value());
}

// 2020-12 Section 8.2.1 leaves an identifier naming a resource only where it
// carries no fragment, and one that carries an empty fragment names the same
// resource as one that carries none
TEST(a_root_identifier_that_carries_an_empty_fragment) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://example.com/empty#",
    "$defs": { "one": { "type": "string" } }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Locations, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_EQ(frame.root(), "https://example.com/empty");
  EXPECT_TRUE(frame.traverse("https://example.com/empty").has_value());
  EXPECT_TRUE(
      frame.traverse("https://example.com/empty#/$defs/one").has_value());
}

// Draft 7 and older let an identifier be a fragment alone, which names an
// anchor of the document rather than a resource. Where the caller supplies no
// name of its own, the document answers to none and the fragment goes on
// naming the anchor
TEST(a_root_anchor_identifier_with_no_name_beside_it) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "#root",
    "$schema": "http://json-schema.org/draft-07/schema#",
    "definitions": { "one": { "type": "string" } }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Locations, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  EXPECT_TRUE(frame.root().empty());
  EXPECT_TRUE(frame.traverse("#root").has_value());
  EXPECT_TRUE(frame.traverse("#/definitions/one").has_value());
}

// The OpenAPI 3.0 dialect reads by the Draft 4 base dialect while bringing no
// keyword of its own that introduces an identifier, and none that declares a
// dialect either, so it can only be named from outside. A subschema under it
// that names a dialect spelling identifiers the other way is read for one
// twice, under the dialect it names and under the dialect it inherits, and
// neither reading leaves it naming a resource
TEST(a_subschema_whose_identifier_neither_dialect_in_play_can_read) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "properties": {
      "one": {
        "$schema": "https://json-schema.org/draft/2020-12/schema",
        "id": "https://example.com/one",
        "type": "string"
      }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Locations, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver,
      "tag:spec.openapis.org,2024-10-18:oas/3.0/dialect"};

  EXPECT_TRUE(frame.root().empty());
  EXPECT_FALSE(frame.traverse("https://example.com/one").has_value());
  EXPECT_TRUE(frame.traverse("#/properties/one").has_value());
}

// A caller may hand a document a name of its own alongside the one it
// declares. A name of nothing but a number sign is a same-document reference
// in the sense of RFC 3986 Section 4.4, and carries an empty fragment that
// settles to nothing once there is no base to resolve it against, so what it
// registers answers to no name while the declared one goes on standing
TEST(a_caller_supplied_name_that_settles_to_nothing) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://example.com/declared",
    "$defs": { "one": { "$id": "nested" } }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Locations,
      document,
      sourcemeta::core::schema_walker,
      sourcemeta::core::schema_resolver,
      "",
      "#"};

  EXPECT_EQ(frame.root(), "https://example.com/declared");
  EXPECT_TRUE(frame.traverse("https://example.com/declared").has_value());
  EXPECT_TRUE(frame.traverse("https://example.com/nested").has_value());
  const auto nameless{frame.traverse("")};
  EXPECT_TRUE(nameless.has_value());
  EXPECT_EQ(nameless.value().get().type,
            sourcemeta::core::SchemaFrame::LocationType::Resource);
  EXPECT_TRUE(nameless.value().get().pointer.empty());
}

// A dynamic reference names an anchor, so what it reaches is settled by the
// name rather than by the place, and a subschema carrying a dynamic anchor of
// another name is not reached by it
TEST(accessors_has_references_to_a_dynamic_anchor_of_another_name) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "named": { "$dynamicAnchor": "wanted", "type": "number" },
      "other": { "$dynamicAnchor": "ignored", "type": "string" }
    },
    "properties": {
      "one": { "$dynamicRef": "#wanted" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const sourcemeta::core::Pointer named{"$defs", "named"};
  const sourcemeta::core::Pointer other{"$defs", "other"};
  EXPECT_TRUE(
      frame.has_references_to(sourcemeta::core::to_weak_pointer(named)));
  EXPECT_FALSE(
      frame.has_references_to(sourcemeta::core::to_weak_pointer(other)));
}

// Asking what reaches through a place reads a dynamic reference by the anchor
// it names, so a dynamic anchor of another name sitting under that place is
// not something anything reaches through it
TEST(accessors_has_references_through_a_dynamic_anchor_of_another_name) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "named": { "$dynamicAnchor": "wanted", "type": "number" },
      "other": { "$dynamicAnchor": "ignored", "type": "string" }
    },
    "properties": {
      "one": { "$dynamicRef": "#wanted" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const sourcemeta::core::Pointer named{"$defs", "named"};
  const sourcemeta::core::Pointer other{"$defs", "other"};
  EXPECT_TRUE(
      frame.has_references_through(sourcemeta::core::to_weak_pointer(named)));
  EXPECT_FALSE(
      frame.has_references_through(sourcemeta::core::to_weak_pointer(other)));
}

// A reference reads as dynamic where the name it holds reaches no anchor of
// the resource it was written in, and what it reaches then is settled by that
// name, so a resource carrying a dynamic anchor of another name is not
// something it reaches through
TEST(accessors_has_references_through_a_resource_holding_another_anchor) {
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$id": "https://example.com/schema",
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$defs": {
      "inner": {
        "$id": "https://example.com/inner",
        "$dynamicAnchor": "wanted",
        "type": "number"
      },
      "other": {
        "$id": "https://example.com/other",
        "$dynamicAnchor": "ignored",
        "type": "string"
      }
    },
    "properties": {
      "one": { "$dynamicRef": "#wanted" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::References, document,
      sourcemeta::core::schema_walker, sourcemeta::core::schema_resolver};

  const sourcemeta::core::Pointer definitions{"$defs"};
  const sourcemeta::core::Pointer inner{"$defs", "inner"};
  const sourcemeta::core::JSON::String anchor{"$dynamicAnchor"};
  const sourcemeta::core::JSON::String inner_name{"inner"};
  const sourcemeta::core::JSON::String other_name{"other"};
  const sourcemeta::core::WeakPointer::Token anchor_token{std::cref(anchor)};
  const sourcemeta::core::WeakPointer::Token inner_token{std::cref(inner_name)};
  const sourcemeta::core::WeakPointer::Token other_token{std::cref(other_name)};
  EXPECT_TRUE(frame.has_references_through(
      sourcemeta::core::to_weak_pointer(definitions), inner_token));
  EXPECT_FALSE(frame.has_references_through(
      sourcemeta::core::to_weak_pointer(definitions), other_token));
  EXPECT_FALSE(frame.has_references_through(
      sourcemeta::core::to_weak_pointer(inner), anchor_token));
}

// A dialect named through a JSON Pointer fragment spells that fragment the way
// RFC 6901 Section 6 asks, which is not the spelling generic URI
// normalisation leaves behind, so the destination has to be settled the same
// way the destination of every other reference is. Otherwise the one question
// is answered two ways, as whether the document stands alone is asked of the
// destination as recorded while whether a reference resolves settles the
// spelling first
TEST(a_dialect_named_through_a_percent_encoded_pointer_fragment) {
  const sourcemeta::core::JSON metaschema =
      sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$vocabulary": {
      "https://json-schema.org/draft/2020-12/vocab/core": true
    },
    "type": "object"
  })JSON");

  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://example.com/schema#/$defs/a%3Ab",
    "$id": "https://example.com/schema",
    "$defs": {
      "a:b": { "type": "string" }
    }
  })JSON");

  const sourcemeta::core::SchemaFrame frame{
      sourcemeta::core::SchemaFrame::Mode::Pointers, document,
      sourcemeta::core::schema_walker,
      [&metaschema](const std::string_view identifier)
          -> sourcemeta::core::SchemaResolverResult {
        if (identifier == "https://example.com/schema#/$defs/a%3Ab") {
          // The value outlives this call and goes back by reference, so there
          // is no move to be had NOLINTNEXTLINE(performance-no-automatic-move)
          return metaschema;
        }

        return sourcemeta::core::schema_resolver(identifier);
      }};

  const sourcemeta::core::Pointer origin{"$schema"};
  const auto reference{
      frame.reference(sourcemeta::core::SchemaReferenceType::Static,
                      sourcemeta::core::to_weak_pointer(origin))};
  EXPECT_TRUE(reference.has_value());
  EXPECT_EQ(reference.value().get().original,
            "https://example.com/schema#/$defs/a%3Ab");
  EXPECT_EQ(reference.value().get().destination,
            "https://example.com/schema#/$defs/a:b");
  // Either spelling reaches the one place, which is what a lookup settles and
  // a comparison of the two strings does not
  const auto decoded{frame.traverse(reference.value().get().destination)};
  const auto encoded{frame.traverse(reference.value().get().original)};
  EXPECT_TRUE(decoded.has_value());
  EXPECT_TRUE(encoded.has_value());
  EXPECT_EQ(decoded.value().get().pointer, encoded.value().get().pointer);
  EXPECT_EQ(sourcemeta::core::to_pointer(decoded.value().get().pointer),
            (sourcemeta::core::Pointer{"$defs", "a:b"}));

  EXPECT_TRUE(frame.standalone());
  EXPECT_TRUE(frame.standalone_ignoring_metaschemas());
}
