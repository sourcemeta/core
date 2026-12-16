#include <sourcemeta/core/json.h>
#include <sourcemeta/core/jsonld.h>
#include <sourcemeta/core/test.h>

#include <cstddef>  // std::size_t
#include <optional> // std::optional, std::nullopt
#include <string>   // std::string
#include <utility>  // std::move

TEST(deeply_nested_input_is_rejected) {
  auto input{sourcemeta::core::JSON::make_array()};
  for (std::size_t level = 0; level < 1500; level++) {
    auto wrapper{sourcemeta::core::JSON::make_array()};
    wrapper.push_back(std::move(input));
    input = std::move(wrapper);
  }

  try {
    const auto result{sourcemeta::core::jsonld_expand(input)};
    FAIL();
  } catch (const sourcemeta::core::JSONLDError &error) {
    EXPECT_EQ(std::string{error.what()}, "Maximum nesting depth exceeded");
  }
}

TEST(empty_object) {
  const auto input = sourcemeta::core::parse_json("{}");
  const auto expected = sourcemeta::core::parse_json("[]");
  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(absolute_iri_property_with_string_value) {
  const auto input = sourcemeta::core::parse_json(R"({
    "http://example.com/foo": "bar"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/foo": [ { "@value": "bar" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(node_with_id_and_property) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@id": "http://example.com/a",
    "http://example.com/foo": "bar"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/a",
      "http://example.com/foo": [ { "@value": "bar" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(type_is_made_an_array) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@id": "http://example.com/a",
    "@type": "http://example.com/T",
    "http://example.com/foo": "bar"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/a",
      "@type": [ "http://example.com/T" ],
      "http://example.com/foo": [ { "@value": "bar" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(multiple_values_preserve_order) {
  const auto input = sourcemeta::core::parse_json(R"({
    "http://example.com/foo": [ "a", "b" ]
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/foo": [ { "@value": "a" }, { "@value": "b" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(numeric_value) {
  const auto input = sourcemeta::core::parse_json(R"({
    "http://example.com/foo": 1
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/foo": [ { "@value": 1 } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(boolean_value) {
  const auto input = sourcemeta::core::parse_json(R"({
    "http://example.com/foo": true
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/foo": [ { "@value": true } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(undefined_term_without_context_is_dropped) {
  const auto input = sourcemeta::core::parse_json(R"({
    "foo": "bar"
  })");

  const auto expected = sourcemeta::core::parse_json("[]");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(type_map_null_value_contributes_nothing) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "@version": 1.1,
      "p": { "@id": "http://example.com/p", "@container": "@type" }
    },
    "p": { "http://example.com/T": null }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(graph_map_null_value_contributes_nothing) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "@version": 1.1,
      "p": {
        "@id": "http://example.com/p",
        "@container": [ "@graph", "@index" ]
      }
    },
    "p": { "idx": null }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(graph_container_null_value_is_dropped) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "@version": 1.1,
      "p": { "@id": "http://example.com/p", "@container": "@graph" }
    },
    "p": null
  })");

  const auto expected = sourcemeta::core::parse_json("[]");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(graph_container_value_expanding_to_null_is_dropped) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "@version": 1.1,
      "p": { "@id": "http://example.com/p", "@container": "@graph" }
    },
    "p": { "@value": null }
  })");

  const auto expected = sourcemeta::core::parse_json("[]");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(graph_container_empty_array_contributes_an_empty_array) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "@version": 1.1,
      "p": { "@id": "http://example.com/p", "@container": "@graph" }
    },
    "p": [ null ]
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(reordered_container_does_not_redefine_a_protected_term) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": [
      { "@version": 1.1, "@protected": true,
        "t": { "@id": "http://example.com/t",
               "@container": [ "@set", "@index" ] } },
      { "@version": 1.1,
        "t": { "@id": "http://example.com/t",
               "@container": [ "@index", "@set" ] } }
    ],
    "t": { "k": "v" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/t": [ { "@value": "v", "@index": "k" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(index_map_null_value_contributes_nothing) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": { "@id": "http://example.com/p", "@container": "@index" }
    },
    "p": { "idx": null }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(empty_index_map_contributes_nothing) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": { "@id": "http://example.com/p", "@container": "@index" }
    },
    "p": { }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(index_map_null_value_among_others_is_dropped) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": { "@id": "http://example.com/p", "@container": "@index" }
    },
    "p": { "a": null, "b": "value" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [ { "@value": "value", "@index": "b" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(id_map_null_value_contributes_nothing) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": { "@id": "http://example.com/p", "@container": "@id" }
    },
    "p": { "http://example.com/a": null }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(free_floating_list_is_dropped) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@list": [ "foo" ], "@id": "http://example.com/bar"
  })");

  const auto expected = sourcemeta::core::parse_json("[]");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(free_floating_list_in_graph_is_dropped) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@graph": { "@list": [ "foo" ], "@id": "http://example.com/bar" }
  })");

  const auto expected = sourcemeta::core::parse_json("[]");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(term_maps_to_iri) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "name": "http://example.com/name" },
    "name": "John"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/name": [ { "@value": "John" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(vocabulary_mapping) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "@vocab": "http://example.com/" },
    "name": "John"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/name": [ { "@value": "John" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(compact_iri_via_prefix) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "ex": "http://example.com/" },
    "ex:name": "John"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/name": [ { "@value": "John" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(type_coercion_to_id) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "knows": { "@id": "http://example.com/knows", "@type": "@id" }
    },
    "knows": "http://example.com/jane"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/knows": [ { "@id": "http://example.com/jane" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(type_coercion_to_datatype) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "born": {
        "@id": "http://example.com/born",
        "@type": "http://www.w3.org/2001/XMLSchema#date"
      }
    },
    "born": "1990-01-01"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/born": [
        {
          "@value": "1990-01-01",
          "@type": "http://www.w3.org/2001/XMLSchema#date"
        }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(relative_typed_value_datatype_resolves_against_the_base) {
  const auto input = sourcemeta::core::parse_json(R"({
    "http://example.com/p": { "@value": "x", "@type": "relative" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "@value": "x", "@type": "https://example.com/relative" }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input, "https://example.com/"),
            expected);
}

TEST(fragment_typed_value_datatype) {
  const auto input = sourcemeta::core::parse_json(R"({
    "http://example.com/p": {
      "@value": "x",
      "@type": "http://example.com/t#dt"
    }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "@value": "x", "@type": "http://example.com/t#dt" }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(exponent_version_value) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "@version": 1.1e0, "p": "http://example.com/p" },
    "p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(default_language) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "@language": "en", "name": "http://example.com/name" },
    "name": "John"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/name": [ { "@value": "John", "@language": "en" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(list_keyword) {
  const auto input = sourcemeta::core::parse_json(R"({
    "http://example.com/foo": { "@list": [ "a", "b" ] }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/foo": [
        { "@list": [ { "@value": "a" }, { "@value": "b" } ] }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(direction_dropped_in_json_ld_1_0) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "p": "http://example.com/p" },
    "p": { "@value": "v", "@direction": "rtl" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(
                input, "", {}, sourcemeta::core::JSONLDVersion::V1_0),
            expected);
}

TEST(included_dropped_in_json_ld_1_0) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "p": "http://example.com/p" },
    "p": "v",
    "@included": { "@id": "http://example.com/other" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(
                input, "", {}, sourcemeta::core::JSONLDVersion::V1_0),
            expected);
}

TEST(nest_term_whose_scoped_context_redefines_itself) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "nest": {
        "@id": "@nest",
        "@context": { "nest": { "@id": "http://example.com/nest" } }
      }
    },
    "nest": { "http://example.com/foo": "bar" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/foo": [ { "@value": "bar" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(json_typed_value_in_list_container) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "e": {
        "@id": "http://example.com/e",
        "@type": "@json",
        "@container": "@list"
      }
    },
    "e": 42
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/e": [
        { "@list": [ { "@value": 42, "@type": "@json" } ] }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(id_typed_keyword_form_value_expands_to_null) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "p": { "@id": "http://example.com/p", "@type": "@id" } },
    "p": "@foo"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@id": null } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(non_expandable_type_value_is_omitted) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@id": "http://example.com/n",
    "@type": "@foo",
    "http://example.com/p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/n",
      "http://example.com/p": [ { "@value": "v" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(graph_value_expanding_to_null_yields_no_element) {
  const auto input = sourcemeta::core::parse_json(R"({ "@graph": "scalar" })");
  const auto expected = sourcemeta::core::parse_json("[]");
  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(base_in_remote_context_is_ignored) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": "https://example.com/remote-base",
    "@id": "relative-node",
    "http://example.com/p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://doc.example/relative-node",
      "http://example.com/p": [ { "@value": "v" } ]
    }
  ])");

  EXPECT_EQ(
      sourcemeta::core::jsonld_expand(
          input, "http://doc.example/",
          [](const sourcemeta::core::JSON::StringView identifier)
              -> std::optional<sourcemeta::core::JSON> {
            if (identifier == "https://example.com/remote-base") {
              return sourcemeta::core::parse_json(
                  R"({ "@context": { "@base": "http://remote.example/" } })");
            }
            return std::nullopt;
          }),
      expected);
}

TEST(language_map_direction_uses_the_term_definition) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": {
        "@id": "http://example.com/p",
        "@container": "@language",
        "@direction": "rtl"
      }
    },
    "p": { "en": "hello" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "@value": "hello", "@language": "en", "@direction": "rtl" }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(reverse_term_with_set_container) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "rev": { "@reverse": "http://example.com/x", "@container": "@set" }
    },
    "@id": "http://example.com/subject",
    "rev": { "@id": "http://example.com/object" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/subject",
      "@reverse": {
        "http://example.com/x": [ { "@id": "http://example.com/object" } ]
      }
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// A reverse value naming a blank node is admitted alongside one naming an IRI
// See https://www.w3.org/TR/json-ld11-api/#create-term-definition step 13.4
TEST(reverse_term_naming_a_blank_node) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "rev": { "@reverse": "_:b" }
    },
    "@id": "http://example.com/subject",
    "rev": { "@id": "http://example.com/object" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/subject",
      "@reverse": {
        "_:b": [ { "@id": "http://example.com/object" } ]
      }
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(reverse_term_with_null_container) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "rev": { "@reverse": "http://example.com/x", "@container": null }
    },
    "@id": "http://example.com/subject",
    "rev": { "@id": "http://example.com/object" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/subject",
      "@reverse": {
        "http://example.com/x": [ { "@id": "http://example.com/object" } ]
      }
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(reverse_term_ignores_prefix_entry) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "rev": { "@reverse": "http://example.com/x", "@prefix": "not-a-boolean" }
    },
    "@id": "http://example.com/subject",
    "rev": { "@id": "http://example.com/object" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/subject",
      "@reverse": {
        "http://example.com/x": [ { "@id": "http://example.com/object" } ]
      }
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(type_redefinition_with_set_container) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "@type": { "@container": "@set" } },
    "@type": "http://example.com/Type"
  })");

  const auto result{sourcemeta::core::jsonld_expand(input)};
  EXPECT_TRUE(result.is_array());
  EXPECT_EQ(result.size(), 1);
  EXPECT_TRUE(result.at(0).defines("@type"));
  EXPECT_TRUE(result.at(0).at("@type").is_array());
  EXPECT_EQ(result.at(0).at("@type").size(), 1);
  EXPECT_EQ(result.at(0).at("@type").at(0).to_string(),
            "http://example.com/Type");
}

TEST(term_with_slash_expands_against_vocabulary) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "@vocab": "http://vocab.example/",
      "a/b": { "@type": "@id" }
    },
    "a/b": "http://example.com/x"
  })");

  const auto result{sourcemeta::core::jsonld_expand(input)};
  const auto expected{sourcemeta::core::parse_json(R"JSON([
    {
      "http://vocab.example/a/b": [
        { "@id": "http://example.com/x" }
      ]
    }
  ])JSON")};
  EXPECT_EQ(result, expected);
}

TEST(compact_iri_term_with_unresolvable_prefix) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "ex:suffix": { "@type": "@id" }
    },
    "ex:suffix": "http://example.com/x"
  })");

  const auto result{sourcemeta::core::jsonld_expand(input)};
  const auto expected{sourcemeta::core::parse_json(R"JSON([
    {
      "ex:suffix": [
        { "@id": "http://example.com/x" }
      ]
    }
  ])JSON")};
  EXPECT_EQ(result, expected);
}

TEST(type_redefinition_protected_with_matching_definition) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": [
      { "@type": { "@container": "@set", "@protected": true } },
      { "@type": { "@container": "@set" } }
    ],
    "@type": "http://example.com/T"
  })");

  const auto result{sourcemeta::core::jsonld_expand(input)};
  const auto expected{sourcemeta::core::parse_json(R"([
    { "@type": [ "http://example.com/T" ] }
  ])")};
  EXPECT_EQ(result, expected);
}

