#include <sourcemeta/core/json.h>
#include <sourcemeta/core/jsonld.h>
#include <sourcemeta/core/test.h>

TEST(nested_anonymous_node_gets_blank_node_identifier) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/a",
      "http://example.com/p": [
        { "http://example.com/q": [ { "@value": "x" } ] }
      ]
    }
  ])");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "_:b0",
      "http://example.com/q": [ { "@value": "x" } ]
    },
    {
      "@id": "http://example.com/a",
      "http://example.com/p": [ { "@id": "_:b0" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_flatten(input), expected);
}

TEST(named_graph_is_folded_into_graph_entry) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/g",
      "@graph": [
        {
          "@id": "http://example.com/a",
          "http://example.com/p": [ { "@value": "x" } ]
        }
      ]
    }
  ])");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/g",
      "@graph": [
        {
          "@id": "http://example.com/a",
          "http://example.com/p": [ { "@value": "x" } ]
        }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_flatten(input), expected);
}

TEST(reverse_property_becomes_forward_edge) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/a",
      "@reverse": {
        "http://example.com/p": [ { "@id": "http://example.com/b" } ]
      }
    }
  ])");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/b",
      "http://example.com/p": [ { "@id": "http://example.com/a" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_flatten(input), expected);
}

TEST(list_value_is_preserved) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/a",
      "http://example.com/p": [
        { "@list": [ { "@value": "x" }, { "@value": "y" } ] }
      ]
    }
  ])");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/a",
      "http://example.com/p": [
        { "@list": [ { "@value": "x" }, { "@value": "y" } ] }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_flatten(input), expected);
}

TEST(set_object_items_are_unwrapped) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/a",
      "http://example.com/p": [
        { "@set": [ { "@value": "x" }, { "@value": "y" } ] }
      ]
    }
  ])");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/a",
      "http://example.com/p": [ { "@value": "x" }, { "@value": "y" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_flatten(input), expected);
}

TEST(set_object_wrapping_anonymous_node) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/a",
      "http://example.com/p": [
        { "@set": [ { "http://example.com/q": [ { "@value": "z" } ] } ] }
      ]
    }
  ])");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "_:b0",
      "http://example.com/q": [ { "@value": "z" } ]
    },
    {
      "@id": "http://example.com/a",
      "http://example.com/p": [ { "@id": "_:b0" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_flatten(input), expected);
}

TEST(conflicting_indexes_are_rejected) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "@id": "http://example.com/a", "@index": "1" },
    { "@id": "http://example.com/a", "@index": "2" }
  ])");

  try {
    sourcemeta::core::jsonld_flatten(input);
    FAIL();
  } catch (const sourcemeta::core::JSONLDError &error) {
    EXPECT_EQ(sourcemeta::core::to_string(error.pointer()), "");
  }
}

TEST(flatten_and_compact_against_context) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/a",
      "http://example.com/p": [
        { "http://example.com/q": [ { "@value": "x" } ] }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json(R"({
    "@vocab": "http://example.com/"
  })");

  const auto expected = sourcemeta::core::parse_json(R"({
    "@graph": [
      { "@id": "_:b0", "q": "x" },
      { "@id": "http://example.com/a", "p": { "@id": "_:b0" } }
    ],
    "@context": { "@vocab": "http://example.com/" }
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_flatten(input, context), expected);
}

// JSON-LD 1.1 API Section 5.2.2 relabels every blank node identifier the
// input carries, and `@type` is one of the places an input may carry one
TEST(blank_node_identifiers_among_several_types_are_relabelled) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/a",
      "@type": [ "_:t0", "http://example.com/T", "_:t1" ]
    }
  ])");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/a",
      "@type": [ "_:b0", "http://example.com/T", "_:b1" ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_flatten(input), expected);
}

