#include <sourcemeta/core/json.h>
#include <sourcemeta/core/test.h>
#include <sourcemeta/core/yaml.h>

#include <cstdint>    // std::uint64_t
#include <filesystem> // std::filesystem
#include <sstream>    // std::ostringstream, std::istringstream
#include <string>     // std::string, std::char_traits

static auto stringify(const sourcemeta::core::JSON &document,
                      const sourcemeta::core::YAMLRoundTrip &metadata)
    -> std::string {
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, metadata);
  return stream.str();
}

static auto roundtrip(const std::string &input) -> std::string {
  sourcemeta::core::YAMLRoundTrip metadata;
  const auto document{sourcemeta::core::parse_yaml(input, metadata)};
  return stringify(document, metadata);
}

static auto roundtrip_value(const std::string &input)
    -> sourcemeta::core::JSON {
  sourcemeta::core::YAMLRoundTrip metadata;
  const auto document{sourcemeta::core::parse_yaml(input, metadata)};
  return sourcemeta::core::parse_yaml(stringify(document, metadata));
}

static auto roundtrip_stream(const std::string &input) -> std::string {
  std::istringstream stream{input};
  std::ostringstream output;
  while (stream.peek() != std::char_traits<char>::eof()) {
    sourcemeta::core::YAMLRoundTrip metadata;
    const auto document{sourcemeta::core::parse_yaml(stream, metadata)};
    sourcemeta::core::stringify_yaml(document, output, metadata);
  }

  return output.str();
}

TEST(read_file_with_roundtrip) {
  sourcemeta::core::YAMLRoundTrip metadata;
  const auto document{sourcemeta::core::read_yaml(
      std::filesystem::path{STUBS_PATH} / "test_1.yaml", metadata)};
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.at("foo"), sourcemeta::core::JSON{"bar"});
  EXPECT_EQ(stringify(document, metadata), "foo: bar\nbaz: 2\n");
}

TEST(read_file_with_roundtrip_and_callback) {
  sourcemeta::core::YAMLRoundTrip metadata;
  sourcemeta::core::JSON document{nullptr};
  std::size_t events{0};
  sourcemeta::core::read_yaml(
      std::filesystem::path{STUBS_PATH} / "test_1.yaml", metadata, document,
      [&events](const sourcemeta::core::JSON::ParsePhase,
                const sourcemeta::core::JSON::Type, const std::uint64_t,
                const std::uint64_t, const sourcemeta::core::JSON::ParseContext,
                const std::size_t,
                const sourcemeta::core::JSON::String &) { events += 1; });
  EXPECT_EQ(document.at("baz"), sourcemeta::core::JSON{2});
  EXPECT_EQ(events, 6);
  EXPECT_EQ(stringify(document, metadata), "foo: bar\nbaz: 2\n");
}

TEST(read_file_with_roundtrip_rejects_trailing_documents) {
  sourcemeta::core::YAMLRoundTrip metadata;
  try {
    sourcemeta::core::read_yaml(std::filesystem::path{STUBS_PATH} /
                                    "multi_document_objects.yaml",
                                metadata);
    FAIL();
  } catch (const sourcemeta::core::YAMLFileParseError &error) {
    EXPECT_EQ(error.path(), std::filesystem::path{STUBS_PATH} /
                                "multi_document_objects.yaml");
  } catch (...) {
    FAIL();
  }
}

TEST(read_file_with_roundtrip_carries_the_path_on_failure) {
  sourcemeta::core::YAMLRoundTrip metadata;
  try {
    sourcemeta::core::read_yaml(
        std::filesystem::path{STUBS_PATH} / "invalid.yaml", metadata);
    FAIL();
  } catch (const sourcemeta::core::YAMLFileParseError &error) {
    EXPECT_EQ(error.path(), std::filesystem::path{STUBS_PATH} / "invalid.yaml");
  } catch (...) {
    FAIL();
  }
}

TEST(stringify_with_an_explicit_indentation) {
  const auto document{
      sourcemeta::core::parse_yaml("foo:\n  bar:\n    baz: 1\n")};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, 4);
  EXPECT_EQ(stream.str(), "foo:\n    bar:\n        baz: 1\n");
}

TEST(stringify_with_the_default_indentation) {
  const auto document{
      sourcemeta::core::parse_yaml("foo:\n  bar:\n    baz: 1\n")};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "foo:\n  bar:\n    baz: 1\n");
}

TEST(reordering_past_an_anchor_drops_the_unused_anchor) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{
      sourcemeta::core::parse_yaml("defs:\n  name: &name\n    type: string\n"
                                   "props:\n  first: *name\n",
                                   metadata)};
  document.reorder(
      [](const auto &left, const auto &right) { return left > right; });
  EXPECT_EQ(stringify(document, metadata),
            "props:\n  first:\n    type: string\n"
            "defs:\n  name:\n    type: string\n");
}

TEST(reordering_that_leaves_an_anchor_first_keeps_the_alias) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{
      sourcemeta::core::parse_yaml("defs:\n  name: &name\n    type: string\n"
                                   "props:\n  first: *name\n",
                                   metadata)};
  document.reorder(
      [](const auto &left, const auto &right) { return left < right; });
  EXPECT_EQ(stringify(document, metadata),
            "defs:\n  name: &name\n    type: string\n"
            "props:\n  first: *name\n");
}

TEST(an_anchor_with_no_alias_at_all_is_kept) {
  const std::string input{"defs:\n  name: &name\n    type: string\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(stringify_with_a_zero_indentation) {
  const auto document{sourcemeta::core::parse_yaml("foo:\n  bar: 1\n")};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, 0);
  EXPECT_EQ(stream.str(), "foo:\n bar: 1\n");
}

TEST(read_file_with_roundtrip_rejects_documents_after_an_end_marker) {
  sourcemeta::core::YAMLRoundTrip metadata;
  try {
    sourcemeta::core::read_yaml(std::filesystem::path{STUBS_PATH} /
                                    "end_marker_documents.yaml",
                                metadata);
    FAIL();
  } catch (const sourcemeta::core::YAMLFileParseError &error) {
    EXPECT_EQ(error.path(),
              std::filesystem::path{STUBS_PATH} / "end_marker_documents.yaml");
  } catch (...) {
    FAIL();
  }
}

TEST(read_file_with_roundtrip_rejects_a_later_document_after_a_directive) {
  sourcemeta::core::YAMLRoundTrip metadata;
  try {
    sourcemeta::core::read_yaml(std::filesystem::path{STUBS_PATH} /
                                    "multi_document_tag_directive.yaml",
                                metadata);
    FAIL();
  } catch (const sourcemeta::core::YAMLFileParseError &error) {
    EXPECT_EQ(error.path(), std::filesystem::path{STUBS_PATH} /
                                "multi_document_tag_directive.yaml");
  } catch (...) {
    FAIL();
  }
}

TEST(read_file_with_roundtrip_keeps_trailing_comments) {
  sourcemeta::core::YAMLRoundTrip metadata;
  const auto document{sourcemeta::core::read_yaml(
      std::filesystem::path{STUBS_PATH} / "trailing_comment.yaml", metadata)};
  EXPECT_EQ(document.at("foo"), sourcemeta::core::JSON{"bar"});
  EXPECT_EQ(stringify(document, metadata), "foo: bar\n# trailing\n");
}

TEST(stringify_with_roundtrip_and_an_indentation_override) {
  sourcemeta::core::YAMLRoundTrip metadata;
  const auto document{
      sourcemeta::core::parse_yaml("# lead\nfoo:\n  bar: 1\n", metadata)};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, metadata, 4);
  EXPECT_EQ(stream.str(), "# lead\nfoo:\n    bar: 1\n");
}

TEST(stringify_with_roundtrip_keeps_the_document_width_by_default) {
  sourcemeta::core::YAMLRoundTrip metadata;
  const auto document{
      sourcemeta::core::parse_yaml("foo:\n    bar: 1\n", metadata)};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, metadata);
  EXPECT_EQ(stream.str(), "foo:\n    bar: 1\n");
}

TEST(stringify_with_roundtrip_leaves_the_metadata_alone) {
  sourcemeta::core::YAMLRoundTrip metadata;
  const auto document{
      sourcemeta::core::parse_yaml("foo:\n  bar: 1\n", metadata)};
  std::ostringstream overridden;
  sourcemeta::core::stringify_yaml(document, overridden, metadata, 4);
  std::ostringstream plain;
  sourcemeta::core::stringify_yaml(document, plain, metadata);
  EXPECT_EQ(overridden.str(), "foo:\n    bar: 1\n");
  EXPECT_EQ(plain.str(), "foo:\n  bar: 1\n");
}

TEST(stringify_with_roundtrip_and_a_zero_indentation) {
  sourcemeta::core::YAMLRoundTrip metadata;
  const auto document{
      sourcemeta::core::parse_yaml("foo:\n  bar: 1\n", metadata)};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, metadata, 0);
  EXPECT_EQ(stream.str(), "foo:\n bar: 1\n");
}

TEST(roundtrip_records_the_width_of_the_first_nesting_level) {
  sourcemeta::core::YAMLRoundTrip metadata;
  const auto document{
      sourcemeta::core::parse_yaml("foo:\n    bar: 1\n", metadata)};
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(metadata.indent_width, 4);
}

TEST(stringify_with_roundtrip_and_a_zero_width_in_the_metadata) {
  sourcemeta::core::YAMLRoundTrip metadata;
  const auto document{
      sourcemeta::core::parse_yaml("foo:\n  bar: 1\n", metadata)};
  metadata.indent_width = 0;
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, metadata);
  EXPECT_EQ(stream.str(), "foo:\n bar: 1\n");
}