TEST(simple_term_with_keyword_form_is_dropped) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "@vocab": "http://example.com/", "ignored": "@nest" },
    "ignored": { "http://example.com/foo": "bar" }
  })");

  const auto result{sourcemeta::core::jsonld_expand(input)};
  const auto expected{sourcemeta::core::parse_json(R"([
    { "http://example.com/foo": [ { "@value": "bar" } ] }
  ])")};
  EXPECT_EQ(result, expected);
}

TEST(self_referential_compact_term_via_prefix) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "ex": "http://example.com/",
      "ex:name": "ex:name"
    },
    "ex:name": "value"
  })");

  const auto result{sourcemeta::core::jsonld_expand(input)};
  const auto expected{sourcemeta::core::parse_json(R"([
    { "http://example.com/name": [ { "@value": "value" } ] }
  ])")};
  EXPECT_EQ(result, expected);
}

TEST(type_array_with_non_string_item_is_rejected) {
  const auto input = sourcemeta::core::parse_json(R"({ "@type": [ 123 ] })");
  try {
    const auto result{sourcemeta::core::jsonld_expand(input)};
    FAIL();
  } catch (const sourcemeta::core::JSONLDError &error) {
    EXPECT_STREQ(error.what(), "Invalid type value");
  }
}

TEST(top_level_non_string_direction_is_rejected) {
  const auto input = sourcemeta::core::parse_json(R"({ "@direction": 123 })");
  try {
    const auto result{sourcemeta::core::jsonld_expand(input)};
    FAIL();
  } catch (const sourcemeta::core::JSONLDError &error) {
    EXPECT_STREQ(error.what(), "Invalid base direction");
  }
}

TEST(nest_array_item_not_an_object_is_rejected) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "@vocab": "http://example.com/" },
    "@nest": [ "x" ]
  })");
  try {
    const auto result{sourcemeta::core::jsonld_expand(input)};
    FAIL();
  } catch (const sourcemeta::core::JSONLDError &error) {
    EXPECT_STREQ(error.what(), "Invalid @nest value");
  }
}

TEST(nest_array_item_value_object_is_rejected) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "@vocab": "http://example.com/" },
    "@nest": [ { "@value": "x" } ]
  })");
  try {
    const auto result{sourcemeta::core::jsonld_expand(input)};
    FAIL();
  } catch (const sourcemeta::core::JSONLDError &error) {
    EXPECT_STREQ(error.what(), "Invalid @nest value");
  }
}

TEST(term_container_array_with_non_string_is_rejected) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "t": { "@id": "http://ex/t", "@container": [ 123 ] } },
    "t": "x"
  })");
  try {
    const auto result{sourcemeta::core::jsonld_expand(input)};
    FAIL();
  } catch (const sourcemeta::core::JSONLDError &error) {
    EXPECT_STREQ(error.what(), "Invalid container mapping");
  }
}

TEST(term_container_array_with_invalid_container_is_rejected) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "t": { "@id": "http://ex/t", "@container": [ "@bogus" ] } },
    "t": "x"
  })");
  try {
    const auto result{sourcemeta::core::jsonld_expand(input)};
    FAIL();
  } catch (const sourcemeta::core::JSONLDError &error) {
    EXPECT_STREQ(error.what(), "Invalid container mapping");
  }
}

TEST(term_direction_non_string_is_rejected) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "t": { "@id": "http://ex/t", "@direction": 123 } },
    "t": "x"
  })");
  try {
    const auto result{sourcemeta::core::jsonld_expand(input)};
    FAIL();
  } catch (const sourcemeta::core::JSONLDError &error) {
    EXPECT_STREQ(error.what(), "Invalid base direction");
  }
}

TEST(term_nest_non_string_is_rejected) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "t": { "@id": "http://ex/t", "@nest": 123 } },
    "t": "x"
  })");
  try {
    const auto result{sourcemeta::core::jsonld_expand(input)};
    FAIL();
  } catch (const sourcemeta::core::JSONLDError &error) {
    EXPECT_STREQ(error.what(), "Invalid @nest value");
  }
}

// JSON-LD 1.1 Expansion calls a reverse property inside a reverse property map
// "properties that are reversed twice", and merges those entries forward into
// the result rather than leaving them reversed
TEST(reverse_term_inside_a_reverse_map_is_reversed_twice) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "rev": { "@reverse": "http://example.com/x" }
    },
    "@id": "http://example.com/subject",
    "@reverse": { "rev": { "@id": "http://example.com/object" } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/subject",
      "http://example.com/x": [ { "@id": "http://example.com/object" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// The only keyword a reverse property map may carry is `@context`, which is
// read as a scoped context rather than rejected
TEST(context_inside_a_reverse_map_is_allowed) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@id": "http://example.com/subject",
    "@reverse": {
      "@context": { "p": "http://example.com/p" },
      "p": { "@id": "http://example.com/object" }
    }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/subject",
      "@reverse": {
        "http://example.com/p": [ { "@id": "http://example.com/object" } ]
      }
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(self_referential_scoped_context_is_valid) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": "https://example.com/self-scoped",
    "p": { "http://example.com/q": "v" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "http://example.com/q": [ { "@value": "v" } ] }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(
                input, "",
                [](const sourcemeta::core::JSON::StringView identifier)
                    -> std::optional<sourcemeta::core::JSON> {
                  if (identifier == "https://example.com/self-scoped") {
                    return sourcemeta::core::parse_json(R"({
                      "@context": {
                        "p": {
                          "@id": "http://example.com/p",
                          "@context": "https://example.com/self-scoped"
                        }
                      }
                    })");
                  }

                  return std::nullopt;
                }),
            expected);
}

TEST(null_id_term_drops_the_property) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "a": { "@id": null } },
    "a": "x",
    "https://example.com/p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "https://example.com/p": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// A term retired by a null identifier keeps no IRI mapping, so it cannot serve
// as the prefix of a compact IRI, which then stands as an IRI of its own
TEST(null_id_term_is_not_a_prefix) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "a": { "@id": null } },
    "a:b": "x"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "a:b": [ { "@value": "x" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(scoped_context_is_invisible_to_language_map_keys) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": {
        "@id": "http://example.com/p",
        "@container": "@language",
        "@context": { "none": "@none", "@direction": "rtl" }
      }
    },
    "p": { "en": "y" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@value": "y", "@language": "en" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(null_type_scoped_context_restores_the_outer_context) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "@vocab": "https://example.com/",
      "T": { "@id": "https://example.com/T", "@context": null }
    },
    "@type": "T",
    "q": "drop",
    "https://example.com/child": { "p": "keep" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@type": [ "https://example.com/T" ],
      "https://example.com/child": [
        { "https://example.com/p": [ { "@value": "keep" } ] }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(nonpropagating_scoped_context_with_a_local_override) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": {
        "@id": "http://example.com/p",
        "@context": { "a": "http://example.com/scoped-a", "@propagate": false }
      }
    },
    "p": { "@context": { "a": "http://example.com/local-a" }, "a": "v" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "http://example.com/local-a": [ { "@value": "v" } ] }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(nonpropagating_scoped_context_over_array_values) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "@vocab": "http://example.com/",
      "p": {
        "@id": "http://example.com/p",
        "@context": { "q": "http://example.com/scoped-q", "@propagate": false }
      }
    },
    "p": [ { "q": { "q": "deep" } } ]
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        {
          "http://example.com/scoped-q": [
            { "http://example.com/q": [ { "@value": "deep" } ] }
          ]
        }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(type_map_string_value_uses_the_property_scoped_context) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "@version": 1.1,
      "@vocab": "http://example.org/ns/",
      "@base": "http://example.org/base/",
      "foo": {
        "@container": "@type",
        "@context": { "@base": "http://scoped.example/" }
      }
    },
    "foo": { "bar": "baz" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.org/ns/foo": [
        {
          "@id": "http://scoped.example/baz",
          "@type": [ "http://example.org/ns/bar" ]
        }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(index_map_value_keeps_the_type_scoped_context) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "@version": 1.1,
      "T": {
        "@id": "https://example.com/T",
        "@context": { "a": "https://example.com/type-a" }
      },
      "p": { "@id": "https://example.com/p", "@container": "@index" }
    },
    "@type": "T",
    "p": { "i": { "a": "v" } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@type": [ "https://example.com/T" ],
      "https://example.com/p": [
        {
          "https://example.com/type-a": [ { "@value": "v" } ],
          "@index": "i"
        }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(type_map_string_value_uses_a_scoped_vocabulary_term) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "@version": 1.1,
      "@vocab": "https://example.com/",
      "p": {
        "@container": "@type",
        "@type": "@vocab",
        "@context": { "x": "https://example.com/scoped" }
      }
    },
    "p": { "https://example.com/T": "x" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "https://example.com/p": [
        {
          "@id": "https://example.com/scoped",
          "@type": [ "https://example.com/T" ]
        }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(index_map_array_value_keeps_the_type_scoped_context) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "@version": 1.1,
      "T": {
        "@id": "https://example.com/T",
        "@context": { "a": "https://example.com/type-a" }
      },
      "p": { "@id": "https://example.com/p", "@container": "@index" }
    },
    "@type": "T",
    "p": { "i": [ { "a": "v" } ] }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@type": [ "https://example.com/T" ],
      "https://example.com/p": [
        {
          "https://example.com/type-a": [ { "@value": "v" } ],
          "@index": "i"
        }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(context_direction_applies_to_a_value) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "@direction": "rtl", "p": "https://example.com/p" },
    "p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "https://example.com/p": [ { "@value": "v", "@direction": "rtl" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(reverse_term_with_a_keyword_value_is_ignored) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "p": { "@reverse": "@id" } },
    "http://example.com/q": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/q": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(reverse_term_with_a_keyword_form_value_is_ignored) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "p": { "@reverse": "@foo" } },
    "http://example.com/q": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/q": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(remote_context_dereferenced_once) {
  std::size_t invocations{0};

  const auto input = sourcemeta::core::parse_json(R"({
    "@context": [
      "https://example.com/context.jsonld",
      "https://example.com/context.jsonld"
    ],
    "name": "Juan"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "https://example.com/name": [ { "@value": "Juan" } ]
    }
  ])");

  EXPECT_EQ(
      sourcemeta::core::jsonld_expand(
          input, "",
          [&invocations](const sourcemeta::core::JSON::StringView)
              -> std::optional<sourcemeta::core::JSON> {
            invocations += 1;
            return sourcemeta::core::parse_json(
                R"({ "@context": { "name": "https://example.com/name" } })");
          }),
      expected);
  EXPECT_EQ(invocations, 1);
}

