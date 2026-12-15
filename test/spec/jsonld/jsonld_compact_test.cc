#include <sourcemeta/core/json.h>
#include <sourcemeta/core/jsonld.h>
#include <sourcemeta/core/test.h>

#include <cstddef>  // std::size_t
#include <optional> // std::optional, std::nullopt
#include <string>   // std::string
#include <utility>  // std::move

// A document-relative identifier that names nothing beyond the document
// stays as it is when no base settles what it points at, and it compacts to
// itself rather than through the context
TEST(empty_identifier_without_a_base) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "",
      "http://example.com/b": [ { "@value": "v" } ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "b": "http://example.com/b"
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "@id": "",
    "b": "v",
    "@context": { "b": "http://example.com/b" }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(compact_to_relative_true_relativises_against_base) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.org/a",
      "http://example.com/b": [ { "@id": "http://example.org/c" } ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "b": "http://example.com/b"
  })");

  const auto result{sourcemeta::core::jsonld_compact(
      input, context, "http://example.org/", {},
      sourcemeta::core::JSONLDVersion::V1_1, true, true)};

  const auto expected = sourcemeta::core::parse_json(R"({
    "@id": "a",
    "b": { "@id": "c" },
    "@context": { "b": "http://example.com/b" }
  })");

  EXPECT_EQ(result, expected);
}

TEST(compact_to_relative_false_keeps_absolute_against_base) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.org/a",
      "http://example.com/b": [ { "@id": "http://example.org/c" } ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "b": "http://example.com/b"
  })");

  const auto result{sourcemeta::core::jsonld_compact(
      input, context, "http://example.org/", {},
      sourcemeta::core::JSONLDVersion::V1_1, true, false)};

  const auto expected = sourcemeta::core::parse_json(R"({
    "@id": "http://example.org/a",
    "b": { "@id": "http://example.org/c" },
    "@context": { "b": "http://example.com/b" }
  })");

  EXPECT_EQ(result, expected);
}

TEST(id_typed_value_with_index_keeps_index) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/id": [
        { "@id": "http://example.org/x", "@index": "foo" }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "id": { "@id": "http://example.com/id", "@type": "@id" }
  })");

  const auto result{sourcemeta::core::jsonld_compact(input, context)};

  const auto expected = sourcemeta::core::parse_json(R"({
    "id": { "@id": "http://example.org/x", "@index": "foo" },
    "@context": { "id": { "@id": "http://example.com/id", "@type": "@id" } }
  })");

  EXPECT_EQ(result, expected);
}

TEST(nest_value_not_expanding_to_nest_is_rejected) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@value": "v" } ] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "@vocab": "http://example.com/",
    "p": { "@nest": "other" },
    "other": "http://example.com/other"
  })");

  try {
    sourcemeta::core::jsonld_compact(input, context);
    FAIL();
  } catch (const sourcemeta::core::JSONLDError &error) {
    EXPECT_EQ(sourcemeta::core::to_string(error.pointer()), "");
  }
}

TEST(nest_value_aliasing_nest_nests_the_property) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@value": "v" } ] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "@vocab": "http://example.com/",
    "p": { "@nest": "nst" },
    "nst": "@nest"
  })");

  const auto result{sourcemeta::core::jsonld_compact(input, context)};

  const auto expected = sourcemeta::core::parse_json(R"({
    "nst": { "p": "v" },
    "@context": {
      "@vocab": "http://example.com/",
      "p": { "@nest": "nst" },
      "nst": "@nest"
    }
  })");

  EXPECT_EQ(result, expected);
}

TEST(type_map_remaining_stays_array_without_compact_arrays) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        {
          "@type": [ "http://example.com/A", "http://example.com/B" ],
          "http://example.com/v": [ { "@value": "x" } ]
        }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "@vocab": "http://example.com/",
    "p": { "@id": "http://example.com/p", "@container": "@type" }
  })");

  const auto result{sourcemeta::core::jsonld_compact(
      input, context, "", {}, sourcemeta::core::JSONLDVersion::V1_1, false)};

  const auto expected = sourcemeta::core::parse_json(R"({
    "@graph": [
      { "p": { "A": [ { "@type": [ "B" ], "v": [ "x" ] } ] } }
    ],
    "@context": {
      "@vocab": "http://example.com/",
      "p": { "@id": "http://example.com/p", "@container": "@type" }
    }
  })");

  EXPECT_EQ(result, expected);
}

TEST(protected_redefinition_with_different_index_expansion) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@value": "x" } ] }
  ])");

  // The two definitions of "t" share the same lexical @index ("idx"), but it
  // expands differently in each, so redefining the protected term is rejected.
  const auto context = sourcemeta::core::parse_json(R"([
    {
      "@version": 1.1,
      "@vocab": "http://example.com/",
      "idx": "http://example.com/a",
      "t": {
        "@id": "http://example.com/p",
        "@container": "@index",
        "@index": "idx",
        "@protected": true
      }
    },
    {
      "idx": "http://example.com/b",
      "t": {
        "@id": "http://example.com/p",
        "@container": "@index",
        "@index": "idx"
      }
    }
  ])");

  try {
    sourcemeta::core::jsonld_compact(input, context);
    FAIL();
  } catch (const sourcemeta::core::JSONLDError &error) {
    EXPECT_EQ(sourcemeta::core::to_string(error.pointer()), "/1/t");
  }
}

TEST(list_object_stays_array_without_compact_arrays) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@list": [ { "@value": "a" } ] } ] }
  ])");

  const auto context = sourcemeta::core::parse_json("{}");

  const auto result{sourcemeta::core::jsonld_compact(
      input, context, "", {}, sourcemeta::core::JSONLDVersion::V1_1, false)};

  const auto expected = sourcemeta::core::parse_json(R"({
    "@graph": [
      { "http://example.com/p": [ { "@list": [ "a" ] } ] }
    ]
  })");

  EXPECT_EQ(result, expected);
}

TEST(iri_compaction_prefers_no_container_type_over_index) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "@type": [ "http://example.com/T" ] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "t": "http://example.com/T",
    "idx": { "@id": "http://example.com/T", "@container": "@index" }
  })");

  const auto result{sourcemeta::core::jsonld_compact(input, context)};

  const auto expected = sourcemeta::core::parse_json(R"({
    "@type": "t",
    "@context": {
      "t": "http://example.com/T",
      "idx": { "@id": "http://example.com/T", "@container": "@index" }
    }
  })");

  EXPECT_EQ(result, expected);
}

TEST(iri_compaction_prefers_plain_graph_over_graph_id) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/g": [
        { "@graph": [ { "@id": "http://example.com/node" } ] }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "g": { "@id": "http://example.com/g", "@container": "@graph" },
    "gid": {
      "@id": "http://example.com/g",
      "@container": [ "@graph", "@id" ]
    }
  })");

  const auto result{sourcemeta::core::jsonld_compact(input, context)};

  const auto expected = sourcemeta::core::parse_json(R"({
    "g": { "@id": "http://example.com/node" },
    "@context": {
      "g": { "@id": "http://example.com/g", "@container": "@graph" },
      "gid": {
        "@id": "http://example.com/g",
        "@container": [ "@graph", "@id" ]
      }
    }
  })");

  EXPECT_EQ(result, expected);
}

// JSON-LD 1.1 API Section 6.2.3: an @index container is added as a candidate
// only when the processing mode is not json-ld-1.0. Nullifying the compaction
// context must not discard that processing mode, otherwise a 1.0 compaction
// would wrongly select the @index-container term. Under 1.0 the term is not a
// candidate, so the property stays expanded.
TEST(iri_compaction_1_0_preserves_processing_mode_across_a_null_context) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/prop": [ { "@value": "x" } ] }
  ])");
  const auto context = sourcemeta::core::parse_json(R"([
    null,
    { "prop": { "@id": "http://example.com/prop", "@container": "@index" } }
  ])");
  const auto result{sourcemeta::core::jsonld_compact(
      input, context, "", {}, sourcemeta::core::JSONLDVersion::V1_0)};
  const auto expected = sourcemeta::core::parse_json(R"({
    "http://example.com/prop": "x",
    "@context": [
      null,
      { "prop": { "@id": "http://example.com/prop", "@container": "@index" } }
    ]
  })");
  EXPECT_EQ(result, expected);
}

// JSON-LD 1.1 API Section 6.2.3: the @index candidate is added only when the
// processing mode is not json-ld-1.0. This applies to the node-reference branch
// too, so under 1.0 a node reference does not select the @index-container term
// and its property stays expanded.
TEST(iri_compaction_1_0_does_not_add_index_candidate_for_a_node_reference) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/prop": [ { "@id": "http://example.com/n" } ] }
  ])");
  const auto context = sourcemeta::core::parse_json(R"([
    null,
    { "prop": { "@id": "http://example.com/prop", "@container": "@index" } }
  ])");
  const auto result{sourcemeta::core::jsonld_compact(
      input, context, "", {}, sourcemeta::core::JSONLDVersion::V1_0)};
  const auto expected = sourcemeta::core::parse_json(R"({
    "http://example.com/prop": { "@id": "http://example.com/n" },
    "@context": [
      null,
      { "prop": { "@id": "http://example.com/prop", "@container": "@index" } }
    ]
  })");
  EXPECT_EQ(result, expected);
}

// A JSON literal holding null compacts to a bare null under a term coerced
// to @json, and the null is data rather than absence, so it survives inside
// compacted lists instead of being dropped with other null items
TEST(json_literal_null_in_list_is_kept) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.org/vocab#e": [
        {
          "@list": [
            { "@value": null, "@type": "@json" },
            { "@value": 1, "@type": "@json" }
          ]
        }
      ]
    }
  ])");
  const auto context = sourcemeta::core::parse_json(R"({
    "e": {
      "@id": "http://example.org/vocab#e",
      "@type": "@json",
      "@container": "@list"
    }
  })");
  const auto result{sourcemeta::core::jsonld_compact(input, context)};
  const auto expected = sourcemeta::core::parse_json(R"({
    "e": [ null, 1 ],
    "@context": {
      "e": {
        "@id": "http://example.org/vocab#e",
        "@type": "@json",
        "@container": "@list"
      }
    }
  })");
  EXPECT_EQ(result, expected);
}

TEST(json_literal_null_among_property_values_is_kept) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.org/vocab#e": [
        { "@value": null, "@type": "@json" },
        { "@value": true, "@type": "@json" }
      ]
    }
  ])");
  const auto context = sourcemeta::core::parse_json(R"({
    "e": { "@id": "http://example.org/vocab#e", "@type": "@json" }
  })");
  const auto result{sourcemeta::core::jsonld_compact(input, context)};
  const auto expected = sourcemeta::core::parse_json(R"({
    "e": [ null, true ],
    "@context": {
      "e": { "@id": "http://example.org/vocab#e", "@type": "@json" }
    }
  })");
  EXPECT_EQ(result, expected);
}

TEST(json_literal_null_without_json_term_keeps_value_object) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.org/vocab#e": [
        { "@value": null, "@type": "@json" }
      ]
    }
  ])");
  const auto context = sourcemeta::core::parse_json(R"({
    "e": { "@id": "http://example.org/vocab#e" }
  })");
  const auto result{sourcemeta::core::jsonld_compact(input, context)};
  const auto expected = sourcemeta::core::parse_json(R"({
    "e": { "@value": null, "@type": "@json" },
    "@context": {
      "e": { "@id": "http://example.org/vocab#e" }
    }
  })");
  EXPECT_EQ(result, expected);
}

// Language tags are case insensitive (RFC 5646 Section 2.1.1), so a value
// whose language differs from the term language mapping only in casing still
// compacts to a plain string
TEST(language_match_is_case_insensitive) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.org/vocab#label": [
        { "@value": "hello", "@language": "EN-us" }
      ]
    }
  ])");
  const auto context = sourcemeta::core::parse_json(R"({
    "label": { "@id": "http://example.org/vocab#label", "@language": "en-US" }
  })");
  const auto result{sourcemeta::core::jsonld_compact(input, context)};
  const auto expected = sourcemeta::core::parse_json(R"({
    "label": "hello",
    "@context": {
      "label": {
        "@id": "http://example.org/vocab#label",
        "@language": "en-US"
      }
    }
  })");
  EXPECT_EQ(result, expected);
}

// A genuinely different language keeps the value object regardless of casing
TEST(language_mismatch_keeps_value_object) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.org/vocab#label": [
        { "@value": "hallo", "@language": "DE-ch" }
      ]
    }
  ])");
  const auto context = sourcemeta::core::parse_json(R"({
    "label": { "@id": "http://example.org/vocab#label", "@language": "en-US" }
  })");
  const auto result{sourcemeta::core::jsonld_compact(input, context)};
  const auto expected = sourcemeta::core::parse_json(R"({
    "http://example.org/vocab#label": {
      "@value": "hallo",
      "@language": "DE-ch"
    },
    "@context": {
      "label": {
        "@id": "http://example.org/vocab#label",
        "@language": "en-US"
      }
    }
  })");
  EXPECT_EQ(result, expected);
}