TEST(block_mapping_simple) {
  const std::string input{R"YAML(foo: bar
baz: qux
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_mapping_nested) {
  const std::string input{R"YAML(foo:
  bar: baz
  qux: 1
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_sequence_simple) {
  const std::string input{R"YAML(- one
- two
- three
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_of_mappings) {
  const std::string input{R"YAML(- foo: bar
  baz: qux
- hello: world
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mapping_with_sequence) {
  const std::string input{R"YAML(foo:
  - one
  - two
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(deeply_nested) {
  const std::string input{R"YAML(a:
  b:
    c:
      d: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_of_sequences) {
  const std::string input{R"YAML(- - a
  - b
- - c
  - d
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mixed_types_in_mapping) {
  const std::string input{R"YAML(name: app
count: 3
enabled: true
null_val: null
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(kubernetes_like) {
  const std::string input{R"YAML(apiVersion: v1
kind: Service
metadata:
  name: my-service
  labels:
    app: my-app
spec:
  selector:
    app: my-app
  ports:
    - protocol: TCP
      port: 80
      targetPort: 9376
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(github_actions_like) {
  const std::string input{R"YAML(name: CI
on:
  push:
    branches:
      - main
jobs:
  build:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - name: Build
        run: make build
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_sequence_at_the_parent_indentation) {
  const std::string input{"foo:\n- a\n- b\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(nested_block_sequence_at_the_parent_indentation) {
  const std::string input{"spec:\n  ports:\n  - port: 80\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_sequence_indentation_differing_per_key) {
  const std::string input{"a:\n- 1\nb:\n  - 2\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_sequence_of_mappings_at_the_parent_indentation) {
  const std::string input{"items:\n- name: one\n  size: 1\n- name: two\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_sequence_at_the_parent_indentation_with_comments) {
  const std::string input{"foo:\n# one\n- a\n# two\n- b\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(kubernetes_like_at_the_parent_indentation) {
  const std::string input{R"YAML(spec:
  containers:
  - name: app
    ports:
    - containerPort: 80
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(byte_order_mark) {
  const std::string input{"\xEF\xBB\xBF"
                          "foo: bar\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(carriage_return_line_breaks) {
  const std::string input{"foo: bar\r\nbaz: qux\r\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(carriage_return_line_breaks_in_a_block_scalar) {
  const std::string input{"foo: |\r\n  one\r\n  two\r\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(carriage_return_line_breaks_with_comments) {
  const std::string input{"# lead\r\nfoo: bar # side\r\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(carriage_return_line_breaks_in_a_sequence) {
  const std::string input{"items:\r\n  - one\r\n  - two\r\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(byte_order_mark_with_carriage_return_line_breaks) {
  const std::string input{"\xEF\xBB\xBF"
                          "foo: bar\r\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_of_mappings_at_a_four_space_indentation) {
  const std::string input{R"YAML(product:
    - sku: BL394D
      quantity: 4
    - sku: BL4438H
      quantity: 1
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(nested_mapping_at_a_four_space_indentation) {
  const std::string input{R"YAML(bill-to:
    given: Chris
    address:
        city: Royal Oak
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_scalar_at_a_four_space_indentation) {
  const std::string input{R"YAML(address:
    lines: |
        458 Walkman Dr.
        Suite #292
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_scalar_at_the_document_root_followed_by_a_comment) {
  const std::string input{"|\n  one\n  two\n# trailing\n"};
  EXPECT_EQ(roundtrip_value(input), sourcemeta::core::JSON{"one\ntwo\n"});
}

TEST(block_scalar_with_an_indentation_indicator_in_a_sequence) {
  const std::string input{"- |1\n  explicit\n"};
  EXPECT_EQ(roundtrip_value(input).at(0),
            sourcemeta::core::JSON{" explicit\n"});
}

TEST(block_scalar_with_an_indentation_indicator_under_a_key) {
  const std::string input{"folded: >1\n value\n"};
  EXPECT_EQ(roundtrip_value(input).at("folded"),
            sourcemeta::core::JSON{"value\n"});
}

TEST(root_block_scalar_indicator_follows_its_new_column) {
  const std::string input{"|1\n  foo\n"};
  EXPECT_EQ(roundtrip(input), "|3\n    foo\n");
  EXPECT_EQ(roundtrip_value(input), sourcemeta::core::JSON{"  foo\n"});
}

TEST(root_folded_scalar_indicator_follows_its_new_column) {
  const std::string input{">1\n  foo\n"};
  EXPECT_EQ(roundtrip(input), ">3\n    foo\n");
  EXPECT_EQ(roundtrip_value(input), sourcemeta::core::JSON{"  foo\n"});
}

TEST(nested_sequence_block_scalar_indicator_follows_its_new_column) {
  const std::string input{"a:\n  - |1\n     foo\n"};
  EXPECT_EQ(roundtrip(input), "a:\n  - |2\n      foo\n");
  EXPECT_EQ(roundtrip_value(input).at("a").at(0),
            sourcemeta::core::JSON{"  foo\n"});
}

TEST(tag_on_an_empty_mapping_value_before_another_key) {
  const std::string input{"foo: !Custom\nbar: baz\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(tag_on_an_empty_sequence_item_before_another_item) {
  const std::string input{"- !Custom\n- foo\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(tag_on_an_implicit_null_in_a_flow_mapping) {
  const std::string input{"a: {foo: !Custom}\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_between_a_directive_and_the_document_start) {
  const std::string input{"%YAML 1.2\n# note\n---\nfoo: bar\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_before_a_directive) {
  const std::string input{"# note\n%YAML 1.2\n---\nfoo: bar\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_between_two_directives) {
  const std::string input{
      "%YAML 1.2\n# note\n%TAG !e! tag:example.com,2000:\n---\nfoo: bar\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(multi_document_stream) {
  const std::string input{"foo: bar\n---\nbaz: qux\n"};
  EXPECT_EQ(roundtrip_stream(input), input);
}

TEST(multi_document_stream_with_end_markers) {
  const std::string input{"foo: bar\n...\n---\nbaz: qux\n"};
  EXPECT_EQ(roundtrip_stream(input), input);
}

TEST(multi_document_stream_with_comments) {
  const std::string input{"# one\nfoo: bar\n---\n# two\nbaz: qux\n"};
  EXPECT_EQ(roundtrip_stream(input), input);
}

TEST(multi_document_stream_with_an_empty_document) {
  const std::string input{"Document\n---\n# Empty\n...\n%YAML 1.2\n---\n"
                          "matches %: 20\n"};
  EXPECT_EQ(roundtrip_stream(input), input);
}

TEST(multi_document_stream_with_directives) {
  const std::string input{
      "%YAML 1.2\n---\nfoo: bar\n...\n%YAML 1.2\n---\nbaz: qux\n"};
  EXPECT_EQ(roundtrip_stream(input), input);
}

TEST(multi_document_stream_with_scalars) {
  const std::string input{"one\n---\ntwo\n---\nthree\n"};
  EXPECT_EQ(roundtrip_stream(input), input);
}

TEST(multi_document_stream_preserving_styles) {
  const std::string input{
      "foo: |\n  block\n---\nbar: [ 1, 2 ]\n---\nbaz: !Custom value\n"};
  EXPECT_EQ(roundtrip_stream(input), input);
}

TEST(document_start_comment_after_root_properties) {
  const std::string input{"--- !Custom # note\nfoo: bar\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(multi_document_stream_of_empty_documents) {
  const std::string input{"---\n---\n"};
  EXPECT_EQ(roundtrip_stream(input), input);
}

TEST(multi_document_stream_with_a_comment_introducing_the_next_document) {
  const std::string input{
      "# one\nfoo\n...\n# two\n%TAG ! tag:example.com,2000:\n---\nbar\n"};
  EXPECT_EQ(roundtrip_stream(input), input);
}

TEST(multi_document_stream_is_written_the_same_way_twice) {
  const std::string input{
      "# one\nfoo\n...\n# two\n%TAG ! tag:example.com,2000:\n---\nbar\n"};
  EXPECT_EQ(roundtrip_stream(roundtrip_stream(input)), input);
}

TEST(string_tag_on_an_empty_mapping_value_before_another_key) {
  const std::string input{"foo: !!str\nbar: baz\n"};
  EXPECT_EQ(roundtrip(input), "foo: !!str \"\"\nbar: baz\n");
  EXPECT_EQ(roundtrip_value(input).at("foo"), sourcemeta::core::JSON{""});
}

TEST(multi_document_stream_with_an_empty_document_and_a_comment) {
  const std::string input{"---\n# note\n---\nfoo\n"};
  EXPECT_EQ(roundtrip_stream(input), input);
}

TEST(multi_document_stream_with_an_empty_document_and_comments) {
  const std::string input{"---\n# one\n# two\n---\nfoo\n"};
  EXPECT_EQ(roundtrip_stream(input), input);
}

TEST(multi_document_stream_keeps_the_line_endings_of_each_document) {
  const std::string input{"foo: bar\r\n---\nbaz: qux\n"};
  EXPECT_EQ(roundtrip_stream(input), input);
}

TEST(multi_document_stream_keeps_later_carriage_return_line_endings) {
  const std::string input{"foo: bar\n---\r\nbaz: qux\r\n"};
  EXPECT_EQ(roundtrip_stream(input), input);
}

TEST(single_quoted_value) {
  const std::string input{R"YAML(foo: 'bar'
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_value) {
  const std::string input{R"YAML(foo: "bar"
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mixed_scalar_styles) {
  const std::string input{R"YAML(plain: hello
single: 'world'
double: "!"
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_quoted_in_sequence) {
  const std::string input{R"YAML(- 'one'
- 'two'
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_in_sequence) {
  const std::string input{R"YAML(- "one"
- "two"
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(literal_block_scalar) {
  const std::string input{R"YAML(foo: |
  hello
  world
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(literal_block_strip) {
  const std::string input{R"YAML(foo: |-
  hello
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(literal_block_keep) {
  const std::string input{R"YAML(foo: |+
  hello

)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(folded_block_scalar) {
  const std::string input{R"YAML(foo: >
  hello
  world
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(folded_block_strip) {
  const std::string input{R"YAML(foo: >-
  hello
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(folded_block_keep) {
  const std::string input{R"YAML(foo: >+
  hello

)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(literal_block_multiline) {
  const std::string input{R"YAML(description: |
  This is a
  multi-line
  description
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(folded_block_multiline) {
  const std::string input{R"YAML(description: >
  This is a
  multi-line
  description
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_quoted_empty) {
  const std::string input{R"YAML(foo: ''
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_empty) {
  const std::string input{R"YAML(foo: ""
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_quoted_with_special_chars) {
  const std::string input{R"YAML(foo: 'bar: baz'
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_with_escapes) {
  const std::string input{"foo: \"hello\\nworld\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_quoted_number_string) {
  const std::string input{R"YAML(port: '8080'
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_boolean_string) {
  const std::string input{R"YAML(flag: "true"
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping) {
  const std::string input{R"YAML(foo: {bar: baz, qux: 1}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence) {
  const std::string input{R"YAML(items: [1, 2, 3]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_padded) {
  const std::string input{"items: [ 1, 2, 3 ]\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_padded) {
  const std::string input{"foo: { bar: baz, qux: 1 }\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_padded_nested_in_flow_mapping) {
  const std::string input{"foo: { bar: [ 1, 2 ] }\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_padded_alongside_an_unpadded_one) {
  const std::string input{"a: [ 1 ]\nb: [2]\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_padded_and_compact) {
  const std::string input{"items: [ 1,2 ]\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_nested_in_block) {
  const std::string input{R"YAML(foo: {bar: baz}
items: [1, 2, 3]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_strings) {
  const std::string input{R"YAML(branches: [main, develop]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(github_actions_with_flow) {
  const std::string input{R"YAML(name: CI
on:
  push:
    branches: [main]
jobs:
  build:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - name: Build
        run: make build
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(directive_yaml_version) {
  const std::string input{"%YAML 1.2\n---\nfoo: bar\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(directive_yaml_version_with_comment) {
  const std::string input{"%YAML 1.2 # the version\n---\nfoo: bar\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(directive_tag_primary_handle) {
  const std::string input{
      "%TAG ! tag:example.com,2000:\n---\nfoo: !thing bar\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(directive_tag_secondary_handle) {
  const std::string input{
      "%TAG !! tag:example.com,2000:\n---\nfoo: !!thing bar\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(directive_tag_named_handle) {
  const std::string input{
      "%TAG !e! tag:example.com,2000:\n---\nfoo: !e!thing bar\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(directive_yaml_and_tag) {
  const std::string input{
      "%YAML 1.2\n%TAG !e! tag:example.com,2000:\n---\nfoo: !e!thing bar\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(directive_reserved) {
  const std::string input{"%FOO bar baz\n---\nfoo: bar\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(explicit_document_start) {
  const std::string input{R"YAML(---
foo: bar
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(explicit_document_end) {
  const std::string input{R"YAML(---
foo: bar
...
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(document_start_with_sequence) {
  const std::string input{R"YAML(---
- one
- two
- three
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mixed_everything) {
  const std::string input{R"YAML(---
name: 'My App'
version: "1.0"
description: |
  A multi-line
  description
items: [1, 2, 3]
nested:
  flow: {a: b}
  block:
    - one
    - two
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_scalar_in_sequence) {
  const std::string input{R"YAML(steps:
  - name: Build
    run: |
      echo hello
      make build
  - name: Test
    run: make test
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(nested_flow_and_block) {
  const std::string input{R"YAML(rules:
  - pattern: "*.cc"
    options: {verbose: true, strict: false}
  - pattern: "*.h"
    options: {verbose: false}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_scalar) {
  const std::string input{R"YAML(foo: &tag value
bar: *tag
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_and_alias_mapping) {
  const std::string input{R"YAML(foo: &anchor
  bar: baz
ref: *anchor
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(multiple_anchors) {
  const std::string input{R"YAML(a: &x 1
b: &y 2
c: *x
d: *y
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_sequence) {
  const std::string input{R"YAML(items: &list
  - one
  - two
ref: *list
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_reused_multiple) {
  const std::string input{R"YAML(a: &val hello
b: *val
c: *val
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_before_mapping) {
  const std::string input{R"YAML(# header comment
foo: bar
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_inline) {
  const std::string input{"foo: bar # inline comment\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_between_keys) {
  const std::string input{R"YAML(foo: bar
# between
baz: qux
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_before_value) {
  const std::string input{R"YAML(foo:
  # comment
  bar: baz
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_before_sequence) {
  const std::string input{R"YAML(# items
- one
- two
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_inline_sequence) {
  const std::string input{"- one # first\n- two # second\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(multiple_comment_lines) {
  const std::string input{R"YAML(# line 1
# line 2
foo: bar
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_at_end) {
  const std::string input{R"YAML(foo: bar
# trailing
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_inline_on_nested_key) {
  const std::string input{"foo: bar # comment\nbaz:\n  qux: 1\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_after_document_start) {
  const std::string input{R"YAML(---
# comment after doc start
foo: bar
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_before_document_start) {
  const std::string input{R"YAML(# comment before doc start
---
foo: bar
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_inline_on_flow_mapping) {
  const std::string input{"foo: {a: 1} # flow comment\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_inline_on_flow_sequence) {
  const std::string input{"items: [1, 2] # list comment\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_last_key_in_mapping) {
  const std::string input{"a: 1\nb: 2 # last\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_with_single_quoted) {
  const std::string input{R"YAML(foo: &tag 'value'
bar: *tag
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_with_double_quoted) {
  const std::string input{"foo: &tag \"value\"\nbar: *tag\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_flow_mapping) {
  const std::string input{R"YAML(defaults: &defs {a: 1, b: 2}
foo: *defs
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_flow_sequence) {
  const std::string input{R"YAML(items: &list [1, 2, 3]
ref: *list
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(literal_block_deeply_nested) {
  const std::string input{R"YAML(outer:
  inner:
    script: |
      line one
      line two
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(folded_block_deeply_nested) {
  const std::string input{R"YAML(outer:
  inner:
    text: >
      line one
      line two
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(literal_block_with_blank_lines) {
  const std::string input{R"YAML(foo: |
  first

  third
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_scalar_followed_by_key) {
  const std::string input{R"YAML(script: |
  echo hello
next: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_in_sequence) {
  const std::string input{R"YAML(- {a: 1}
- {b: 2}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_in_sequence) {
  const std::string input{R"YAML(- [1, 2]
- [3, 4]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mixed_flow_and_block_in_sequence) {
  const std::string input{R"YAML(- name: foo
  tags: [a, b]
- name: bar
  tags: [c, d]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_scalar_plain) {
  const std::string input{"hello\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_scalar_quoted) {
  const std::string input{"'hello'\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_scalar_double_quoted) {
  const std::string input{"\"hello\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_mixed_scalar_styles) {
  const std::string input{R"YAML(- plain
- 'single'
- "double"
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(numeric_key) {
  const std::string input{R"YAML("42": value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(boolean_like_key) {
  const std::string input{R"YAML("true": value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(null_like_key) {
  const std::string input{R"YAML("null": value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(triple_nested_sequence) {
  const std::string input{R"YAML(- - - a
    - b
  - - c
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_between_sequence_items) {
  const std::string input{R"YAML(- one
# between items
- two
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_with_block_scalar) {
  const std::string input{R"YAML(template: &tmpl |
  hello world
ref: *tmpl
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(document_markers_with_comments) {
  const std::string input{R"YAML(# header
---
foo: bar
# footer
...
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(multiple_inline_comments) {
  const std::string input{"a: 1 # first\nb: 2 # second\nc: 3 # third\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_on_alias) {
  const std::string input{"foo: &tag value\nbar: *tag # reuse\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_on_key_with_nested_mapping) {
  const std::string input{R"YAML(foo: # config section
  bar: baz
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_on_key_with_nested_sequence) {
  const std::string input{R"YAML(items: # the list
  - one
  - two
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_with_inline_comment) {
  const std::string input{"foo: &tag value # tagged\nbar: *tag\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_before_nested_sequence_item) {
  const std::string input{R"YAML(items:
  # first item
  - one
  - two
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_on_empty_flow_mapping) {
  const std::string input{"foo: {} # empty\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_on_empty_flow_sequence) {
  const std::string input{"foo: [] # empty\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_between_mapping_entries_in_sequence) {
  const std::string input{R"YAML(- name: foo
  # separator
  value: 1
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(multiple_comments_before_key) {
  const std::string input{R"YAML(# line 1
# line 2
# line 3
foo: bar
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_after_document_start_with_sequence) {
  const std::string input{R"YAML(---
# list follows
- one
- two
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_on_sequence_item_flow_mapping) {
  const std::string input{"- {a: 1} # first\n- {b: 2} # second\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_before_and_inline_same_key) {
  const std::string input{"# before\nfoo: bar # inline\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(deeply_nested_comment) {
  const std::string input{R"YAML(a:
  b:
    # deep comment
    c: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_after_block_scalar) {
  const std::string input{R"YAML(script: |
  echo hello
# next section
next: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_on_anchor_flow_mapping) {
  const std::string input{"defaults: &defs {a: 1} # defaults\nfoo: *defs\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_between_doc_start_and_end) {
  const std::string input{R"YAML(---
foo: bar
# between markers
...
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(multiple_anchors_with_comments) {
  const std::string input{R"YAML(# first anchor
a: &x 1
# second anchor
b: &y 2
c: *x
d: *y
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_on_sequence_with_nested_mappings) {
  const std::string input{R"YAML(# steps
- name: build
  run: make
# next step
- name: test
  run: make test
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(null_value_then_comment_then_key) {
  const std::string input{R"YAML(a: null
# comment
b: 2
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_on_non_first_key_with_nested_mapping) {
  const std::string input{R"YAML(first: 1
second: # nested
  a: 2
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_on_non_first_key_with_nested_sequence) {
  const std::string input{R"YAML(first: 1
second: # list
  - a
  - b
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comments_at_every_nesting_level) {
  const std::string input{R"YAML(# top level
a:
  # level 1
  b:
    # level 2
    c: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_between_sequence_items_nested_mappings) {
  const std::string input{R"YAML(- name: foo
  value: 1
# separator
- name: bar
  value: 2
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_on_sequence_item_scalar) {
  const std::string input{R"YAML(items:
  - one # first
  - two # second
  - three
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_scalar_then_comment_then_block_scalar) {
  const std::string input{R"YAML(a: |
  content1
# between scalars
b: |
  content2
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_null_value_with_comment) {
  const std::string input{R"YAML(# comment before alias
a: &tag value
b: *tag
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_implicit_null) {
  const std::string input{R"YAML(a: &tag
b: *tag
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_in_sequence_with_comments) {
  const std::string input{R"YAML(# first list
- [1, 2]
# second list
- [3, 4]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_then_preceding_comment_same_key_series) {
  const std::string input{
      "a: 1 # on a\n# before b\nb: 2 # on b\n# before c\nc: 3\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_after_flow_in_nested_mapping) {
  const std::string input{R"YAML(outer:
  tags: [a, b] # tag list
  name: foo
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(multiple_null_values_with_comments) {
  const std::string input{R"YAML(a: null
b: null
# comment
c: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_on_nested_mapping_first_key) {
  const std::string input{R"YAML(outer:
  inner: value # the value
  other: 2
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_of_sequences_with_comments) {
  const std::string input{R"YAML(# outer
- - a
  - b
# between
- - c
  - d
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_alias_with_preceding_and_inline_comments) {
  const std::string input{R"YAML(# anchor def
a: &tag value # anchor inline
# alias ref
b: *tag # alias inline
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(deeply_nested_sequence_with_comments) {
  const std::string input{R"YAML(items:
  - sub:
      - deep # inline deep
    name: foo
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_only_before_document_end) {
  const std::string input{R"YAML(---
foo: bar
# only comment
...
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_with_special_yaml_chars) {
  const std::string input{"foo: bar # { } [ ] : - * &\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_after_last_sequence_item_mapping) {
  const std::string input{R"YAML(- name: foo
  value: 1
- name: bar
  value: 2 # last value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_key_null_value_with_inline_comment) {
  const std::string input{"foo: null # empty\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(implicit_null_value) {
  const std::string input{"foo:\nbar: value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(implicit_null_with_inline_comment) {
  const std::string input{"foo: # empty\nbar: value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(explicit_null_value) {
  const std::string input{"foo: null\nbar: value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(implicit_null_multiple) {
  const std::string input{"a:\nb:\nc: value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(kubernetes_like_with_comments) {
  const std::string input{R"YAML(apiVersion: v1 # required
kind: Service
metadata:
  # identifying info
  name: my-service
  labels: # the labels
    app: my-app
spec:
  ports:
    # main port
    - port: 80
      protocol: TCP
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_on_block_mapping_key_path) {
  const std::string input{R"YAML(a: 1
b: # nested via block key
  c: 2
  d: 3
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_on_third_key_nested) {
  const std::string input{R"YAML(a: 1
b: 2
c: # third key nested
  d: 3
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_after_anchor_value) {
  const std::string input{"a: &x 1 # anchored\nb: *x\nc: *x # reused\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_after_nested_flow_sequence_non_first) {
  const std::string input{R"YAML(name: foo
tags: [a, b] # the tags
version: 1
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(preceding_comment_on_second_nested_key) {
  const std::string input{R"YAML(outer:
  a: 1
  # before b
  b: 2
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_on_nested_last_key) {
  const std::string input{R"YAML(outer:
  a: 1
  b: 2 # last nested
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_between_nested_sequences) {
  const std::string input{R"YAML(items:
  - one
  # between
  - two
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_value_in_sequence_with_comment) {
  const std::string input{R"YAML(- name: foo
  config: {debug: true} # cfg
- name: bar
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_value_with_inline_comment) {
  const std::string input{"foo: \"bar\" # quoted\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_quoted_value_with_inline_comment) {
  const std::string input{"foo: 'bar' # quoted\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_scalar_between_commented_keys) {
  const std::string input{R"YAML(# before script
script: |
  echo hello
# before next
next: value # inline
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(three_level_nested_inline_comments) {
  const std::string input{R"YAML(a: # level 0
  b: # level 1
    c: value # level 2
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_between_doc_start_and_mapping) {
  const std::string input{R"YAML(---
# after start
a: 1
# before end
...
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(alias_in_sequence_with_comment) {
  const std::string input{R"YAML(- &item value
- *item # reused
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mixed_comments_and_anchors_realistic) {
  const std::string input{R"YAML(# Database config
database:
  host: localhost # default host
  port: 5432
  credentials: &db_creds
    user: admin
    pass: secret
# Cache config
cache:
  host: localhost
  credentials: *db_creds # reuse db creds
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_item_with_flow_and_block_mixed) {
  const std::string input{R"YAML(- tags: [a, b] # tags
  name: foo
  script: |
    echo hello
# next item
- tags: [c]
  name: bar
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_after_empty_flow_in_nested) {
  const std::string input{R"YAML(outer:
  empty_map: {} # nothing here
  empty_list: [] # also nothing
  real: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_every_key_in_nested) {
  const std::string input{
      "a: 1 # one\nb: 2 # two\nc: 3 # three\nd: 4 # four\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(multiple_preceding_comments_non_first_key) {
  const std::string input{R"YAML(a: 1
# line 1
# line 2
# line 3
b: 2
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_on_sequence_first_item_is_mapping) {
  const std::string input{R"YAML(# first entry
- key: value
  other: 2
# second entry
- key: value2
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_on_mapping_inside_first_seq_item) {
  const std::string input{R"YAML(- a: 1 # on a
- b: 2
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_on_mapping_inside_last_seq_item) {
  const std::string input{R"YAML(- a: 1
- b: 2 # on b
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(two_flow_collections_inline_comments) {
  const std::string input{"a: [1, 2] # first\nb: {x: 1} # second\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_on_alias_in_sequence) {
  const std::string input{R"YAML(- &x hello
- *x # reused
- world
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_between_nested_mapping_keys_deep) {
  const std::string input{R"YAML(a:
  b:
    x: 1
    # between x and y
    y: 2
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_on_deeply_nested_last_key) {
  const std::string input{R"YAML(a:
  b:
    x: 1
    y: 2 # deep last
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(preceding_and_inline_on_every_key) {
  const std::string input{R"YAML(# before a
a: 1 # on a
# before b
b: 2 # on b
# before c
c: 3 # on c
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(nested_mapping_in_sequence_with_flow_and_comment) {
  const std::string input{R"YAML(- name: test
  env: {DEBUG: true} # env vars
  run: make
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_non_first_key_with_comment) {
  const std::string input{R"YAML(name: CI
branches: [main, develop] # tracked
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_nested_mapping_with_comments) {
  const std::string input{R"YAML(defaults: &defs
  # default timeout
  timeout: 30
  retries: 3
job:
  name: build
  settings: *defs # use defaults
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_scalar_keep_with_comment_after) {
  const std::string input{R"YAML(first: |+
  content

# after block
second: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_scalar_strip_with_comment_after) {
  const std::string input{R"YAML(first: |-
  content
# after block
second: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(folded_scalar_then_comment_then_key) {
  const std::string input{R"YAML(text: >
  folded content
# separator
next: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_three_items_comments_between_each) {
  const std::string input{R"YAML(- one
# between 1 and 2
- two
# between 2 and 3
- three
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mapping_value_is_flow_then_nested_mapping) {
  const std::string input{R"YAML(flow: {a: 1} # inline
nested: # section
  b: 2
  c: 3
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(three_keys_middle_has_nested_with_comment) {
  const std::string input{R"YAML(first: 1
second: # has children
  a: 2
  b: 3
third: 4
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_in_mapping_with_preceding_comment) {
  const std::string input{R"YAML(config:
  name: app
  # the items
  items:
    - one
    - two
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(doc_start_comment_then_sequence) {
  const std::string input{R"YAML(# header
---
# after start
- one
- two
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_on_single_key_mapping) {
  const std::string input{"foo: bar # only key\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_special_chars_in_text) {
  const std::string input{
      "foo: bar # contains: colons, [brackets], {braces}\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(nested_flow_mapping_non_first_with_comment) {
  const std::string input{R"YAML(a: 1
b: {x: 1, y: 2} # flow map
c: 3
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(four_level_nesting_with_comment) {
  const std::string input{R"YAML(a:
  b:
    c:
      # deepest
      d: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_item_anchor_then_comment_on_next) {
  const std::string input{R"YAML(- &first one
# between
- two
- *first # alias
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mixed_block_scalars_with_comments) {
  const std::string input{R"YAML(# literal
a: |
  hello
# folded
b: >
  world
# plain
c: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_on_sequence_dash) {
  const std::string input{R"YAML(- # comment
  value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_on_document_start) {
  const std::string input{R"YAML(--- # start comment
key: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(trailing_comment_nested_sequence) {
  const std::string input{R"YAML(items:
  - one
  - two
# trailing
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_on_dash_with_nested_mapping) {
  const std::string input{R"YAML(- # item comment
  key: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_on_dash_with_nested_sequence) {
  const std::string input{R"YAML(- # outer
  - inner
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_on_dash_multiple_items) {
  const std::string input{R"YAML(- # first
  one
- # second
  two
- three
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_on_colon_with_next_line_value) {
  const std::string input{R"YAML(key: # on colon
  value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(document_start_comment_with_post_start_comments) {
  const std::string input{R"YAML(--- # start
# after start
key: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(document_end_inline_comment) {
  const std::string input{R"YAML(---
key: value
... # end
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_sequence_item) {
  const std::string input{R"YAML(- &first one
- &second two
- *first
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_scalar_with_indicator_comment) {
  const std::string input{R"YAML(key: | # block comment
  hello
  world
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_on_dash_first_item_only) {
  const std::string input{R"YAML(- # has comment
  first
- second
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(deeply_nested_comment_on_dash) {
  const std::string input{R"YAML(outer:
  - # nested
    inner: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(alias_with_preceding_comment) {
  const std::string input{R"YAML(a: &tag value
# before alias
b: *tag
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(empty_flow_mapping_with_comment) {
  const std::string input{R"YAML(a: {} # empty
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(empty_flow_sequence_with_comment) {
  const std::string input{R"YAML(a: [] # empty
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(document_start_comment_and_content) {
  const std::string input{R"YAML(--- # doc comment
a: 1
b: 2
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_on_anchor_definition) {
  const std::string input{R"YAML(a: &tag value # on value
b: *tag
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_between_sequence_items_and_mapping) {
  const std::string input{R"YAML(items:
  - one
  # between
  - two
next: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(folded_scalar_with_indicator_comment) {
  const std::string input{R"YAML(key: > # folded comment
  hello
  world
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_on_colon_with_nested_mapping) {
  const std::string input{R"YAML(outer: # on outer
  inner: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_on_colon_with_nested_sequence) {
  const std::string input{R"YAML(items: # on items
  - one
  - two
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_on_colon_with_block_scalar) {
  const std::string input{R"YAML(text: |
  hello
  world
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_on_dash_with_flow_mapping) {
  const std::string input{R"YAML(- # item
  {a: 1}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_on_dash_with_anchor) {
  const std::string input{R"YAML(- # anchored
  &tag value
- *tag
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_on_colon_and_inline_on_value) {
  const std::string input{"key: # on colon\n  value # on value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(strip_chomping_with_comment) {
  const std::string input{R"YAML(key: |- # stripped
  hello
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(keep_chomping_with_comment) {
  const std::string input{R"YAML(key: |+ # kept
  hello
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_with_comment_on_colon) {
  const std::string input{R"YAML(a: # comment
  &tag value
b: *tag
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(multiple_keys_with_colon_comments) {
  const std::string input{R"YAML(a: # first
  1
b: # second
  2
c: 3
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_on_dash_null_item) {
  const std::string input{R"YAML(- # null item
- value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(leading_comment_and_document_start_comment) {
  const std::string input{R"YAML(# leading
--- # start
key: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(document_end_comment_with_trailing) {
  const std::string input{R"YAML(---
key: value
... # end
# trailing
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(pre_end_comment_and_end_comment) {
  const std::string input{R"YAML(---
key: value
# before end
... # end
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_with_escapes_roundtrip) {
  const std::string input{"key: \"hello\\nworld\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_quoted_with_inner_quotes) {
  const std::string input{"key: 'it''s here'\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_nested_in_flow_sequence) {
  const std::string input{"- [{a: 1}, {b: 2}]\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_nested_in_flow_mapping) {
  const std::string input{"{a: [1, 2], b: [3, 4]}\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(empty_mapping_value_with_comment_then_next_key) {
  const std::string input{R"YAML(a: # empty
b: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_between_mapping_entries) {
  const std::string input{R"YAML(a: 1
# between
b: 2
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(deeply_nested_colon_indicator_comment) {
  const std::string input{R"YAML(level1:
  level2: # deep
    level3: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mixed_indicator_comments_mapping_and_sequence) {
  const std::string input{R"YAML(data: # on data
  - # on dash
    item
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_alias_same_key_implicit_null) {
  const std::string input{R"YAML(a: &x
b: *x
c: &y
d: *y
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

// A flow mapping member that names an anchor is written as that name, even
// where what it stands for is the empty value a plain member would leave out
TEST(flow_mapping_member_aliasing_an_anchored_empty_value) {
  const std::string input{R"YAML(a: &x
b: {c: *x}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_sequence_at_root) {
  const std::string input{R"YAML(- a
- b
- c
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(nested_empty_collections) {
  const std::string input{R"YAML(a: {}
b: []
c: {x: {}}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(string_keys_that_look_numeric) {
  const std::string input{R"YAML("1": one
"2": two
"10": ten
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(boolean_values_mixed_styles) {
  const std::string input{R"YAML(a: true
b: false
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(null_explicit_in_sequence) {
  const std::string input{R"YAML(- null
- value
- null
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_with_comment_after) {
  const std::string input{R"YAML(data: {a: 1, b: 2} # inline
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_with_comment_after) {
  const std::string input{R"YAML(data: [1, 2, 3] # list
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_flow_collection) {
  const std::string input{R"YAML(a: &tag {x: 1}
b: *tag
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_flow_sequence_with_alias) {
  const std::string input{R"YAML(a: &tag [1, 2]
b: *tag
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_block_scalar) {
  const std::string input{R"YAML(a: &tag |
  hello
b: *tag
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_on_colon_implicit_null_with_comment) {
  const std::string input{R"YAML(a: # null with comment
b: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_on_every_dash_in_sequence) {
  const std::string input{R"YAML(- # a
  one
- # b
  two
- # c
  three
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_of_mappings_with_comments) {
  const std::string input{R"YAML(# first item
- name: alice
  age: 30
# second item
- name: bob
  age: 25
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mapping_then_sequence_then_mapping) {
  const std::string input{R"YAML(config:
  items:
    - key: val
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_empty_string) {
  const std::string input{"key: \"\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_quoted_empty_string) {
  const std::string input{"key: ''\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(literal_block_strip_empty_lines) {
  const std::string input{R"YAML(key: |-
  hello
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(literal_block_keep_trailing_newlines) {
  const std::string input{"key: |+\n  hello\n\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_single_entry) {
  const std::string input{"{key: value}\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_single_entry) {
  const std::string input{"[value]\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mixed_flow_and_block_in_mapping) {
  const std::string input{R"YAML(block_key: block_value
flow_key: {nested: value}
list_key: [a, b, c]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(alias_in_sequence) {
  const std::string input{R"YAML(- &item value
- *item
- *item
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(indicator_comment_then_inline_comment_different_key) {
  const std::string input{R"YAML(a: # indicator
  value
b: plain # inline
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(nested_flow_three_levels) {
  const std::string input{"{a: {b: {c: 1}}}\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_in_mapping_value_with_indicator_comment) {
  const std::string input{R"YAML(key: # on key
  - first
  - second
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mapping_in_sequence_with_indicator_comment) {
  const std::string input{R"YAML(- # entry
  name: alice
  age: 30
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_nested_block_mapping) {
  const std::string input{R"YAML(a: &ref
  x: 1
  y: 2
b: *ref
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_nested_block_sequence) {
  const std::string input{R"YAML(a: &ref
  - 1
  - 2
b: *ref
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(integer_value_document) {
  const std::string input{"42\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(all_comment_types_combined) {
  const std::string input{R"YAML(# leading
--- # start
# after start
# before a
a: 1 # on a
# before b
b: # on colon
  2
# before end
... # end
# trailing
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_on_dash_with_double_quoted) {
  const std::string input{R"YAML(- # quoted
  "hello world"
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_on_dash_with_single_quoted) {
  const std::string input{R"YAML(- # quoted
  'hello world'
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_with_all_null) {
  const std::string input{R"YAML(-
-
-
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mapping_with_all_implicit_null) {
  const std::string input{R"YAML(a:
b:
c:
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_implicit_null_with_inline_comment) {
  const std::string input{R"YAML(- # first
- # second
- # third
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mapping_implicit_null_with_inline_comment) {
  const std::string input{R"YAML(a: # first
b: # second
c: # third
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(literal_block_multiline_with_blank_lines) {
  const std::string input{R"YAML(key: |
  line one

  line three
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(folded_block_multiline_with_blank_lines) {
  const std::string input{R"YAML(key: >
  line one

  line three
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_with_special_chars) {
  const std::string input{"key: \"hello\\tworld\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_empty_with_anchor) {
  const std::string input{R"YAML(a: &tag {}
b: *tag
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_empty_with_anchor) {
  const std::string input{R"YAML(a: &tag []
b: *tag
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_after_last_sequence_item) {
  const std::string input{R"YAML(- one
- two # last
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_after_last_mapping_value) {
  const std::string input{R"YAML(a: 1
b: 2 # last
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(alias_as_sequence_item_with_comment) {
  const std::string input{R"YAML(- &tag value
- *tag # reuse
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mixed_scalar_styles_in_mapping) {
  const std::string input{R"YAML(plain: hello
single: 'world'
double: "foo"
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mixed_scalar_styles_in_sequence) {
  const std::string input{R"YAML(- hello
- 'world'
- "foo"
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_multiple_entries_with_styles) {
  const std::string input{"{a: 1, b: 'two', c: \"three\"}\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_of_flow_mappings) {
  const std::string input{R"YAML(- {name: alice}
- {name: bob}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_mapping_in_block_sequence_in_mapping) {
  const std::string input{R"YAML(users:
  - name: alice
    role: admin
  - name: bob
    role: user
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_before_first_key_in_mapping) {
  const std::string input{R"YAML(# header comment
key: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_on_colon_with_flow_mapping_value) {
  const std::string input{R"YAML(key: # on key
  {a: 1}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_on_colon_with_flow_sequence_value) {
  const std::string input{R"YAML(key: # on key
  [1, 2]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_alias_with_flow_collection) {
  const std::string input{R"YAML(defaults: &def
  timeout: 30
  retries: 3
production:
  <<: *def
  timeout: 60
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_pair_flow_mapping_in_sequence) {
  const std::string input{R"YAML(- {key: value}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(nested_block_sequences) {
  const std::string input{R"YAML(-
  - a
  - b
-
  - c
  - d
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_on_dash_nested_block_sequences) {
  const std::string input{R"YAML(- # outer1
  - a
  - b
- # outer2
  - c
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(empty_value_between_keys) {
  const std::string input{R"YAML(a:
b: value
c:
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(literal_block_single_line) {
  const std::string input{R"YAML(key: |
  single line
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(folded_block_single_line) {
  const std::string input{R"YAML(key: >
  single line
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_explicit_null) {
  const std::string input{R"YAML(a: &tag null
b: *tag
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(true_false_null_as_quoted_strings) {
  const std::string input{R"YAML(a: "true"
b: "false"
c: "null"
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(yes_no_on_off_plain_scalars) {
  const std::string input{R"YAML(a: yes
b: no
c: on
d: off
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(explicit_null_roundtrip) {
  const std::string input{R"YAML(a: null
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(float_values) {
  const std::string input{R"YAML(a: 1.5
b: -3.14
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(large_integer) {
  const std::string input{R"YAML(big: 9999999999
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(negative_integer) {
  const std::string input{R"YAML(neg: -42
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(colon_in_double_quoted_scalar) {
  const std::string input{"key: \"value: with colon\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(hash_in_quoted_string) {
  const std::string input{"key: \"value # not a comment\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_on_colon_with_literal_block) {
  const std::string input{R"YAML(key: # before block
  |
  hello
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(document_start_end_no_content_comments) {
  const std::string input{R"YAML(--- # doc
key: value
...
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_with_preceding_and_inline_comments) {
  const std::string input{R"YAML(# before first
- one # after first
# before second
- two # after second
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(deeply_nested_mixed_with_comments) {
  const std::string input{R"YAML(root:
  # section
  items:
    - name: test # item name
      tags: [a, b] # the tags
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_single_quoted) {
  const std::string input{R"YAML(a: &tag 'hello'
b: *tag
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_double_quoted) {
  const std::string input{R"YAML(a: &tag "hello"
b: *tag
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_integer) {
  const std::string input{R"YAML(a: &tag 42
b: *tag
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_boolean) {
  const std::string input{R"YAML(a: &tag true
b: *tag
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_item_on_next_line_scalar) {
  const std::string input{R"YAML(-
  value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_item_on_next_line_mapping) {
  const std::string input{R"YAML(-
  key: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_mixed_same_and_next_line) {
  const std::string input{R"YAML(- inline
-
  next_line
- also_inline
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_on_dash_then_next_item_inline) {
  const std::string input{R"YAML(- # commented
  value
- inline
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_next_line_value) {
  const std::string input{R"YAML(-
  &tag value
- *tag
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(deeply_nested_next_line_sequences) {
  const std::string input{R"YAML(-
  -
    -
      deep
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_literal_in_next_line_sequence_item) {
  const std::string input{R"YAML(-
  |
  hello
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_in_next_line_sequence_item) {
  const std::string input{R"YAML(-
  {a: 1}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_in_next_line_sequence_item) {
  const std::string input{R"YAML(-
  [1, 2, 3]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(multiple_anchors_and_aliases) {
  const std::string input{R"YAML(x: &a 1
y: &b 2
z: &c 3
p: *a
q: *b
r: *c
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(alias_in_flow_mapping) {
  const std::string input{R"YAML(a: &tag value
b: {ref: *tag}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(alias_in_flow_sequence) {
  const std::string input{R"YAML(a: &tag value
b: [*tag, other]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(long_plain_scalar) {
  const std::string input{
      "key: this is a fairly long plain scalar value that stays on one line\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(special_chars_in_double_quoted) {
  const std::string input{"key: \"line1\\nline2\\ttab\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mapping_value_is_integer_zero) {
  const std::string input{R"YAML(a: 0
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mapping_value_is_empty_string_double_quoted) {
  const std::string input{"a: \"\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_of_integers) {
  const std::string input{R"YAML(- 1
- 2
- 3
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_of_booleans) {
  const std::string input{R"YAML(- true
- false
- true
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_of_mixed_types) {
  const std::string input{R"YAML(- hello
- 42
- true
- null
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mapping_with_mixed_value_types) {
  const std::string input{R"YAML(str: hello
int: 42
bool: true
nil: null
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_on_implicit_null_mapping_value) {
  const std::string input{R"YAML(a: # null a
b: # null b
c: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(preceding_comment_on_nested_mapping_key) {
  const std::string input{R"YAML(outer:
  # before inner
  inner: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(preceding_comment_on_nested_sequence_item) {
  const std::string input{R"YAML(items:
  # before first
  - one
  # before second
  - two
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_and_preceding_alternating) {
  const std::string input{R"YAML(a: 1 # on a
# before b
b: 2
# before c
c: 3 # on c
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_scalar_strip_with_anchor) {
  const std::string input{R"YAML(a: &tag |-
  hello
b: *tag
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_scalar_keep_with_anchor) {
  const std::string input{"a: &tag |+\n  hello\n\nb: *tag\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(folded_scalar_with_anchor) {
  const std::string input{R"YAML(a: &tag >
  hello
  world
b: *tag
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_with_next_line_then_inline_then_next_line) {
  const std::string input{R"YAML(-
  first
- second
-
  third
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(indicator_comment_on_colon_with_nested_mapping_deep) {
  const std::string input{R"YAML(a: # level1
  b: # level2
    c: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(indicator_comment_mixed_with_nested_and_inline) {
  const std::string input{R"YAML(config: # config section
  name: test # the name
  items: # items section
    - one
    - two
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_in_block_with_preceding_comment) {
  const std::string input{R"YAML(# tags
tags: [a, b, c]
# names
names: [x, y]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(document_markers_with_all_comment_types) {
  const std::string input{R"YAML(# leading 1
# leading 2
--- # start
# post start
a: 1
# pre end
... # end
# trailing
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_implicit_null_in_sequence) {
  const std::string input{R"YAML(- &tag
- *tag
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(next_line_value_with_inline_comment_on_value) {
  const std::string input{R"YAML(-
  value # comment on value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(next_line_mapping_with_inline_comments) {
  const std::string input{R"YAML(-
  a: 1 # on a
  b: 2 # on b
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(three_level_mapping_with_all_indicator_comments) {
  const std::string input{R"YAML(root: # root
  mid: # mid
    leaf: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_in_mapping_next_line_style) {
  const std::string input{R"YAML(items:
  -
    a
  -
    b
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_item_sequence_next_line) {
  const std::string input{R"YAML(-
  only_item
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_key) {
  const std::string input{"\"special key\": value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_quoted_key) {
  const std::string input{"'special key': value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(deeply_nested_mapping_five_levels) {
  const std::string input{R"YAML(a:
  b:
    c:
      d:
        e: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mapping_key_with_spaces) {
  const std::string input{R"YAML(key with spaces: value
another key: other
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_empty) {
  const std::string input{"{}\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_empty) {
  const std::string input{"[]\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_mapping_single_entry) {
  const std::string input{R"YAML(only: entry
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_sequence_single_entry) {
  const std::string input{R"YAML(- only
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(complex_real_world_config) {
  const std::string input{R"YAML(# Application config
app:
  name: myapp # app name
  version: '1.0'
  debug: false

# Database settings
database:
  host: localhost
  port: 5432
  credentials:
    user: admin
    pass: "s3cret"

# Feature flags
features:
  - logging
  - metrics
  - tracing
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(blank_line_between_mapping_entries) {
  const std::string input{R"YAML(a: 1

b: 2
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(blank_line_between_sequence_items) {
  const std::string input{R"YAML(- one

- two
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(multiple_blank_lines) {
  const std::string input{R"YAML(a: 1


b: 2
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(blank_line_before_comment) {
  const std::string input{R"YAML(a: 1

# comment
b: 2
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(blank_line_after_comment) {
  const std::string input{R"YAML(# first group
a: 1

# second group
b: 2
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(blank_line_in_nested_mapping) {
  const std::string input{R"YAML(outer:
  a: 1

  b: 2
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(blank_line_in_nested_sequence) {
  const std::string input{R"YAML(items:
  - first

  - second
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(blank_line_between_sections_with_comments) {
  const std::string input{R"YAML(# Section A
a: 1

# Section B
b: 2

# Section C
c: 3
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(no_blank_lines) {
  const std::string input{R"YAML(a: 1
b: 2
c: 3
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(blank_line_with_document_markers) {
  const std::string input{R"YAML(---
a: 1

b: 2
...
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(indent_width_four_spaces) {
  const std::string input{R"YAML(parent:
    child: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(indent_width_four_spaces_nested) {
  const std::string input{R"YAML(a:
    b:
        c: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(indent_width_four_spaces_sequence) {
  const std::string input{R"YAML(items:
    - one
    - two
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(indent_width_three_spaces) {
  const std::string input{R"YAML(parent:
   child: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(indent_width_four_mapping_and_sequence) {
  const std::string input{R"YAML(config:
    name: test
    items:
        - one
        - two
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_key_with_special_chars) {
  const std::string input{"\"key: with colon\": value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_quoted_key_plain_value) {
  const std::string input{"'my-key': 42\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mixed_key_styles) {
  const std::string input{R"YAML(plain_key: 1
'single key': 2
"double key": 3
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(quoted_key_with_nested_value) {
  const std::string input{R"YAML("my key":
  child: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_scalar_with_extra_indent) {
  const std::string input{R"YAML(key: |
  normal
    indented
  back
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(folded_block_with_extra_indent) {
  const std::string input{R"YAML(key: >
  normal
    indented
  back
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_quoted_keys) {
  const std::string input{"{\"a b\": 1, 'c d': 2}\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_quoted_values) {
  const std::string input{"{a: 'one', b: \"two\"}\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_quoted_values) {
  const std::string input{"['one', \"two\", three]\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(tilde_null) {
  const std::string input{"key: ~\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(special_float_inf) {
  const std::string input{"key: .inf\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(special_float_neg_inf) {
  const std::string input{"key: -.inf\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(special_float_nan) {
  const std::string input{"key: .nan\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_quoted_key_with_apostrophe) {
  const std::string input{"'it''s': value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(empty_single_quoted_key) {
  const std::string input{"'': value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(empty_double_quoted_key) {
  const std::string input{"\"\": value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(value_with_hash_quoted) {
  const std::string input{"key: '#not-a-comment'\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_false) {
  const std::string input{"a: &tag false\nb: *tag\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_float) {
  const std::string input{"a: &tag 3.14\nb: *tag\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(nested_flow_sequences) {
  const std::string input{"[[1, 2], [3, [4, 5]]]\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_null_and_bool) {
  const std::string input{"{a: null, b: true, c: false}\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(zero_in_sequence) {
  const std::string input{"- 0\n- 0.0\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_backslash) {
  const std::string input{"key: \"path\\\\to\\\\file\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(false_key) {
  const std::string input{"\"false\": value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(blank_line_between_sequence_mappings) {
  const std::string input{R"YAML(- name: alice

- name: bob
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_root_with_doc_markers) {
  const std::string input{"---\n{a: 1}\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_root_with_doc_markers) {
  const std::string input{"---\n[1, 2]\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(scalar_doc_with_markers) {
  const std::string input{"---\nhello\n...\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(boolean_doc) {
  const std::string input{"true\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(null_doc) {
  const std::string input{"null\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(float_doc) {
  const std::string input{"3.14\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(negative_integer_doc) {
  const std::string input{"-42\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(boolean_true_capitalized) {
  const std::string input{"key: True\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(boolean_true_uppercase) {
  const std::string input{"key: TRUE\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(boolean_false_capitalized) {
  const std::string input{"key: False\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(boolean_false_uppercase) {
  const std::string input{"key: FALSE\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(null_capitalized) {
  const std::string input{"key: Null\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(null_uppercase) {
  const std::string input{"key: NULL\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(special_float_inf_capitalized) {
  const std::string input{"key: .Inf\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(special_float_inf_uppercase) {
  const std::string input{"key: .INF\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(special_float_pos_inf) {
  const std::string input{"key: +.inf\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(special_float_neg_inf_capitalized) {
  const std::string input{"key: -.Inf\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(special_float_neg_inf_uppercase) {
  const std::string input{"key: -.INF\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(special_float_nan_capitalized) {
  const std::string input{"key: .NaN\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(special_float_nan_uppercase) {
  const std::string input{"key: .NAN\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(octal_number) {
  const std::string input{"key: 0o77\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(hex_number) {
  const std::string input{"key: 0x3A\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(float_one_point_zero) {
  const std::string input{"key: 1.0\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(float_two_point_zero) {
  const std::string input{"key: 2.0\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(float_hundred_point_zero) {
  const std::string input{"key: 100.0\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(scientific_notation) {
  const std::string input{"key: 1e3\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(scientific_notation_negative_exponent) {
  const std::string input{"key: 1.5e-2\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(boolean_key_true) {
  const std::string input{"true: value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(boolean_key_false) {
  const std::string input{"false: value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(boolean_key_capitalized) {
  const std::string input{"True: value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(null_key) {
  const std::string input{"null: value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(tilde_key) {
  const std::string input{"~: value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(number_key) {
  const std::string input{"123: value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(float_key) {
  const std::string input{"3.14: value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_tilde_null) {
  const std::string input{"{a: ~, b: null}\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_special_floats) {
  const std::string input{"{a: .inf, b: .nan}\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_boolean_variants) {
  const std::string input{"{a: True, b: FALSE}\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_tilde_null) {
  const std::string input{"[~, null]\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_special_floats) {
  const std::string input{"[.inf, -.inf, .nan]\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_boolean_variants) {
  const std::string input{"[True, FALSE, true, false]\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_number_key) {
  const std::string input{"{123: value}\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_boolean_key) {
  const std::string input{"{true: value}\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_null_key) {
  const std::string input{"{null: value}\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(nested_block_with_special_values) {
  const std::string input{R"YAML(config:
  nullable: ~
  enabled: True
  pi: 3.14
  precision: 1.0
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_of_special_values) {
  const std::string input{R"YAML(- ~
- null
- True
- FALSE
- .inf
- .nan
- 0o77
- 0x3A
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mixed_special_keys_and_values) {
  const std::string input{R"YAML(true: false
null: ~
123: 456
.inf: .nan
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(implicit_null_block_mapping) {
  const std::string input{R"YAML(key:
next: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(multiple_implicit_nulls) {
  const std::string input{R"YAML(a:
b:
c: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(implicit_null_with_explicit_null) {
  const std::string input{R"YAML(implicit:
explicit: null
tilde: ~
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_in_block_mapping) {
  const std::string input{R"YAML(key: [1, 2, 3]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_in_block_mapping) {
  const std::string input{R"YAML(key: {a: 1, b: 2}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mixed_flow_and_block) {
  const std::string input{R"YAML(config:
  name: test
  ports: [80, 443]
  labels: {app: web, env: prod}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_of_flow_mappings_multiple) {
  const std::string input{R"YAML(- {a: 1}
- {b: 2}
- {c: 3}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_tab_escape) {
  const std::string input{"key: \"col1\\tcol2\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_carriage_return) {
  const std::string input{"key: \"line1\\rline2\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_null_char) {
  const std::string input{"key: \"before\\0after\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_quote_escape) {
  const std::string input{"key: \"she said \\\"hello\\\"\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_multiple_escapes) {
  const std::string input{"key: \"line1\\nline2\\ttab\\\\backslash\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_quoted_special_value_true) {
  const std::string input{"key: 'true'\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_quoted_special_value_null) {
  const std::string input{"key: 'null'\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_number) {
  const std::string input{"key: \"123\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_quoted_number) {
  const std::string input{"key: '456'\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(negative_float) {
  const std::string input{"key: -3.14\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(small_float) {
  const std::string input{"key: 0.001\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(large_integer_as_value) {
  const std::string input{"key: 99999999999999999999\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(negative_large_integer_as_value) {
  const std::string input{"key: -99999999999999999999\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(zero_float) {
  const std::string input{"key: 0.0\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(negative_zero) {
  const std::string input{"key: -0\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_mixed_key_quoting) {
  const std::string input{"{\"a b\": 1, plain: 2, 'quoted': 3}\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_special_value_keys) {
  const std::string input{"{true: 1, null: 2, 123: 3}\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_scalar_literal_strip) {
  const std::string input{"key: |-\n  text without trailing newline\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_scalar_literal_keep) {
  const std::string input{R"YAML(key: |+
  text with trailing newlines

)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_scalar_folded_strip) {
  const std::string input{"key: >-\n  folded without trailing newline\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_scalar_folded_keep) {
  const std::string input{R"YAML(key: >+
  folded with trailing newlines

)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_with_special_values_in_block) {
  const std::string input{R"YAML(values: [~, null, True, .inf, 0x3A]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(deeply_nested_flow_in_block) {
  const std::string input{R"YAML(a:
  b:
    c: {x: [1, 2], y: {z: 3}}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_flow_sequence_roundtrip) {
  const std::string input{"a: &tag [1, 2, 3]\nb: *tag\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_flow_mapping_roundtrip) {
  const std::string input{"a: &tag {x: 1}\nb: *tag\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(special_key_inf) {
  const std::string input{".inf: value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(special_key_nan) {
  const std::string input{".nan: value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(special_key_tilde_with_special_value) {
  const std::string input{"~: ~\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(all_null_variants_in_sequence) {
  const std::string input{R"YAML(- null
- Null
- NULL
- ~
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(all_boolean_variants_in_sequence) {
  const std::string input{R"YAML(- true
- True
- TRUE
- false
- False
- FALSE
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(all_inf_variants_in_sequence) {
  const std::string input{R"YAML(- .inf
- .Inf
- .INF
- +.inf
- +.Inf
- +.INF
- -.inf
- -.Inf
- -.INF
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(all_nan_variants_in_sequence) {
  const std::string input{R"YAML(- .nan
- .NaN
- .NAN
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(hex_variants) {
  const std::string input{R"YAML(- 0x0
- 0xFF
- 0x1A2B
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(octal_variants) {
  const std::string input{R"YAML(- 0o0
- 0o77
- 0o777
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(scientific_notation_variants) {
  const std::string input{R"YAML(- 1e3
- 1E3
- 1.5e-2
- 1.5E+2
- 3e0
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_implicit_null) {
  const std::string input{"{a: , b: 1}\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(real_world_docker_compose) {
  const std::string input{R"YAML(version: '3.8'
services:
  web:
    image: nginx:latest
    ports: [80, 443]
    environment:
      DEBUG: False
      LOG_LEVEL: info
    labels:
      app: web
      managed: True
    deploy:
      replicas: 3
      resources:
        limits:
          cpus: '0.5'
          memory: 128M
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(real_world_github_actions) {
  const std::string input{R"YAML(name: CI
on:
  push:
    branches: [main, develop]
  pull_request:
    branches: [main]
jobs:
  test:
    runs-on: ubuntu-latest
    strategy:
      matrix:
        node: [16, 18, 20]
    steps:
      - uses: actions/checkout@v4
      - name: Setup
        run: npm install
      - name: Test
        run: npm test
        env:
          CI: True
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_hex_escape) {
  const std::string input{"key: \"\\x41\\x42\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_unicode_escape_u) {
  const std::string input{"key: \"\\u0041\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_escaped_slash) {
  const std::string input{"key: \"path\\/to\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_bell_escape) {
  const std::string input{"key: \"\\a\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_escape_char) {
  const std::string input{"key: \"\\e\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_backspace_escape) {
  const std::string input{"key: \"\\b\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_next_line_escape) {
  const std::string input{"key: \"\\N\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_nbsp_escape) {
  const std::string input{"key: \"\\_\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_line_continuation) {
  const std::string input{"key: \"hello \\\n  world\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_quoted_multiline) {
  const std::string input{"key: 'hello\n  world'\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_literal_newline_multiline) {
  const std::string input{"key: \"line1\n  line2\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(document_start_only) {
  const std::string input{"---\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_scalar_explicit_indent_indicator) {
  const std::string input{R"YAML(key: |2
   leading space
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_all_implicit_nulls) {
  const std::string input{"{a: , b: , c: }\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(plain_scalar_with_bare_hash) {
  const std::string input{"key: foo#bar\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(plain_scalar_with_bare_colon) {
  const std::string input{"key: http://example.com\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_no_space_after_hash) {
  const std::string input{"#comment\nkey: value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_double_hash) {
  const std::string input{"key: value ## double hash\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_leading_space) {
  const std::string input{"key: \" leading space\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_trailing_space) {
  const std::string input{"key: \"trailing space \"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(large_float_many_decimals) {
  const std::string input{"key: 3.141592653589793\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(positive_zero) {
  const std::string input{"key: +0\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_with_dots_and_hyphens) {
  const std::string input{"a: &my-anchor.1 value\nb: *my-anchor.1\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_key_with_newline) {
  const std::string input{"\"multi\\nline\": value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(root_flow_sequence_with_quoted_keys) {
  const std::string input{"[{\"a b\": 1}, {'c d': 2}]\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(unicode_plain_scalar) {
  const std::string input{R"YAML(key: café résumé
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(unicode_emoji_value) {
  const std::string input{R"YAML(mood: happy 😀
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_scalar_indent_before_strip) {
  const std::string input{"key: |2-\n   leading space\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_scalar_indent_before_keep) {
  const std::string input{R"YAML(key: |2+
   leading space

)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(folded_scalar_indent_before_strip) {
  const std::string input{"key: >2-\n   leading space\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_scalar_standard_order_strip_indent) {
  const std::string input{"key: |-2\n   leading space\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_key_escaped_slash) {
  const std::string input{"\"path\\/to\": value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_key_bell_escape) {
  const std::string input{"\"\\a\": value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_key_backspace_escape) {
  const std::string input{"\"\\b\": value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_key_escape_char) {
  const std::string input{"\"\\e\": value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_key_next_line_escape) {
  const std::string input{"\"\\N\": value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_key_nbsp_escape) {
  const std::string input{"\"\\_\": value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_key_hex_escape) {
  const std::string input{"\"\\x41\\x42\": value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_key_unicode_escape) {
  const std::string input{"\"\\u0041\": value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_double_quoted_key_bell) {
  const std::string input{"{\"\\a\": value}\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(multiline_plain_scalar) {
  const std::string input{R"YAML(key: this is a long
  plain scalar value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(multiline_plain_scalar_three_lines) {
  const std::string input{R"YAML(key: line one
  line two
  line three
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(multiline_plain_scalar_with_blank_line) {
  const std::string input{R"YAML(key: line one

  line three
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(multiline_plain_scalar_in_sequence) {
  const std::string input{R"YAML(- this is a long
  plain scalar value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_quoted_with_escaped_quote) {
  const std::string input{R"YAML(key: 'it''s working'
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_quoted_key_with_escaped_quote) {
  const std::string input{R"YAML('it''s': value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(plain_scalar_with_hash_no_space) {
  const std::string input{R"YAML(key: value#not_a_comment
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_with_urls) {
  const std::string input{R"YAML(urls: [http://example.com, https://test.org]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(nested_flow_sequences_matrix) {
  const std::string input{R"YAML(matrix: [[1, 2], [3, 4]]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(nested_flow_mappings) {
  const std::string input{R"YAML(data: {a: {x: 1}, b: {y: 2}}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(empty_flow_mapping) {
  const std::string input{R"YAML(empty: {}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(empty_flow_sequence) {
  const std::string input{R"YAML(empty: []
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_literal_with_empty_lines) {
  const std::string input{R"YAML(content: |
  line one

  line three
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_folded_basic) {
  const std::string input{R"YAML(content: >
  this is a long text
  that spans multiple lines
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_literal_keep_trailing_blanks) {
  const std::string input{"content: |+\n  text\n\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(implicit_null_in_sequence) {
  const std::string input{R"YAML(-
- value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_implicit_null_value) {
  const std::string input{R"YAML({a: , b: 2}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_implicit_null_mapping) {
  const std::string input{R"YAML(key: &anchor
next: *anchor
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(large_integer_roundtrip) {
  const std::string input{R"YAML(big: 99999999999999999
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(float_precision) {
  const std::string input{R"YAML(pi: 3.14159265358979
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(explicit_document_start_only) {
  const std::string input{R"YAML(---
key: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(explicit_document_start_and_end) {
  const std::string input{R"YAML(---
key: value
...
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(root_level_scalar_plain) {
  const std::string input{R"YAML(hello world
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(root_level_scalar_quoted) {
  const std::string input{R"YAML("hello world"
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(root_level_flow_sequence) {
  const std::string input{R"YAML([1, 2, 3]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(root_level_flow_mapping) {
  const std::string input{R"YAML({a: 1, b: 2}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mixed_block_and_flow) {
  const std::string input{R"YAML(block:
  key1: [1, 2]
  key2: {a: b}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_of_mappings_multikey) {
  const std::string input{R"YAML(- name: Alice
  age: 30
- name: Bob
  age: 25
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_quoted_empty_value) {
  const std::string input{R"YAML(key: ''
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_empty_value) {
  const std::string input{R"YAML(key: ""
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(colon_in_plain_scalar) {
  const std::string input{R"YAML(key: http://example.com
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(integer_key) {
  const std::string input{R"YAML(123: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(float_key_plain) {
  const std::string input{R"YAML(1.5: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(boolean_value_true_lowercase) {
  const std::string input{R"YAML(key: true
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(boolean_value_false_lowercase) {
  const std::string input{R"YAML(key: false
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(null_value_lowercase) {
  const std::string input{R"YAML(key: null
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_with_mixed_types) {
  const std::string input{R"YAML(- 1
- two
- true
- null
- 3.14
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_with_strings) {
  const std::string input{R"YAML(items: [hello, world]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(multiline_double_quoted_value) {
  const std::string input{"key: \"line one\\nline two\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_scalar_strip_no_trailing_newline) {
  const std::string input{R"YAML(content: |-
  no trailing newline
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(multiple_anchors_and_aliases_four_keys) {
  const std::string input{R"YAML(first: &a hello
second: &b world
ref_a: *a
ref_b: *b
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_mapping) {
  const std::string input{R"YAML(defaults: &defaults
  color: red
  size: large
custom:
  <<: *defaults
  color: blue
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(plain_scalar_with_colon_no_space) {
  const std::string input{R"YAML(key: value:stuff
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_nested_in_flow_sequence_two_items) {
  const std::string input{R"YAML(items: [{a: 1}, {b: 2}]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_nested_in_flow_mapping_three_items) {
  const std::string input{R"YAML(data: {list: [1, 2, 3]}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_quoted_with_newline) {
  const std::string input{"key: 'line one\\nline two'\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_with_tab) {
  const std::string input{"key: \"value\\twith\\ttabs\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_with_null_escape) {
  const std::string input{"key: \"null\\0char\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_with_unicode_escape_4digit) {
  const std::string input{"key: \"\\u0048ello\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_with_backslash_escape) {
  const std::string input{"key: \"back\\\\slash\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mapping_with_sequence_value) {
  const std::string input{R"YAML(fruits:
  - apple
  - banana
vegetables:
  - carrot
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(three_indent_width) {
  const std::string input{R"YAML(outer:
   inner: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(four_indent_width) {
  const std::string input{R"YAML(outer:
    inner: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_single_quoted_value) {
  const std::string input{R"YAML({key: 'value'}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_double_quoted_value) {
  const std::string input{R"YAML({key: "value"}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_single_quoted) {
  const std::string input{R"YAML(['hello', 'world']
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_double_quoted) {
  const std::string input{R"YAML(["hello", "world"]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_mapping_with_explicit_document_and_comment) {
  const std::string input{R"YAML(---
# top comment
key: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_before_sequence_item) {
  const std::string input{R"YAML(# comment
- item
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(inline_comment_after_mapping_value) {
  const std::string input{R"YAML(key: value # comment
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_on_colon_indicator) {
  const std::string input{R"YAML(parent: # comment
  child: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(unicode_value) {
  const std::string input{"key: \xC3\xA9\xC3\xA0\xC3\xBC\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(unicode_key) {
  const std::string input{"\xC3\xA9\xC3\xA0\xC3\xBC: value\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_with_integer_values) {
  const std::string input{R"YAML({x: 1, y: 2, z: 3}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_boolean_values) {
  const std::string input{R"YAML({enabled: true, disabled: false}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(negative_integer_value) {
  const std::string input{R"YAML(value: -42
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(negative_float_value) {
  const std::string input{R"YAML(value: -3.14
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(positive_float_with_exponent) {
  const std::string input{R"YAML(value: 1.5e10
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(string_that_looks_like_number) {
  const std::string input{R"YAML(zip: "01onal"
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_empty_string_value) {
  const std::string input{R"YAML({key: ""}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_mapping_special_chars_in_value) {
  const std::string input{R"YAML(key: "hello: world"
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_scalar_value) {
  const std::string input{R"YAML(key: &ref value
other: *ref
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_block_sequence) {
  const std::string input{R"YAML(list: &items
  - one
  - two
copy: *items
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(plain_scalar_starting_with_special) {
  const std::string input{R"YAML(key: ---not-a-document
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_item_flow_sequence) {
  const std::string input{R"YAML(items: [only]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_item_flow_mapping) {
  const std::string input{R"YAML(data: {only: one}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_literal_single_line) {
  const std::string input{R"YAML(content: |
  single line
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(folded_scalar_with_empty_line) {
  const std::string input{R"YAML(content: >
  first paragraph

  second paragraph
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(folded_scalar_strip) {
  const std::string input{R"YAML(content: >-
  no trailing newline
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(folded_scalar_keep) {
  const std::string input{"content: >+\n  keep trailing\n\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_literal_multiple_paragraphs) {
  const std::string input{R"YAML(content: |
  paragraph one
  continues here

  paragraph two
  continues here
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mixed_scalar_styles_all_five) {
  const std::string input{R"YAML(plain: hello
single: 'world'
double: "foo"
literal: |
  bar
folded: >
  baz
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(nested_mapping_with_flow_value) {
  const std::string input{R"YAML(config:
  ports: [80, 443]
  hosts:
    - example.com
    - test.org
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_between_mapping_entries_two_keys) {
  const std::string input{R"YAML(first: 1
# comment between
second: 2
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_between_sequence_items_two) {
  const std::string input{R"YAML(- first
# comment between
- second
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_no_spaces) {
  const std::string input{R"YAML({a: 1,b: 2}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_no_spaces) {
  const std::string input{R"YAML([1,2,3]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_pair_mapping) {
  const std::string input{R"YAML(key: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_item_sequence) {
  const std::string input{R"YAML(- item
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(document_end_marker) {
  const std::string input{R"YAML(key: value
...
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(scientific_notation_uppercase) {
  const std::string input{R"YAML(value: 1.5E10
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(scientific_notation_negative_exponent_value) {
  const std::string input{R"YAML(value: 1.5e-3
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(compact_flow_mapping_three_entries) {
  const std::string input{R"YAML({a: 1,b: 2,c: 3}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(compact_flow_sequence_strings) {
  const std::string input{R"YAML([a,b,c]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(compact_nested_flow) {
  const std::string input{R"YAML({a: [1,2],b: [3,4]}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(null_key_tilde) {
  const std::string input{R"YAML(~: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(null_key_word) {
  const std::string input{R"YAML(null: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(empty_key_quoted) {
  const std::string input{R"YAML("": value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(nested_sequence_same_line) {
  const std::string input{R"YAML(- - a
  - b
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_literal_with_trailing_spaces_in_content) {
  const std::string input{"content: |\n  line one\n  line two\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_scalar_clip_multiple_trailing) {
  const std::string input{"content: |\n  text\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(multiline_plain_scalar_as_sequence_item) {
  const std::string input{R"YAML(- first line
  second line
- other
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_single_null) {
  const std::string input{R"YAML([null]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_with_null) {
  const std::string input{R"YAML([1, null, 3]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_with_null_value) {
  const std::string input{R"YAML({key: null}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_with_space_escape) {
  const std::string input{"key: \"hello\\x20world\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_with_double_quoted_value) {
  const std::string input{R"YAML(key: &ref "quoted value"
other: *ref
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_with_single_quoted_value) {
  const std::string input{R"YAML(key: &ref 'quoted value'
other: *ref
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_mapping_four_indent) {
  const std::string input{R"YAML(outer:
    nested:
        deep: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_in_mapping_four_indent) {
  const std::string input{R"YAML(list:
    - one
    - two
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(two_comments_before_key) {
  const std::string input{R"YAML(# first comment
# second comment
key: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(empty_line_between_comments) {
  const std::string input{R"YAML(# comment one

# comment two
key: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_after_document_end) {
  const std::string input{R"YAML(key: value
... # end comment
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_with_anchor_value) {
  const std::string input{R"YAML({key: &ref value, other: *ref}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(multiline_plain_value_in_nested_mapping) {
  const std::string input{R"YAML(outer:
  key: line one
    line two
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_multiline_literal) {
  const std::string input{"key: \"line one\\nline two\\nline three\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_quoted_with_double_quote_inside) {
  const std::string input{R"YAML(key: 'say "hello"'
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_with_single_quote_inside) {
  const std::string input{"key: \"it's fine\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(sequence_with_inline_comments) {
  const std::string input{R"YAML(- one # first
- two # second
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mapping_with_inline_comments_multiple) {
  const std::string input{R"YAML(a: 1 # first
b: 2 # second
c: 3 # third
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_scalar_after_comment_on_indicator) {
  const std::string input{R"YAML(content: | # block comment
  the content
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(folded_scalar_after_comment_on_indicator) {
  const std::string input{R"YAML(content: > # folded comment
  the content
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_in_flow_sequence) {
  const std::string input{R"YAML([&ref hello, *ref]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_with_flow_mapping_items) {
  const std::string input{R"YAML([{a: 1, b: 2}, {c: 3}]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(compact_flow_mapping_with_quoted_values) {
  const std::string input{R"YAML({a: "x",b: "y"}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(compact_flow_sequence_with_quoted_values) {
  const std::string input{R"YAML(["a","b","c"]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_mapping_single_quoted_key) {
  const std::string input{R"YAML('quoted key': value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_mapping_double_quoted_key) {
  const std::string input{R"YAML("quoted key": value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(multiple_block_scalars) {
  const std::string input{R"YAML(first: |
  content one
second: |
  content two
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_scalar_in_sequence_two_items) {
  const std::string input{R"YAML(- |
  literal text
- |
  more text
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(nested_mapping_with_block_scalar) {
  const std::string input{R"YAML(outer:
  inner: |
    block content
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(multiline_plain_scalar_with_continuation_indent) {
  const std::string input{R"YAML(key: first line
  continuation
  more continuation
next: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_null_key_value) {
  const std::string input{R"YAML({null: value}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_integer_key_value) {
  const std::string input{R"YAML({42: value}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_boolean_key_value) {
  const std::string input{R"YAML({true: value}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_sequence_with_empty_items) {
  const std::string input{R"YAML(-
-
- value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(deeply_nested_flow_in_block_sequence) {
  const std::string input{R"YAML(- key: [1, 2]
- other: {a: b}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(quoted_value_with_colon_space) {
  const std::string input{R"YAML(key: "has: colon"
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(quoted_value_with_hash) {
  const std::string input{R"YAML(key: "has # hash"
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_quoted_value_with_colon) {
  const std::string input{R"YAML(key: 'has: colon'
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(plain_value_with_bracket) {
  const std::string input{R"YAML(key: value [not flow]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(plain_value_with_brace) {
  const std::string input{R"YAML(key: value {not flow}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(leading_comment_before_mapping) {
  const std::string input{R"YAML(# leading comment
key: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(trailing_comment_after_document) {
  const std::string input{"key: value\n# trailing comment\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_sequence_with_comments_per_item) {
  const std::string input{R"YAML(# item one
- one
# item two
- two
# item three
- three
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_empty_string_items) {
  const std::string input{R"YAML(["", "", ""]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mapping_with_very_long_key) {
  const std::string input{R"YAML(this_is_a_very_long_key_name: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mixed_indent_mapping_and_sequence) {
  const std::string input{R"YAML(mapping:
  list:
    - item1
    - item2
  other: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(real_world_docker_compose_nginx) {
  const std::string input{R"YAML(services:
  web:
    image: nginx:latest
    ports:
      - "80:80"
      - "443:443"
    volumes:
      - ./html:/usr/share/nginx/html
    environment:
      - NGINX_HOST=example.com
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(real_world_kubernetes_config) {
  const std::string input{R"YAML(apiVersion: v1
kind: ConfigMap
metadata:
  name: my-config
  labels:
    app: myapp
data:
  config.json: |
    {"key": "value"}
  message: hello world
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(plain_value_ending_with_colon) {
  const std::string input{R"YAML(key: 10:30
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(multiple_colons_in_plain_value) {
  const std::string input{R"YAML(time: 10:30:45
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_sequence_of_flow_mappings) {
  const std::string input{R"YAML(- {name: Alice, age: 30}
- {name: Bob, age: 25}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(block_sequence_of_flow_sequences) {
  const std::string input{R"YAML(- [1, 2, 3]
- [4, 5, 6]
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mapping_with_empty_flow_collections) {
  const std::string input{R"YAML(empty_list: []
empty_map: {}
normal: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(tilde_null_in_sequence) {
  const std::string input{R"YAML(- ~
- value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(Null_capitalized) {
  const std::string input{R"YAML(key: Null
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(NULL_uppercase) {
  const std::string input{R"YAML(key: NULL
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(True_capitalized) {
  const std::string input{R"YAML(key: True
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(FALSE_uppercase) {
  const std::string input{R"YAML(key: FALSE
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(yes_as_string_value) {
  const std::string input{R"YAML(key: yes
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(no_as_string_value) {
  const std::string input{R"YAML(key: no
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(on_as_string_value) {
  const std::string input{R"YAML(key: on
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(off_as_string_value) {
  const std::string input{R"YAML(key: off
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(octal_number_mode) {
  const std::string input{R"YAML(mode: 0o755
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(hex_number_color) {
  const std::string input{R"YAML(color: 0xFF00FF
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(positive_infinity) {
  const std::string input{R"YAML(value: .inf
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(negative_infinity) {
  const std::string input{R"YAML(value: -.inf
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(not_a_number) {
  const std::string input{R"YAML(value: .nan
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(Inf_capitalized) {
  const std::string input{R"YAML(value: .Inf
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(NaN_capitalized) {
  const std::string input{R"YAML(value: .NaN
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(zero_float_variations) {
  const std::string input{R"YAML(a: 0.0
b: 0
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(negative_zero_float) {
  const std::string input{R"YAML(key: -0.0
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(document_start_with_block_sequence) {
  const std::string input{R"YAML(---
- one
- two
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(document_start_with_flow_mapping) {
  const std::string input{R"YAML(---
{key: value}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(compact_flow_with_special_values) {
  const std::string input{R"YAML({a: true,b: null,c: 42}
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(root_scalar_with_inline_comment) {
  const std::string input{"hello # comment\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_block_sequence_with_inline_comment) {
  const std::string input{R"YAML(list: &anchor # comment
  - item
ref: *anchor
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_on_block_mapping_with_inline_comment) {
  const std::string input{R"YAML(config: &defaults # defaults
  color: red
  size: large
ref: *defaults
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(implicit_null_anchor_with_inline_comment) {
  const std::string input{R"YAML(key: &anchor # comment
next: value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(implicit_null_anchor_with_inline_comment_sequence) {
  const std::string input{R"YAML(- &anchor # comment
- value
)YAML"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_quoted_scalar_with_exponent_shape) {
  const std::string input{"foo: '1e+5'\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(single_quoted_scalar_with_embedded_quote) {
  const std::string input{"foo: 'it''s'\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_scalar_with_carriage_return) {
  const std::string input{"foo: \"a\\rb\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_scalar_with_tab_escape) {
  const std::string input{"foo: \"a\\tb\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_scalar_with_null_escape) {
  const std::string input{"foo: \"a\\0b\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(double_quoted_scalar_with_control_escape) {
  const std::string input{"foo: \"a\\x01b\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchored_null_alias) {
  const std::string input{"a: &x null\nb: *x\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_sequence_anchor_alias) {
  const std::string input{"c: [&y 1, *y]\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(tag_shorthand_on_plain_scalar) {
  const std::string input{"foo: !!str 123\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(tag_shorthand_on_sequence_item) {
  const std::string input{"- !!str 1\n- 2\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(tag_non_specific_on_plain_scalar) {
  const std::string input{"foo: ! 12\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(tag_primary_handle_on_plain_scalar) {
  const std::string input{"foo: !Custom bar\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(tag_verbatim_on_plain_scalar) {
  const std::string input{"foo: !<tag:example.com,2000:thing> bar\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(tag_on_block_mapping) {
  const std::string input{"foo: !Custom\n  bar: 1\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(tag_on_block_sequence) {
  const std::string input{"foo: !Custom\n  - 1\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(tag_on_flow_sequence) {
  const std::string input{"foo: !Custom [1, 2]\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(tag_on_quoted_scalar) {
  const std::string input{"foo: !Custom \"bar\"\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(tag_on_block_scalar) {
  const std::string input{"foo: !Custom |\n  bar\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(tag_before_anchor) {
  const std::string input{"foo: !Custom &x bar\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(anchor_before_tag) {
  const std::string input{"foo: &x !Custom bar\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(tag_on_empty_value_becomes_explicit) {
  const std::string input{"foo: !!str\n"};
  EXPECT_EQ(roundtrip(input), "foo: !!str \"\"\n");
}

TEST(tag_at_document_root) {
  const std::string input{"--- !Custom\nfoo: bar\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mutated_tagged_scalar_of_the_same_type_keeps_the_tag) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("foo: !!str 123\n", metadata)};
  document.assign("foo", sourcemeta::core::JSON{"456"});
  EXPECT_EQ(stringify(document, metadata), "foo: !!str \"456\"\n");
}

TEST(mutated_tagged_scalar_of_another_type_drops_the_tag) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("foo: !!str 123\n", metadata)};
  document.assign("foo", sourcemeta::core::JSON{456});
  EXPECT_EQ(stringify(document, metadata), "foo: 456\n");
}

TEST(mutated_plain_scalar) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("foo: bar\n", metadata)};
  document.assign("foo", sourcemeta::core::JSON{"qux"});
  EXPECT_EQ(stringify(document, metadata), "foo: qux\n");
}

TEST(mutated_plain_scalar_into_another_type) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("key: 0x3A\n", metadata)};
  document.assign("key", sourcemeta::core::JSON{42});
  EXPECT_EQ(stringify(document, metadata), "key: 42\n");
}

TEST(mutated_plain_scalar_needing_quotes) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("foo: bar\n", metadata)};
  document.assign("foo", sourcemeta::core::JSON{"true"});
  EXPECT_EQ(stringify(document, metadata), "foo: \"true\"\n");
}

TEST(mutated_single_quoted_scalar) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("foo: 'bar'\n", metadata)};
  document.assign("foo", sourcemeta::core::JSON{"qux"});
  EXPECT_EQ(stringify(document, metadata), "foo: 'qux'\n");
}

TEST(mutated_single_quoted_scalar_into_embedded_quote) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("foo: 'bar'\n", metadata)};
  document.assign("foo", sourcemeta::core::JSON{"it's"});
  EXPECT_EQ(stringify(document, metadata), "foo: 'it''s'\n");
}

// YAML 1.2.2 production 120 keeps every single quoted character printable, so
// a value the document can no longer spell that way is written the one way
// that can hold it
TEST(mutated_single_quoted_scalar_into_one_holding_a_control_byte) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("foo: 'bar'\n", metadata)};
  document.assign("foo", sourcemeta::core::JSON{std::string{"a\x01"
                                                            "b"}});
  EXPECT_EQ(stringify(document, metadata), "foo: \"a\\x01b\"\n");
}

TEST(mutated_double_quoted_scalar) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("foo: \"bar\"\n", metadata)};
  document.assign("foo", sourcemeta::core::JSON{"qux"});
  EXPECT_EQ(stringify(document, metadata), "foo: \"qux\"\n");
}

TEST(mutated_double_quoted_scalar_into_escape) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("foo: \"a\\nb\"\n", metadata)};
  document.assign("foo", sourcemeta::core::JSON{"c\td"});
  EXPECT_EQ(stringify(document, metadata), "foo: \"c\\td\"\n");
}

TEST(mutated_literal_block_scalar) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{
      sourcemeta::core::parse_yaml("foo: |\n  one\n  two\n", metadata)};
  document.assign("foo", sourcemeta::core::JSON{"three\n"});
  EXPECT_EQ(stringify(document, metadata), "foo: |\n  three\n");
}

TEST(mutated_folded_block_scalar) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{
      sourcemeta::core::parse_yaml("foo: >\n  one\n  two\n", metadata)};
  document.assign("foo", sourcemeta::core::JSON{"three\n"});
  EXPECT_EQ(stringify(document, metadata), "foo: >\n  three\n");
}

TEST(empty_keep_block_scalar_keeps_its_value) {
  EXPECT_EQ(roundtrip_value("--- |1+"), sourcemeta::core::JSON{""});
}

TEST(mutated_literal_block_scalar_without_a_trailing_break) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("foo: |\n  one\n", metadata)};
  document.assign("foo", sourcemeta::core::JSON{"two"});
  EXPECT_EQ(stringify(document, metadata), "foo: |-\n  two\n");
}

TEST(mutated_literal_block_scalar_with_several_trailing_breaks) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("foo: |\n  one\n", metadata)};
  document.assign("foo", sourcemeta::core::JSON{"two\n\n"});
  EXPECT_EQ(stringify(document, metadata), "foo: |+\n  two\n\n");
}

TEST(mutated_folded_block_scalar_into_several_lines) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("foo: >\n  one\n", metadata)};
  document.assign("foo", sourcemeta::core::JSON{"two\nthree\n"});
  EXPECT_EQ(stringify(document, metadata), "foo: |\n  two\n  three\n");
}

TEST(mutated_strip_block_scalar_into_a_trailing_break) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("foo: |-\n  one\n", metadata)};
  document.assign("foo", sourcemeta::core::JSON{"two\n"});
  EXPECT_EQ(stringify(document, metadata), "foo: |\n  two\n");
}

TEST(erasing_a_sequence_item_drops_the_item_comments) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml(
      "items:\n  # one\n  - a\n  # two\n  - b\n  # three\n  - c\n", metadata)};
  auto &items{document.at("items")};
  items.erase(items.as_array().cbegin());
  EXPECT_EQ(stringify(document, metadata), "items:\n  - b\n  - c\n");
}

TEST(appending_a_sequence_item_drops_the_item_comments) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{
      sourcemeta::core::parse_yaml("items:\n  # one\n  - a\n", metadata)};
  document.at("items").push_back(sourcemeta::core::JSON{"b"});
  EXPECT_EQ(stringify(document, metadata), "items:\n  - a\n  - b\n");
}

TEST(erasing_a_sequence_item_drops_the_item_anchors) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{
      sourcemeta::core::parse_yaml("items:\n  - &x a\n  - b\n", metadata)};
  auto &items{document.at("items")};
  items.erase(items.as_array().cbegin());
  EXPECT_EQ(stringify(document, metadata), "items:\n  - b\n");
}

TEST(replacing_a_sequence_item_keeps_the_item_comments) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml(
      "items:\n  # one\n  - a\n  # two\n  - b\n", metadata)};
  document.at("items").at(1) = sourcemeta::core::JSON{"c"};
  EXPECT_EQ(stringify(document, metadata),
            "items:\n  # one\n  - a\n  # two\n  - c\n");
}

TEST(erasing_a_flow_sequence_item_drops_the_item_anchors) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("items: [&x a, b]\n", metadata)};
  auto &items{document.at("items")};
  items.erase(items.as_array().cbegin());
  EXPECT_EQ(stringify(document, metadata), "items: [b]\n");
}

TEST(comment_above_the_first_key_travels_with_it) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml(
      "# about b\nb: 2\n# about a\na: 1\n", metadata)};
  document.reorder(
      [](const auto &left, const auto &right) { return left < right; });
  EXPECT_EQ(stringify(document, metadata),
            "# about a\na: 1\n# about b\nb: 2\n");
}

TEST(comment_separated_from_the_first_key_stays_at_the_top) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml(
      "# header\n\n# about b\nb: 2\n# about a\na: 1\n", metadata)};
  document.reorder(
      [](const auto &left, const auto &right) { return left < right; });
  EXPECT_EQ(stringify(document, metadata),
            "# header\n\n# about a\na: 1\n# about b\nb: 2\n");
}

TEST(comment_above_the_first_key_after_a_document_start_travels_with_it) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml(
      "---\n# about b\nb: 2\n# about a\na: 1\n", metadata)};
  document.reorder(
      [](const auto &left, const auto &right) { return left < right; });
  EXPECT_EQ(stringify(document, metadata),
            "---\n# about a\na: 1\n# about b\nb: 2\n");
}

TEST(comment_above_the_first_key_is_written_back_unchanged) {
  const std::string input{"# about foo\nfoo: bar\nbaz: qux\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(comment_separated_from_the_first_key_is_written_back_unchanged) {
  const std::string input{"# header\n\n# about foo\nfoo: bar\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(mutated_scalar_preserves_sibling_content) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{
      sourcemeta::core::parse_yaml("foo: 'bar'\nbaz: 'qux'\n", metadata)};
  document.assign("baz", sourcemeta::core::JSON{"new"});
  EXPECT_EQ(stringify(document, metadata), "foo: 'bar'\nbaz: 'new'\n");
}

TEST(mutated_nested_scalar) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("foo:\n  bar: 'baz'\n", metadata)};
  document.at("foo").assign("bar", sourcemeta::core::JSON{"qux"});
  EXPECT_EQ(stringify(document, metadata), "foo:\n  bar: 'qux'\n");
}

TEST(mutated_sequence_item) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("- 'one'\n- 'two'\n", metadata)};
  document.at(1) = sourcemeta::core::JSON{"three"};
  EXPECT_EQ(stringify(document, metadata), "- 'one'\n- 'three'\n");
}

TEST(mutated_flow_sequence_item) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{
      sourcemeta::core::parse_yaml("foo: ['one', 'two']\n", metadata)};
  document.at("foo").at(0) = sourcemeta::core::JSON{"three"};
  EXPECT_EQ(stringify(document, metadata), "foo: ['three', 'two']\n");
}

TEST(mutated_scalar_under_quoted_key) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("\"foo\": 'bar'\n", metadata)};
  document.assign("foo", sourcemeta::core::JSON{"qux"});
  EXPECT_EQ(stringify(document, metadata), "\"foo\": 'qux'\n");
}

TEST(mutated_scalar_with_comments) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("# leading\nfoo: 'bar' # inline\n",
                                             metadata)};
  document.assign("foo", sourcemeta::core::JSON{"qux"});
  EXPECT_EQ(stringify(document, metadata), "# leading\nfoo: 'qux' # inline\n");
}

TEST(renamed_quoted_key_reverts_to_plain) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("\"foo\": bar\n", metadata)};
  document.erase("foo");
  document.assign("baz", sourcemeta::core::JSON{"bar"});
  EXPECT_EQ(stringify(document, metadata), "baz: bar\n");
}

TEST(mutated_alias_value) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("a: &x 1\nb: *x\n", metadata)};
  document.assign("b", sourcemeta::core::JSON{2});
  EXPECT_EQ(stringify(document, metadata), "a: &x 1\nb: 2\n");
}

TEST(mutated_anchor_value) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("a: &x 1\nb: *x\n", metadata)};
  document.assign("a", sourcemeta::core::JSON{2});
  EXPECT_EQ(stringify(document, metadata), "a: &x 2\nb: 1\n");
}

TEST(mutated_alias_and_anchor_to_the_same_value) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("a: &x 1\nb: *x\n", metadata)};
  document.assign("a", sourcemeta::core::JSON{2});
  document.assign("b", sourcemeta::core::JSON{2});
  EXPECT_EQ(stringify(document, metadata), "a: &x 2\nb: *x\n");
}

TEST(mutated_alias_to_null) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("a: &x null\nb: *x\n", metadata)};
  document.assign("b", sourcemeta::core::JSON{1});
  EXPECT_EQ(stringify(document, metadata), "a: &x null\nb: 1\n");
}

TEST(mutated_alias_in_flow_sequence) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("c: [&y 1, *y]\n", metadata)};
  document.at("c").at(1) = sourcemeta::core::JSON{2};
  EXPECT_EQ(stringify(document, metadata), "c: [&y 1, 2]\n");
}

TEST(mutated_alias_to_mapping) {
  const std::string input{R"YAML(defaults: &defaults
  color: red
ref: *defaults
)YAML"};
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml(input, metadata)};
  document.at("ref").assign("color", sourcemeta::core::JSON{"blue"});
  EXPECT_EQ(stringify(document, metadata), R"YAML(defaults: &defaults
  color: red
ref:
  color: blue
)YAML");
}

TEST(mutated_alias_to_sequence) {
  const std::string input{R"YAML(defaults: &defaults
  - one
ref: *defaults
)YAML"};
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml(input, metadata)};
  document.at("ref").at(0) = sourcemeta::core::JSON{"two"};
  EXPECT_EQ(stringify(document, metadata), R"YAML(defaults: &defaults
  - one
ref:
  - two
)YAML");
}

TEST(mutated_alias_in_sequence_item) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("- &x 1\n- *x\n", metadata)};
  document.at(1) = sourcemeta::core::JSON{2};
  EXPECT_EQ(stringify(document, metadata), "- &x 1\n- 2\n");
}

// A block scalar used as a mapping key is written back as a quoted scalar.
// What such a key stands for rests on the indicator, the chomping and the
// folding it was written with together, so writing it back in block form
// without carrying all three names a different key than the one read.
TEST(block_scalar_as_an_explicit_key_keeps_the_key_it_stands_for) {
  EXPECT_EQ(roundtrip_value("? |\n  text\n: value\n"),
            sourcemeta::core::parse_yaml("? |\n  text\n: value\n"));
  EXPECT_EQ(roundtrip_value("? |2\n   text\n: value\n"),
            sourcemeta::core::parse_yaml("? |2\n   text\n: value\n"));
  EXPECT_EQ(roundtrip_value("? |\n  text"),
            sourcemeta::core::parse_yaml("? |\n  text"));
  EXPECT_EQ(roundtrip_value("? >\n  one\n\n  two\n: value\n"),
            sourcemeta::core::parse_yaml("? >\n  one\n\n  two\n: value\n"));
  EXPECT_EQ(roundtrip_value("? |2-\n   text\n: value\n"),
            sourcemeta::core::parse_yaml("? |2-\n   text\n: value\n"));
}

// A key is written back without the indicator that can open an explicit one,
// so quoted text spanning lines cannot be replayed as it was read. Replaying
// it put a line break inside a key that nothing marked as explicit, which is
// not a document that can be read again.
TEST(multiline_quoted_explicit_key_is_written_on_one_line) {
  const auto once{roundtrip("? \"one\n  two\"\n: value\n")};
  EXPECT_EQ(once, "\"one two\": value\n");
  EXPECT_EQ(roundtrip(once), once);
  EXPECT_EQ(roundtrip_value("? \"one\n  two\"\n: value\n"),
            sourcemeta::core::parse_yaml("? \"one\n  two\"\n: value\n"));
}

// A document that separates its lines with a carriage return and a line feed
// is written back the same way, which the roundtrip remembers of the whole
// document rather than of each line
TEST(crlf_comment_on_a_mapping_entry) {
  EXPECT_EQ(roundtrip("foo: 1 # note\r\nbar: 2\r\n"),
            "foo: 1 # note\r\nbar: 2\r\n");
}

TEST(crlf_comment_on_its_own_line) {
  EXPECT_EQ(roundtrip("# note\r\nfoo: 1\r\n"), "# note\r\nfoo: 1\r\n");
}

TEST(crlf_flow_sequence_entry_without_a_space) {
  EXPECT_EQ(roundtrip("[1,\r\n2]\r\n"), "[1, 2]\r\n");
}

TEST(crlf_mapping) {
  EXPECT_EQ(roundtrip("foo: 1\r\nbar: 2\r\n"), "foo: 1\r\nbar: 2\r\n");
}

TEST(crlf_sequence) {
  EXPECT_EQ(roundtrip("- 1\r\n- 2\r\n"), "- 1\r\n- 2\r\n");
}

TEST(crlf_literal_block_scalar) {
  EXPECT_EQ(roundtrip("text: |\r\n  one\r\n  two\r\n"),
            "text: |\r\n  one\r\n  two\r\n");
}

TEST(crlf_folded_block_scalar) {
  EXPECT_EQ(roundtrip("text: >\r\n  one\r\n  two\r\n"),
            "text: >\r\n  one\r\n  two\r\n");
}

TEST(crlf_blank_line_between_entries) {
  EXPECT_EQ(roundtrip("foo: 1\r\n\r\nbar: 2\r\n"), "foo: 1\r\n\r\nbar: 2\r\n");
}

TEST(crlf_anchor_and_alias) {
  EXPECT_EQ(roundtrip("foo: &a 1\r\nbar: *a\r\n"), "foo: &a 1\r\nbar: *a\r\n");
}

TEST(crlf_tag) {
  EXPECT_EQ(roundtrip("foo: !!str 1\r\n"), "foo: !!str 1\r\n");
}

TEST(crlf_document_markers) {
  EXPECT_EQ(roundtrip("---\r\nfoo: 1\r\n...\r\n"), "---\r\nfoo: 1\r\n...\r\n");
}

TEST(crlf_plain_scalar_over_two_lines) {
  EXPECT_EQ(roundtrip("text: one\r\n  two\r\n"), "text: one\r\n  two\r\n");
}

// A carriage return on its own is a line break too, but it is not the pair the
// document is remembered as using, so the lines come back separated by a line
// feed
TEST(lone_carriage_return_as_a_line_break) {
  EXPECT_EQ(roundtrip("foo: 1\rbar: 2\r"), "foo: 1\nbar: 2\n");
}

// A round trip describes the one document it was read from, and a run of end
// markers closes that document rather than opening another, so the stream
// still holds nothing a round trip could not write back
TEST(read_file_with_roundtrip_accepts_a_run_of_end_markers) {
  sourcemeta::core::YAMLRoundTrip metadata;
  const auto document{sourcemeta::core::read_yaml(
      std::filesystem::path{STUBS_PATH} /
          "single_document_with_two_end_markers.yaml",
      metadata)};
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.at("foo"), sourcemeta::core::JSON{1});
}

TEST(folded_block_scalar_with_an_empty_line_deeper_than_its_content) {
  EXPECT_EQ(roundtrip("a: >\n  x\n    \n  y\n"), "a: >\n  x\n    \n  y\n");
}

TEST(flow_sequence_entry_separator_followed_by_a_line_break) {
  EXPECT_EQ(roundtrip("[ a,\n  b ]\n"), "[ a, b ]\n");
}

TEST(nested_explicit_key_mapping_is_written_without_the_indicator) {
  const auto once{roundtrip("a:\n  ? b\n  : c\n")};
  EXPECT_EQ(once, "a:\n  b: c\n");
  EXPECT_EQ(roundtrip(once), once);
  EXPECT_EQ(roundtrip_value("a:\n  ? b\n  : c\n"),
            sourcemeta::core::parse_yaml("a:\n  ? b\n  : c\n"));
}

// YAML 1.2.2 production 96 lets a node carry an anchor or a tag with nothing
// after it, which at the root of a document leaves the document itself empty
TEST(anchor_on_an_empty_document_root) {
  const std::string input{"--- &a\n"};
  EXPECT_EQ(roundtrip(input), input);
}

// A node property of the document itself is written against the start marker,
// so what it describes begins on the line after, and a tag that settles the
// type of an empty value is spelled out there the way it is anywhere else
TEST(tag_on_an_empty_document_root) {
  EXPECT_EQ(roundtrip("--- !!str\n"), "--- !!str\n\"\"\n");
}

TEST(tag_and_anchor_on_an_empty_document_root) {
  EXPECT_EQ(roundtrip("--- !!str &a\n"), "--- !!str &a\n\"\"\n");
}

TEST(tag_on_a_document_root_holding_a_scalar) {
  EXPECT_EQ(roundtrip("--- !!str x\n"), "--- !!str\nx\n");
}

// YAML 1.2.2 Section 7.1 has an alias in key position stand for the value of
// its anchor, and an explicit key is written back the way it was read
TEST(explicit_key_that_is_an_alias) {
  const std::string input{R"YAML(x: &a zzz
? *a
: 2
)YAML"};
  EXPECT_EQ(roundtrip(input), "x: &a zzz\nzzz: 2\n");
}

TEST(trailing_document_end_marker_is_written_back) {
  const std::string input{"key: 1\n...\n"};
  EXPECT_EQ(roundtrip(input), input);
}

// YAML 1.2.2 production 137 separates flow entries with a comma, which needs no
// space after it, and that spelling travels with the collection
TEST(flow_mapping_without_a_space_after_the_comma) {
  const std::string input{"{a: 1,b: 2}\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(flow_mapping_entry_without_a_value_and_no_space_after_the_comma) {
  EXPECT_EQ(roundtrip("{a,b: 2}\n"), "{a: ,b: 2}\n");
}

// A node property of the document itself travels with the start marker,
// whatever kind of node it goes on to describe
TEST(anchor_on_a_document_root_holding_a_sequence) {
  const std::string input{"--- &a\n- 1\n"};
  EXPECT_EQ(roundtrip(input), input);
}

TEST(tag_on_a_document_root_holding_a_mapping) {
  const std::string input{"--- !!map\na: 1\n"};
  EXPECT_EQ(roundtrip(input), input);
}

// YAML 1.2.2 production 140 admits a single pair as a flow sequence entry, and
// Section 10.3.2 resolves the value it leaves out to null
TEST(flow_sequence_holding_a_pair_without_a_value) {
  EXPECT_EQ(roundtrip("[a: ]\n"), "[{a: }]\n");
}

// YAML 1.2.2 production 205 writes a document end marker on its own, so a
// stream may carry several of them before it ends, and what they end is still
// the one document the round-trip describes
TEST(several_document_end_markers) {
  sourcemeta::core::YAMLRoundTrip roundtrip;
  const auto result{
      sourcemeta::core::parse_yaml(std::string{"a: 1\n...\n...\n"}, roundtrip)};
  EXPECT_EQ(result, sourcemeta::core::parse_json(R"JSON({ "a": 1 })JSON"));
}

// YAML 1.2.2 Section 8.1.1.1 reads the content indentation of a block scalar
// that carries no indicator off its first non-empty line, so content opening
// with empty lines is what makes that reading look past them
TEST(block_scalar_opening_with_an_empty_line) {
  EXPECT_EQ(roundtrip("a: |\n\n  one\n"), "a: |\n\n  one\n");
}

// Section 8.1.1.2 clips the trailing line breaks of content that holds no
// non-empty line down to nothing, so the value is empty and what is written
// back carries the block style without the lines that produced it
TEST(block_scalar_of_only_empty_lines) {
  EXPECT_EQ(roundtrip("a: |\n\n\n"), "a: |\n");
  EXPECT_EQ(roundtrip_value("a: |\n\n\n"),
            sourcemeta::core::parse_json(R"JSON({ "a": "" })JSON"));
}

// A key whose value is left out holds the null that YAML reads there, which a
// round trip writes back the way it was given rather than spelling the null out
TEST(block_mapping_key_with_no_value_at_the_end_of_the_document) {
  EXPECT_EQ(roundtrip("a:\n"), "a:\n");
}

TEST(block_mapping_keys_with_no_values) {
  EXPECT_EQ(roundtrip("a:\nb:\n"), "a:\nb:\n");
}

// A flow mapping may leave out the separator along with the value, which has
// nowhere to be written back to, so the null is spelled out instead
TEST(flow_mapping_key_with_no_separator_or_value) {
  EXPECT_EQ(roundtrip("{a}\n"), "{a: }\n");
}

TEST(flow_mapping_last_key_with_no_separator_or_value) {
  EXPECT_EQ(roundtrip("{a: 1, b}\n"), "{a: 1, b: }\n");
}

// Round-trip metadata describes the one document it was read from, so the
// marker that ends a document is read past rather than taken for content
TEST(document_end_marker_alone) {
  EXPECT_EQ(roundtrip("a: 1\n...\n"), "a: 1\n...\n");
}

TEST(repeated_document_end_markers) {
  EXPECT_EQ(roundtrip("a: 1\n...\n...\n"), "a: 1\n...\n");
}

// A tab is the one control character a single-quoted scalar may carry, so a
// value holding one is still written back in that style
TEST(single_quoted_scalar_holding_a_tab) {
  EXPECT_EQ(roundtrip("a: 'x\ty'\n"), "a: 'x\ty'\n");
}

// YAML 1.2.2 Section 8.1.1.1 reads the content indentation of a block scalar
// off its first non-empty line, so content of nothing but empty lines offers
// none to read. Clip chomping leaves such content the empty string, which is
// written back as a block scalar holding nothing, and reads back the same
TEST(literal_block_scalar_of_empty_lines_only) {
  EXPECT_TRUE(
      sourcemeta::core::parse_yaml("a: |\n\n\n").at("a").to_string().empty());
  EXPECT_EQ(roundtrip("a: |\n\n\n"), "a: |\n");
  EXPECT_EQ(roundtrip("a: |\n"), "a: |\n");
}

TEST(literal_block_scalar_with_an_indicator_before_the_chomping) {
  EXPECT_EQ(roundtrip("a: |2-\n    x\n"), "a: |2-\n    x\n");
}

TEST(folded_block_scalar_that_strips) {
  EXPECT_EQ(roundtrip("a: >-\n  x\n"), "a: >-\n  x\n");
}

TEST(double_quoted_scalar_ending_in_a_space) {
  EXPECT_EQ(roundtrip("a: \"x \"\n"), "a: \"x \"\n");
}

TEST(single_quoted_scalar_holding_a_comment_indicator) {
  EXPECT_EQ(roundtrip("a: 'a#b'\n"), "a: 'a#b'\n");
}

TEST(literal_block_scalar_that_keeps) {
  EXPECT_EQ(roundtrip("a: |+\n  x\n\n"), "a: |+\n  x\n\n");
}

// YAML 1.2.2 Section 7.1 lets a node property stand on a node that is empty,
// which at the top of a document is the document's own node
TEST(root_anchor_on_an_empty_node) {
  EXPECT_EQ(roundtrip("&a\n"), "");
}

TEST(root_tag_on_an_empty_node) {
  EXPECT_EQ(roundtrip("!!str\n"), "!!str \"\"\n");
}

TEST(root_anchor_on_an_empty_node_after_a_document_start) {
  EXPECT_EQ(roundtrip("--- &a\n"), "--- &a\n");
}

TEST(root_anchor_and_tag_on_an_empty_node) {
  EXPECT_EQ(roundtrip("&a !!str\n"), "&a !!str \"\"\n");
}

// Metadata describes the document it was read from, so a node added since
// then has no style recorded for it and is written in the default one
TEST(stringify_a_sequence_added_after_reading) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("a: [1, 2]\n", metadata)};
  document.assign("b", sourcemeta::core::parse_json("[3]"));
  EXPECT_EQ(stringify(document, metadata), "a: [1, 2]\nb:\n  - 3\n");
}

TEST(stringify_a_mapping_added_after_reading) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("a: 1\n", metadata)};
  document.assign("b", sourcemeta::core::parse_json("{\"c\": 2}"));
  EXPECT_EQ(stringify(document, metadata), "a: 1\nb:\n  c: 2\n");
}

TEST(stringify_a_block_sequence_entry_added_after_reading) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("a:\n  - 1\n", metadata)};
  document.at("a").push_back(sourcemeta::core::parse_json("null"));
  EXPECT_EQ(stringify(document, metadata), "a:\n  - 1\n  -\n");
}

TEST(stringify_a_flow_sequence_entry_added_after_reading) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("a: [1]\n", metadata)};
  document.at("a").push_back(sourcemeta::core::parse_json("null"));
  EXPECT_EQ(stringify(document, metadata), "a: [1, null]\n");
}

// A style recorded for a node describes the value that was read there, so a
// value put in its place keeps the style only where the style still fits it
TEST(stringify_a_single_quoted_scalar_whose_value_changed) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("a: 'x'\n", metadata)};
  document.assign("a", sourcemeta::core::parse_json(R"("y")"));
  EXPECT_EQ(stringify(document, metadata), "a: 'y'\n");
}

// A tag names the type of what it was read on, so one recorded for a string
// says nothing about a number put in its place and is left out
TEST(stringify_a_tagged_scalar_whose_type_changed) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("a: !!str x\n", metadata)};
  document.assign("a", sourcemeta::core::parse_json("5"));
  EXPECT_EQ(stringify(document, metadata), "a: 5\n");
}

TEST(stringify_a_flow_sequence_whose_size_changed) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("a: [1, 2]\n", metadata)};
  document.assign("a", sourcemeta::core::parse_json("[1]"));
  EXPECT_EQ(stringify(document, metadata), "a: [1]\n");
}

// A key added since the document was read has no style recorded for it, and
// takes quoting where what it spells needs it
TEST(stringify_a_key_added_after_reading_that_needs_quoting) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("a: 1\n", metadata)};
  const std::string key{"needs: quoting"};
  document.assign(key, sourcemeta::core::parse_json("1"));
  EXPECT_EQ(stringify(document, metadata), "a: 1\n\"needs: quoting\": 1\n");
}

TEST(stringify_a_block_scalar_whose_value_changed) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("a: |\n  x\n", metadata)};
  document.assign("a", sourcemeta::core::parse_json(R"("z\n")"));
  EXPECT_EQ(stringify(document, metadata), "a: |\n  z\n");
}

// A plain scalar cannot carry a trailing space, as reading one back would
// drop it, so a value that ends in one takes quoting instead
TEST(stringify_a_plain_scalar_whose_value_gained_a_trailing_space) {
  sourcemeta::core::YAMLRoundTrip metadata;
  auto document{sourcemeta::core::parse_yaml("a: x\n", metadata)};
  document.assign("a", sourcemeta::core::parse_json(R"("x ")"));
  EXPECT_EQ(stringify(document, metadata), "a: \"x \"\n");
}

// A tab is the one control character a single-quoted scalar may carry, which
// holds for a key as much as for a value
TEST(single_quoted_key_holding_a_tab) {
  EXPECT_EQ(roundtrip("'a\tb': 1\n"), "'a\tb': 1\n");
}

// YAML 1.2.2 Section 8.1.1.1 reads the content indentation of a block scalar
// off its first non-empty line, so content of nothing but line breaks offers
// none and the indicator has to be written out for it to read back
TEST(kept_block_scalar_of_line_breaks_only) {
  EXPECT_EQ(roundtrip("a: |+\n\n\n"), "a: |+2\n\n\n");
}

TEST(kept_block_scalar_with_trailing_line_breaks) {
  EXPECT_EQ(roundtrip("a: |+\n  x\n\n\n"), "a: |+\n  x\n\n\n");
}

// YAML 1.2.2 production 158 holds an implicit key of a block mapping to one
// line, while a flow mapping lets one span lines. Such a key is recorded under
// the style it was read with but not under the text, as writing the text back
// would put a line break inside a key that nothing marks as explicit, so it is
// written out afresh on one line
TEST(flow_mapping_single_quoted_key_spanning_two_lines) {
  EXPECT_EQ(roundtrip("{'a\n  b': 1}\n"), "{'a b': 1}\n");
}

TEST(flow_mapping_double_quoted_key_spanning_two_lines) {
  EXPECT_EQ(roundtrip("{\"a\n  b\": 1}\n"), "{\"a b\": 1}\n");
}

TEST(flow_mapping_single_quoted_key_spanning_two_lines_holding_a_tab) {
  EXPECT_EQ(roundtrip("{'a\tb\n  c': 1}\n"), "{'a\tb c': 1}\n");
}

TEST(flow_mapping_single_quoted_key_on_one_line) {
  EXPECT_EQ(roundtrip("{'a b': 1}\n"), "{'a b': 1}\n");
}

// A separator that no space follows is written back the way it was read, which
// holds for one closing an entry whose value was left out as much as for one
// closing an entry that carries a value
TEST(flow_mapping_compact_separator_after_a_value_that_was_left_out) {
  EXPECT_EQ(roundtrip("{a: ,b: 1}\n"), "{a: ,b: 1}\n");
}

// An explicit key indicator is presentation that the entry it opens does not
// need once the key is known, so the entry is written back without it
TEST(flow_mapping_explicit_key_is_written_without_the_indicator) {
  EXPECT_EQ(roundtrip("{? a : b}\n"), "{a: b}\n");
}

TEST(flow_sequence_explicit_pair_is_written_as_a_mapping) {
  EXPECT_EQ(roundtrip("[? a : b]\n"), "[{a: b}]\n");
}

TEST(flow_mapping_explicit_key_indicator_alone_is_written_as_an_empty_key) {
  EXPECT_EQ(roundtrip("{? }\n"), "{\"\": }\n");
}

TEST(flow_sequence_pair_with_no_key_is_written_as_a_mapping) {
  EXPECT_EQ(roundtrip("[ : ]\n"), "[ {\"\": } ]\n");
}

TEST(block_mapping_explicit_key_indicator_alone_is_written_as_an_empty_key) {
  EXPECT_EQ(roundtrip("?\na: 1\n"), "\"\":\na: 1\n");
}

// An anchor on a node that holds nothing is kept, and what it names is written
// out so that the anchor has a node to stand on
TEST(flow_sequence_anchored_empty_entry_is_written_with_its_anchor) {
  EXPECT_EQ(roundtrip("[ &a ]\n"), "[ &a null ]\n");
}

TEST(flow_mapping_anchored_empty_value_is_written_with_its_anchor) {
  EXPECT_EQ(roundtrip("{a: &x , b: 1}\n"), "{a: &x, b: 1}\n");
}

// YAML 1.2.2 Section 8.2.1 leaves a block sequence that is the value of a
// mapping key free to sit at the indentation of that key rather than one level
// further in, which is written back the way it was read
TEST(unindented_sequence_under_a_mapping_key) {
  EXPECT_EQ(roundtrip("a:\n- 1\n"), "a:\n- 1\n");
}

TEST(indented_sequence_under_a_mapping_key) {
  EXPECT_EQ(roundtrip("a:\n  - 1\n"), "a:\n  - 1\n");
}

// Where a root node carries its properties is not among the styles that are
// recorded, so they are written on the document start marker whichever line
// they were read from
TEST(root_node_properties_below_the_document_marker) {
  EXPECT_EQ(roundtrip("---\n&anchor foo\n"), "--- &anchor\nfoo\n");
}

TEST(root_tag_below_the_document_marker) {
  EXPECT_EQ(roundtrip("---\n!!str foo\n"), "--- !!str\nfoo\n");
}

// A space just inside the delimiters is given away by the first entry sharing
// the opening line, so a collection written across lines keeps none
TEST(flow_sequence_with_its_first_entry_on_the_next_line) {
  EXPECT_EQ(roundtrip("foo: [\n  1, 2 ]\n"), "foo: [1, 2]\n");
}

TEST(double_quoted_scalar_with_multi_byte_characters) {
  EXPECT_EQ(roundtrip("foo: \"caf\xc3\xa9\"\n"), "foo: \"caf\xc3\xa9\"\n");
}

TEST(tag_without_an_anchor) {
  EXPECT_EQ(roundtrip("foo: !!str bar\n"), "foo: !!str bar\n");
}