TEST(remote_context_reuse_is_scoped_to_one_expansion) {
  std::size_t invocations{0};
  // The tally below is shared by every call that follows, which a free
  // function cannot hold and inlining would copy once per call
  // NOLINTNEXTLINE(custom-avoid-named-lambda)
  const sourcemeta::core::JSONLDResolver resolver =
      [&invocations](const sourcemeta::core::JSON::StringView)
      -> std::optional<sourcemeta::core::JSON> {
    invocations += 1;
    if (invocations == 1) {
      return sourcemeta::core::parse_json(
          R"({ "@context": { "name": "https://example.com/first" } })");
    }

    return sourcemeta::core::parse_json(
        R"({ "@context": { "name": "https://example.com/second" } })");
  };

  const auto input = sourcemeta::core::parse_json(R"({
    "@context": "https://example.com/context.jsonld",
    "name": "Juan"
  })");

  const auto first = sourcemeta::core::parse_json(R"([
    {
      "https://example.com/first": [ { "@value": "Juan" } ]
    }
  ])");

  const auto second = sourcemeta::core::parse_json(R"([
    {
      "https://example.com/second": [ { "@value": "Juan" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input, "", resolver), first);
  EXPECT_EQ(invocations, 1);
  EXPECT_EQ(sourcemeta::core::jsonld_expand(input, "", resolver), second);
  EXPECT_EQ(invocations, 2);
}

TEST(index_map_none_alias_suppresses_index) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "none": "@none",
      "p": { "@id": "https://example.com/p", "@container": "@index" }
    },
    "p": { "none": { "@id": "https://example.com/item" } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "https://example.com/p": [ { "@id": "https://example.com/item" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(property_valued_index_map_none_alias_suppresses_index) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "none": "@none",
      "label": "https://example.com/label",
      "p": {
        "@id": "https://example.com/p",
        "@container": "@index",
        "@index": "label"
      }
    },
    "p": { "none": { "@id": "https://example.com/item" } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "https://example.com/p": [ { "@id": "https://example.com/item" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(type_container_defaults_to_identifier_coercion) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": { "@id": "https://example.com/p", "@container": "@type" }
    },
    "p": "https://example.com/node"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "https://example.com/p": [ { "@id": "https://example.com/node" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(type_container_keeps_an_explicit_vocab_mapping) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "@vocab": "https://example.com/",
      "p": {
        "@id": "https://example.com/p",
        "@container": "@type",
        "@type": "@vocab"
      }
    },
    "p": "node"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "https://example.com/p": [ { "@id": "https://example.com/node" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(protected_only_type_keyword_definition) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "@type": { "@protected": true } },
    "@type": "https://example.com/Type",
    "https://example.com/p": "value"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@type": [ "https://example.com/Type" ],
      "https://example.com/p": [ { "@value": "value" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(remote_context_reused_across_a_scoped_reference) {
  std::size_t invocations{0};

  const auto input = sourcemeta::core::parse_json(R"({
    "@context": [
      "https://example.com/shared",
      { "@vocab": "https://example.com/vocab/" },
      "https://example.com/shared"
    ],
    "p": { "@context": "https://example.com/shared", "p": "v" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "https://example.com/p": [
        { "https://example.com/p": [ { "@value": "v" } ] }
      ]
    }
  ])");

  EXPECT_EQ(
      sourcemeta::core::jsonld_expand(
          input, "",
          [&invocations](const sourcemeta::core::JSON::StringView identifier)
              -> std::optional<sourcemeta::core::JSON> {
            if (identifier == "https://example.com/shared") {
              invocations += 1;
              return sourcemeta::core::parse_json(
                  R"({ "@context": { "p": "https://example.com/p" } })");
            }

            return std::nullopt;
          }),
      expected);
  EXPECT_EQ(invocations, 1);
}

TEST(protected_type_container_redefinition_with_explicit_id) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": [
      {
        "@protected": true,
        "p": { "@id": "https://example.com/p", "@container": "@type" }
      },
      {
        "p": {
          "@id": "https://example.com/p",
          "@container": "@type",
          "@type": "@id"
        }
      }
    ],
    "p": { "https://example.com/T": "https://example.com/node" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "https://example.com/p": [
        {
          "@id": "https://example.com/node",
          "@type": [ "https://example.com/T" ]
        }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(nested_raw_array_in_explicit_list_flattens) {
  const auto input = sourcemeta::core::parse_json(R"({
    "https://example.com/p": { "@list": [ [ 1 ] ] }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "https://example.com/p": [ { "@list": [ { "@value": 1 } ] } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(nested_list_object_in_explicit_list_is_preserved) {
  const auto input = sourcemeta::core::parse_json(R"({
    "https://example.com/p": { "@list": [ { "@list": [ 1 ] } ] }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "https://example.com/p": [
        { "@list": [ { "@list": [ { "@value": 1 } ] } ] }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(nested_array_under_list_container_is_wrapped) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": { "@id": "https://example.com/p", "@container": "@list" }
    },
    "p": [ [ 1 ] ]
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "https://example.com/p": [
        { "@list": [ { "@list": [ { "@value": 1 } ] } ] }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(type_keyword_definition_explicit_false_overrides_context_protected) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": [
      { "@protected": true, "@type": { "@protected": false } },
      null
    ],
    "https://example.com/p": "value"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "https://example.com/p": [ { "@value": "value" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(included_identifier_only_node) {
  const auto input = sourcemeta::core::parse_json(R"({
    "http://example.com/p": "v",
    "@included": { "@id": "http://example.com/n" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [ { "@value": "v" } ],
      "@included": [ { "@id": "http://example.com/n" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(included_identifier_only_node_array) {
  const auto input = sourcemeta::core::parse_json(R"({
    "http://example.com/p": "v",
    "@included": [ { "@id": "http://example.com/n" } ]
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [ { "@value": "v" } ],
      "@included": [ { "@id": "http://example.com/n" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(decimal_version_value) {
  auto input = sourcemeta::core::parse_json(R"({
    "@context": { "p": "http://example.com/p" },
    "p": "v"
  })");
  input.at("@context")
      .assign("@version",
              sourcemeta::core::JSON{sourcemeta::core::Decimal{"1.1"}});

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(null_id_map_value) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": { "@id": "http://example.com/p", "@container": "@id" }
    },
    "p": {
      "https://example.com/a": null,
      "https://example.com/b": {}
    }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [ { "@id": "https://example.com/b" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(null_type_map_value) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": { "@id": "http://example.com/p", "@container": "@type" }
    },
    "p": { "http://example.com/T": null }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(null_graph_index_map_value) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": {
        "@id": "http://example.com/p",
        "@container": [ "@graph", "@index" ]
      }
    },
    "p": { "i": null }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(protected_redefinition_with_reordered_container) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": [
      {
        "@protected": true,
        "p": {
          "@id": "http://example.com/p",
          "@container": [ "@set", "@index" ]
        }
      },
      {
        "p": {
          "@id": "http://example.com/p",
          "@container": [ "@index", "@set" ]
        }
      }
    ],
    "p": { "a": "v" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [ { "@value": "v", "@index": "a" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(null_index_map_value) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": { "@id": "http://example.com/p", "@container": "@index" }
    },
    "p": { "a": null }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(relative_context_resolved_against_base) {
  sourcemeta::core::JSON::String resolved_identifier;

  const auto input = sourcemeta::core::parse_json(R"({
    "@context": "context.jsonld",
    "p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(
                input, "https://example.com/dir/document.jsonld",
                [&resolved_identifier](
                    const sourcemeta::core::JSON::StringView identifier)
                    -> std::optional<sourcemeta::core::JSON> {
                  resolved_identifier = identifier;
                  if (identifier == "https://example.com/dir/context.jsonld") {
                    return sourcemeta::core::parse_json(
                        R"({ "@context": { "p": "http://example.com/p" } })");
                  }
                  return std::nullopt;
                }),
            expected);
  EXPECT_EQ(resolved_identifier, "https://example.com/dir/context.jsonld");
}

TEST(none_alias_in_language_map) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "none": "@none",
      "@direction": "rtl",
      "p": { "@id": "http://example.com/p", "@container": "@language" }
    },
    "p": { "en": "y", "none": "x" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "@value": "y", "@language": "en", "@direction": "rtl" },
        { "@value": "x", "@direction": "rtl" }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(list_object_with_index) {
  const auto input = sourcemeta::core::parse_json(R"({
    "http://example.com/p": { "@list": [ "a" ], "@index": "i" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "@list": [ { "@value": "a" } ], "@index": "i" }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(unicode_iri_term_mapping) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "café": "https://example.com/café" },
    "café": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "https://example.com/café": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(unicode_relative_id_resolved_against_base) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@id": "café",
    "http://example.com/p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "https://example.com/dir/café",
      "http://example.com/p": [ { "@value": "v" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input, "https://example.com/dir/"),
            expected);
}

TEST(unicode_remote_context_reference) {
  sourcemeta::core::JSON::String resolved_identifier;

  const auto input = sourcemeta::core::parse_json(R"({
    "@context": "ctx-café.jsonld",
    "p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(
                input, "https://example.com/",
                [&resolved_identifier](
                    const sourcemeta::core::JSON::StringView identifier)
                    -> std::optional<sourcemeta::core::JSON> {
                  resolved_identifier = identifier;
                  if (identifier == "https://example.com/ctx-café.jsonld") {
                    return sourcemeta::core::parse_json(
                        R"({ "@context": { "p": "http://example.com/p" } })");
                  }
                  return std::nullopt;
                }),
            expected);
  EXPECT_EQ(resolved_identifier, "https://example.com/ctx-café.jsonld");
}

TEST(local_scoped_context_base_applies) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": {
        "@id": "http://example.com/p",
        "@context": { "@base": "https://scoped.example/" }
      }
    },
    "p": { "@id": "child" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "@id": "https://scoped.example/child" }
      ]
    }
  ])");

  EXPECT_EQ(
      sourcemeta::core::jsonld_expand(input, "https://local.example/dir/"),
      expected);
}

TEST(repeated_sibling_remote_references) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": [
      "https://example.com/sibling",
      "https://example.com/sibling"
    ],
    "p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(
                input, "",
                [](const sourcemeta::core::JSON::StringView identifier)
                    -> std::optional<sourcemeta::core::JSON> {
                  if (identifier == "https://example.com/sibling") {
                    return sourcemeta::core::parse_json(
                        R"({ "@context": { "p": "http://example.com/p" } })");
                  }
                  return std::nullopt;
                }),
            expected);
}

TEST(local_base_after_remote_context) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": [
      "https://example.com/sibling",
      { "@base": "https://local.example/" }
    ],
    "@id": "relative-node",
    "p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "https://local.example/relative-node",
      "http://example.com/p": [ { "@value": "v" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(
                input, "",
                [](const sourcemeta::core::JSON::StringView identifier)
                    -> std::optional<sourcemeta::core::JSON> {
                  if (identifier == "https://example.com/sibling") {
                    return sourcemeta::core::parse_json(
                        R"({ "@context": { "p": "http://example.com/p" } })");
                  }
                  return std::nullopt;
                }),
            expected);
}

TEST(language_map_direction_uses_term_definition) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "@direction": "ltr",
      "p": {
        "@id": "http://example.com/p",
        "@container": "@language",
        "@direction": "rtl"
      }
    },
    "p": { "en": "hello" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "@value": "hello", "@language": "en", "@direction": "rtl" }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(scoped_alias_invisible_to_language_map_keys) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": {
        "@id": "http://example.com/p",
        "@container": "@language",
        "@context": { "none": "@none" }
      }
    },
    "p": { "none": "x" }
  })");

  // Language map keys read the element's own active context, so an alias
  // defined only in the property-scoped context does not strip @language
  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "@value": "x", "@language": "none" }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(language_map_term_direction_wins_over_scoped) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": {
        "@id": "http://example.com/p",
        "@container": "@language",
        "@direction": "rtl",
        "@context": { "@direction": "ltr" }
      }
    },
    "p": { "en": "hello" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "@value": "hello", "@language": "en", "@direction": "rtl" }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(reverse_term_null_container) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": { "@reverse": "http://example.org/p", "@container": null }
    },
    "p": { "@id": "http://example.org/o" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@reverse": {
        "http://example.org/p": [ { "@id": "http://example.org/o" } ]
      }
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(reverse_term_null_container_in_1_0) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": { "@reverse": "http://example.org/p", "@container": null }
    },
    "p": { "@id": "http://example.org/o" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@reverse": {
        "http://example.org/p": [ { "@id": "http://example.org/o" } ]
      }
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(
                input, "", {}, sourcemeta::core::JSONLDVersion::V1_0),
            expected);
}

TEST(expansion_context_base_applies) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@id": "child",
    "http://example.com/p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "https://ctx.example/dir/child",
      "http://example.com/p": [ { "@value": "v" } ]
    }
  ])");

  const auto bare = sourcemeta::core::parse_json(
      R"({ "@base": "https://ctx.example/dir/" })");
  EXPECT_EQ(sourcemeta::core::jsonld_expand(input, bare), expected);

  const auto wrapped = sourcemeta::core::parse_json(
      R"({ "@context": { "@base": "https://ctx.example/dir/" } })");
  EXPECT_EQ(sourcemeta::core::jsonld_expand(input, wrapped), expected);

  const auto array = sourcemeta::core::parse_json(
      R"([ { "@base": "https://ctx.example/dir/" } ])");
  EXPECT_EQ(sourcemeta::core::jsonld_expand(input, array), expected);
}

TEST(document_context_overrides_expansion_context_base) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "@base": "https://doc.example/" },
    "@id": "child",
    "http://example.com/p": "v"
  })");
  const auto context = sourcemeta::core::parse_json(
      R"({ "@base": "https://ctx.example/dir/" })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "https://doc.example/child",
      "http://example.com/p": [ { "@value": "v" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input, context), expected);
}

TEST(object_definition_is_not_a_prefix) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "p": { "@id": "https://example.com/ns/" } },
    "p:x": "v",
    "https://example.com/q": { "@id": "p:y" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "p:x": [ { "@value": "v" } ],
      "https://example.com/q": [ { "@id": "p:y" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(object_definition_is_not_a_prefix_in_1_0) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "p": { "@id": "https://example.com/ns/" } },
    "p:x": "v",
    "https://example.com/q": { "@id": "p:y" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "p:x": [ { "@value": "v" } ],
      "https://example.com/q": [ { "@id": "p:y" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(
                input, "", {}, sourcemeta::core::JSONLDVersion::V1_0),
            expected);
}

TEST(simple_definition_is_a_prefix) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "p": "https://example.com/ns/" },
    "p:x": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "https://example.com/ns/x": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
  EXPECT_EQ(sourcemeta::core::jsonld_expand(
                input, "", {}, sourcemeta::core::JSONLDVersion::V1_0),
            expected);
}

TEST(empty_type_array_preserved) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@type": [],
    "https://example.com/p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@type": [],
      "https://example.com/p": [ { "@value": "v" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
  EXPECT_EQ(sourcemeta::core::jsonld_expand(input,
                                            sourcemeta::core::parse_json("{}")),
            expected);
}

TEST(empty_type_array_preserved_through_alias) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "type": "@type" },
    "type": [],
    "https://example.com/p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@type": [],
      "https://example.com/p": [ { "@value": "v" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(remote_context_loaded_once) {
  std::size_t invocations{0};

  const auto input = sourcemeta::core::parse_json(R"({
    "@context": [
      "https://example.com/shared",
      { "@vocab": "http://example.com/vocab/" },
      "https://example.com/shared"
    ],
    "p": { "@context": "https://example.com/shared", "p": "v" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "http://example.com/p": [ { "@value": "v" } ] }
      ]
    }
  ])");

  EXPECT_EQ(
      sourcemeta::core::jsonld_expand(
          input, "",
          [&invocations](const sourcemeta::core::JSON::StringView identifier)
              -> std::optional<sourcemeta::core::JSON> {
            if (identifier == "https://example.com/shared") {
              invocations += 1;
              return sourcemeta::core::parse_json(
                  R"({ "@context": { "p": "http://example.com/p" } })");
            }
            return std::nullopt;
          }),
      expected);
  // A previously dereferenced context is never dereferenced again within one
  // expansion
  EXPECT_EQ(invocations, 1);
}

TEST(remote_context_reuse_keeps_first_document) {
  std::size_t invocations{0};
  // The tally below is shared by every call that follows, which a free
  // function cannot hold and inlining would copy once per call
  // NOLINTNEXTLINE(custom-avoid-named-lambda)
  const sourcemeta::core::JSONLDResolver resolver =
      [&invocations](const sourcemeta::core::JSON::StringView)
      -> std::optional<sourcemeta::core::JSON> {
    invocations += 1;
    if (invocations == 1) {
      return sourcemeta::core::parse_json(
          R"({ "@context": { "p": "http://example.com/first" } })");
    }
    return sourcemeta::core::parse_json(
        R"({ "@context": { "p": "http://example.com/second" } })");
  };

  const auto input = sourcemeta::core::parse_json(R"({
    "@context": [
      "https://example.com/stateful",
      {},
      "https://example.com/stateful"
    ],
    "p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/first": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input, "", resolver), expected);
  EXPECT_EQ(invocations, 1);

  // A later expansion call starts fresh and observes the new document
  const auto second_expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/second": [ { "@value": "v" } ] }
  ])");
  EXPECT_EQ(sourcemeta::core::jsonld_expand(input, "", resolver),
            second_expected);
}