// JSON-LD 1.1 API Section 4.3, Inverse Context Creation, builds a key from a
// term's language and direction together, so a term carrying both has to be
// told apart from one carrying either alone or neither. The uppercase language
// tag is what pins the lowercasing that algorithm asks for
TEST(compact_selects_a_term_carrying_both_language_and_direction) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/both": [
        { "@value": "x", "@language": "en", "@direction": "ltr" }
      ],
      "http://example.com/lang": [ { "@value": "x", "@language": "en" } ],
      "http://example.com/dir": [ { "@value": "x", "@direction": "ltr" } ],
      "http://example.com/neither": [ { "@value": "x" } ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "both": {
      "@id": "http://example.com/both",
      "@language": "EN",
      "@direction": "ltr"
    },
    "lang": { "@id": "http://example.com/lang", "@language": "en" },
    "dir": { "@id": "http://example.com/dir", "@direction": "ltr" },
    "neither": { "@id": "http://example.com/neither" }
  })");

  const auto result{sourcemeta::core::jsonld_compact(
      input, context, "", {}, sourcemeta::core::JSONLDVersion::V1_1, true,
      true)};

  const auto expected = sourcemeta::core::parse_json(R"({
    "both": "x",
    "lang": "x",
    "dir": "x",
    "neither": "x",
    "@context": {
      "both": {
        "@id": "http://example.com/both",
        "@language": "EN",
        "@direction": "ltr"
      },
      "lang": { "@id": "http://example.com/lang", "@language": "en" },
      "dir": { "@id": "http://example.com/dir", "@direction": "ltr" },
      "neither": { "@id": "http://example.com/neither" }
    }
  })");

  EXPECT_EQ(result, expected);
}

// JSON-LD 1.1 API Section 4.3 builds that key from whichever of the two
// mappings is not null, so a term setting one of them to null, or both, lands
// under a key of its own
TEST(compact_selects_terms_whose_language_or_direction_is_null) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/lang": [ { "@value": "x", "@language": "en" } ],
      "http://example.com/dir": [ { "@value": "x", "@direction": "ltr" } ],
      "http://example.com/none": [ { "@value": "x" } ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "lang": {
      "@id": "http://example.com/lang",
      "@language": "EN",
      "@direction": null
    },
    "dir": {
      "@id": "http://example.com/dir",
      "@language": null,
      "@direction": "ltr"
    },
    "none": {
      "@id": "http://example.com/none",
      "@language": null,
      "@direction": null
    }
  })");

  const auto result{sourcemeta::core::jsonld_compact(
      input, context, "", {}, sourcemeta::core::JSONLDVersion::V1_1, true,
      true)};

  const auto expected = sourcemeta::core::parse_json(R"({
    "lang": "x",
    "dir": "x",
    "none": "x",
    "@context": {
      "lang": {
        "@id": "http://example.com/lang",
        "@language": "EN",
        "@direction": null
      },
      "dir": {
        "@id": "http://example.com/dir",
        "@language": null,
        "@direction": "ltr"
      },
      "none": {
        "@id": "http://example.com/none",
        "@language": null,
        "@direction": null
      }
    }
  })");

  EXPECT_EQ(result, expected);
}

// JSON-LD 1.1 API Section 4.4, Term Selection, reaches the same key while
// choosing a term for a list, which asks for every item to carry both
TEST(compact_selects_a_list_term_carrying_both_language_and_direction) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/both": [
        {
          "@list": [
            { "@value": "x", "@language": "en", "@direction": "ltr" },
            { "@value": "y", "@language": "en", "@direction": "ltr" }
          ]
        }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "both": {
      "@id": "http://example.com/both",
      "@container": "@list",
      "@language": "EN",
      "@direction": "ltr"
    }
  })");

  const auto result{sourcemeta::core::jsonld_compact(
      input, context, "", {}, sourcemeta::core::JSONLDVersion::V1_1, true,
      true)};

  const auto expected = sourcemeta::core::parse_json(R"({
    "both": [ "x", "y" ],
    "@context": {
      "both": {
        "@id": "http://example.com/both",
        "@container": "@list",
        "@language": "EN",
        "@direction": "ltr"
      }
    }
  })");

  EXPECT_EQ(result, expected);
}

// JSON-LD 1.1 API Section 6.2 keeps a candidate that is shorter, or the same
// length and lexicographically less, so two prefixes of one length settle it
// by comparison rather than by the order they were written
TEST(compact_breaks_a_tie_between_two_prefixes_of_one_length) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/x": [ { "@value": "v" } ] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "aa": "http://example.com/",
    "ab": "http://example.com/"
  })");

  const auto result{sourcemeta::core::jsonld_compact(
      input, context, "", {}, sourcemeta::core::JSONLDVersion::V1_1, true,
      true)};

  const auto expected = sourcemeta::core::parse_json(R"({
    "aa:x": "v",
    "@context": {
      "aa": "http://example.com/",
      "ab": "http://example.com/"
    }
  })");

  EXPECT_EQ(result, expected);
}

// An identifier equal to the base relativises to nothing, and with no base
// path there is no last segment to put in its place
TEST(an_identifier_equal_to_a_base_that_carries_no_path) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.org",
      "http://example.com/b": [ { "@value": "v" } ]
    }
  ])");

  const auto context =
      sourcemeta::core::parse_json(R"({ "b": "http://example.com/b" })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "@id": "",
    "b": "v",
    "@context": { "b": "http://example.com/b" }
  })");

  EXPECT_EQ(
      sourcemeta::core::jsonld_compact(input, context, "http://example.org"),
      expected);
}

// A base path with no slash is its own last segment
TEST(an_identifier_equal_to_a_base_whose_path_holds_no_slash) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "urn:example",
      "http://example.com/b": [ { "@value": "v" } ]
    }
  ])");

  const auto context =
      sourcemeta::core::parse_json(R"({ "b": "http://example.com/b" })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "@id": "example",
    "b": "v",
    "@context": { "b": "http://example.com/b" }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context, "urn:example"),
            expected);
}

// JSON-LD 1.1 API Section 5.2.3 joins the default language and direction
// with an underscore when a direction is set, which is the key a value
// carrying both is looked up under
TEST(a_context_carrying_both_a_language_and_a_direction) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/b": [
        { "@value": "v", "@language": "en", "@direction": "ltr" }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "@version": 1.1,
    "@language": "en",
    "@direction": "ltr",
    "b": "http://example.com/b"
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "b": "v",
    "@context": {
      "@version": 1.1,
      "@language": "en",
      "@direction": "ltr",
      "b": "http://example.com/b"
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context, ""), expected);
}

// The index candidates are offered only to a value that does not already
// carry an index of its own
TEST(a_value_that_already_carries_an_index) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/b": [ { "@value": "v", "@index": "i" } ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "@version": 1.1,
    "b": { "@id": "http://example.com/b", "@container": "@index" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "b": { "i": "v" },
    "@context": {
      "@version": 1.1,
      "b": { "@id": "http://example.com/b", "@container": "@index" }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context, ""), expected);
}

// The compacted document carries the context it was compacted against, and an
// empty one says nothing worth carrying
TEST(compact_against_an_empty_array_context_carries_no_context) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "@id": "http://example.org/a" }
  ])");

  const auto context = sourcemeta::core::parse_json("[]");

  const auto result{sourcemeta::core::jsonld_compact(
      input, context, "http://example.org/", {},
      sourcemeta::core::JSONLDVersion::V1_1, true, false)};

  EXPECT_FALSE(result.defines("@context"));
  EXPECT_EQ(result.at("@id").to_string(), "http://example.org/a");
}

// JSON-LD 1.1 API Section 6.1 keeps the value object whole when its index
// cannot be carried by the term, even though the type mapping does match
TEST(a_typed_value_that_already_carries_an_index) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/b": [
        { "@value": "x", "@type": "http://example.com/t", "@index": "i" }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "b": { "@id": "http://example.com/b", "@type": "http://example.com/t" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "b": {
      "@value": "x",
      "@type": "http://example.com/t",
      "@index": "i"
    },
    "@context": {
      "b": { "@id": "http://example.com/b", "@type": "http://example.com/t" }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context, ""), expected);
}

// A value whose direction disagrees with the one the context sets by default
// has to keep that direction, so it cannot compact to a bare string
TEST(a_value_whose_direction_disagrees_with_the_default) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/b": [ { "@value": "x", "@direction": "rtl" } ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "@version": 1.1,
    "@direction": "ltr",
    "b": "http://example.com/b"
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "b": { "@value": "x", "@direction": "rtl" },
    "@context": {
      "@version": 1.1,
      "@direction": "ltr",
      "b": "http://example.com/b"
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context, ""), expected);
}

// JSON-LD 1.1 API Section 5.2.2 refuses to compact a list of lists under the
// json-ld-1.0 processing mode, as that revision has no spelling for one
TEST(compaction_in_1_0_refuses_a_list_of_lists) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "@list": [ { "@list": [ { "@value": "x" } ] } ] }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "p": "http://example.com/p"
  })");

  try {
    sourcemeta::core::jsonld_compact(input, context, "", {},
                                     sourcemeta::core::JSONLDVersion::V1_0);
    FAIL();
  } catch (const sourcemeta::core::JSONLDError &error) {
    EXPECT_EQ(sourcemeta::core::to_string(error.pointer()), "");
  }
}

// A list whose members are not themselves lists is what that revision does
// have a spelling for
TEST(compaction_in_1_0_keeps_a_plain_list) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "@list": [ { "@value": "x" }, { "@value": "y" } ] }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "p": "http://example.com/p"
  })");

  const auto result{sourcemeta::core::jsonld_compact(
      input, context, "", {}, sourcemeta::core::JSONLDVersion::V1_0)};

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": { "@list": [ "x", "y" ] },
    "@context": { "p": "http://example.com/p" }
  })");

  EXPECT_EQ(result, expected);
}

// JSON-LD 1.1 API Section 6.1.2 takes the index key of a property-valued index
// container from the compacted item's own property, which the container then
// drops. A term keeping that property as an array is what shows the key being
// lifted out of one
TEST(compaction_takes_a_property_index_key_from_a_single_valued_array) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        {
          "@id": "http://example.com/a",
          "http://example.com/key": [ { "@value": "one" } ]
        }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "@version": 1.1,
    "p": {
      "@id": "http://example.com/p",
      "@container": "@index",
      "@index": "http://example.com/key"
    },
    "key": { "@id": "http://example.com/key", "@container": "@set" }
  })");

  const auto result{sourcemeta::core::jsonld_compact(input, context, "")};

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": { "one": { "@id": "http://example.com/a" } },
    "@context": {
      "@version": 1.1,
      "p": {
        "@id": "http://example.com/p",
        "@container": "@index",
        "@index": "http://example.com/key"
      },
      "key": { "@id": "http://example.com/key", "@container": "@set" }
    }
  })");

  EXPECT_EQ(result, expected);
}

// Only the first value becomes the key, so the rest of the property stays on
// the item
TEST(compaction_takes_a_property_index_key_from_the_first_of_several) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        {
          "@id": "http://example.com/a",
          "http://example.com/key": [
            { "@value": "one" },
            { "@value": "two" },
            { "@value": "three" }
          ]
        }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "@version": 1.1,
    "p": {
      "@id": "http://example.com/p",
      "@container": "@index",
      "@index": "http://example.com/key"
    },
    "key": "http://example.com/key"
  })");

  const auto result{sourcemeta::core::jsonld_compact(input, context, "")};

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": {
      "one": {
        "@id": "http://example.com/a",
        "key": [ "two", "three" ]
      }
    },
    "@context": {
      "@version": 1.1,
      "p": {
        "@id": "http://example.com/p",
        "@container": "@index",
        "@index": "http://example.com/key"
      },
      "key": "http://example.com/key"
    }
  })");

  EXPECT_EQ(result, expected);
}

// A lone remaining value collapses to a scalar only when arrays are being
// compacted, so leaving them alone keeps it an array of one
TEST(compaction_keeps_a_lone_remaining_property_index_value_as_an_array) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        {
          "@id": "http://example.com/a",
          "http://example.com/key": [ { "@value": "one" }, { "@value": "two" } ]
        }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "@version": 1.1,
    "p": {
      "@id": "http://example.com/p",
      "@container": "@index",
      "@index": "http://example.com/key"
    },
    "key": "http://example.com/key"
  })");

  const auto result{sourcemeta::core::jsonld_compact(
      input, context, "", {}, sourcemeta::core::JSONLDVersion::V1_1, false,
      true)};

  const auto expected = sourcemeta::core::parse_json(R"({
    "@graph": [
      {
        "p": {
          "one": [
            {
              "@id": "http://example.com/a",
              "key": [ "two" ]
            }
          ]
        }
      }
    ],
    "@context": {
      "@version": 1.1,
      "p": {
        "@id": "http://example.com/p",
        "@container": "@index",
        "@index": "http://example.com/key"
      },
      "key": "http://example.com/key"
    }
  })");

  EXPECT_EQ(result, expected);
}