// Section 5.2.2 keeps the label it issued for a blank node identifier, so the
// same identifier arriving again names the same node rather than a new one
TEST(blank_node_identifier_used_twice_names_one_node) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "_:x",
      "http://example.com/p": [ { "@value": "one" } ]
    },
    {
      "@id": "http://example.com/a",
      "http://example.com/q": [ { "@id": "_:x" } ]
    }
  ])");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "_:b0",
      "http://example.com/p": [ { "@value": "one" } ]
    },
    {
      "@id": "http://example.com/a",
      "http://example.com/q": [ { "@id": "_:b0" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_flatten(input), expected);
}

TEST(a_blank_node_property_is_relabelled) {
  // A property may itself be a blank node identifier, and it is relabelled the
  // way a subject is so that the whole document agrees on the label (JSON-LD
  // 1.1 API Section 7.1.2)
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/a",
      "_:prop": [ { "@value": "x" } ]
    }
  ])");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/a",
      "_:b0": [ { "@value": "x" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_flatten(input), expected);
}

TEST(a_node_reached_twice_under_one_index_is_kept) {
  // Two node objects naming the same subject are merged, and an index they
  // agree on stands rather than being refused (JSON-LD 1.1 API Section 7.2.2)
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/a",
      "@index": "one",
      "http://example.com/p": [ { "@value": "x" } ]
    },
    {
      "@id": "http://example.com/a",
      "@index": "one",
      "http://example.com/q": [ { "@value": "y" } ]
    }
  ])");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/a",
      "@index": "one",
      "http://example.com/p": [ { "@value": "x" } ],
      "http://example.com/q": [ { "@value": "y" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_flatten(input), expected);
}

TEST(a_type_naming_an_iri_is_not_relabelled) {
  // Only a name that stands for a blank node is relabelled, so a type naming
  // an IRI is carried over as it was
  const auto input = sourcemeta::core::parse_json(R"([
    { "@id": "http://example.com/s", "@type": [ "http://example.com/T" ] }
  ])");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "@id": "http://example.com/s", "@type": [ "http://example.com/T" ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_flatten(input), expected);
}

// A null context asks for no compaction, so the flattened output stays in
// expanded document form (JSON-LD 1.1 API Section 9.1)
TEST(a_null_context_leaves_the_flattened_output_expanded) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/a",
      "http://example.com/p": [
        { "http://example.com/q": [ { "@value": "x" } ] }
      ]
    }
  ])");

  const auto context = sourcemeta::core::parse_json("null");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "_:b0",
      "http://example.com/q": [ { "@value": "x" } ]
    },
    {
      "@id": "http://example.com/a",
      "http://example.com/p": [ { "@id": "_:b0" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_flatten(input, context), expected);
}

TEST(a_null_context_and_the_context_free_overload_flatten_alike) {
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/a",
      "http://example.com/p": [ { "@value": 1 } ]
    }
  ])");

  EXPECT_EQ(
      sourcemeta::core::jsonld_flatten(input, sourcemeta::core::JSON{nullptr}),
      sourcemeta::core::jsonld_flatten(input));
}

TEST(an_explicitly_empty_named_graph_survives_flattening) {
  // A named graph whose @graph entry holds no node still states that the
  // graph exists, so flattening keeps the node that names it rather than
  // dropping it as reference only, the way jsonld.js does
  const auto input = sourcemeta::core::parse_json(R"([
    { "@id": "http://example.com/g", "@graph": [] }
  ])");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "@id": "http://example.com/g", "@graph": [] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_flatten(input), expected);
}

TEST(a_later_empty_occurrence_keeps_the_graph_members) {
  // A second occurrence of a graph that states no members adds nothing to
  // the graph it names, and the members the first occurrence placed stay
  const auto input = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/g",
      "@graph": [
        {
          "@id": "http://example.com/n",
          "http://example.com/p": [ { "@value": "v" } ]
        }
      ]
    },
    { "@id": "http://example.com/g", "@graph": [] }
  ])");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/g",
      "@graph": [
        {
          "@id": "http://example.com/n",
          "http://example.com/p": [ { "@value": "v" } ]
        }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_flatten(input), expected);
}

TEST(a_node_stating_only_its_identifier_is_dropped) {
  // A node that carries no entry besides @id states nothing, so flattening
  // omits it, which an empty @graph entry saves a graph name from
  const auto input = sourcemeta::core::parse_json(R"([
    { "@id": "http://example.com/x" }
  ])");

  const auto expected = sourcemeta::core::parse_json("[]");

  EXPECT_EQ(sourcemeta::core::jsonld_flatten(input), expected);
}