TEST(index_map_none_alias_suppresses_metadata) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "none": "@none",
      "p": { "@id": "https://example.com/p", "@container": "@index" }
    },
    "p": { "none": "v", "other": "w" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "https://example.com/p": [
        { "@value": "v" },
        { "@value": "w", "@index": "other" }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(property_valued_index_map_none_alias) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "none": "@none",
      "p": {
        "@id": "https://example.com/p",
        "@container": "@index",
        "@index": "https://example.com/prop"
      }
    },
    "p": { "none": { "@id": "https://example.com/node" } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "https://example.com/p": [
        { "@id": "https://example.com/node" }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(type_container_explicit_vocab_mapping_is_kept) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "@vocab": "https://example.com/vocab/",
      "p": {
        "@id": "https://example.com/p",
        "@container": "@type",
        "@type": "@vocab"
      }
    },
    "p": "node"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "https://example.com/p": [
        { "@id": "https://example.com/vocab/node" }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(scalar_scoped_context_overrides_protected_term) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": [
      { "x": { "@id": "urn:x", "@protected": true } },
      { "p": { "@id": "urn:p", "@context": { "x": "urn:y" } } }
    ],
    "p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "urn:p": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);

  const auto array_input = sourcemeta::core::parse_json(R"({
    "@context": [
      { "x": { "@id": "urn:x", "@protected": true } },
      { "p": { "@id": "urn:p", "@context": { "x": "urn:y" } } }
    ],
    "p": [ "v" ]
  })");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(array_input), expected);
}