// The key has to be a string, so a property holding anything else names no
// index and the item falls to the default entry
TEST(compaction_falls_back_when_a_property_index_value_is_no_string) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        {
          "@id": "http://example.com/a",
          "http://example.com/key": [ { "@value": 5 } ]
        }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "@version": 1.1,
    "p": {
      "@id": "http://example.com/p",
      "@container": "@index",
      "@index": "http://example.com/key"
    },
    "key": { "@id": "http://example.com/key", "@container": "@set" }
  })");

  const auto result{sourcemeta::core::jsonld_compact(input, context, "")};

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": {
      "@none": {
        "@id": "http://example.com/a",
        "key": [ 5 ]
      }
    },
    "@context": {
      "@version": 1.1,
      "p": {
        "@id": "http://example.com/p",
        "@container": "@index",
        "@index": "http://example.com/key"
      },
      "key": { "@id": "http://example.com/key", "@container": "@set" }
    }
  })");

  EXPECT_EQ(result, expected);
}

// An item that holds no such property at all names no index either
TEST(compaction_falls_back_when_an_item_lacks_the_index_property) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [ { "@id": "http://example.com/a" } ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "@version": 1.1,
    "p": {
      "@id": "http://example.com/p",
      "@container": "@index",
      "@index": "http://example.com/key"
    }
  })");

  const auto result{sourcemeta::core::jsonld_compact(input, context, "")};

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": { "@none": { "@id": "http://example.com/a" } },
    "@context": {
      "@version": 1.1,
      "p": {
        "@id": "http://example.com/p",
        "@container": "@index",
        "@index": "http://example.com/key"
      }
    }
  })");

  EXPECT_EQ(result, expected);
}

// JSON-LD 1.1 API Section 6.1.2 indexes a type map by the item's first type and
// drops that type from the item, which leaves a node holding nothing but an
// identifier as the identifier alone. Leaving arrays alone is what keeps the
// single type an array long enough to be dropped as one
TEST(compaction_indexes_a_type_map_by_a_lone_type) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        {
          "@id": "http://example.com/a",
          "@type": [ "http://example.com/T" ]
        }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "@version": 1.1,
    "p": { "@id": "http://example.com/p", "@container": "@type" },
    "T": "http://example.com/T"
  })");

  const auto result{sourcemeta::core::jsonld_compact(
      input, context, "", {}, sourcemeta::core::JSONLDVersion::V1_1, false,
      true)};

  const auto expected = sourcemeta::core::parse_json(R"({
    "@graph": [
      { "p": { "T": [ "http://example.com/a" ] } }
    ],
    "@context": {
      "@version": 1.1,
      "p": { "@id": "http://example.com/p", "@container": "@type" },
      "T": "http://example.com/T"
    }
  })");

  EXPECT_EQ(result, expected);
}

// Only the first type is dropped, so the types beyond the second stay an array
TEST(compaction_indexes_a_type_map_and_keeps_the_remaining_types) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        {
          "@id": "http://example.com/a",
          "@type": [
            "http://example.com/T",
            "http://example.com/U",
            "http://example.com/V"
          ]
        }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "@version": 1.1,
    "p": { "@id": "http://example.com/p", "@container": "@type" },
    "T": "http://example.com/T",
    "U": "http://example.com/U",
    "V": "http://example.com/V"
  })");

  const auto result{sourcemeta::core::jsonld_compact(input, context, "")};

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": {
      "T": {
        "@id": "http://example.com/a",
        "@type": [ "U", "V" ]
      }
    },
    "@context": {
      "@version": 1.1,
      "p": { "@id": "http://example.com/p", "@container": "@type" },
      "T": "http://example.com/T",
      "U": "http://example.com/U",
      "V": "http://example.com/V"
    }
  })");

  EXPECT_EQ(result, expected);
}

// JSON-LD 1.1 Section 4 writes the value of `@value` as any value, and a null
// one is a datum of its own once a document already holds it, so compaction
// keeps it rather than reading it as the absence the algorithm drops
TEST(value_object_holding_null_without_a_type) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.org/a",
      "http://example.com/p": [ { "@value": null } ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "p": "http://example.com/p"
  })");

  const auto result{sourcemeta::core::jsonld_compact(input, context)};

  const auto expected = sourcemeta::core::parse_json(R"({
    "@id": "http://example.org/a",
    "p": null,
    "@context": { "p": "http://example.com/p" }
  })");

  EXPECT_EQ(result, expected);
}

// A type the term is not coerced to leaves the value object standing, as the
// shape is what carries the type rather than the term
TEST(value_object_holding_null_with_an_ordinary_type) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.org/a",
      "http://example.com/p": [
        { "@value": null, "@type": "http://example.com/t" }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "p": "http://example.com/p"
  })");

  const auto result{sourcemeta::core::jsonld_compact(input, context)};

  const auto expected = sourcemeta::core::parse_json(R"({
    "@id": "http://example.org/a",
    "p": { "@value": null, "@type": "http://example.com/t" },
    "@context": { "p": "http://example.com/p" }
  })");

  EXPECT_EQ(result, expected);
}

// JSON-LD 1.1 API Section 6.1.2 writes an empty array out as it stands rather
// than dropping it, since the property is present and says it holds nothing
TEST(property_holding_an_empty_array) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "@id": "http://example.org/a", "http://example.com/p": [] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "p": "http://example.com/p"
  })");

  const auto result{sourcemeta::core::jsonld_compact(input, context)};

  const auto expected = sourcemeta::core::parse_json(R"({
    "@id": "http://example.org/a",
    "p": [],
    "@context": { "p": "http://example.com/p" }
  })");

  EXPECT_EQ(result, expected);
}

// JSON-LD 1.0 has no list of lists, which compaction of a list under a term
// that wraps its value in one has to account for
TEST(list_compacted_under_1_0) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.org/a",
      "http://example.com/p": [ { "@list": [ { "@value": "x" } ] } ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "p": { "@id": "http://example.com/p", "@container": "@list" }
  })");

  const auto result{sourcemeta::core::jsonld_compact(
      input, context, "", {}, sourcemeta::core::JSONLDVersion::V1_0)};

  const auto expected = sourcemeta::core::parse_json(R"({
    "@id": "http://example.org/a",
    "p": [ "x" ],
    "@context": {
      "p": { "@id": "http://example.com/p", "@container": "@list" }
    }
  })");

  EXPECT_EQ(result, expected);
}

// Compaction walks the same nesting that expansion does, so it is held to the
// same bound on how deep that nesting may run
TEST(deeply_nested_input_is_rejected) {
  // Expanded form nests a node object inside the array of a property, so the
  // depth is reached by wrapping that shape around itself from the inside out
  auto input{sourcemeta::core::JSON::make_array()};
  for (std::size_t level = 0; level < 150; level++) {
    auto node{sourcemeta::core::JSON::make_object()};
    node.assign("http://example.com/p", std::move(input));
    input = sourcemeta::core::JSON::make_array();
    input.push_back(std::move(node));
  }

  const auto context{sourcemeta::core::parse_json("{}")};
  try {
    [[maybe_unused]] const auto result{
        sourcemeta::core::jsonld_compact(input, context)};
    FAIL();
  } catch (const sourcemeta::core::JSONLDError &error) {
    EXPECT_EQ(std::string{error.what()}, "Maximum nesting depth exceeded");
  }
}

TEST(list_of_lists_is_rejected_under_the_1_0_processing_mode) {
  // JSON-LD 1.0 holds that a term with a list container cannot carry two list
  // objects, and names the refusal "compaction to list of lists" (JSON-LD 1.0
  // API Section 8.1). JSON-LD 1.1 permits a list of lists and drops that error
  // code from the ones it names (JSON-LD 1.1 API Section 9.6.2), so only the
  // earlier processing mode refuses this
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example/list": [
        { "@list": [ { "@list": [ { "@value": "foo" } ] },
                     { "@list": [ { "@value": "bar" } ] } ] }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "list": { "@id": "http://example/list", "@container": "@list" }
  })");

  try {
    sourcemeta::core::jsonld_compact(input, context, "", nullptr,
                                     sourcemeta::core::JSONLDVersion::V1_0);
    FAIL();
  } catch (const sourcemeta::core::JSONLDError &error) {
    EXPECT_EQ(std::string{error.what()}, "Compaction to list of lists");
  }
}

TEST(graph_container_over_a_value_that_is_not_a_graph_object) {
  // A graph container only takes hold of a graph object, so a value object
  // under the same term compacts as any other value would (JSON-LD 1.1 API
  // Section 6.1.2)
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/g": [ { "@value": "plain" } ] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "g": { "@id": "http://example.com/g", "@container": "@graph" }
  })");

  // The term is declined because its container does not match the value, so
  // the property keeps the IRI it was expanded to
  const auto result{sourcemeta::core::jsonld_compact(input, context)};
  const auto expected = sourcemeta::core::parse_json(R"({
    "http://example.com/g": "plain",
    "@context": {
      "g": { "@id": "http://example.com/g", "@container": "@graph" }
    }
  })");

  EXPECT_EQ(result, expected);
}

TEST(graph_container_keeps_an_array_when_arrays_are_not_compacted) {
  // Holding every value in an array is what asking for arrays to stand
  // uncompacted means, a graph container included (JSON-LD 1.1 API Section
  // 6.1.2)
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/g": [
        { "@graph": [ { "@id": "http://example.com/node" } ] }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "g": { "@id": "http://example.com/g", "@container": "@graph" }
  })");

  const auto result{sourcemeta::core::jsonld_compact(
      input, context, "", nullptr, sourcemeta::core::JSONLDVersion::V1_1,
      false)};
  const auto expected = sourcemeta::core::parse_json(R"({
    "@graph": [ { "g": [ { "@id": "http://example.com/node" } ] } ],
    "@context": {
      "g": { "@id": "http://example.com/g", "@container": "@graph" }
    }
  })");

  EXPECT_EQ(result, expected);
}

TEST(language_container_over_a_node_object) {
  // A language map keys value objects by their language, so a node object
  // under the same term takes the ordinary path instead (JSON-LD 1.1 API
  // Section 6.1.2)
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/label": [ { "@id": "http://example.com/other" } ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "label": { "@id": "http://example.com/label", "@container": "@language" }
  })");

  const auto result{sourcemeta::core::jsonld_compact(input, context)};
  const auto expected = sourcemeta::core::parse_json(R"({
    "http://example.com/label": { "@id": "http://example.com/other" },
    "@context": {
      "label": { "@id": "http://example.com/label", "@container": "@language" }
    }
  })");

  EXPECT_EQ(result, expected);
}

TEST(reverse_property_under_the_1_0_processing_mode) {
  // The index candidates join the container preferences only past 1.0 and only
  // where the value carries no index of its own, so the earlier mode weighs a
  // reverse property without them (JSON-LD 1.1 API Section 6.2.2)
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/parent",
      "@reverse": {
        "http://example.com/child": [ { "@id": "http://example.com/kid" } ]
      }
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "child": { "@reverse": "http://example.com/child" }
  })");

  const auto result{sourcemeta::core::jsonld_compact(
      input, context, "", nullptr, sourcemeta::core::JSONLDVersion::V1_0)};
  const auto expected = sourcemeta::core::parse_json(R"({
    "@id": "http://example.com/parent",
    "child": { "@id": "http://example.com/kid" },
    "@context": { "child": { "@reverse": "http://example.com/child" } }
  })");

  EXPECT_EQ(result, expected);
}

TEST(identifier_valued_term_prefers_vocab_when_the_target_names_a_term) {
  // Where the identifier compacts onto a term that maps back to the very same
  // IRI, the vocabulary candidate is weighed ahead of the identifier one
  // (JSON-LD 1.1 API Section 6.2.2)
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/ref": [ { "@id": "http://example.com/target" } ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "ref": { "@id": "http://example.com/ref", "@type": "@id" },
    "target": "http://example.com/target"
  })");

  // The term is typed as an identifier rather than as a vocabulary entry, so
  // the value stands as an IRI against the document and keeps its full form
  // even though a term names it (JSON-LD 1.1 API Section 6.3.2)
  const auto result{sourcemeta::core::jsonld_compact(input, context)};
  const auto expected = sourcemeta::core::parse_json(R"({
    "ref": "http://example.com/target",
    "@context": {
      "ref": { "@id": "http://example.com/ref", "@type": "@id" },
      "target": "http://example.com/target"
    }
  })");

  EXPECT_EQ(result, expected);
}

TEST(context_named_by_an_iri_is_carried_into_the_result) {
  // The compacted document carries the context it was compacted against, and a
  // context handed over as an IRI reference is carried as that reference
  // rather than as the document it loaded (JSON-LD 1.1 API Section 6.1.2)
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@value": "v" } ] }
  ])");

  const sourcemeta::core::JSON context{"https://example.com/context"};
  const auto result{sourcemeta::core::jsonld_compact(
      input, context, "",
      [](const sourcemeta::core::JSON::StringView identifier)
          -> std::optional<sourcemeta::core::JSON> {
        if (identifier == "https://example.com/context") {
          return sourcemeta::core::parse_json(
              R"({ "@context": { "p": "http://example.com/p" } })");
        }
        return std::nullopt;
      })};
  const auto expected = sourcemeta::core::parse_json(R"({
    "p": "v",
    "@context": "https://example.com/context"
  })");

  EXPECT_EQ(result, expected);
}

TEST(list_member_value_object_keeps_its_language_and_direction) {
  // A list member is compacted in its own right, so a value object standing
  // there has its own keywords compacted alongside its value (JSON-LD 1.1 API
  // Section 6.1.2)
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        {
          "@list": [
            { "@value": "v", "@language": "en", "@direction": "ltr" }
          ]
        }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "p": { "@id": "http://example.com/p", "@container": "@list" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": [ { "@value": "v", "@language": "en", "@direction": "ltr" } ],
    "@context": {
      "p": { "@id": "http://example.com/p", "@container": "@list" }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(list_member_value_object_keeps_its_index) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "@list": [ { "@value": "v", "@index": "one" } ] }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "p": { "@id": "http://example.com/p", "@container": "@list" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": [ { "@value": "v", "@index": "one" } ],
    "@context": {
      "p": { "@id": "http://example.com/p", "@container": "@list" }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(type_map_container_keys_an_untyped_node_under_none) {
  // A type map keys its members by their first type, so a member carrying no
  // type at all stands under the none label (JSON-LD 1.1 API Section 6.1.2)
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@id": "http://example.com/x" } ] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "p": { "@id": "http://example.com/p", "@container": "@type" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": { "@none": "http://example.com/x" },
    "@context": {
      "p": { "@id": "http://example.com/p", "@container": "@type" }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(type_map_container_keys_a_node_with_an_empty_type_under_none) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "@id": "http://example.com/x", "@type": [] }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "p": { "@id": "http://example.com/p", "@container": "@type" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": { "@none": "http://example.com/x" },
    "@context": {
      "p": { "@id": "http://example.com/p", "@container": "@type" }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(value_object_with_a_direction_and_an_index) {
  // A direction joins the language in what the term preferences are weighed
  // against, but only where the value carries no index of its own
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "@value": "v", "@direction": "ltr", "@index": "one" }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "p": { "@id": "http://example.com/p" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": { "@value": "v", "@direction": "ltr", "@index": "one" },
    "@context": { "p": { "@id": "http://example.com/p" } }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(an_iri_whose_scheme_names_a_term_that_is_no_prefix_stands) {
  // An IRI is refused where its scheme names a term usable as a prefix, since
  // the result would read as a compact IRI instead. A term that came from an
  // expanded definition is no prefix, so nothing is confused here (JSON-LD
  // 1.1 API Section 6.2.2)
  const auto input = sourcemeta::core::parse_json(R"([
    { "foo:bar": [ { "@value": "v" } ] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "foo": { "@id": "http://example.com/foo" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "foo:bar": "v",
    "@context": { "foo": { "@id": "http://example.com/foo" } }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_context_handed_over_wrapped_in_a_context_entry) {
  // A context may arrive as the document that carries it, in which case the
  // entry inside is what the result is compacted against
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@value": "v" } ] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "@context": { "p": "http://example.com/p" }
  })");

  // The result carries the context that was inside the wrapper rather than
  // the wrapper itself
  const auto expected = sourcemeta::core::parse_json(R"({
    "p": "v",
    "@context": { "p": "http://example.com/p" }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_context_handed_over_as_an_array) {
  // A context may arrive as a list of contexts, which are layered in order
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@value": "v" } ] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"([
    { "q": "http://example.com/q" },
    { "p": "http://example.com/p" }
  ])");

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": "v",
    "@context": [
      { "q": "http://example.com/q" },
      { "p": "http://example.com/p" }
    ]
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_term_that_declares_a_language_takes_it_off_the_value) {
  // Where the term already supplies the language, the value carries none of
  // its own (JSON-LD 1.1 API Section 6.3.2)
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [ { "@value": "v", "@language": "en" } ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "p": { "@id": "http://example.com/p", "@language": "en" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": "v",
    "@context": {
      "p": { "@id": "http://example.com/p", "@language": "en" }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_term_that_declares_a_direction_takes_it_off_the_value) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [ { "@value": "v", "@direction": "ltr" } ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "p": { "@id": "http://example.com/p", "@direction": "ltr" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": "v",
    "@context": {
      "p": { "@id": "http://example.com/p", "@direction": "ltr" }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_context_that_is_null_is_not_carried_into_the_result) {
  // The result carries the context it was compacted against only where that
  // context holds something, so one that names nothing leaves no entry behind
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@value": "v" } ] }
  ])");

  const auto context = sourcemeta::core::parse_json("null");

  const auto expected = sourcemeta::core::parse_json(R"({
    "http://example.com/p": "v"
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(nest_naming_a_retired_term_is_refused) {
  // A nest value that is not the keyword itself has to name a term expanding
  // onto it, and a term that was retired maps to nothing at all
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@value": "v" } ] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "n": null,
    "p": { "@id": "http://example.com/p", "@nest": "n" }
  })");

  try {
    sourcemeta::core::jsonld_compact(input, context);
    FAIL();
  } catch (const sourcemeta::core::JSONLDError &error) {
    EXPECT_STREQ(error.what(), "Invalid @nest value");
  }
}

// A term can both nest its entry and gather its values into a map, and the two
// meet where the map is placed, which the nest name takes part in
// See https://www.w3.org/TR/json-ld11-api/#compaction-algorithm step 12.8.9
TEST(an_index_container_under_a_nested_term) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [ { "@value": "x", "@index": "i" } ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "n": "@nest",
    "p": { "@id": "http://example.com/p", "@container": "@index", "@nest": "n" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "n": { "p": { "i": "x" } },
    "@context": {
      "n": "@nest",
      "p": {
        "@id": "http://example.com/p",
        "@container": "@index",
        "@nest": "n"
      }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

// A named graph keeps its array whatever the caller asked of arrays, as the
// step weighs the graph keyword alongside a set container
// See https://www.w3.org/TR/json-ld11-api/#compaction-algorithm step 12.8.5
TEST(a_named_graph_holding_one_node) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/g",
      "@graph": [ { "@id": "http://example.com/n" } ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({})");

  const auto expected = sourcemeta::core::parse_json(R"({
    "@id": "http://example.com/g",
    "@graph": [ { "@id": "http://example.com/n" } ]
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_list_object_under_a_term_without_a_list_container) {
  // A list object compacts to a bare array only where the term coerces a list,
  // so one under a plain term keeps the list entry (JSON-LD 1.1 API Section
  // 6.1.2)
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [ { "@list": [ { "@value": "x" } ] } ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "p": { "@id": "http://example.com/p" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": { "@list": [ "x" ] },
    "@context": { "p": { "@id": "http://example.com/p" } }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_list_container_over_a_plain_value_under_the_1_0_processing_mode) {
  // The refusal of a list inside a list weighs the value the term carries, and
  // a term coercing a list may still be handed a value that is no list at all
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@value": "x" } ] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "p": { "@id": "http://example.com/p", "@container": "@list" }
  })");

  const auto result{sourcemeta::core::jsonld_compact(
      input, context, "", nullptr, sourcemeta::core::JSONLDVersion::V1_0)};
  // The term is declined because its container does not match the value, so
  // the property keeps the IRI it was expanded to and the list refusal is
  // never weighed against it
  const auto expected = sourcemeta::core::parse_json(R"({
    "http://example.com/p": "x",
    "@context": {
      "p": { "@id": "http://example.com/p", "@container": "@list" }
    }
  })");

  EXPECT_EQ(result, expected);
}

TEST(property_index_keys_by_an_identifier_typed_property) {
  // An index map may key by a property of the item rather than by its index,
  // and the key is taken from that property only where it reads as a string
  // (JSON-LD 1.1 API Section 6.1.2)
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        {
          "@id": "http://example.com/x",
          "http://example.com/label": [ { "@id": "http://example.com/y" } ]
        }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "p": {
      "@id": "http://example.com/p",
      "@container": "@index",
      "@index": "http://example.com/label"
    },
    "label": { "@id": "http://example.com/label", "@type": "@id" }
  })");

  // The label term coerces an identifier, so the node reference compacts to a
  // bare IRI and reads as the key
  const auto expected = sourcemeta::core::parse_json(R"({
    "p": { "http://example.com/y": { "@id": "http://example.com/x" } },
    "@context": {
      "p": {
        "@id": "http://example.com/p",
        "@container": "@index",
        "@index": "http://example.com/label"
      },
      "label": { "@id": "http://example.com/label", "@type": "@id" }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(property_index_keys_under_none_where_the_property_holds_an_object) {
  // Where the property names no string, the item stands under the none label
  // rather than under a key of its own (JSON-LD 1.1 API Section 6.1.2)
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        {
          "@id": "http://example.com/x",
          "http://example.com/label": [ { "@id": "http://example.com/y" } ]
        }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "p": {
      "@id": "http://example.com/p",
      "@container": "@index",
      "@index": "http://example.com/label"
    },
    "label": { "@id": "http://example.com/label" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": {
      "@none": {
        "@id": "http://example.com/x",
        "label": { "@id": "http://example.com/y" }
      }
    },
    "@context": {
      "p": {
        "@id": "http://example.com/p",
        "@container": "@index",
        "@index": "http://example.com/label"
      },
      "label": { "@id": "http://example.com/label" }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_set_container_term_is_declined_for_a_list_object) {
  // Term selection asks for a term whose container suits the value, and a list
  // object asks for a list container, so a term offering a set container is no
  // candidate and the property stands as the IRI it names (Section 4.4.2)
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@list": [ { "@value": "a" } ] } ] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "p": { "@id": "http://example.com/p", "@container": "@set" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "http://example.com/p": { "@list": [ "a" ] },
    "@context": {
      "p": { "@id": "http://example.com/p", "@container": "@set" }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(identifier_map_keys_under_none_where_the_member_coerces_to_a_scalar) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@id": "http://example.com/x" } ] }
  ])");
  const auto context = sourcemeta::core::parse_json(R"({
    "idmap": {
      "@id": "http://example.com/p",
      "@container": "@id",
      "@type": "@id"
    }
  })");
  // The identifier the key is read from is the one the compacted member
  // carries, and a member that coerced to a bare identifier is no map and so
  // carries none, which leaves it under the none label rather than keyed by an
  // identifier it also still holds (Section 6.1.2)
  const auto expected = sourcemeta::core::parse_json(R"({
    "idmap": { "@none": "http://example.com/x" },
    "@context": {
      "idmap": {
        "@id": "http://example.com/p",
        "@container": "@id",
        "@type": "@id"
      }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_bare_graph_object_holding_one_node_collapses) {
  // A graph object carrying no name of its own lets its lone node stand on its
  // own, which is what the official suite requires of it (suite entries
  // #t0090, #t0092 and #t0094)
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        {
          "@graph": [
            {
              "@id": "http://example.com/n",
              "http://example.com/q": [ { "@value": "v" } ]
            }
          ]
        }
      ]
    }
  ])");
  const auto context = sourcemeta::core::parse_json(R"({
    "p": "http://example.com/p",
    "q": "http://example.com/q"
  })");
  const auto expected = sourcemeta::core::parse_json(R"({
    "p": { "@graph": { "@id": "http://example.com/n", "q": "v" } },
    "@context": {
      "p": "http://example.com/p",
      "q": "http://example.com/q"
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_typed_value_matching_the_term_type_drops_its_type) {
  // A term coercing a type carries it, so a value object stating that very
  // type need not state it again (Section 6.1.2)
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "@value": "v", "@type": "http://example.com/T" }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "p": { "@id": "http://example.com/p", "@type": "http://example.com/T" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": "v",
    "@context": {
      "p": { "@id": "http://example.com/p", "@type": "http://example.com/T" }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_typed_value_parting_from_the_term_type_keeps_its_type) {
  // Where the type stated is not the one the term coerces, term selection
  // declines that term, so the property stands as the IRI it names and the
  // value object states its type in full (Section 4.4.2, Section 6.1.2)
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "@value": "v", "@type": "http://example.com/U" }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "p": { "@id": "http://example.com/p", "@type": "http://example.com/T" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "http://example.com/p": {
      "@value": "v",
      "@type": "http://example.com/U"
    },
    "@context": {
      "p": { "@id": "http://example.com/p", "@type": "http://example.com/T" }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_list_of_lists_under_a_plain_term_keeps_its_nesting) {
  // Compacting the members of a list hands an inner list to the same walk
  // under a term that coerces no list, and the inner list keeps its own
  // boundary rather than being unwrapped (Section 6.1.2 step 3.3)
  const auto input = sourcemeta::core::parse_json(
      R"([ { "http://e/p": [ { "@list": [ { "@list": [] } ] } ] } ])");

  const auto context = sourcemeta::core::parse_json(R"({ "p": "http://e/p" })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": { "@list": [ { "@list": [] } ] },
    "@context": { "p": "http://e/p" }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_named_graph_holding_several_nodes_keeps_its_array) {
  // A graph naming itself holds its nodes as an array whatever their number,
  // so one holding several is carried over as it stands
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://e/p": [
        {
          "@id": "http://e/g",
          "@graph": [ { "@id": "http://e/n1" }, { "@id": "http://e/n2" } ]
        }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({ "p": "http://e/p" })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": {
      "@id": "http://e/g",
      "@graph": [ { "@id": "http://e/n1" }, { "@id": "http://e/n2" } ]
    },
    "@context": { "p": "http://e/p" }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_term_named_by_the_iri_it_maps_is_found_whatever_the_value_holds) {
  // A term whose name is the very IRI it maps is settled on without weighing
  // the value, so a container it carries says nothing about the shape in hand
  const auto input = sourcemeta::core::parse_json(
      R"([ { "http://e/p": [ { "@value": "v" } ] } ])");

  const auto context = sourcemeta::core::parse_json(
      R"({ "http://e/p": { "@container": "@graph" } })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "http://e/p": "v",
    "@context": { "http://e/p": { "@container": "@graph" } }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_list_mixing_a_language_tagged_value_with_a_node_reference) {
  // A node reference carries no language of its own, so it parts ways with the
  // language the values agreed on without being a value itself
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://e/p": [
        {
          "@list": [
            { "@value": "x", "@language": "en" },
            { "@id": "http://e/n" }
          ]
        }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(
      R"({ "p": { "@id": "http://e/p", "@container": "@list" } })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": [ { "@value": "x", "@language": "en" }, { "@id": "http://e/n" } ],
    "@context": { "p": { "@id": "http://e/p", "@container": "@list" } }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_compact_iri_candidate_whose_term_gave_up_its_mapping_is_declined) {
  // The name a prefix would build is already a term, and that term maps
  // nothing, so the name is not free to take and the IRI stands (Section 6.2.2)
  const auto input =
      sourcemeta::core::parse_json(R"([ { "@type": [ "http://e/x" ] } ])");

  const auto context =
      sourcemeta::core::parse_json(R"({ "ex": "http://e/", "ex:x": null })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "@type": "http://e/x",
    "@context": { "ex": "http://e/", "ex:x": null }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(of_two_candidates_the_same_length_the_one_sorting_first_wins) {
  // Two prefixes can build names of equal length, and the order the terms are
  // read in is not the order those names sort in, so the comparison settles it
  // (Section 6.2.2)
  const auto input =
      sourcemeta::core::parse_json(R"([ { "@type": [ "http://e/xyz" ] } ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "a": "http://e/",
    "a-": { "@id": "http://e/x", "@prefix": true }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "@type": "a-:yz",
    "@context": {
      "a": "http://e/",
      "a-": { "@id": "http://e/x", "@prefix": true }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(the_shorter_candidate_wins_whatever_order_the_terms_are_read_in) {
  // Two prefixes build names of differing length, and the terms are read in
  // their own order rather than in the order of the names they build, so a
  // longer name met after a shorter one is turned down (Section 6.2.2)
  const auto input =
      sourcemeta::core::parse_json(R"([ { "@type": [ "http://e/xyz" ] } ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "a": { "@id": "http://e/xy", "@prefix": true },
    "b": { "@id": "http://e/", "@prefix": true }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "@type": "a:z",
    "@context": {
      "a": { "@id": "http://e/xy", "@prefix": true },
      "b": { "@id": "http://e/", "@prefix": true }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_set_container_on_a_self_named_term_over_a_list_object) {
  // A term whose name is the very IRI it maps is settled on without weighing
  // the value, so a set container may be in hand for a list object, which
  // keeps its own shape and is held in an array by that container
  const auto input = sourcemeta::core::parse_json(
      R"([ { "http://e/p": [ { "@list": [ { "@value": "a" } ] } ] } ])");

  const auto context = sourcemeta::core::parse_json(
      R"({ "http://e/p": { "@container": "@set" } })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "http://e/p": [ { "@list": [ "a" ] } ],
    "@context": { "http://e/p": { "@container": "@set" } }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(an_index_container_over_a_member_carrying_no_index) {
  // A member carrying no index has none to key by, so it stands under the
  // none label (Section 6.1.2)
  const auto input = sourcemeta::core::parse_json(
      R"([ { "http://e/p": [ { "@id": "http://e/n" } ] } ])");

  const auto context = sourcemeta::core::parse_json(
      R"({ "http://e/p": { "@container": "@index" } })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "http://e/p": { "@none": { "@id": "http://e/n" } },
    "@context": { "http://e/p": { "@container": "@index" } }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_type_container_over_a_member_carrying_no_type) {
  // A member carrying no type has none to key by, so it stands under the none
  // label and compacts as any value would (Section 6.1.2)
  const auto input = sourcemeta::core::parse_json(
      R"([ { "http://e/p": [ { "@value": "a" } ] } ])");

  const auto context = sourcemeta::core::parse_json(
      R"({ "http://e/p": { "@container": "@type" } })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "http://e/p": { "@none": "a" },
    "@context": { "http://e/p": { "@container": "@type" } }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(an_identifier_naming_a_term_that_gave_up_its_mapping) {
  // The name the identifier compacts to is a term that maps nothing, so it
  // offers no vocabulary reading to prefer and the identifier stands as the
  // IRI it names (Section 6.2.2)
  const auto input = sourcemeta::core::parse_json(
      R"([ { "http://e/p": [ { "@id": "http://e/x" } ] } ])");

  const auto context = sourcemeta::core::parse_json(
      R"({ "p": { "@id": "http://e/p", "@type": "@id" }, "http://e/x": null })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": "http://e/x",
    "@context": {
      "p": { "@id": "http://e/p", "@type": "@id" },
      "http://e/x": null
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_relative_identifier_sharing_a_term_name_stays_itself) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@id": "foo" } ] }
  ])");
  const auto context = sourcemeta::core::parse_json(R"({
    "foo": "http://example.com/other",
    "p": { "@id": "http://example.com/p", "@type": "@id" }
  })");
  const auto expected = sourcemeta::core::parse_json(R"({
    "p": "foo",
    "@context": {
      "foo": "http://example.com/other",
      "p": { "@id": "http://example.com/p", "@type": "@id" }
    }
  })");
  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_term_that_gave_up_its_mapping_does_not_vouch_for_an_identifier) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@id": "foo" } ] }
  ])");
  const auto context = sourcemeta::core::parse_json(R"([
    { "foo": "http://example.com/other" },
    { "foo": null, "p": { "@id": "http://example.com/p", "@type": "@id" } }
  ])");
  const auto expected = sourcemeta::core::parse_json(R"({
    "p": "foo",
    "@context": [
      { "foo": "http://example.com/other" },
      { "foo": null, "p": { "@id": "http://example.com/p", "@type": "@id" } }
    ]
  })");
  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_prefix_redefined_by_a_later_context_leaves_its_compact_iris_behind) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://other.example/b": [ { "@value": 1 } ] }
  ])");
  const auto context = sourcemeta::core::parse_json(R"([
    { "a": "http://first.example/", "a:b": "http://first.example/b" },
    { "a": "http://other.example/" }
  ])");
  const auto expected = sourcemeta::core::parse_json(R"({
    "http://other.example/b": 1,
    "@context": [
      { "a": "http://first.example/", "a:b": "http://first.example/b" },
      { "a": "http://other.example/" }
    ]
  })");
  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_set_object_holding_a_list_keeps_the_list_array) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@set": [ { "@list": [ { "@value": 1 } ] } ] } ] }
  ])");
  const auto context = sourcemeta::core::parse_json(R"({
    "p": "http://example.com/p"
  })");
  const auto expected = sourcemeta::core::parse_json(R"({
    "p": { "@set": { "@list": [ 1 ] } },
    "@context": { "p": "http://example.com/p" }
  })");
  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(an_empty_property_joins_the_name_it_shares_through_a_legacy_mapping) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "urn:p": [ { "@value": 1 } ], "urn:q": [] }
  ])");
  const auto context = sourcemeta::core::parse_json(R"({
    "urn:p": "urn:q"
  })");
  const auto expected = sourcemeta::core::parse_json(R"({
    "urn:p": [ 1 ],
    "@context": { "urn:p": "urn:q" }
  })");
  EXPECT_EQ(
      sourcemeta::core::jsonld_compact(input, context, "", nullptr,
                                       sourcemeta::core::JSONLDVersion::V1_0),
      expected);
}

TEST(an_empty_property_lands_in_the_nest_its_term_names) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [] }
  ])");
  const auto context = sourcemeta::core::parse_json(R"({
    "p": { "@id": "http://example.com/p", "@nest": "@nest" }
  })");
  const auto expected = sourcemeta::core::parse_json(R"({
    "@nest": { "p": [] },
    "@context": { "p": { "@id": "http://example.com/p", "@nest": "@nest" } }
  })");
  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_scoped_context_taking_the_identifier_alias_blocks_the_reduction) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/t": [
      { "@type": [ "http://example.com/T" ],
        "urn:q": [ { "@value": 1 } ] }
    ] }
  ])");
  const auto context = sourcemeta::core::parse_json(R"({
    "id": "@id",
    "t": { "@id": "http://example.com/t", "@container": "@type",
           "@context": { "id": "urn:q" } }
  })");
  const auto expected = sourcemeta::core::parse_json(R"({
    "t": { "http://example.com/T": { "id": 1 } },
    "@context": {
      "id": "@id",
      "t": { "@id": "http://example.com/t", "@container": "@type",
             "@context": { "id": "urn:q" } }
    }
  })");
  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(an_empty_property_joins_an_array_already_standing_under_its_name) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "urn:p": [ { "@value": 1 }, { "@value": 2 } ], "urn:q": [] }
  ])");
  const auto context = sourcemeta::core::parse_json(R"({
    "urn:p": "urn:q"
  })");
  const auto expected = sourcemeta::core::parse_json(R"({
    "urn:p": [ 1, 2 ],
    "@context": { "urn:p": "urn:q" }
  })");
  EXPECT_EQ(
      sourcemeta::core::jsonld_compact(input, context, "", nullptr,
                                       sourcemeta::core::JSONLDVersion::V1_0),
      expected);
}