TEST(default_framing_keyword_type_is_dropped) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@type": "@default",
    "https://example.com/p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "https://example.com/p": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(default_framing_keyword_as_coerced_identifier) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": { "@id": "https://example.com/p", "@type": "@id" }
    },
    "p": "@default"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "https://example.com/p": [ { "@id": null } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(graph_container_with_single_map_kind_and_set) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": {
        "@id": "https://example.com/p",
        "@container": [ "@graph", "@index", "@set" ]
      }
    },
    "p": { "i": { "https://example.com/q": "v" } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "https://example.com/p": [
        {
          "@graph": [ { "https://example.com/q": [ { "@value": "v" } ] } ],
          "@index": "i"
        }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(unprotected_context_nullification_mid_array) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": [ { "a": "urn:a" }, null ],
    "urn:p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "urn:p": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(type_scoped_precedence_follows_input_keys) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "A": { "@id": "urn:A", "@context": { "p": "urn:fromA" } },
      "Z": { "@id": "urn:Z", "@context": { "p": "urn:fromZ" } },
      "t": "@type"
    },
    "@type": "Z",
    "t": "A",
    "p": "x"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@type": [ "urn:Z", "urn:A" ],
      "urn:fromA": [ { "@value": "x" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(type_scoped_precedence_sorts_values_within_entry) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "A": { "@id": "urn:A", "@context": { "p": "urn:fromA" } },
      "Z": { "@id": "urn:Z", "@context": { "p": "urn:fromZ" } }
    },
    "@type": [ "Z", "A" ],
    "p": "x"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@type": [ "urn:Z", "urn:A" ],
      "urn:fromZ": [ { "@value": "x" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(term_direction_accepted_in_1_0) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "p": { "@id": "urn:p", "@direction": "rtl" } },
    "p": "x"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "urn:p": [ { "@value": "x", "@direction": "rtl" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(
                input, "", {}, sourcemeta::core::JSONLDVersion::V1_0),
            expected);
}

TEST(explicit_unprotected_type_definition_is_redefinable) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": [
      { "@protected": true, "@type": { "@protected": false } },
      { "@type": { "@container": "@set" } }
    ],
    "@type": "urn:T"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "@type": [ "urn:T" ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(null_set_drops_property) {
  const auto input = sourcemeta::core::parse_json(R"({
    "urn:p": { "@set": null },
    "urn:q": "x"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "urn:q": [ { "@value": "x" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(empty_set_keeps_empty_property) {
  const auto input = sourcemeta::core::parse_json(R"({
    "urn:p": { "@set": [] },
    "urn:q": "x"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "urn:p": [],
      "urn:q": [ { "@value": "x" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(error_message_survives_copy) {
  std::optional<sourcemeta::core::JSONLDError> copy;

  {
    const sourcemeta::core::JSONLDError error{
        "A custom error code longer than small string optimization",
        sourcemeta::core::Pointer{"where"}};
    copy.emplace(error);
  }

  EXPECT_STREQ(copy->what(),
               "A custom error code longer than small string optimization");
  EXPECT_EQ(sourcemeta::core::to_string(copy->pointer()), "/where");
}

TEST(free_floating_json_literal_is_dropped) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@type": "@json",
    "@value": 42
  })");

  const auto expected = sourcemeta::core::parse_json("[]");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(free_floating_json_literal_in_graph_is_dropped) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@graph": [ { "@type": "@json", "@value": 42 } ]
  })");

  const auto expected = sourcemeta::core::parse_json("[]");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(json_literal_under_property_is_preserved) {
  const auto input = sourcemeta::core::parse_json(R"({
    "urn:p": { "@type": "@json", "@value": [ 2, 1 ] }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "urn:p": [ { "@type": "@json", "@value": [ 2, 1 ] } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(null_mapped_type_map_key_preserves_node) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": { "@id": "urn:p", "@container": "@type" },
      "NoType": null
    },
    "p": { "NoType": { "@id": "urn:n" } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "urn:p": [ { "@id": "urn:n" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(included_nested_array_member_expands) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@included": [ [ { "urn:p": "v" } ] ]
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@included": [ { "urn:p": [ { "@value": "v" } ] } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(included_set_member_expands) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@included": { "@set": [ { "urn:p": "v" } ] }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@included": [ { "urn:p": [ { "@value": "v" } ] } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(query_distinct_contexts_resolve_separately) {
  std::size_t invocations{0};

  const auto input = sourcemeta::core::parse_json(R"({
    "@context": [
      "https://example.com/ctx?v=1",
      "https://example.com/ctx?v=2"
    ],
    "p": "x"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "urn:second": [ { "@value": "x" } ] }
  ])");

  EXPECT_EQ(
      sourcemeta::core::jsonld_expand(
          input, "",
          [&invocations](const sourcemeta::core::JSON::StringView identifier)
              -> std::optional<sourcemeta::core::JSON> {
            invocations += 1;
            if (identifier == "https://example.com/ctx?v=1") {
              return sourcemeta::core::parse_json(
                  R"({ "@context": { "p": "urn:first" } })");
            }
            if (identifier == "https://example.com/ctx?v=2") {
              return sourcemeta::core::parse_json(
                  R"({ "@context": { "p": "urn:second" } })");
            }
            return std::nullopt;
          }),
      expected);
  EXPECT_EQ(invocations, 2);
}

TEST(top_level_graph_object_unwraps) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@graph": [ { "urn:p": "x" } ]
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "urn:p": [ { "@value": "x" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(top_level_array_preserves_graph_object) {
  const auto input = sourcemeta::core::parse_json(R"([
    { "@graph": [ { "urn:p": "x" } ] }
  ])");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "@graph": [ { "urn:p": [ { "@value": "x" } ] } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(included_named_graph_member_expands) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@included": { "@id": "urn:g", "@graph": [ { "urn:p": "v" } ] }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@included": [
        {
          "@id": "urn:g",
          "@graph": [ { "urn:p": [ { "@value": "v" } ] } ]
        }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(resolved_property_valued_index_control) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "@vocab": "urn:",
      "p": { "@id": "urn:p", "@container": "@index", "@index": "relative" }
    },
    "p": { "x": { "@id": "urn:n" } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "urn:p": [
        { "@id": "urn:n", "urn:relative": [ { "@value": "x" } ] }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(nest_expands_in_1_1) {
  const auto input = sourcemeta::core::parse_json(R"({
    "urn:q": "y",
    "@nest": { "urn:p": "x" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "urn:q": [ { "@value": "y" } ],
      "urn:p": [ { "@value": "x" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(included_empty_set_member) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@included": { "@set": [] },
    "urn:p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@included": [],
      "urn:p": [ { "@value": "v" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(included_set_alias_valid_members) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@included": {
      "@context": { "s": "@set" },
      "s": [ { "@id": "urn:n" } ]
    },
    "urn:p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@included": [ { "@id": "urn:n" } ],
      "urn:p": [ { "@value": "v" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(inputs_are_unchanged) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "p": { "@id": "urn:p", "@container": "@list" } },
    "p": [ "a", [ "b" ] ],
    "urn:q": { "@value": 1 }
  })");
  const auto context = sourcemeta::core::parse_json(R"({
    "@vocab": "urn:"
  })");
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
  const auto input_copy{input};
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
  const auto context_copy{context};

  sourcemeta::core::jsonld_expand(input, context);

  EXPECT_EQ(input, input_copy);
  EXPECT_EQ(context, context_copy);
}

TEST(explicit_nested_list_accepted_in_1_1) {
  const auto input = sourcemeta::core::parse_json(R"({
    "urn:p": { "@list": [ { "@set": [ { "@list": [ "x" ] } ] } ] }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "urn:p": [
        { "@list": [ { "@list": [ { "@value": "x" } ] } ] }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(external_base_keeps_document_context_resolution) {
  std::vector<sourcemeta::core::JSON::String> requests;

  const auto input = sourcemeta::core::parse_json(R"({
    "@context": "ctx.jsonld",
    "@id": "node",
    "name": "Alice"
  })");
  const auto context = sourcemeta::core::parse_json(R"({
    "@base": "https://ids.example/"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "https://ids.example/node",
      "urn:name": [ { "@value": "Alice" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(
                input, context, "https://document.example/dir/input.jsonld",
                [&requests](const sourcemeta::core::JSON::StringView identifier)
                    -> std::optional<sourcemeta::core::JSON> {
                  requests.emplace_back(identifier);
                  if (identifier == "https://document.example/dir/ctx.jsonld") {
                    return sourcemeta::core::parse_json(
                        R"({ "@context": { "name": "urn:name" } })");
                  }
                  return std::nullopt;
                }),
            expected);
  EXPECT_EQ(requests.size(), 1);
  EXPECT_EQ(requests.front(), "https://document.example/dir/ctx.jsonld");
}

TEST(unknown_only_type_array_retained) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@type": [ "@foo" ],
    "urn:p": "x"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@type": [],
      "urn:p": [ { "@value": "x" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(unknown_scalar_type_omitted) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@type": "@foo",
    "urn:p": "x"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "urn:p": [ { "@value": "x" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(set_container_control) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "p": { "@id": "urn:p", "@container": [ "@set" ] } },
    "p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "urn:p": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(keyword_form_id_with_valid_type_ignored) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "p": { "@id": "@foo", "@type": "@id" } },
    "urn:q": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "urn:q": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(null_redefined_index_term_drops_metadata) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": [
      {
        "i": "urn:i",
        "p": { "@id": "urn:p", "@container": "@index", "@index": "i" }
      },
      { "i": null }
    ],
    "p": { "x": { "@id": "urn:n" } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "urn:p": [ { "@id": "urn:n" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(custom_index_term_control) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "i": "urn:i",
      "p": { "@id": "urn:p", "@container": "@index", "@index": "i" }
    },
    "p": { "x": { "@id": "urn:n" } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "urn:p": [
        { "@id": "urn:n", "urn:i": [ { "@value": "x" } ] }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(null_redefined_index_term_graph_container) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": [
      {
        "i": "urn:i",
        "p": {
          "@id": "urn:p",
          "@container": [ "@graph", "@index" ],
          "@index": "i"
        }
      },
      { "i": null }
    ],
    "p": { "x": { "@id": "urn:n" } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "urn:p": [
        { "@graph": [ { "@id": "urn:n" } ] }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(malformed_identifier_preserved_with_base) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@id": "bad%zz",
    "urn:p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "bad%zz",
      "urn:p": [ { "@value": "v" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input, "https://example.com/", {}),
            expected);
}

TEST(malformed_coerced_identifier_preserved_with_base) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "p": { "@id": "urn:p", "@type": "@id" } },
    "p": "bad%zz"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "urn:p": [ { "@id": "bad%zz" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input, "https://example.com/", {}),
            expected);
}

TEST(indexed_set_accepts_index_metadata) {
  const auto input = sourcemeta::core::parse_json(R"({
    "urn:p": { "@set": [ "x" ], "@index": "i" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "urn:p": [ { "@value": "x" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(indexed_set_accepts_index_metadata_in_1_0) {
  const auto input = sourcemeta::core::parse_json(R"({
    "urn:p": { "@set": [ "x" ], "@index": "i" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "urn:p": [ { "@value": "x" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(
                input, "", {}, sourcemeta::core::JSONLDVersion::V1_0),
            expected);
}

TEST(aliased_indexed_set_accepts_index_metadata) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "s": "@set", "i": "@index" },
    "urn:p": { "s": [ "x" ], "i": "i" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "urn:p": [ { "@value": "x" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(included_null_array_member_is_dropped) {
  const auto input = sourcemeta::core::parse_json(R"({
    "urn:p": "v",
    "@included": [ null ]
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "urn:p": [ { "@value": "v" } ],
      "@included": []
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// JSON-LD 1.1 API Section 4.2 steps 16.1 to 16.3 resolve the prefix of a
// compact IRI by defining that prefix's own term first, so a context that
// spells the dependent term before its prefix gives the same result as one that
// spells them the other way round
TEST(context_defines_a_compact_iri_term_before_its_prefix) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "ex:foo": { "@container": "@set" },
      "ex": "http://example.com/"
    },
    "ex:foo": "x"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/foo": [ { "@value": "x" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(context_defines_a_compact_iri_term_after_its_prefix) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "ex": "http://example.com/",
      "ex:foo": { "@container": "@set" }
    },
    "ex:foo": "x"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/foo": [ { "@value": "x" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// The same dependency, with the dependent term given as a string rather than as
// a definition object
TEST(context_defines_a_compact_iri_string_term_before_its_prefix) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "bar": "ex:foo",
      "ex": "http://example.com/"
    },
    "bar": "x"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/foo": [ { "@value": "x" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// JSON-LD 1.1 API Section 5.2 step 6 resolves a compact IRI through a term for
// its prefix, and with no such term the value is handed back as it was
// written, which the mapping check accepts because a scheme stands in front of
// it (JSON-LD 1.1 API Section 4.2.2 step 14.2.3)
TEST(context_defines_a_compact_iri_term_whose_prefix_has_no_term) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "bar": "ex:foo" },
    "bar": "x"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "ex:foo": [ { "@value": "x" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// A term that maps to itself and carries a slash is not a prefix of itself, so
// resolving it stops rather than recurring, and a vocabulary is what turns the
// relative reference it is left holding into an IRI (JSON-LD 1.1 API Section
// 4.2.2 step 16.2)
TEST(context_defines_a_self_referential_term_holding_a_slash) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "@vocab": "http://example.com/", "foo/bar": "foo/bar" },
    "foo/bar": "x"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/foo/bar": [ { "@value": "x" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// JSON-LD 1.1 API Section 5.2 step 4 leaves a prefix of a single
// underscore alone, so the term stands for the blank node it spells
TEST(a_self_referential_blank_node_term) {
  const auto input = sourcemeta::core::parse_json(
      R"({ "@context": { "_:b": "_:b" }, "_:b": "v" })");

  const auto expected =
      sourcemeta::core::parse_json(R"([ { "_:b": [ { "@value": "v" } ] } ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// A suffix beginning with two slashes belongs to an absolute IRI rather
// than to a compact one, so no prefix is looked up
TEST(a_self_referential_term_whose_suffix_opens_an_authority) {
  const auto input = sourcemeta::core::parse_json(
      R"({ "@context": { "http://x": "http://x" }, "http://x": "v" })");

  const auto expected = sourcemeta::core::parse_json(
      R"([ { "http://x": [ { "@value": "v" } ] } ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// A prefix the same context defines later is created on demand, so the
// order the two are written in does not matter
TEST(a_self_referential_compact_term_defined_after_its_prefix) {
  const auto input = sourcemeta::core::parse_json(
      R"({
    "@context": { "foo:bar": "foo:bar", "foo": "http://example.com/" },
    "foo:bar": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(
      R"([ { "http://example.com/bar": [ { "@value": "v" } ] } ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// With nothing defining the prefix the term keeps the IRI it already
// spells
TEST(a_self_referential_compact_term_with_no_prefix_definition) {
  const auto input = sourcemeta::core::parse_json(
      R"({ "@context": { "foo:bar": "foo:bar" }, "foo:bar": "v" })");

  const auto expected = sourcemeta::core::parse_json(
      R"([ { "foo:bar": [ { "@value": "v" } ] } ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// A colon in first position leaves no prefix, so the term is not IRI like
// and its mapping is not held to expanding onto itself
TEST(a_term_whose_mapping_begins_with_a_colon) {
  const auto input = sourcemeta::core::parse_json(
      R"({ "@context": { ":bar": "http://example.com/x" }, ":bar": "v" })");

  const auto expected = sourcemeta::core::parse_json(
      R"([ { "http://example.com/x": [ { "@value": "v" } ] } ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// A colon in first or last position leaves the term short of the IRI form,
// so it is not held to expanding onto its own mapping
TEST(a_term_opening_with_a_colon_given_an_explicit_identifier) {
  const auto input = sourcemeta::core::parse_json(
      R"({
    "@context": { ":bar": { "@id": "http://example.com/x" } },
    ":bar": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(
      R"([ { "http://example.com/x": [ { "@value": "v" } ] } ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(a_term_closing_with_a_colon_given_an_explicit_identifier) {
  const auto input = sourcemeta::core::parse_json(
      R"({
    "@context": { "foo:": { "@id": "http://example.com/x" } },
    "foo:": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(
      R"([ { "http://example.com/x": [ { "@value": "v" } ] } ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// A prefix of a single underscore is left alone, so the term keeps the
// blank node it already spells
TEST(a_blank_node_term_defined_without_an_identifier) {
  const auto input = sourcemeta::core::parse_json(
      R"({ "@context": { "_:b": { "@type": "@id" } }, "_:b": "http://x/y" })");

  const auto expected = sourcemeta::core::parse_json(
      R"([ { "_:b": [ { "@id": "http://x/y" } ] } ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// JSON-LD 1.1 API Section 4.2 step 14.2.2 has a processor warn and return
// for an identifier that only looks like a keyword, which leaves the term
// with no mapping to expand against
TEST(an_identifier_with_the_form_of_a_keyword_retires_the_term) {
  const auto input = sourcemeta::core::parse_json(
      R"({ "@context": { "t": { "@id": "@foo" } }, "t": "v" })");

  const auto expected = sourcemeta::core::parse_json(R"([ ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// Step 15.3 leaves a reverse value that looks like a keyword alone in the
// same way
TEST(a_reverse_mapping_with_the_form_of_a_keyword_retires_the_term) {
  const auto input = sourcemeta::core::parse_json(
      R"({
    "@context": { "t": { "@reverse": "@foo" } },
    "t": { "@id": "http://x/y" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([ ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// JSON-LD 1.1 API Section 5.3.3 step 2 expands a value typed as vocab through
// IRI expansion, which yields nothing for a value that only looks like a
// keyword
TEST(a_vocab_typed_value_with_the_form_of_a_keyword) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "t": { "@id": "http://x/t", "@type": "@vocab" } },
    "t": "@foo"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://x/t": [ { "@id": null } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// A scalar standing alone is no node object, so expansion yields nothing
TEST(a_document_that_is_only_a_scalar) {
  const auto input = sourcemeta::core::parse_json(R"("hello")");

  const auto expected = sourcemeta::core::parse_json(R"([ ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// JSON-LD 1.1 API Section 5.1 drops a result that is a map with only an
// identifier, and one with nothing at all, since neither says anything
TEST(node_with_only_an_identifier_expands_to_nothing) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@id": "http://example.com/a"
  })");
  EXPECT_EQ(sourcemeta::core::jsonld_expand(input),
            sourcemeta::core::parse_json("[]"));
}

TEST(graph_holding_an_empty_node_expands_to_nothing) {
  const auto input = sourcemeta::core::parse_json(R"({ "@graph": {} })");
  EXPECT_EQ(sourcemeta::core::jsonld_expand(input),
            sourcemeta::core::parse_json("[]"));
}

// JSON-LD 1.0 has no list of lists, and a term that wraps its value in a list
// reaches that shape as soon as what it wraps is a list of its own
TEST(list_container_in_1_0_wrapping_a_scalar) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "p": { "@id": "urn:p", "@container": "@list" } },
    "p": "x"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "urn:p": [ { "@list": [ { "@value": "x" } ] } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(
                input, "", {}, sourcemeta::core::JSONLDVersion::V1_0),
            expected);
}

TEST(list_container_in_1_0_wrapping_a_list_object) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "p": { "@id": "urn:p", "@container": "@list" } },
    "p": [ { "@list": [ "x" ] } ]
  })");

  try {
    [[maybe_unused]] const auto result{sourcemeta::core::jsonld_expand(
        input, "", {}, sourcemeta::core::JSONLDVersion::V1_0)};
    FAIL();
  } catch (const sourcemeta::core::JSONLDError &error) {
    EXPECT_EQ(std::string{error.what()}, "List of lists");
  }
}

// JSON-LD 1.1 Section 4.1.8 has `@direction` reset the base direction when it
// is null, so one context undoes what an earlier one set rather than leaving
// the direction on every string it governs
TEST(context_base_direction_carries_onto_a_string) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "@direction": "ltr" },
    "http://example.com/p": "x"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@value": "x", "@direction": "ltr" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(context_base_direction_reset_to_null_undoes_an_earlier_one) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": [ { "@direction": "ltr" }, { "@direction": null } ],
    "http://example.com/p": "x"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@value": "x" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// That section writes `@version` as the number 1.1, so a value of another
// kind entirely names no processing mode this reads
TEST(context_version_that_is_an_integer) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "@version": 1 },
    "http://example.com/p": "x"
  })");

  try {
    [[maybe_unused]] const auto result{sourcemeta::core::jsonld_expand(input)};
    FAIL();
  } catch (const sourcemeta::core::JSONLDError &error) {
    EXPECT_EQ(std::string{error.what()}, "Invalid @version value");
  }
}

// JSON-LD 1.1 API Section 5.1.2 step 18 nulls a map holding only a
// language, and a language beside an index is no such map, so it stays the
// way jsonld.js keeps it
TEST(value_object_with_a_language_and_an_index_but_no_value_is_kept) {
  const auto input = sourcemeta::core::parse_json(R"({
    "http://example.com/p": { "@language": "en", "@index": "i" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [ { "@index": "i", "@language": "en" } ]
    }
  ])");
  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(value_object_with_a_language_and_an_identifier_is_kept) {
  const auto input = sourcemeta::core::parse_json(R"({
    "http://example.com/p": { "@language": "en", "@id": "http://example.org/a" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "@id": "http://example.org/a", "@language": "en" }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// A property-scoped context lifts the protection of the terms it redefines
// while it is being read, and what it lifted is put back whether reading it
// settles or refuses
TEST(property_scoped_context_that_cannot_be_read) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": { "@id": "urn:p", "@context": { "@version": 1 } }
    },
    "p": { "http://example.com/q": "x" }
  })");

  try {
    [[maybe_unused]] const auto result{sourcemeta::core::jsonld_expand(input)};
    FAIL();
  } catch (const sourcemeta::core::JSONLDError &error) {
    EXPECT_EQ(std::string{error.what()}, "Invalid scoped context");
  }
}

// JSON-LD 1.1 API Section 5.1.2 step 13 adds nothing to the result for a
// keyword it has no handler for, so one reached through an alias in property
// position carries no expanded value of its own
TEST(aliased_keyword_without_a_handler_adds_nothing) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "none": "@none", "p": "http://example.com/p" },
    "none": "ignored",
    "p": "kept"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@value": "kept" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// JSON-LD 1.1 API Section 5.1.2 drops a result that carries nothing but an
// identifier, since there is nothing said about the node it names
TEST(object_of_only_an_identifier_expands_to_nothing) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@id": "http://example.com/a"
  })");
  const auto expected = sourcemeta::core::parse_json("[]");
  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(free_floating_node_reference_in_graph_is_dropped) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@graph": { "@id": "http://example.com/bar" }
  })");

  const auto expected = sourcemeta::core::parse_json("[]");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(empty_object_in_graph_is_dropped) {
  const auto input = sourcemeta::core::parse_json(R"({ "@graph": {} })");

  const auto expected = sourcemeta::core::parse_json("[]");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(free_floating_node_reference_in_set_is_dropped) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@set": { "@id": "http://example.com/bar" }
  })");
  const auto expected = sourcemeta::core::parse_json("[]");
  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(shorthand_term_definition_with_keyword_form_is_ignored) {
  // A term definition whose IRI is not a keyword but carries the shape of one
  // is abandoned rather than refused, and a processor should say so (JSON-LD
  // 1.1 API Section 4.2.2)
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "term": "@unknown" },
    "http://example.com/p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(expanded_term_definition_with_keyword_form_id_is_ignored) {
  // The same holds when the shape arrives through an expanded term definition
  // rather than through a string (JSON-LD 1.1 API Section 4.2.2)
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "term": { "@id": "@unknown" } },
    "http://example.com/p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(term_with_keyword_form_definition_does_not_expand_its_key) {
  // The term is left undefined, so a key naming it is dropped rather than
  // expanded through a definition that was never made
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "term": "@unknown" },
    "term": "v"
  })");

  const auto expected = sourcemeta::core::parse_json("[]");
  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(nest_object_with_a_keyword_form_key_carries_no_value_entry) {
  // A nested property must not carry a value entry, and the keys are weighed
  // after expansion, so one shaped like a keyword without being one settles
  // nothing and the nest stands (JSON-LD 1.1 API Section 5.1.2)
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "@vocab": "http://example.com/" },
    "@nest": [ { "@unknown": "x" } ]
  })");

  const auto expected = sourcemeta::core::parse_json("[]");
  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(list_of_lists_under_1_0_reports_past_a_keyword_form_key) {
  // JSON-LD 1.0 refuses a list inside a list, and naming the member it refuses
  // means weighing every key of that member, a key shaped like a keyword
  // without being one included (JSON-LD 1.0 API Section 7.1)
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "@vocab": "http://example.com/",
      "p": { "@id": "http://example.com/p", "@container": "@list" }
    },
    "p": [ { "@list": [ "a" ], "@unknown": 1 } ]
  })");

  try {
    sourcemeta::core::jsonld_expand(input, "", {},
                                    sourcemeta::core::JSONLDVersion::V1_0);
    FAIL();
  } catch (const sourcemeta::core::JSONLDError &error) {
    EXPECT_STREQ(error.what(), "List of lists");
  }
}

TEST(invalid_value_object_reports_past_a_keyword_form_key) {
  // Naming the entry that spoils a value object means weighing every key of
  // that object, since a keyword may arrive under an alias, and one shaped
  // like a keyword without being one is passed over (JSON-LD 1.1 Section 9.16)
  const auto input = sourcemeta::core::parse_json(R"({
    "http://example.com/p": {
      "@value": "v",
      "@graph": 1,
      "@unknown": 2
    }
  })");

  try {
    sourcemeta::core::jsonld_expand(input);
    FAIL();
  } catch (const sourcemeta::core::JSONLDError &error) {
    EXPECT_STREQ(error.what(), "Invalid value object");
  }
}

TEST(context_only_keywords_as_document_keys_are_dropped) {
  // A keyword belongs to a context rather than to a node object, so a key
  // naming one carries nothing into expanded form while still being weighed
  // as a keyword (JSON-LD 1.1 API Section 5.1.2)
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "@vocab": "http://example.com/" },
    "@base": "x",
    "@container": "x",
    "@import": "x",
    "@prefix": "x",
    "@propagate": "x",
    "@protected": "x",
    "@version": "x",
    "p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(a_typed_term_definition_passes_over_its_language) {
  // A language mapping is read only where the term definition carries no type
  // of its own, so a typed term leaves the language aside rather than refusing
  // it (JSON-LD 1.1 API Section 4.2.2)
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": {
        "@id": "http://example.com/p",
        "@type": "http://example.com/T",
        "@language": "en"
      }
    },
    "p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "@value": "v", "@type": "http://example.com/T" }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(a_typed_term_definition_passes_over_its_direction) {
  // The same holds for a base direction, which only ever applies to a value
  // the term has not already given a type (JSON-LD 1.1 API Section 4.2.2)
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": {
        "@id": "http://example.com/p",
        "@type": "http://example.com/T",
        "@direction": "ltr"
      }
    },
    "p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "@value": "v", "@type": "http://example.com/T" }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(graph_id_container_keeps_an_identifier_the_value_already_carries) {
  // The map key names the graph, but only where the graph has not named
  // itself already (JSON-LD 1.1 API Section 5.1.2)
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "g": {
        "@id": "http://example.com/g",
        "@container": [ "@graph", "@id" ]
      }
    },
    "g": {
      "http://example.com/key": {
        "@id": "http://example.com/explicit",
        "@graph": [ { "http://example.com/p": "v" } ]
      }
    }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/g": [
        {
          "@graph": [
            { "http://example.com/p": [ { "@value": "v" } ] }
          ],
          "@id": "http://example.com/explicit"
        }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(graph_index_container_keeps_an_index_the_value_already_carries) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "g": {
        "@id": "http://example.com/g",
        "@container": [ "@graph", "@index" ]
      }
    },
    "g": {
      "one": {
        "@index": "other",
        "@graph": [ { "http://example.com/p": "v" } ]
      }
    }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/g": [
        {
          "@graph": [
            { "http://example.com/p": [ { "@value": "v" } ] }
          ],
          "@index": "other"
        }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(index_container_with_a_keyword_form_key) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": { "@id": "http://example.com/p", "@container": "@index" }
    },
    "p": { "@unknown": "v" }
  })");

  // The label an index map keys by is weighed by expanding it, which yields
  // nothing for a label shaped like a keyword, so the label itself stands
  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [ { "@value": "v", "@index": "@unknown" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(language_container_with_a_keyword_form_key) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": { "@id": "http://example.com/p", "@container": "@language" }
    },
    "p": { "@unknown": "v" }
  })");

  // A language map keys by language tag, and one shaped like a keyword is
  // weighed the same way before standing as the tag itself
  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [ { "@value": "v", "@language": "@unknown" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(list_container_under_the_1_0_processing_mode_without_a_nested_list) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": { "@id": "http://example.com/p", "@container": "@list" }
    },
    "p": [ "x", "y" ]
  })");

  // JSON-LD 1.0 refuses a list inside a list, so every member of a list
  // container is weighed against that, and a list of plain values stands
  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "@list": [ { "@value": "x" }, { "@value": "y" } ] }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(
                input, "", {}, sourcemeta::core::JSONLDVersion::V1_0),
            expected);
}

TEST(an_expand_context_handed_over_wrapped_in_a_context_entry) {
  // The context to expand against may arrive as the document that carries it
  const auto input = sourcemeta::core::parse_json(R"({ "p": "v" })");
  const auto expand_context = sourcemeta::core::parse_json(R"({
    "@context": { "p": "http://example.com/p" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input, expand_context), expected);
}

TEST(a_term_that_declares_a_language_gives_it_to_the_value) {
  // A term may supply the language every value under it carries (JSON-LD 1.1
  // API Section 5.3.2)
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": { "@id": "http://example.com/p", "@language": "en" }
    },
    "p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [ { "@value": "v", "@language": "en" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(a_term_that_declares_a_direction_gives_it_to_the_value) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": { "@id": "http://example.com/p", "@direction": "ltr" }
    },
    "p": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [ { "@value": "v", "@direction": "ltr" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(reverse_with_keyword_form_is_left_alone) {
  // "If the value associated with the @reverse entry is not a keyword, but has
  // the form of a keyword, return" (JSON-LD 1.1 API Section 4.2.2 step 15.3),
  // so the term is abandoned rather than refused
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "p": { "@reverse": "@unknown" } },
    "http://example.com/q": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/q": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(an_identifier_type_mapping_stands_under_the_1_0_processing_mode) {
  // Only the JSON and none type mappings arrived with 1.1, so the earlier mode
  // refuses those two and leaves every other type mapping standing (JSON-LD
  // 1.1 API Section 4.2.2)
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "a": { "@id": "http://example.com/a", "@type": "@id" }
    },
    "a": "http://example.com/target"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/a": [ { "@id": "http://example.com/target" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(
                input, "", {}, sourcemeta::core::JSONLDVersion::V1_0),
            expected);
}

TEST(list_container_over_a_null_value_carries_nothing) {
  // A list container gathers the value it is handed into a list object, and a
  // value that expanded to nothing has nothing to gather (JSON-LD 1.1 API
  // Section 5.1.2)
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": { "@id": "http://example.com/p", "@container": "@list" }
    },
    "p": null
  })");

  const auto expected = sourcemeta::core::parse_json("[]");
  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(self_referential_compact_iri_term_over_a_retired_prefix) {
  // A term that maps onto itself resolves through its own prefix, and a prefix
  // that was retired maps to nothing, leaving the term standing as written
  // (JSON-LD 1.1 API Section 4.2.2)
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "foo": null, "foo:bar": "foo:bar" },
    "foo:bar": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "foo:bar": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(a_root_set_object_collapses_to_nothing_in_1_0) {
  // A set object hands its members to the position it stands in, and at the
  // top of a document that position carries no property, so the scalar it
  // holds is free floating and dropped
  const auto input = sourcemeta::core::parse_json(R"({ "@set": [ "a" ] })");

  const auto expected = sourcemeta::core::parse_json("[]");
  EXPECT_EQ(sourcemeta::core::jsonld_expand(
                input, "", {}, sourcemeta::core::JSONLDVersion::V1_0),
            expected);
}

TEST(both_reverse_forms_on_one_node_merge_into_one_map) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "rev": { "@reverse": "http://example.com/r" } },
    "@id": "http://example.com/s",
    "@reverse": { "http://example.com/q": [ { "@id": "http://example.com/a" } ] },
    "rev": { "@id": "http://example.com/b" }
  })");
  // Both forms reach the same reverse map, and the one already standing there
  // is carried forward rather than replaced
  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/s",
      "@reverse": {
        "http://example.com/q": [ { "@id": "http://example.com/a" } ],
        "http://example.com/r": [ { "@id": "http://example.com/b" } ]
      }
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(identifier_map_inside_a_type_scoped_context) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "Foo": {
        "@id": "http://example.com/Foo",
        "@context": {
          "idmap": { "@id": "http://example.com/p", "@container": "@id" }
        }
      }
    },
    "@type": "Foo",
    "idmap": { "http://example.com/x": { "http://example.com/q": "v" } }
  })");
  // An identifier map reads its keys against the context that preceded the
  // type-scoped one, and the map term itself came from that scoped context
  // (JSON-LD 1.1 API Section 5.1.2 step 13.8.3.1)
  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@type": [ "http://example.com/Foo" ],
      "http://example.com/p": [
        {
          "http://example.com/q": [ { "@value": "v" } ],
          "@id": "http://example.com/x"
        }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(identifier_map_over_a_scalar_yields_an_identified_value_object) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "idmap": { "@id": "http://example.com/p", "@container": "@id" }
    },
    "idmap": { "http://example.com/x": "hello" }
  })");
  // An identifier map takes node objects, and a scalar is not one, so this
  // stands outside what the grammar admits (JSON-LD 1.1 Section 9.11). No
  // error covers it, and the step that adds the identifier asks only whether
  // one is already there, so a scalar expands to a value object and is handed
  // an identifier the grammar does not allow it to carry, which no later step
  // revisits (JSON-LD 1.1 API Section 5.1.2 step 13.8.3.7.4, JSON-LD 1.1
  // Section 4.5)
  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "@value": "hello", "@id": "http://example.com/x" }
      ]
    }
  ])");

  const auto result{sourcemeta::core::jsonld_expand(input)};
  EXPECT_EQ(result, expected);
  EXPECT_FALSE(sourcemeta::core::jsonld_is_expanded(result));
}