TEST(an_identifier_compacts_through_a_prefix_whose_term_maps_it) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "@id": "http://first.example/b" }
  ])");
  const auto context = sourcemeta::core::parse_json(R"({
    "a": "http://first.example/",
    "a:b": "http://first.example/b"
  })");
  const auto expected = sourcemeta::core::parse_json(R"({
    "@id": "a:b",
    "@context": {
      "a": "http://first.example/",
      "a:b": "http://first.example/b"
    }
  })");
  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(an_identifier_declines_a_prefix_whose_term_maps_elsewhere) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "@id": "http://other.example/b" }
  ])");
  const auto context = sourcemeta::core::parse_json(R"([
    { "a": "http://first.example/", "a:b": "http://first.example/b" },
    { "a": "http://other.example/" }
  ])");
  const auto expected = sourcemeta::core::parse_json(R"({
    "@id": "http://other.example/b",
    "@context": [
      { "a": "http://first.example/", "a:b": "http://first.example/b" },
      { "a": "http://other.example/" }
    ]
  })");
  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

// The vocabulary mapping compacts http://e/@nest to the literal name @nest,
// which lands the value 1 in the slot the nest target needs. jsonld.js hands
// the name to whichever claimant comes last, so the nest arriving second
// replaces the standing value with a fresh map
TEST(a_nest_replaces_a_property_standing_on_the_nest_name) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://e/@nest": [ { "@value": 1 } ],
      "http://e/p": []
    }
  ])");
  const auto context = sourcemeta::core::parse_json(R"({
    "@vocab": "http://e/",
    "p": { "@id": "http://e/p", "@nest": "@nest" }
  })");
  const auto expected = sourcemeta::core::parse_json(R"({
    "@nest": { "p": [] },
    "@context": {
      "@vocab": "http://e/",
      "p": { "@id": "http://e/p", "@nest": "@nest" }
    }
  })");
  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