TEST(included_holding_an_empty_set_carries_an_empty_block) {
  // A set object hands over the members it holds, and an empty one hands over
  // none, so the block is there with nothing in it and no member of it can be
  // anything other than a node object (JSON-LD 1.1 API Section 5.1.2 step
  // 13.4.7)
  const auto input =
      sourcemeta::core::parse_json(R"({ "@included": { "@set": [] } })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "@included": [] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(a_set_object_under_a_plain_term_in_1_0) {
  // JSON-LD 1.0 refuses a list among the items a list collects, so the items a
  // set hands over are weighed against the term above them, and a term that
  // collects nothing into a list leaves them as they are (JSON-LD 1.0 API
  // Expansion Algorithm step 3.2)
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "p": "http://example.com/p" },
    "p": { "@set": [ "a" ] }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/p": [ { "@value": "a" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(
                input, "", {}, sourcemeta::core::JSONLDVersion::V1_0),
            expected);
}

TEST(a_type_map_string_value_becomes_a_node_reference) {
  // A type map admits a string in place of a node object, which stands for the
  // node that string names, so it becomes a reference and the key it stood
  // under is added as its type (JSON-LD 1.1 Section 9.12)
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "typemap": { "@id": "http://example.com/p", "@container": "@type" }
    },
    "typemap": { "http://example.com/T": "str" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/p": [
        { "@id": "str", "@type": [ "http://example.com/T" ] }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(an_identifier_mapping_over_a_retired_prefix) {
  // An identifier mapping written as a compact IRI resolves through its
  // prefix, and a prefix that was retired maps to nothing, so the mapping
  // stands as written (JSON-LD 1.1 API Section 4.2.2 step 16)
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "foo": null, "term": { "@id": "foo:bar" } },
    "term": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "foo:bar": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(a_compact_iri_term_name_over_a_retired_prefix) {
  // A term named as a compact IRI and given no identifier of its own resolves
  // through its prefix, and a prefix that was retired maps to nothing, so the
  // name stands as written (JSON-LD 1.1 API Section 4.2.2 step 16)
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "foo": null, "foo:bar": { "@container": "@set" } },
    "foo:bar": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "foo:bar": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(a_prefix_flag_on_a_term_that_gave_up_its_identifier) {
  // A term may be marked usable as a prefix and still name nothing, and the
  // check that a prefix names no keyword has nothing to weigh then, so the
  // compact IRI written against it stands as it is (JSON-LD 1.1 API Section
  // 4.2.2 step 24)
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "foo": { "@id": null, "@prefix": true } },
    "foo:bar": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "foo:bar": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(an_import_inside_a_remote_context_reports_against_the_reference) {
  // A context reached by reference already stands in for a document the input
  // does not spell out, so an import nested inside it keeps that reference as
  // what its entries report against rather than naming the import

  const auto input = sourcemeta::core::parse_json(R"({
    "@context": "https://example.com/remote",
    "x": "vx",
    "y": "vy"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/x": [ { "@value": "vx" } ],
      "http://example.com/y": [ { "@value": "vy" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(
                input, "",
                [](const sourcemeta::core::JSON::StringView identifier)
                    -> std::optional<sourcemeta::core::JSON> {
                  if (identifier == "https://example.com/remote") {
                    return sourcemeta::core::parse_json(R"({
                      "@context": {
                        "@import": "https://example.com/imported",
                        "x": "http://example.com/x"
                      }
                    })");
                  }

                  if (identifier == "https://example.com/imported") {
                    return sourcemeta::core::parse_json(
                        R"({ "@context": { "y": "http://example.com/y" } })");
                  }

                  return std::nullopt;
                }),
            expected);
}

TEST(an_array_among_the_items_of_a_list_flattens_into_it) {
  // An array standing among the items a list collects hands its members over
  // to the list rather than nesting inside it (JSON-LD 1.1 API Section 5.1.2)
  const auto input = sourcemeta::core::parse_json(
      R"({ "@context": { "p": "http://e/p" }, "p": { "@list": [ [ "a" ] ] } })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://e/p": [ { "@list": [ { "@value": "a" } ] } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(two_reverse_mapped_terms_merge_into_one_reverse_map) {
  // Two terms carrying a reverse mapping each contribute to the one reverse
  // map the node holds, rather than the second replacing the first
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "0rev": { "@reverse": "http://e/r" },
      "rev2": { "@reverse": "http://e/r2" }
    },
    "@id": "http://e/s",
    "0rev": { "@id": "http://e/b" },
    "rev2": { "@id": "http://e/c" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://e/s",
      "@reverse": {
        "http://e/r": [ { "@id": "http://e/b" } ],
        "http://e/r2": [ { "@id": "http://e/c" } ]
      }
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(an_identifier_mapping_parting_from_its_term_stands_in_1_0) {
  // The step above arrived with 1.1, so standing in for a 1.0 processor means
  // withholding it and letting the mapping stand (JSON-LD 1.0 API Section 6.2)
  const auto input = sourcemeta::core::parse_json(
      R"({ "@context": { "a": null, "a:b": { "@id": "http://e/x" } },
           "a:b": "v" })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://e/x": [ { "@value": "v" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(
                input, "", {}, sourcemeta::core::JSONLDVersion::V1_0),
            expected);
}

TEST(a_set_object_under_a_list_container_is_gathered_into_a_list) {
  // A set object hands its members over as an array, which is no list object,
  // so the container gathers them into one (JSON-LD 1.1 API Section 5.1.2)
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "p": { "@id": "http://e/p", "@container": "@list" } },
    "p": { "@set": [ "a", "b" ] }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://e/p": [
        { "@list": [ { "@value": "a" }, { "@value": "b" } ] }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// The prefix flag of a simple term is inferred inside the step taking an
// identifier spelled differently from the term, so a term standing on its
// own spelling never becomes a prefix and a name leaning on it goes through
// the vocabulary whole (JSON-LD 1.1 API Section 4.2.2 steps 14 and 14.5)
TEST(a_self_referential_term_ending_in_a_delimiter_is_not_a_prefix) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "@vocab": "http://example.com/", "self#": "self#" },
    "self#:a": "x"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/self#:a": [ { "@value": "x" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(an_explicitly_mapped_term_ending_in_a_delimiter_is_a_prefix) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "named#": "http://example.com/named#" },
    "named#:a": "y"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/named#a": [ { "@value": "y" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// The inference asks for a term carrying neither a colon nor a slash, so a
// slash term spelled onto its own expansion expands fine and still infers no
// prefix flag (JSON-LD 1.1 API Section 4.2.2 step 14.5)
TEST(an_explicitly_mapped_slash_term_is_not_a_prefix) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "@vocab": "http://example.com/",
      "a/b": "http://example.com/a/b"
    },
    "a/b": "x"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/a/b": [ { "@value": "x" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// A colon closing a term still counts as "a colon (:) anywhere after the
// first character", so the term derives its mapping from its own spelling,
// an empty suffix leaving the scheme alone (JSON-LD 1.1 API Section 4.2.2
// step 15)
TEST(a_term_closing_with_a_colon_maps_to_itself) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "foo:": { "@type": "@id" } },
    "foo:": "https://example.com/n"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "foo:": [ { "@id": "https://example.com/n" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(a_term_closing_with_a_colon_keeps_its_shorthand_mapping) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "foo:": "foo:" },
    "foo:": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "foo:": [ { "@value": "v" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// The empty suffix rides on the prefix mapping, so the term resolves to the
// prefix IRI itself
TEST(a_term_closing_with_a_colon_leans_on_its_prefix) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "foo": "http://example.com/", "foo:": { "@type": "@id" } },
    "foo:": "https://example.com/n"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/": [ { "@id": "https://example.com/n" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// The colon step stands before the vocabulary one, so a vocabulary does not
// capture a term closing with a colon
TEST(a_term_closing_with_a_colon_escapes_the_vocabulary) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "@vocab": "http://vocab.example/", "foo:": { "@type": "@id" } },
    "foo:": "https://example.com/n"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "foo:": [ { "@id": "https://example.com/n" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// A term opening with a colon leans on no prefix, so under a vocabulary it
// re-expands onto the vocabulary IRI and a mapping naming that spot stands
TEST(a_term_opening_with_a_colon_expands_onto_the_vocabulary) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "@vocab": "http://example.com/",
      ":a:b": { "@id": "http://example.com/:a:b" }
    },
    ":a:b": "v"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/:a:b": [ { "@value": "v" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(a_self_referential_term_opening_with_a_colon_rides_the_vocabulary) {
  // A colon opening the term is no compact IRI divider: the step reads "a
  // colon (:) at any position other than as the first character", so the
  // term resolves through the vocabulary like any colon-free one (JSON-LD
  // 1.1 API Section 4.2.2 step 13)
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "@vocab": "http://v/", ":foo": ":foo" },
    ":foo": "x"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://v/:foo": [ { "@value": "x" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(a_self_referential_term_opening_with_a_colon_and_carrying_another) {
  // As above: a second colon standing past the opening one still makes no
  // compact IRI of the term and no IRI either, so the vocabulary carries
  // the whole term
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "@vocab": "http://v/", ":a:b": ":a:b" },
    ":a:b": "x"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://v/:a:b": [ { "@value": "x" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(context_defines_a_term_mapping_to_a_blank_node) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "bar": "_:b0" },
    "bar": "x"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "_:b0": [ { "@value": "x" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(context_defines_a_term_whose_mapping_ends_at_its_colon) {
  // A scheme followed by nothing is still an IRI, which jsonld.js likewise
  // accepts as a term mapping
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "bar": "ex:" },
    "bar": "x"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "ex:": [ { "@value": "x" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(context_defines_an_identified_compact_iri_term_before_its_prefix) {
  // The consistency step settles the term and re-expands it "using local
  // context, and defined" (JSON-LD 1.1 API Section 4.2.2), so the prefix is
  // made from the local context even when its entry comes later
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "ex:foo": { "@id": "http://example.com/foo" },
      "ex": "http://example.com/"
    },
    "ex:foo": "x"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/foo": [ { "@value": "x" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(context_defines_an_identified_compact_iri_term_after_its_prefix) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "ex": "http://example.com/",
      "ex:foo": { "@id": "http://example.com/foo" }
    },
    "ex:foo": "x"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/foo": [ { "@value": "x" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(context_restates_a_compact_iri_term_mapping_before_its_prefix) {
  // The same consistency step, met through a string definition naming the
  // IRI the term expands to
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "ex:foo": "http://example.com/foo",
      "ex": "http://example.com/"
    },
    "ex:foo": "x"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/foo": [ { "@value": "x" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(context_restates_a_compact_iri_term_mapping_after_its_prefix) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "ex": "http://example.com/",
      "ex:foo": "http://example.com/foo"
    },
    "ex:foo": "x"
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    { "http://example.com/foo": [ { "@value": "x" } ] }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(an_index_naming_the_defining_term_resolves_through_its_prefix) {
  // The term is marked defined once its IRI mapping settles, so the @index
  // validation expanding a compact IRI that names the defining term reads
  // the settled state through its prefix rather than restarting the term
  // definition as a cycle (JSON-LD 1.1 API Section 4.2.2 step 21.2)
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "ex": "http://e/",
      "ex:p": {
        "@id": "http://e/p",
        "@container": "@index",
        "@index": "ex:p"
      }
    },
    "ex:p": { "k": { "urn:q": "v" } }
  })");

  const auto result{sourcemeta::core::jsonld_expand(input)};
  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://e/p": [
        {
          "urn:q": [ { "@value": "v" } ],
          "http://e/p": [ { "@value": "k" } ]
        }
      ]
    }
  ])");
  EXPECT_EQ(result, expected);
}

// A map of only doubly reversed properties contributes forward properties
// alone, so the node gains no reverse entry for it and a later aliased entry
// is free to make one
TEST(a_reverse_map_of_only_twice_reversed_properties_does_not_collide) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "alias": "@reverse",
      "rev": { "@reverse": "http://example.com/x" }
    },
    "@id": "http://example.com/subject",
    "@reverse": { "rev": { "@id": "http://example.com/object" } },
    "alias": { "http://example.com/q": { "@id": "http://example.com/other" } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@id": "http://example.com/subject",
      "http://example.com/x": [ { "@id": "http://example.com/object" } ],
      "@reverse": {
        "http://example.com/q": [ { "@id": "http://example.com/other" } ]
      }
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(graph_id_container_names_a_keyword_form_key_null) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "g": {
        "@id": "http://example.com/g",
        "@container": [ "@graph", "@id" ]
      }
    },
    "g": {
      "@unknown": { "http://example.com/p": "v" }
    }
  })");

  // The name comes out of expanding the key, and a key shaped like a keyword
  // expands to null, which is what the step adds, the way the official suite
  // keeps a null identifier in expanded form (JSON-LD 1.1 API Section 5.1.2,
  // suite entry #t0122). Like that entry's output, the result is correct
  // expansion output yet not a valid expanded document, which the validator
  // rejects
  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/g": [
        {
          "@graph": [
            { "http://example.com/p": [ { "@value": "v" } ] }
          ],
          "@id": null
        }
      ]
    }
  ])");

  const auto result{sourcemeta::core::jsonld_expand(input)};
  EXPECT_EQ(result, expected);
  EXPECT_FALSE(sourcemeta::core::jsonld_is_expanded(result));
}

TEST(id_container_names_a_keyword_form_key_null) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "m": { "@id": "http://example.com/m", "@container": "@id" }
    },
    "m": {
      "@unknown": { "http://example.com/p": "v" }
    }
  })");

  // As above, outside any graph wrapping: the member takes the null
  // identifier the key expanded to
  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/m": [
        {
          "http://example.com/p": [ { "@value": "v" } ],
          "@id": null
        }
      ]
    }
  ])");

  const auto result{sourcemeta::core::jsonld_expand(input)};
  EXPECT_EQ(result, expected);
  EXPECT_FALSE(sourcemeta::core::jsonld_is_expanded(result));
}