// With the property IRIs reversed the nest map stands first, and the
// ordinary property compacting onto the nest name joins it in an array, the
// way jsonld.js appends to whatever the slot already holds
TEST(a_property_on_the_nest_name_joins_a_standing_nest_in_an_array) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://e/@a": [],
      "http://e/@nest": [ { "@value": 1 } ]
    }
  ])");
  const auto context = sourcemeta::core::parse_json(R"({
    "@vocab": "http://e/",
    "p": { "@id": "http://e/@a", "@nest": "@nest" }
  })");
  const auto expected = sourcemeta::core::parse_json(R"({
    "@nest": [ { "p": [] }, 1 ],
    "@context": {
      "@vocab": "http://e/",
      "p": { "@id": "http://e/@a", "@nest": "@nest" }
    }
  })");
  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

// A node carrying more than its identifier is no reference, so its
// properties are compacted beside their values, where the language-carrying
// term can be chosen and an IRI spelled like a compact one stays whole
TEST(an_identified_node_compacts_its_properties_with_their_values) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/a",
      "ex:name": [ { "@value": "x", "@language": "en" } ]
    }
  ])");
  const auto context = sourcemeta::core::parse_json(R"([
    { "name": { "@id": "ex:name", "@language": "en" } },
    { "ex": "http://example.org/" }
  ])");
  const auto expected = sourcemeta::core::parse_json(R"({
    "@id": "http://example.com/a",
    "name": "x",
    "@context": [
      { "name": { "@id": "ex:name", "@language": "en" } },
      { "ex": "http://example.org/" }
    ]
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

// A list carrying no index of its own still lands in an index map, under the
// none key, when only an index container term names its property
TEST(an_unindexed_list_lands_in_an_index_map_under_the_none_key) {
  const auto input = sourcemeta::core::parse_json(
      R"([ { "http://e/p": [ { "@list": [ { "@value": 1 } ] } ] } ])");
  const auto context = sourcemeta::core::parse_json(
      R"({ "p": { "@id": "http://e/p", "@container": "@index" } })");
  const auto expected = sourcemeta::core::parse_json(R"({
    "p": { "@none": { "@list": [ 1 ] } },
    "@context": { "p": { "@id": "http://e/p", "@container": "@index" } }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

// The index fallback arrived with 1.1, so the earlier mode withholds it and
// the list stays under its own name
TEST(an_unindexed_list_escapes_the_index_map_in_1_0) {
  const auto input = sourcemeta::core::parse_json(
      R"([ { "http://e/p": [ { "@list": [ { "@value": 1 } ] } ] } ])");
  const auto context = sourcemeta::core::parse_json(
      R"({ "p": { "@id": "http://e/p", "@container": "@index" } })");
  const auto result{sourcemeta::core::jsonld_compact(
      input, context, "", {}, sourcemeta::core::JSONLDVersion::V1_0)};
  const auto expected = sourcemeta::core::parse_json(R"({
    "http://e/p": { "@list": [ 1 ] },
    "@context": { "p": { "@id": "http://e/p", "@container": "@index" } }
  })");

  EXPECT_EQ(result, expected);
}

// A property reaching the nest name while the nest map holds nothing yet is
// the route that stands on a node whose properties are not empty, which the
// fixtures covering the empty case cannot reach
TEST(a_nest_takes_the_nest_name_from_a_standing_value) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://e/@nest": [ { "@value": 1 } ],
      "http://e/p": [ { "@value": 2 } ]
    }
  ])");
  const auto context = sourcemeta::core::parse_json(R"({
    "@vocab": "http://e/",
    "p": { "@id": "http://e/p", "@nest": "@nest" }
  })");
  const auto expected = sourcemeta::core::parse_json(R"({
    "@nest": { "p": 2 },
    "@context": {
      "@vocab": "http://e/",
      "p": { "@id": "http://e/p", "@nest": "@nest" }
    }
  })");
  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(an_indexed_list_inside_a_list_keeps_its_index) {
  // The inner wrapped list is one more list member: its index rides along
  // and its array stays one, as the list keyword is the item active
  // property (JSON-LD 1.1 API Section 6.1.2 step 12.8.4)
  const auto input = sourcemeta::core::parse_json(R"([
    { "urn:p": [ { "@list": [
      { "@list": [ { "@value": "x" } ], "@index": "k" } ] } ] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({ "p": "urn:p" })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": { "@list": [ { "@index": "k", "@list": [ "x" ] } ] },
    "@context": { "p": "urn:p" }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(an_indexed_list_inside_a_list_keeps_its_aliased_index) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "urn:p": [ { "@list": [
      { "@list": [ { "@value": "x" } ], "@index": "k" } ] } ] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "p": "urn:p", "list": "@list", "idx": "@index"
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": { "list": [ { "idx": "k", "list": [ "x" ] } ] },
    "@context": { "p": "urn:p", "list": "@list", "idx": "@index" }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_named_graph_holding_one_node_collapses_and_keeps_its_name) {
  // A graph object proper is consumed by the graph steps whole: its contents
  // compact under the term itself, a lone node standing on its own, and the
  // wrap brings the name back beside the graph ("Set compacted item to a new
  // map containing the key from IRI compacting @graph using the original
  // compacted item as a value. If expanded item contains an @id entry, add an
  // entry in compacted item...", JSON-LD 1.1 API Section 6.1.2)
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        {
          "@id": "http://example.com/g",
          "@graph": [
            {
              "@id": "http://example.com/n",
              "http://example.com/q": [ { "@value": "v" } ]
            }
          ]
        }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "p": "http://example.com/p",
    "q": "http://example.com/q"
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": {
      "@graph": { "@id": "http://example.com/n", "q": "v" },
      "@id": "http://example.com/g"
    },
    "@context": {
      "p": "http://example.com/p",
      "q": "http://example.com/q"
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(an_indexed_graph_object_under_a_plain_term_keeps_its_index) {
  // A graph object proper may carry an index beside its graph, and the wrap
  // brings it back ("If expanded item contains an @index entry, add an entry
  // in compacted item using the key from IRI compacting @index and the value
  // of @index in expanded item", JSON-LD 1.1 API Section 6.1.2)
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://e/p": [
      { "@graph": [ { "@id": "http://e/n" } ], "@index": "k" }
    ] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({ "p": "http://e/p" })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": { "@graph": { "@id": "http://e/n" }, "@index": "k" },
    "@context": { "p": "http://e/p" }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_graph_container_over_a_graph_that_holds_no_node) {
  // The @included wrapping step asks for an "array containing more than one
  // value", which a graph holding no node never is, so each of no members
  // is added and the name stays out (JSON-LD 1.1 API Section 6.1.2 step
  // 12.8.9.4)
  const auto input = sourcemeta::core::parse_json(R"([
    { "urn:p": [ { "@graph": [] } ] }
  ])");

  const auto context = sourcemeta::core::parse_json(
      R"({ "p": { "@id": "urn:p", "@container": "@graph" } })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "@context": { "p": { "@id": "urn:p", "@container": "@graph" } }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_graph_set_container_over_a_graph_that_holds_no_node) {
  // As above, except that a term asking for an array leaves an empty one
  // where nothing else claimed the name
  const auto input = sourcemeta::core::parse_json(R"([
    { "urn:p": [ { "@graph": [] } ] }
  ])");

  const auto context = sourcemeta::core::parse_json(
      R"({ "p": { "@id": "urn:p", "@container": [ "@graph", "@set" ] } })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": [],
    "@context": { "p": { "@id": "urn:p", "@container": [ "@graph", "@set" ] } }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_graph_that_holds_no_node_leaves_an_earlier_member_standing) {
  // As above, with the empty graph arriving after a member that stands: each
  // of no members joins what is already there and the entry is unchanged
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "urn:p": [
        {
          "@graph": [
            { "@id": "urn:a", "urn:q": [ { "@value": 1 } ] }
          ]
        },
        { "@graph": [] }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(
      R"({ "p": { "@id": "urn:p", "@container": [ "@graph", "@set" ] } })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": [ { "@id": "urn:a", "urn:q": 1 } ],
    "@context": { "p": { "@id": "urn:p", "@container": [ "@graph", "@set" ] } }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

// As above, through the node object route: the graph entry of a named node
// compacts to an array of compacted node objects, and one already holding
// several nodes is carried over as the array it is
TEST(a_top_level_named_graph_holding_several_nodes_keeps_its_array) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://e/g",
      "@graph": [ { "@id": "http://e/n1" }, { "@id": "http://e/n2" } ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json("{}");

  const auto expected = sourcemeta::core::parse_json(R"({
    "@id": "http://e/g",
    "@graph": [ { "@id": "http://e/n1" }, { "@id": "http://e/n2" } ]
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_list_container_over_something_that_is_no_list_object_in_1_0) {
  // A list container gathers whatever stands under it, and what it gathers
  // here is no list object, so it compacts like any other value, a scalar
  // with nothing asking for an array, and the refusal JSON-LD 1.0 makes of a
  // list among list items has nothing to weigh (JSON-LD 1.1 API Section
  // 6.1.2, the list steps gate on the item being a list object)
  const auto input = sourcemeta::core::parse_json(
      R"([ { "http://e/p": [ { "@value": "a" } ] } ])");

  const auto context = sourcemeta::core::parse_json(
      R"({ "http://e/p": { "@container": "@list" } })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "http://e/p": "a",
    "@context": { "http://e/p": { "@container": "@list" } }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(
                input, context, "", {}, sourcemeta::core::JSONLDVersion::V1_0),
            expected);
}

// "Otherwise, set the value of the item active property entry in nest result
// to compacted item" (JSON-LD 1.1 API Section 6.1.2 step 12.8.7.3): an
// assignment, so of several lists arriving under one list container the last
// one stands alone
TEST(later_list_replaces_an_earlier_one_under_a_term_that_holds_lists) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "@list": [ { "@value": "a" } ] },
        { "@list": [ { "@value": "b" } ] }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "p": { "@id": "http://example.com/p", "@container": "@list" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": [ "b" ],
    "@context": {
      "p": { "@id": "http://example.com/p", "@container": "@list" }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

// As above, the assignment holds for an empty list as well, clearing what the
// earlier one left
TEST(an_empty_later_list_clears_what_an_earlier_one_left) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "@list": [ { "@value": "a" } ] },
        { "@list": [] }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "p": { "@id": "http://example.com/p", "@container": "@list" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": [],
    "@context": {
      "p": { "@id": "http://example.com/p", "@container": "@list" }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_single_list_fills_its_container_under_the_1_0_processing_mode) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "urn:p": [ { "@list": [ { "@value": "a" } ] } ] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "p": { "@id": "urn:p", "@container": "@list" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "p": [ "a" ],
    "@context": { "p": { "@id": "urn:p", "@container": "@list" } }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(
                input, context, "", {}, sourcemeta::core::JSONLDVersion::V1_0),
            expected);
}

TEST(a_language_container_on_a_self_named_term_over_a_node_reference) {
  // As above, so a language container may be in hand for something that
  // carries no value and therefore no language to key by, which stands in
  // the map under the none label (JSON-LD 1.1 API Section 6.1.2)
  const auto input = sourcemeta::core::parse_json(
      R"([ { "http://e/p": [ { "@id": "http://e/n" } ] } ])");

  const auto context = sourcemeta::core::parse_json(
      R"({ "http://e/p": { "@container": "@language" } })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "http://e/p": { "@none": { "@id": "http://e/n" } },
    "@context": { "http://e/p": { "@container": "@language" } }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_language_map_term_holding_a_graph_object_keeps_the_graph_shape) {
  // The graph steps come before the map container ones and consume a graph
  // object whole, so a language container in hand wraps nothing around it
  // (JSON-LD 1.1 API Section 6.1.2)
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://e/p": [ { "@graph": [ { "@id": "http://e/n" } ] } ] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "http://e/p": { "@container": "@language" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "http://e/p": { "@graph": { "@id": "http://e/n" } },
    "@context": { "http://e/p": { "@container": "@language" } }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_language_map_keys_a_node_beside_its_graph_under_none) {
  // A node stating more than its graph is no graph object, so the map
  // container takes it: it carries no value entry, so no language keys it
  // and it stands under the none label whole, its graph keeping its array
  // the way the graph keyword asks for one as the item active property
  // (JSON-LD 1.1 API Section 6.1.2 step 12.8.4)
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://e/p": [
      { "@graph": [ { "@id": "http://e/n" } ],
        "http://e/q": [ { "@value": 1 } ] }
    ] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "http://e/p": { "@container": "@language" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "http://e/p": {
      "@none": { "@graph": [ { "@id": "http://e/n" } ], "http://e/q": 1 }
    },
    "@context": { "http://e/p": { "@container": "@language" } }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_property_scoped_remote_context_resolves_beside_its_document) {
  // A relative reference inside a scoped context resolves against the base
  // of the document that defined the scoped context, not against the base of
  // the document being compacted (JSON-LD 1.1 API Section 4.1.2 step 5.2), as
  // jsonld.js resolves it, so the nested context loads even with no caller
  // base at all

  const auto input = sourcemeta::core::parse_json(R"([
    { "http://e/p": [ { "http://e/q": [ { "@value": "v" } ] } ] }
  ])");

  const sourcemeta::core::JSON context{"http://example.com/ctx/outer.jsonld"};
  const auto expected = sourcemeta::core::parse_json(R"({
    "p": { "q": "v" },
    "@context": "http://example.com/ctx/outer.jsonld"
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(
                input, context, "",
                [](const sourcemeta::core::JSON::StringView identifier)
                    -> std::optional<sourcemeta::core::JSON> {
                  if (identifier == "http://example.com/ctx/outer.jsonld") {
                    return sourcemeta::core::parse_json(R"({
                      "@context": {
                        "p": {
                          "@id": "http://e/p", "@context": "nested.jsonld"
                        }
                      }
                    })");
                  }
                  if (identifier == "http://example.com/ctx/nested.jsonld") {
                    return sourcemeta::core::parse_json(
                        R"({ "@context": { "q": "http://e/q" } })");
                  }
                  return std::nullopt;
                }),
            expected);
}

TEST(a_property_scoped_remote_context_ignores_the_caller_base) {
  // As above, with the compaction invoked under an unrelated document base:
  // the nested reference still resolves beside the context that defined it
  // rather than against that base, as jsonld.js resolves it

  const auto input = sourcemeta::core::parse_json(R"([
    { "http://e/p": [ { "http://e/q": [ { "@value": "v" } ] } ] }
  ])");

  const sourcemeta::core::JSON context{"http://example.com/ctx/outer.jsonld"};
  const auto expected = sourcemeta::core::parse_json(R"({
    "p": { "q": "v" },
    "@context": "http://example.com/ctx/outer.jsonld"
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(
                input, context, "http://other.example/dir/doc.jsonld",
                [](const sourcemeta::core::JSON::StringView identifier)
                    -> std::optional<sourcemeta::core::JSON> {
                  if (identifier == "http://example.com/ctx/outer.jsonld") {
                    return sourcemeta::core::parse_json(R"({
                      "@context": {
                        "p": {
                          "@id": "http://e/p",
                          "@context": "nested.jsonld"
                        }
                      }
                    })");
                  }
                  if (identifier == "http://example.com/ctx/nested.jsonld") {
                    return sourcemeta::core::parse_json(
                        R"({ "@context": { "q": "http://e/q" } })");
                  }
                  return std::nullopt;
                }),
            expected);
}

TEST(a_type_scoped_remote_context_resolves_beside_its_document) {
  // A type-scoped context takes the same treatment as a property-scoped one:
  // its relative reference resolves against the base of the document that
  // defined it (JSON-LD 1.1 API Section 4.1.2 step 5.2), as jsonld.js
  // resolves it

  const auto input = sourcemeta::core::parse_json(R"([
    { "@type": [ "http://e/T" ], "http://e/q": [ { "@value": "v" } ] }
  ])");

  const sourcemeta::core::JSON context{"http://example.com/ctx/typed.jsonld"};
  const auto expected = sourcemeta::core::parse_json(R"({
    "@type": "T",
    "q": "v",
    "@context": "http://example.com/ctx/typed.jsonld"
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(
                input, context, "",
                [](const sourcemeta::core::JSON::StringView identifier)
                    -> std::optional<sourcemeta::core::JSON> {
                  if (identifier == "http://example.com/ctx/typed.jsonld") {
                    return sourcemeta::core::parse_json(R"({
                      "@context": {
                        "T": {
                          "@id": "http://e/T",
                          "@context": "nested.jsonld"
                        }
                      }
                    })");
                  }
                  if (identifier == "http://example.com/ctx/nested.jsonld") {
                    return sourcemeta::core::parse_json(
                        R"({ "@context": { "q": "http://e/q" } })");
                  }
                  return std::nullopt;
                }),
            expected);
}

TEST(an_id_map_member_whose_scope_hands_the_alias_a_string_key) {
  // As above with a string under the reassigned alias spelling: the entry
  // holds a string, so the id map consumes it as the member's key while the
  // member keeps its true identifier (JSON-LD 1.1 API Section 6.1.2), the
  // outcome jsonld.js produces byte for byte
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/m": [
      { "@id": "http://example.com/n",
        "http://example.com/q": [ { "@value": "x" } ] }
    ] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "id": "@id",
    "m": { "@id": "http://example.com/m", "@container": "@id",
           "@context": { "id": "http://example.com/q" } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "m": { "x": { "@id": "http://example.com/n" } },
    "@context": {
      "id": "@id",
      "m": { "@id": "http://example.com/m", "@container": "@id",
             "@context": { "id": "http://example.com/q" } }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(an_id_map_member_whose_scope_retires_the_identifier_alias) {
  // The map key is read from the entry the alias in force here names, while
  // the member compacted under the scoped context its term carries, which
  // retired that alias: the identifier stays under its keyword, the named
  // entry is absent, and the member lands under the none label ("If map key
  // is null, set it to the result of IRI compacting @none", JSON-LD 1.1 API
  // Section 6.1.2)
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/m": [
      { "@id": "http://example.com/n",
        "http://example.com/q": [ { "@value": 42 } ] }
    ] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "id": "@id",
    "q": "http://example.com/q",
    "m": { "@id": "http://example.com/m", "@container": "@id",
           "@context": { "id": null } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "m": { "@none": { "@id": "http://example.com/n", "q": 42 } },
    "@context": {
      "id": "@id",
      "q": "http://example.com/q",
      "m": { "@id": "http://example.com/m", "@container": "@id",
             "@context": { "id": null } }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(an_id_map_member_whose_scope_hands_the_alias_to_a_property) {
  // The scoped context gives the alias spelling to an ordinary property, so
  // the entry that spelling names holds a number and names no identifier:
  // the member keeps every entry and lands under the none label (JSON-LD 1.1
  // API Section 6.1.2)
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/m": [
      { "@id": "http://example.com/n",
        "http://example.com/q": [ { "@value": 42 } ] }
    ] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "id": "@id",
    "m": { "@id": "http://example.com/m", "@container": "@id",
           "@context": { "id": "http://example.com/q" } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "m": { "@none": { "@id": "http://example.com/n", "id": 42 } },
    "@context": {
      "id": "@id",
      "m": { "@id": "http://example.com/m", "@container": "@id",
             "@context": { "id": "http://example.com/q" } }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(an_id_map_member_whose_scope_names_its_own_identifier_alias) {
  // With no alias in force here the identifier keyword itself is looked up,
  // while the member compacted its identifier under the alias its scoped
  // context introduced: the lookup misses and the member lands under the
  // none label with that alias intact (JSON-LD 1.1 API Section 6.1.2)
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/m": [
      { "@id": "http://example.com/n",
        "http://example.com/q": [ { "@value": "v" } ] }
    ] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "m": { "@id": "http://example.com/m", "@container": "@id",
           "@context": { "i": "@id" } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "m": { "@none": { "i": "http://example.com/n",
                      "http://example.com/q": "v" } },
    "@context": {
      "m": { "@id": "http://example.com/m", "@container": "@id",
             "@context": { "i": "@id" } }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_scoped_prefix_spells_the_key_and_identifier_of_a_type_map) {
  // The key of a type map is the first type the member carries once
  // compacted, and a lone identifier reduces by compacting a bare reference
  // under the member's own property, so a prefix the property's scoped
  // context declares reaches both
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "urn:p": [
        { "@id": "http://example.org/n", "@type": [ "http://example.org/x" ] }
      ]
    }
  ])");
  const auto context = sourcemeta::core::parse_json(R"({
    "p": { "@id": "urn:p", "@container": "@type",
           "@context": { "ex": "http://example.org/" } }
  })");
  const auto expected = sourcemeta::core::parse_json(R"({
    "p": { "ex:x": "ex:n" },
    "@context": {
      "p": { "@id": "urn:p", "@container": "@type",
             "@context": { "ex": "http://example.org/" } }
    }
  })");
  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_type_container_term_named_by_its_iri_holding_a_typed_value) {
  // A typed value carries its datatype as a lone string, which becomes the
  // key of the type map its term gathers, leaving the value on its own
  const auto input = sourcemeta::core::parse_json(R"([
    { "urn:p": [ { "@value": "v", "@type": "urn:dt" } ] }
  ])");
  const auto context = sourcemeta::core::parse_json(R"({
    "urn:p": { "@container": "@type" }
  })");
  const auto expected = sourcemeta::core::parse_json(R"({
    "urn:p": { "urn:dt": { "@value": "v" } },
    "@context": { "urn:p": { "@container": "@type" } }
  })");
  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(an_ordinary_property_compacting_onto_the_type_alias) {
  // The map key is read from the types the member carries once compacted,
  // and this member carries none: its one property compacts through the
  // vocabulary onto the type alias spelling, looks nothing like types, and
  // survives under the none label (JSON-LD 1.1 API Section 6.1.2)
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/m": [
      { "http://example.com/@type": [ { "@value": 42 } ] }
    ] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "m": { "@id": "http://example.com/m", "@container": "@type" },
    "@vocab": "http://example.com/"
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "m": { "@none": { "@type": 42 } },
    "@context": {
      "m": { "@id": "http://example.com/m", "@container": "@type" },
      "@vocab": "http://example.com/"
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(an_ordinary_array_property_compacting_onto_the_type_alias) {
  // As above, with several values: the entry under the type alias spelling
  // is an array holding no strings, so it is no types to key by and stays
  // whole under the none label (JSON-LD 1.1 API Section 6.1.2)
  const auto input = sourcemeta::core::parse_json(R"([
    { "http://example.com/m": [
      { "http://example.com/@type": [ { "@value": 1 }, { "@value": 2 } ] }
    ] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "m": { "@id": "http://example.com/m", "@container": "@type" },
    "@vocab": "http://example.com/"
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "m": { "@none": { "@type": [ 1, 2 ] } },
    "@context": {
      "m": { "@id": "http://example.com/m", "@container": "@type" },
      "@vocab": "http://example.com/"
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(property_index_over_an_empty_array_keys_under_none) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "@id": "http://example.com/x", "http://example.com/label": [] }
      ]
    }
  ])");
  const auto context = sourcemeta::core::parse_json(R"({
    "p": {
      "@id": "http://example.com/p",
      "@container": "@index",
      "@index": "http://example.com/label"
    },
    "label": { "@id": "http://example.com/label" }
  })");
  // The key comes from the first value the indexing property holds, and an
  // empty array holds none, so the member stands under the none label and
  // the exhausted property goes, the way the step removes the entry when no
  // values remain (JSON-LD 1.1 API Section 6.1.2)
  const auto expected = sourcemeta::core::parse_json(R"({
    "p": { "@none": { "@id": "http://example.com/x" } },
    "@context": {
      "p": {
        "@id": "http://example.com/p",
        "@container": "@index",
        "@index": "http://example.com/label"
      },
      "label": { "@id": "http://example.com/label" }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_multivalued_reverse_property_joins_its_empty_namesake_one_by_one) {
  // A reverse term spelled as the very IRI of another property makes both
  // compact onto one name, and the members of the promoted reverse array join
  // what already stands there one by one rather than nesting ("use add value
  // to add value to the property entry in result using true for as array",
  // JSON-LD 1.1 API Section 6.1.2)
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/a",
      "http://example.com/p": [],
      "@reverse": {
        "http://example.com/q": [
          { "@id": "http://example.com/b" },
          { "@id": "http://example.com/c" }
        ]
      }
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "http://example.com/p": { "@reverse": "http://example.com/q" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "@id": "http://example.com/a",
    "http://example.com/p": [
      { "@id": "http://example.com/b" },
      { "@id": "http://example.com/c" }
    ],
    "@context": {
      "http://example.com/p": { "@reverse": "http://example.com/q" }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(a_multivalued_reverse_property_stands_whole_on_a_free_name) {
  // A promoted reverse array whose term collides with nothing lands under its
  // name as the array it already is (JSON-LD 1.1 API Section 6.1.2)
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/a",
      "@reverse": {
        "http://example.com/q": [
          { "@id": "http://example.com/b" },
          { "@id": "http://example.com/c" }
        ]
      }
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "child": { "@reverse": "http://example.com/q" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "@id": "http://example.com/a",
    "child": [
      { "@id": "http://example.com/b" },
      { "@id": "http://example.com/c" }
    ],
    "@context": {
      "child": { "@reverse": "http://example.com/q" }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(an_empty_property_joins_its_promoted_reverse_namesake_without_nesting) {
  // The same name collision with the entries the other way around: the
  // reverse array lands first and the empty property joins it, leaving one
  // flat array either way (JSON-LD 1.1 API Section 6.1.2)
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/a",
      "@reverse": {
        "http://example.com/q": [
          { "@id": "http://example.com/b" },
          { "@id": "http://example.com/c" }
        ]
      },
      "http://example.com/p": []
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "http://example.com/p": { "@reverse": "http://example.com/q" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "@id": "http://example.com/a",
    "http://example.com/p": [
      { "@id": "http://example.com/b" },
      { "@id": "http://example.com/c" }
    ],
    "@context": {
      "http://example.com/p": { "@reverse": "http://example.com/q" }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

TEST(an_aliased_graph_entry_keeps_its_singleton_member_array) {
  // A top-level @graph entry always compacts to an array of its members, and
  // spelling the keyword through an alias changes the key alone, not the
  // array shape of a lone member ("If the term definition for item active
  // property does not include @container: @set... add compacted item to...
  // as an array", JSON-LD 1.1 API Section 6.1.2)
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/g",
      "@graph": [
        {
          "@id": "http://example.com/n",
          "http://example.com/q": [ { "@value": "v" } ]
        }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "g": "@graph"
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "@id": "http://example.com/g",
    "g": [ { "@id": "http://example.com/n", "http://example.com/q": "v" } ],
    "@context": { "g": "@graph" }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

// An empty array is the JSON literal itself, not an absence of values, so
// the property keeps it whole instead of vanishing
TEST(an_empty_json_literal_array_keeps_its_shape) {
  const auto input = sourcemeta::core::parse_json(
      R"([ { "urn:p": [ { "@value": [], "@type": "@json" } ] } ])");
  const auto context = sourcemeta::core::parse_json(
      R"({ "p": { "@id": "urn:p", "@type": "@json" } })");
  const auto expected = sourcemeta::core::parse_json(R"({
    "p": [],
    "@context": { "p": { "@id": "urn:p", "@type": "@json" } }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

// The members of a compacted JSON literal array are added one by one, so a
// lone member stands alone under the property
TEST(a_singleton_json_literal_array_stands_alone) {
  const auto input = sourcemeta::core::parse_json(
      R"([ { "urn:p": [ { "@value": [ 1 ], "@type": "@json" } ] } ])");
  const auto context = sourcemeta::core::parse_json(
      R"({ "p": { "@id": "urn:p", "@type": "@json" } })");
  const auto expected = sourcemeta::core::parse_json(R"({
    "p": 1,
    "@context": { "p": { "@id": "urn:p", "@type": "@json" } }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

// An empty literal stands as the property only when nothing claimed the name
// before it, so one arriving after another value adds nothing
TEST(an_empty_json_literal_array_after_another_value_adds_nothing) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "urn:p": [
        { "@value": [ 1 ], "@type": "@json" },
        { "@value": [], "@type": "@json" }
      ]
    }
  ])");
  const auto context = sourcemeta::core::parse_json(
      R"({ "p": { "@id": "urn:p", "@type": "@json" } })");
  const auto expected = sourcemeta::core::parse_json(R"({
    "p": 1,
    "@context": { "p": { "@id": "urn:p", "@type": "@json" } }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

// A named graph matches no case of an index map, so it lands beside the map
// as a wrapped value, and the map keeps collecting the keyed graphs that
// follow it
TEST(a_graph_index_map_survives_a_named_graph_between_keyed_entries) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "urn:g": [
        { "@graph": [ { "urn:a": [ { "@value": 1 } ] } ] },
        { "@id": "urn:named", "@graph": [ { "urn:b": [ { "@value": 2 } ] } ] },
        { "@index": "k", "@graph": [ { "urn:c": [ { "@value": 3 } ] } ] }
      ]
    }
  ])");
  const auto context = sourcemeta::core::parse_json(
      R"({ "g": { "@id": "urn:g", "@container": [ "@graph", "@index" ] } })");
  const auto expected = sourcemeta::core::parse_json(R"({
    "g": [
      { "@none": { "urn:a": 1 }, "k": { "urn:c": 3 } },
      { "@id": "urn:named", "@graph": { "urn:b": 2 } }
    ],
    "@context": { "g": { "@id": "urn:g", "@container": [ "@graph", "@index" ] } }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

// Wrapped graphs standing first share an array, and the map joins them at
// its back, collecting every keyed graph that follows
TEST(a_graph_map_joins_wrapped_graphs_at_the_back_of_their_array) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "urn:g": [
        { "@id": "urn:one", "@graph": [ { "urn:a": [ { "@value": 1 } ] } ] },
        { "@id": "urn:two", "@graph": [ { "urn:b": [ { "@value": 2 } ] } ] },
        { "@index": "k", "@graph": [ { "urn:c": [ { "@value": 3 } ] } ] },
        { "@graph": [ { "urn:d": [ { "@value": 4 } ] } ] }
      ]
    }
  ])");
  const auto context = sourcemeta::core::parse_json(
      R"({ "g": { "@id": "urn:g", "@container": [ "@graph", "@index" ] } })");
  const auto expected = sourcemeta::core::parse_json(R"({
    "g": [
      { "@id": "urn:one", "@graph": { "urn:a": 1 } },
      { "@id": "urn:two", "@graph": { "urn:b": 2 } },
      { "k": { "urn:c": 3 }, "@none": { "urn:d": 4 } }
    ],
    "@context": { "g": { "@id": "urn:g", "@container": [ "@graph", "@index" ] } }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

// The map a keyed graph lands in is the one the step initializes, not
// whatever stands under the name, so a named graph standing first keeps its
// own wrapper to itself
TEST(a_keyed_graph_does_not_merge_into_a_named_graph_standing_first) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "urn:g": [
        { "@id": "urn:named", "@graph": [ { "urn:b": [ { "@value": 2 } ] } ] },
        { "@index": "k", "@graph": [ { "urn:c": [ { "@value": 3 } ] } ] }
      ]
    }
  ])");
  const auto context = sourcemeta::core::parse_json(
      R"({ "g": { "@id": "urn:g", "@container": [ "@graph", "@index" ] } })");
  const auto expected = sourcemeta::core::parse_json(R"({
    "g": [
      { "@id": "urn:named", "@graph": { "urn:b": 2 } },
      { "k": { "urn:c": 3 } }
    ],
    "@context": { "g": { "@id": "urn:g", "@container": [ "@graph", "@index" ] } }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

// Keyed graphs collect in one map ("initializing it to a new empty map, if
// necessary", JSON-LD 1.1 API Section 6.1.2 step 12.7)
TEST(two_keyed_graphs_share_one_index_map) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "urn:g": [
        { "@index": "k", "@graph": [ { "urn:c": [ { "@value": 3 } ] } ] },
        { "@graph": [ { "urn:a": [ { "@value": 1 } ] } ] }
      ]
    }
  ])");
  const auto context = sourcemeta::core::parse_json(
      R"({ "g": { "@id": "urn:g", "@container": [ "@graph", "@index" ] } })");
  const auto expected = sourcemeta::core::parse_json(R"({
    "g": { "k": { "urn:c": 3 }, "@none": { "urn:a": 1 } },
    "@context": { "g": { "@id": "urn:g", "@container": [ "@graph", "@index" ] } }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

// A nest mapping moves the whole map into the nest object, where the keyed
// graphs still find it
TEST(a_graph_index_map_stands_inside_the_nest_its_term_names) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "urn:g": [
        { "@index": "k", "@graph": [ { "urn:c": [ { "@value": 3 } ] } ] }
      ]
    }
  ])");
  const auto context = sourcemeta::core::parse_json(R"({
    "g": {
      "@id": "urn:g",
      "@container": [ "@graph", "@index" ],
      "@nest": "@nest"
    }
  })");
  const auto expected = sourcemeta::core::parse_json(R"({
    "@nest": { "g": { "k": { "urn:c": 3 } } },
    "@context": {
      "g": {
        "@id": "urn:g",
        "@container": [ "@graph", "@index" ],
        "@nest": "@nest"
      }
    }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(input, context), expected);
}

// JSON-LD 1.0 knew no step holding a term of IRI form to its own expansion,
// so such a term may stand for a keyword, and a property can then land on
// the same compacted name as the keyword's alias. jsonld.js refuses such a
// context in any mode, so the entries join through "add value" instead of
// duplicating the key (JSON-LD 1.1 API Section 6.1.2)
TEST(a_legacy_identifier_alias_collision_joins_an_empty_property) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "urn:p": [], "@id": "urn:s" }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "urn:p": "@id"
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "urn:p": [ "urn:s" ],
    "@context": { "urn:p": "@id" }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(
                input, context, "", {}, sourcemeta::core::JSONLDVersion::V1_0),
            expected);
}

TEST(a_legacy_identifier_alias_collision_joins_whichever_entry_came_first) {
  // As above, with the identifier arriving before the colliding property,
  // settling on the same output either way
  const auto input = sourcemeta::core::parse_json(R"([
    { "@id": "urn:s", "urn:p": [] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "urn:p": "@id"
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "urn:p": [ "urn:s" ],
    "@context": { "urn:p": "@id" }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(
                input, context, "", {}, sourcemeta::core::JSONLDVersion::V1_0),
            expected);
}

TEST(a_legacy_identifier_alias_collision_joins_a_standing_value) {
  // As above, with the colliding property carrying a value of its own,
  // which stays ahead of the identifier under the shared name
  const auto input = sourcemeta::core::parse_json(R"([
    { "urn:p": [ { "@value": "v" } ], "@id": "urn:s" }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "urn:p": "@id"
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "urn:p": [ "v", "urn:s" ],
    "@context": { "urn:p": "@id" }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(
                input, context, "", {}, sourcemeta::core::JSONLDVersion::V1_0),
            expected);
}

TEST(a_legacy_type_alias_collision_joins_a_single_type) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "urn:t": [], "@type": [ "urn:x" ] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "urn:t": "@type"
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "urn:t": [ "urn:x" ],
    "@context": { "urn:t": "@type" }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(
                input, context, "", {}, sourcemeta::core::JSONLDVersion::V1_0),
            expected);
}

TEST(a_legacy_type_alias_collision_joins_every_type) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "urn:t": [], "@type": [ "urn:x", "urn:y" ] }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "urn:t": "@type"
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "urn:t": [ "urn:x", "urn:y" ],
    "@context": { "urn:t": "@type" }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(
                input, context, "", {}, sourcemeta::core::JSONLDVersion::V1_0),
            expected);
}