// A map with an @graph entry in the company of any other property is a node
// object rather than a graph object, so the container wraps it whole and the
// key lands on the wrapper, leaving what the node said untouched
TEST(property_indexed_graph_container_wraps_a_node_carrying_its_own_data) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "@version": 1.1,
      "i": "urn:i",
      "p": {
        "@id": "urn:p",
        "@container": [ "@graph", "@index" ],
        "@index": "i"
      }
    },
    "p": {
      "x": { "@graph": { "@id": "urn:n", "urn:q": "y" }, "i": "own" }
    }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "urn:p": [
        {
          "@graph": [
            {
              "@graph": [ { "@id": "urn:n", "urn:q": [ { "@value": "y" } ] } ],
              "urn:i": [ { "@value": "own" } ]
            }
          ],
          "urn:i": [ { "@value": "x" } ]
        }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(a_type_map_key_parts_from_the_enclosing_type_scoped_context) {
  // The container context the keys resolve against is the previous context,
  // so a mapping the enclosing type-scoped context laid over the key falls
  // away with the rest of the type-scoped definitions: the key reads
  // urn:outer, the way both jsonld.js and the editor's Ruby implementation
  // expand it, while the member's own entries part from the type-scoped
  // mapping the same way
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "K": "urn:outer",
      "name": "urn:outer-name",
      "p": { "@id": "urn:p", "@container": "@type" },
      "T": {
        "@id": "urn:T",
        "@context": { "K": "urn:inner", "name": "urn:inner-name" }
      }
    },
    "@type": "T",
    "p": { "K": { "name": "v" } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@type": [ "urn:T" ],
      "urn:p": [
        {
          "urn:outer-name": [ { "@value": "v" } ],
          "@type": [ "urn:outer" ]
        }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(a_type_map_string_stays_a_value_when_the_map_context_lost_the_term) {
  // A string stands for a node reference only while the property keeps an
  // identifier-coerced definition in the map context: a property the
  // type-scoped context alone defined is gone once the map cleared it, so
  // its string takes plain value expansion and the expanded index joins as
  // the type, the way both jsonld.js and the editor's Ruby implementation
  // expand it through "map context as active context, key as active
  // property" (JSON-LD 1.1 API Section 5.1.2 step 13.8.3.6)
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "T": {
        "@id": "urn:T",
        "@context": { "p": { "@id": "urn:p", "@container": "@type" } }
      }
    },
    "@type": "T",
    "p": { "urn:Key": "urn:n" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@type": [ "urn:T" ],
      "urn:p": [
        { "@value": "urn:n", "@type": [ "urn:Key" ] }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(a_type_map_string_stays_a_value_under_an_uncoerced_map_term) {
  // The map context holds the property as a plain term with no coercion, so
  // its string takes plain value expansion even though the type-scoped
  // definition that carries the container coerces to the identifier, the
  // way jsonld.js expands it
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": "urn:p",
      "T": {
        "@id": "urn:T",
        "@context": { "p": { "@id": "urn:p", "@container": "@type" } }
      }
    },
    "@type": "T",
    "p": { "urn:Key": "urn:n" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@type": [ "urn:T" ],
      "urn:p": [
        { "@value": "urn:n", "@type": [ "urn:Key" ] }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(a_type_map_string_takes_the_map_terms_datatype_coercion) {
  // The map context coerces the property to a datatype rather than the
  // identifier, so its string expands to a typed value and the expanded
  // index joins ahead of the datatype, the way jsonld.js expands it
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "p": { "@id": "urn:p", "@type": "urn:dt" },
      "T": {
        "@id": "urn:T",
        "@context": { "p": { "@id": "urn:p", "@container": "@type" } }
      }
    },
    "@type": "T",
    "p": { "urn:Key": "urn:n" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@type": [ "urn:T" ],
      "urn:p": [
        { "@value": "urn:n", "@type": [ "urn:Key", "urn:dt" ] }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(a_type_map_key_redefined_by_its_own_scoped_context_keeps_its_mapping) {
  // The key's scoped context governs the entry's values alone: the key
  // expands under the container context, here the enclosing context whose
  // mapping names urn:T, the way the editor's Ruby implementation reads
  // "Initialize expanded index to the result of IRI expanding index"
  // (JSON-LD 1.1 API Section 5.1.2 step 13.8.3.4). jsonld.js layers the
  // scoped context over the key first and reads urn:inner, a reading
  // neither the spec text nor the Ruby implementation shares
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "T": {
        "@id": "urn:T",
        "@context": { "T": "urn:inner", "q": "urn:scoped-q" }
      },
      "p": { "@id": "urn:p", "@container": "@type" }
    },
    "p": { "T": { "q": "v" } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "urn:p": [
        {
          "urn:scoped-q": [ { "@value": "v" } ],
          "@type": [ "urn:T" ]
        }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(a_type_map_key_without_a_scoped_context_restores_the_outer_context) {
  // A type map hands its members the previous context whether or not the
  // key layers a scope of its own on top: "If container mapping includes
  // @id or @type, initialize map context to the previous context from
  // active context if it exists" (JSON-LD 1.1 API Section 5.1.2 step
  // 13.8.3), so the member parts from the enclosing type-scoped mapping
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": {
      "name": "urn:outer",
      "p": { "@id": "urn:p", "@container": "@type" },
      "T": { "@id": "urn:T", "@context": { "name": "urn:inner" } }
    },
    "@type": "T",
    "p": { "urn:Key": { "name": "value" } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "@type": [ "urn:T" ],
      "urn:p": [
        {
          "@type": [ "urn:Key" ],
          "urn:outer": [ { "@value": "value" } ]
        }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(a_graph_index_term_redefined_as_a_graph_alias_prepends_the_reference) {
  // The index property re-expands against the context in force where the
  // member expands, so a later context aliasing it onto the graph keyword
  // lands the expanded index among the members already gathered, which the
  // step keeps: "an array consisting of re-expanded index followed by the
  // existing values" (JSON-LD 1.1 API Section 5.1.2 step 13.8.3.7.2)
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": [
      {
        "g": "urn:g",
        "p": {
          "@id": "urn:p",
          "@container": [ "@graph", "@index" ],
          "@index": "g"
        }
      },
      { "g": "@graph" }
    ],
    "p": { "k": { "@id": "urn:a", "urn:q": "v" } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "urn:p": [
        {
          "@graph": [
            { "@id": "k" },
            { "@id": "urn:a", "urn:q": [ { "@value": "v" } ] }
          ]
        }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(a_graph_index_term_redefined_as_a_graph_alias_with_a_keyword_form_key) {
  // As above, with a key of keyword form, which identifier expansion
  // answers nothing for, leaving a null reference among the members the
  // way jsonld.js does
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": [
      {
        "g": "urn:g",
        "p": {
          "@id": "urn:p",
          "@container": [ "@graph", "@index" ],
          "@index": "g"
        }
      },
      { "g": "@graph" }
    ],
    "p": { "@kw": { "@id": "urn:a", "urn:q": "v" } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "urn:p": [
        {
          "@graph": [
            { "@id": null },
            { "@id": "urn:a", "urn:q": [ { "@value": "v" } ] }
          ]
        }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(an_index_term_redefined_as_an_identifier_alias_joins_the_identifier) {
  // An index property aliased onto the identifier keyword takes the bare
  // IRI expansion of the key, and the identifier the member already names
  // joins the array rather than being read as one, the way jsonld.js
  // prepends onto an existing scalar (JSON-LD 1.1 API Section 5.1.2 steps
  // 13.8.3.7.1 and 13.8.3.7.2)
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": [
      {
        "prop": "urn:prop",
        "p": { "@id": "urn:p", "@container": "@index", "@index": "prop" }
      },
      { "prop": "@id" }
    ],
    "p": { "i": { "@id": "urn:child" } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "urn:p": [
        { "@id": [ "i", "urn:child" ] }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(an_index_term_redefined_as_an_identifier_alias_with_a_keyword_form_key) {
  // As above, with a key of keyword form, which identifier expansion
  // answers nothing for, leaving a null the way jsonld.js does
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": [
      {
        "prop": "urn:prop",
        "p": { "@id": "urn:p", "@container": "@index", "@index": "prop" }
      },
      { "prop": "@id" }
    ],
    "p": { "@kw": { "urn:q": "v" } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "urn:p": [
        { "urn:q": [ { "@value": "v" } ], "@id": [ null ] }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(an_index_term_redefined_as_an_index_alias_keeps_the_key_as_written) {
  // A property standing for any other keyword keeps the key as written
  // rather than expanding it as a value, the way jsonld.js withholds value
  // expansion from keyword values (JSON-LD 1.1 API Section 5.3.2)
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": [
      {
        "prop": "urn:prop",
        "p": { "@id": "urn:p", "@container": "@index", "@index": "prop" }
      },
      { "prop": "@index" }
    ],
    "p": { "i": { "@id": "urn:child" } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "urn:p": [
        { "@id": "urn:child", "@index": [ "i" ] }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(an_index_term_redefined_as_a_type_alias_prepends_the_key) {
  // A property aliased onto the type keyword takes the vocabulary expansion
  // of the key and prepends it to the types the member already names, the
  // way jsonld.js expands a value whose property stands for the type
  // keyword (JSON-LD 1.1 API Section 5.3.2)
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": [
      {
        "prop": "urn:prop",
        "p": { "@id": "urn:p", "@container": "@index", "@index": "prop" }
      },
      { "prop": "@type" }
    ],
    "p": { "i": { "@type": "urn:T" } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "urn:p": [
        { "@type": [ "i", "urn:T" ] }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(an_index_term_redefined_as_a_graph_alias_adds_a_node_reference) {
  // A property aliased onto the graph keyword takes the identifier
  // expansion a graph entry asks for, a node reference the way jsonld.js
  // re-expands the index there, in an index container as in a graph one
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": [
      {
        "prop": "urn:prop",
        "p": { "@id": "urn:p", "@container": "@index", "@index": "prop" }
      },
      { "prop": "@graph" }
    ],
    "p": { "i": { "urn:q": "v" } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "urn:p": [
        { "urn:q": [ { "@value": "v" } ], "@graph": [ { "@id": "i" } ] }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(a_graph_index_term_redefined_as_an_identifier_alias_names_the_wrapper) {
  // In a graph container, the aliased index lands on the graph wrapper, so
  // an identifier alias names the graph with the bare IRI expansion of the
  // key (JSON-LD 1.1 API Section 5.1.2 step 13.8.3.7.2)
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": [
      {
        "prop": "urn:prop",
        "p": {
          "@id": "urn:p",
          "@container": [ "@graph", "@index" ],
          "@index": "prop"
        }
      },
      { "prop": "@id" }
    ],
    "p": { "i": { "urn:q": "v" } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "urn:p": [
        {
          "@graph": [ { "urn:q": [ { "@value": "v" } ] } ],
          "@id": [ "i" ]
        }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(a_graph_index_term_redefined_as_an_identifier_alias_joins_the_graph_name) {
  // As above, with a member that already arrives as a named graph, whose
  // name joins the array rather than being read as one, the way jsonld.js
  // prepends onto an existing scalar (JSON-LD 1.1 API Section 5.1.2 step
  // 13.8.3.7.2)
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": [
      {
        "prop": "urn:prop",
        "p": {
          "@id": "urn:p",
          "@container": [ "@graph", "@index" ],
          "@index": "prop"
        }
      },
      { "prop": "@id" }
    ],
    "p": { "i": { "@graph": { "urn:q": "v" }, "@id": "urn:g" } }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "urn:p": [
        {
          "@graph": [ { "urn:q": [ { "@value": "v" } ] } ],
          "@id": [ "i", "urn:g" ]
        }
      ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

// An empty array under a term coerced to a JSON literal is the literal
// itself, not an absence of values, so it survives the round trip whole
TEST(an_empty_array_under_a_json_coerced_term_is_the_value) {
  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "p": { "@id": "urn:p", "@type": "@json" } },
    "p": []
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "urn:p": [ { "@value": [], "@type": "@json" } ]
    }
  ])");

  EXPECT_EQ(sourcemeta::core::jsonld_expand(input), expected);
}

TEST(a_scoped_import_reaching_a_second_document_applies_it) {
  // A scoped context may import another document outright, and a chain that
  // ends is no cycle, so the terms the second document defines apply to the
  // values of the term that imported them

  const auto input = sourcemeta::core::parse_json(R"({
    "@context": { "@import": "https://example.com/outer" },
    "term": { "other": "v" }
  })");

  const auto expected = sourcemeta::core::parse_json(R"([
    {
      "http://example.com/term": [
        { "http://example.com/other": [ { "@value": "v" } ] }
      ]
    }
  ])");

  EXPECT_EQ(
      sourcemeta::core::jsonld_expand(
          input, "",
          [](const sourcemeta::core::JSON::StringView identifier)
              -> std::optional<sourcemeta::core::JSON> {
            if (identifier == "https://example.com/outer") {
              return sourcemeta::core::parse_json(R"({
                "@context": {
                  "term": {
                    "@id": "http://example.com/term",
                    "@context": {
                      "@import": "https://example.com/inner"
                    }
                  }
                }
              })");
            }

            if (identifier == "https://example.com/inner") {
              return sourcemeta::core::parse_json(
                  R"({ "@context": { "other": "http://example.com/other" } })");
            }

            return std::nullopt;
          }),
      expected);
}