TEST(a_legacy_index_alias_collision_joins_the_index) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "urn:i": [], "@index": "x", "@id": "urn:s" }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "urn:i": "@index"
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "urn:i": [ "x" ],
    "@id": "urn:s",
    "@context": { "urn:i": "@index" }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(
                input, context, "", {}, sourcemeta::core::JSONLDVersion::V1_0),
            expected);
}

TEST(a_legacy_graph_alias_collision_joins_the_graph_nodes) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "urn:g": [], "@graph": [ { "@id": "urn:n" } ], "@id": "urn:s" }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "urn:g": "@graph"
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "urn:g": [ { "@id": "urn:n" } ],
    "@id": "urn:s",
    "@context": { "urn:g": "@graph" }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(
                input, context, "", {}, sourcemeta::core::JSONLDVersion::V1_0),
            expected);
}

TEST(a_legacy_reverse_alias_collision_joins_the_map) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "urn:r": [], "@reverse": { "urn:q": [ { "@id": "urn:n" } ] } }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "urn:r": "@reverse"
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "urn:r": [ { "urn:q": { "@id": "urn:n" } } ],
    "@context": { "urn:r": "@reverse" }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_compact(
                input, context, "", {}, sourcemeta::core::JSONLDVersion::V1_0),
            expected);
}

TEST(two_sibling_lists_are_rejected_under_the_1_0_processing_mode) {
  // A second list landing on the same compacted name is refused by the
  // earlier mode: "if processing mode is json-ld-1.0 and item active
  // property is a key in nest result, a compaction to list of lists error
  // has been detected" (JSON-LD 1.1 API Section 6.1.2 step 12.8.7.2).
  // jsonld.js no longer carries the earlier mode, so the refusal rests on
  // the step itself
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "urn:p": [
        { "@list": [ { "@value": "a" } ] },
        { "@list": [ { "@value": "b" } ] }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "p": { "@id": "urn:p", "@container": "@list" }
  })");

  try {
    sourcemeta::core::jsonld_compact(input, context, "", nullptr,
                                     sourcemeta::core::JSONLDVersion::V1_0);
    FAIL();
  } catch (const sourcemeta::core::JSONLDError &error) {
    EXPECT_EQ(std::string{error.what()}, "Compaction to list of lists");
  }
}
