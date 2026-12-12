#include <sourcemeta/core/io.h>
#include <sourcemeta/core/json.h>
#include <sourcemeta/core/test.h>
#include <sourcemeta/core/yaml.h>

#include <filesystem> // std::filesystem::path
#include <sstream>    // std::istringstream
#include <tuple>      // std::tuple, std::get
#include <vector>     // std::vector

#define PARSE_YAML_WITH_TRACES(result, input, expected_size)                   \
  std::vector<std::tuple<sourcemeta::core::JSON::ParsePhase,                   \
                         sourcemeta::core::JSON::Type, std::uint64_t,          \
                         std::uint64_t, sourcemeta::core::JSON::ParseContext,  \
                         std::size_t, std::string>>                            \
      traces;                                                                  \
  sourcemeta::core::JSON result{nullptr};                                      \
  sourcemeta::core::parse_yaml(                                                \
      input, result,                                                           \
      [&traces](const sourcemeta::core::JSON::ParsePhase phase,                \
                const sourcemeta::core::JSON::Type type,                       \
                const std::uint64_t line, const std::uint64_t column,          \
                const sourcemeta::core::JSON::ParseContext context,            \
                const std::size_t index,                                       \
                const sourcemeta::core::JSON::StringView property) {           \
        traces.emplace_back(phase, type, line, column, context, index,         \
                            std::string{property});                            \
      });                                                                      \
  EXPECT_EQ(traces.size(), expected_size)

#define READ_YAML_OR_JSON_WITH_TRACES(result, input, expected_size)            \
  std::vector<std::tuple<sourcemeta::core::JSON::ParsePhase,                   \
                         sourcemeta::core::JSON::Type, std::uint64_t,          \
                         std::uint64_t, sourcemeta::core::JSON::ParseContext,  \
                         std::size_t, std::string>>                            \
      traces;                                                                  \
  sourcemeta::core::JSON result{nullptr};                                      \
  sourcemeta::core::read_yaml_or_json(                                         \
      input, result,                                                           \
      [&traces](const sourcemeta::core::JSON::ParsePhase phase,                \
                const sourcemeta::core::JSON::Type type,                       \
                const std::uint64_t line, const std::uint64_t column,          \
                const sourcemeta::core::JSON::ParseContext context,            \
                const std::size_t index,                                       \
                const sourcemeta::core::JSON::StringView property) {           \
        traces.emplace_back(phase, type, line, column, context, index,         \
                            std::string{property});                            \
      });                                                                      \
  EXPECT_EQ(traces.size(), expected_size)

#define EXPECT_TRACE(index, expected_phase, expected_type, expected_line,      \
                     expected_column, expected_context, expected_index,        \
                     expected_property)                                        \
  EXPECT_EQ(std::get<0>(traces.at(index)),                                     \
            sourcemeta::core::JSON::ParsePhase::expected_phase);               \
  EXPECT_EQ(std::get<1>(traces.at(index)),                                     \
            sourcemeta::core::JSON::Type::expected_type);                      \
  EXPECT_EQ(std::get<2>(traces.at(index)), expected_line);                     \
  EXPECT_EQ(std::get<3>(traces.at(index)), expected_column);                   \
  EXPECT_EQ(std::get<4>(traces.at(index)),                                     \
            sourcemeta::core::JSON::ParseContext::expected_context);           \
  EXPECT_EQ(std::get<5>(traces.at(index)), expected_index);                    \
  EXPECT_EQ(std::get<6>(traces.at(index)), expected_property)

TEST(yaml_true) {
  const auto *const input{"true"};
  PARSE_YAML_WITH_TRACES(document, input, 2);
  EXPECT_TRACE(0, Pre, Boolean, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Post, Boolean, 1, 4, Root, 0, "");
}

TEST(yaml_false) {
  const auto *const input{"false"};
  PARSE_YAML_WITH_TRACES(document, input, 2);
  EXPECT_TRACE(0, Pre, Boolean, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Post, Boolean, 1, 5, Root, 0, "");
}

TEST(yaml_null) {
  const auto *const input{"null"};
  PARSE_YAML_WITH_TRACES(document, input, 2);
  EXPECT_TRACE(0, Pre, Null, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Post, Null, 1, 4, Root, 0, "");
}

TEST(yaml_string) {
  const auto *const input{"\"foo\""};
  PARSE_YAML_WITH_TRACES(document, input, 2);
  EXPECT_TRACE(0, Pre, String, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Post, String, 1, 5, Root, 0, "");
}

TEST(yaml_integer) {
  const auto *const input{"1234"};
  PARSE_YAML_WITH_TRACES(document, input, 2);
  EXPECT_TRACE(0, Pre, Integer, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Post, Integer, 1, 4, Root, 0, "");
}

TEST(yaml_real) {
  const auto *const input{"3.5"};
  PARSE_YAML_WITH_TRACES(document, input, 2);
  EXPECT_TRACE(0, Pre, Real, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Post, Real, 1, 3, Root, 0, "");
}

TEST(yaml_empty_array) {
  const auto *const input{"[]"};
  PARSE_YAML_WITH_TRACES(document, input, 2);
  EXPECT_TRACE(0, Pre, Array, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Post, Array, 1, 2, Root, 0, "");
}

TEST(yaml_array_integers) {
  const auto *const input{"[1, 2, 3]"};
  PARSE_YAML_WITH_TRACES(document, input, 8);
  EXPECT_TRACE(0, Pre, Array, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Integer, 1, 2, Index, 0, "");
  EXPECT_TRACE(2, Post, Integer, 1, 2, Root, 0, "");
  EXPECT_TRACE(3, Pre, Integer, 1, 5, Index, 1, "");
  EXPECT_TRACE(4, Post, Integer, 1, 5, Root, 0, "");
  EXPECT_TRACE(5, Pre, Integer, 1, 8, Index, 2, "");
  EXPECT_TRACE(6, Post, Integer, 1, 8, Root, 0, "");
  EXPECT_TRACE(7, Post, Array, 1, 9, Root, 0, "");
}

TEST(yaml_empty_object) {
  const auto *const input{"{}"};
  PARSE_YAML_WITH_TRACES(document, input, 2);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Post, Object, 1, 2, Root, 0, "");
}

TEST(yaml_object_simple) {
  const auto *const input{R"({"foo": "bar"})"};
  PARSE_YAML_WITH_TRACES(document, input, 4);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, String, 1, 2, Property, 0, "foo");
  EXPECT_TRACE(2, Post, String, 1, 13, Root, 0, "");
  EXPECT_TRACE(3, Post, Object, 1, 14, Root, 0, "");
}

TEST(yaml_block_mapping_multiline) {
  const auto *const input{"foo: bar\nbaz: qux\ntest: 123"};
  PARSE_YAML_WITH_TRACES(document, input, 8);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, String, 1, 1, Property, 0, "foo");
  EXPECT_TRACE(2, Post, String, 1, 8, Root, 0, "");
  EXPECT_TRACE(3, Pre, String, 2, 1, Property, 0, "baz");
  EXPECT_TRACE(4, Post, String, 2, 8, Root, 0, "");
  EXPECT_TRACE(5, Pre, Integer, 3, 1, Property, 0, "test");
  EXPECT_TRACE(6, Post, Integer, 3, 9, Root, 0, "");
  EXPECT_TRACE(7, Post, Object, 4, 0, Root, 0, "");
}

TEST(yaml_block_sequence_multiline) {
  const auto *const input{"- foo\n- bar\n- baz"};
  PARSE_YAML_WITH_TRACES(document, input, 8);
  EXPECT_TRACE(0, Pre, Array, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, String, 1, 3, Index, 0, "");
  EXPECT_TRACE(2, Post, String, 1, 5, Root, 0, "");
  EXPECT_TRACE(3, Pre, String, 2, 3, Index, 1, "");
  EXPECT_TRACE(4, Post, String, 2, 5, Root, 0, "");
  EXPECT_TRACE(5, Pre, String, 3, 3, Index, 2, "");
  EXPECT_TRACE(6, Post, String, 3, 5, Root, 0, "");
  EXPECT_TRACE(7, Post, Array, 4, 0, Root, 0, "");
}

TEST(yaml_nested_arrays) {
  const auto *const input{"[[1, 2], [3, 4]]"};
  PARSE_YAML_WITH_TRACES(document, input, 14);
  EXPECT_TRACE(0, Pre, Array, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Array, 1, 2, Index, 0, "");
  EXPECT_TRACE(2, Pre, Integer, 1, 3, Index, 0, "");
  EXPECT_TRACE(3, Post, Integer, 1, 3, Root, 0, "");
  EXPECT_TRACE(4, Pre, Integer, 1, 6, Index, 1, "");
  EXPECT_TRACE(5, Post, Integer, 1, 6, Root, 0, "");
  EXPECT_TRACE(6, Post, Array, 1, 7, Root, 0, "");
  EXPECT_TRACE(7, Pre, Array, 1, 10, Index, 1, "");
  EXPECT_TRACE(8, Pre, Integer, 1, 11, Index, 0, "");
  EXPECT_TRACE(9, Post, Integer, 1, 11, Root, 0, "");
  EXPECT_TRACE(10, Pre, Integer, 1, 14, Index, 1, "");
  EXPECT_TRACE(11, Post, Integer, 1, 14, Root, 0, "");
  EXPECT_TRACE(12, Post, Array, 1, 15, Root, 0, "");
  EXPECT_TRACE(13, Post, Array, 1, 16, Root, 0, "");
}

TEST(yaml_nested_objects) {
  const auto *const input{R"({"outer": {"inner": "value"}})"};
  PARSE_YAML_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Object, 1, 2, Property, 0, "outer");
  EXPECT_TRACE(2, Pre, String, 1, 12, Property, 0, "inner");
  EXPECT_TRACE(3, Post, String, 1, 27, Root, 0, "");
  EXPECT_TRACE(4, Post, Object, 1, 28, Root, 0, "");
  EXPECT_TRACE(5, Post, Object, 1, 29, Root, 0, "");
}

TEST(yaml_block_nested_objects) {
  const auto *const input{"outer:\n  inner:\n    deep: value"};
  PARSE_YAML_WITH_TRACES(document, input, 8);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Object, 1, 1, Property, 0, "outer");
  EXPECT_TRACE(2, Pre, Object, 2, 3, Property, 0, "inner");
  EXPECT_TRACE(3, Pre, String, 3, 5, Property, 0, "deep");
  EXPECT_TRACE(4, Post, String, 3, 15, Root, 0, "");
  EXPECT_TRACE(5, Post, Object, 4, 0, Root, 0, "");
  EXPECT_TRACE(6, Post, Object, 4, 0, Root, 0, "");
  EXPECT_TRACE(7, Post, Object, 4, 0, Root, 0, "");
}

TEST(yaml_block_nested_arrays) {
  const auto *const input{"- - foo\n  - bar\n- - baz"};
  PARSE_YAML_WITH_TRACES(document, input, 12);
  EXPECT_TRACE(0, Pre, Array, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Array, 1, 3, Index, 0, "");
  EXPECT_TRACE(2, Pre, String, 1, 5, Index, 0, "");
  EXPECT_TRACE(3, Post, String, 1, 7, Root, 0, "");
  EXPECT_TRACE(4, Pre, String, 2, 5, Index, 1, "");
  EXPECT_TRACE(5, Post, String, 2, 7, Root, 0, "");
  EXPECT_TRACE(6, Post, Array, 3, 0, Root, 0, "");
  EXPECT_TRACE(7, Pre, Array, 3, 3, Index, 1, "");
  EXPECT_TRACE(8, Pre, String, 3, 5, Index, 0, "");
  EXPECT_TRACE(9, Post, String, 3, 7, Root, 0, "");
  EXPECT_TRACE(10, Post, Array, 4, 0, Root, 0, "");
  EXPECT_TRACE(11, Post, Array, 4, 0, Root, 0, "");
}

TEST(yaml_mixed_block_and_flow) {
  const auto *const input{"array:\n  - {key: value}\n  - [1, 2, 3]"};
  PARSE_YAML_WITH_TRACES(document, input, 16);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Array, 1, 1, Property, 0, "array");
  EXPECT_TRACE(2, Pre, Object, 2, 5, Index, 0, "");
  EXPECT_TRACE(3, Pre, String, 2, 6, Property, 0, "key");
  EXPECT_TRACE(4, Post, String, 2, 15, Root, 0, "");
  EXPECT_TRACE(5, Post, Object, 2, 16, Root, 0, "");
  EXPECT_TRACE(6, Pre, Array, 3, 5, Index, 1, "");
  EXPECT_TRACE(7, Pre, Integer, 3, 6, Index, 0, "");
  EXPECT_TRACE(8, Post, Integer, 3, 6, Root, 0, "");
  EXPECT_TRACE(9, Pre, Integer, 3, 9, Index, 1, "");
  EXPECT_TRACE(10, Post, Integer, 3, 9, Root, 0, "");
  EXPECT_TRACE(11, Pre, Integer, 3, 12, Index, 2, "");
  EXPECT_TRACE(12, Post, Integer, 3, 12, Root, 0, "");
  EXPECT_TRACE(13, Post, Array, 3, 13, Root, 0, "");
  EXPECT_TRACE(14, Post, Array, 4, 0, Root, 0, "");
  EXPECT_TRACE(15, Post, Object, 4, 0, Root, 0, "");
}

TEST(yaml_quoted_strings) {
  const auto *const input{"single: 'foo bar'\ndouble: \"baz qux\""};
  PARSE_YAML_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, String, 1, 1, Property, 0, "single");
  EXPECT_TRACE(2, Post, String, 1, 17, Root, 0, "");
  EXPECT_TRACE(3, Pre, String, 2, 1, Property, 0, "double");
  EXPECT_TRACE(4, Post, String, 2, 17, Root, 0, "");
  EXPECT_TRACE(5, Post, Object, 3, 0, Root, 0, "");
}

TEST(yaml_unquoted_strings) {
  const auto *const input{"plain: hello world\nunquoted: test"};
  PARSE_YAML_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, String, 1, 1, Property, 0, "plain");
  EXPECT_TRACE(2, Post, String, 1, 18, Root, 0, "");
  EXPECT_TRACE(3, Pre, String, 2, 1, Property, 0, "unquoted");
  EXPECT_TRACE(4, Post, String, 2, 14, Root, 0, "");
  EXPECT_TRACE(5, Post, Object, 3, 0, Root, 0, "");
}

TEST(yaml_numbers_various_formats) {
  const auto *const input{
      "decimal: 42\nfloat: 3.5\nnegative: -10\nexponential: 1e10"};
  PARSE_YAML_WITH_TRACES(document, input, 10);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Integer, 1, 1, Property, 0, "decimal");
  EXPECT_TRACE(2, Post, Integer, 1, 11, Root, 0, "");
  EXPECT_TRACE(3, Pre, Real, 2, 1, Property, 0, "float");
  EXPECT_TRACE(4, Post, Real, 2, 10, Root, 0, "");
  EXPECT_TRACE(5, Pre, Integer, 3, 1, Property, 0, "negative");
  EXPECT_TRACE(6, Post, Integer, 3, 13, Root, 0, "");
  EXPECT_TRACE(7, Pre, Decimal, 4, 1, Property, 0, "exponential");
  EXPECT_TRACE(8, Post, Decimal, 4, 17, Root, 0, "");
  EXPECT_TRACE(9, Post, Object, 5, 0, Root, 0, "");
}

TEST(yaml_booleans_all_forms) {
  const auto *const input{"bool_true: true\nbool_false: false"};
  PARSE_YAML_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Boolean, 1, 1, Property, 0, "bool_true");
  EXPECT_TRACE(2, Post, Boolean, 1, 15, Root, 0, "");
  EXPECT_TRACE(3, Pre, Boolean, 2, 1, Property, 0, "bool_false");
  EXPECT_TRACE(4, Post, Boolean, 2, 17, Root, 0, "");
  EXPECT_TRACE(5, Post, Object, 3, 0, Root, 0, "");
}

TEST(yaml_null_values) {
  const auto *const input{"explicit_null: null\n"};
  PARSE_YAML_WITH_TRACES(document, input, 4);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Null, 1, 1, Property, 0, "explicit_null");
  EXPECT_TRACE(2, Post, Null, 1, 19, Root, 0, "");
  EXPECT_TRACE(3, Post, Object, 2, 0, Root, 0, "");
}

TEST(yaml_empty_values) {
  const auto *const input{"empty_key:"};
  PARSE_YAML_WITH_TRACES(document, input, 4);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Null, 1, 1, Property, 0, "empty_key");
  EXPECT_TRACE(2, Post, Null, 1, 10, Root, 0, "");
  EXPECT_TRACE(3, Post, Object, 2, 0, Root, 0, "");
}

TEST(yaml_simple_multiline_object) {
  const auto *const input{"name: Alice\nage: 30"};
  PARSE_YAML_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, String, 1, 1, Property, 0, "name");
  EXPECT_TRACE(2, Post, String, 1, 11, Root, 0, "");
  EXPECT_TRACE(3, Pre, Integer, 2, 1, Property, 0, "age");
  EXPECT_TRACE(4, Post, Integer, 2, 7, Root, 0, "");
  EXPECT_TRACE(5, Post, Object, 3, 0, Root, 0, "");
}

TEST(yaml_array_of_objects) {
  const auto *const input{"[\n  {id: 1, name: foo},\n  {id: 2, name: bar}\n]"};
  PARSE_YAML_WITH_TRACES(document, input, 14);
  EXPECT_TRACE(0, Pre, Array, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Object, 2, 3, Index, 0, "");
  EXPECT_TRACE(2, Pre, Integer, 2, 4, Property, 0, "id");
  EXPECT_TRACE(3, Post, Integer, 2, 8, Root, 0, "");
  EXPECT_TRACE(4, Pre, String, 2, 11, Property, 0, "name");
  EXPECT_TRACE(5, Post, String, 2, 19, Root, 0, "");
  EXPECT_TRACE(6, Post, Object, 2, 20, Root, 0, "");
  EXPECT_TRACE(7, Pre, Object, 3, 3, Index, 1, "");
  EXPECT_TRACE(8, Pre, Integer, 3, 4, Property, 0, "id");
  EXPECT_TRACE(9, Post, Integer, 3, 8, Root, 0, "");
  EXPECT_TRACE(10, Pre, String, 3, 11, Property, 0, "name");
  EXPECT_TRACE(11, Post, String, 3, 19, Root, 0, "");
  EXPECT_TRACE(12, Post, Object, 3, 20, Root, 0, "");
  EXPECT_TRACE(13, Post, Array, 4, 1, Root, 0, "");
}

TEST(yaml_deeply_nested) {
  const auto *const input{"{a: {b: {c: {d: {e: 42}}}}}"};
  PARSE_YAML_WITH_TRACES(document, input, 12);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Object, 1, 2, Property, 0, "a");
  EXPECT_TRACE(2, Pre, Object, 1, 6, Property, 0, "b");
  EXPECT_TRACE(3, Pre, Object, 1, 10, Property, 0, "c");
  EXPECT_TRACE(4, Pre, Object, 1, 14, Property, 0, "d");
  EXPECT_TRACE(5, Pre, Integer, 1, 18, Property, 0, "e");
  EXPECT_TRACE(6, Post, Integer, 1, 22, Root, 0, "");
  EXPECT_TRACE(7, Post, Object, 1, 23, Root, 0, "");
  EXPECT_TRACE(8, Post, Object, 1, 24, Root, 0, "");
  EXPECT_TRACE(9, Post, Object, 1, 25, Root, 0, "");
  EXPECT_TRACE(10, Post, Object, 1, 26, Root, 0, "");
  EXPECT_TRACE(11, Post, Object, 1, 27, Root, 0, "");
}

TEST(yaml_or_json_stub_test_1) {
  const auto input{std::filesystem::path{STUBS_PATH} / "test_1.yaml"};
  READ_YAML_OR_JSON_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, String, 1, 1, Property, 0, "foo");
  EXPECT_TRACE(2, Post, String, 1, 8, Root, 0, "");
  EXPECT_TRACE(3, Pre, Integer, 2, 1, Property, 0, "baz");
  EXPECT_TRACE(4, Post, Integer, 2, 6, Root, 0, "");
  EXPECT_TRACE(5, Post, Object, 3, 0, Root, 0, "");
}

TEST(yaml_or_json_stub_test_2) {
  const auto input{std::filesystem::path{STUBS_PATH} / "test_1.json"};
  READ_YAML_OR_JSON_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, String, 2, 3, Property, 0, "foo");
  EXPECT_TRACE(2, Post, String, 2, 14, Root, 0, "");
  EXPECT_TRACE(3, Pre, Integer, 3, 3, Property, 0, "baz");
  EXPECT_TRACE(4, Post, Integer, 3, 10, Root, 0, "");
  EXPECT_TRACE(5, Post, Object, 4, 1, Root, 0, "");
}

TEST(yaml_simple_anchor_and_alias) {
  const auto *const input{"anchor: &node foo\nalias: *node"};
  PARSE_YAML_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, String, 1, 1, Property, 0, "anchor");
  EXPECT_TRACE(2, Post, String, 1, 17, Root, 0, "");
  EXPECT_TRACE(3, Pre, String, 2, 1, Property, 0, "alias");
  EXPECT_TRACE(4, Post, String, 2, 12, Root, 0, "");
  EXPECT_TRACE(5, Post, Object, 3, 0, Root, 0, "");
}

TEST(yaml_anchor_object_with_alias) {
  const auto *const input{"original: &obj {x: 1, y: 2}\ncopy: *obj"};
  PARSE_YAML_WITH_TRACES(document, input, 14);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Object, 1, 1, Property, 0, "original");
  EXPECT_TRACE(2, Pre, Integer, 1, 17, Property, 0, "x");
  EXPECT_TRACE(3, Post, Integer, 1, 20, Root, 0, "");
  EXPECT_TRACE(4, Pre, Integer, 1, 23, Property, 0, "y");
  EXPECT_TRACE(5, Post, Integer, 1, 26, Root, 0, "");
  EXPECT_TRACE(6, Post, Object, 1, 27, Root, 0, "");
  EXPECT_TRACE(7, Pre, Object, 2, 1, Property, 0, "copy");
  EXPECT_TRACE(8, Pre, Integer, 1, 17, Property, 0, "x");
  EXPECT_TRACE(9, Post, Integer, 1, 20, Root, 0, "");
  EXPECT_TRACE(10, Pre, Integer, 1, 23, Property, 0, "y");
  EXPECT_TRACE(11, Post, Integer, 1, 26, Root, 0, "");
  EXPECT_TRACE(12, Post, Object, 2, 10, Root, 0, "");
  EXPECT_TRACE(13, Post, Object, 3, 0, Root, 0, "");
}

TEST(yaml_anchor_array_with_multiple_aliases) {
  const auto *const input{
      "items: &list [a, b, c]\nfirst: *list\nsecond: *list"};
  PARSE_YAML_WITH_TRACES(document, input, 26);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Array, 1, 1, Property, 0, "items");
  EXPECT_TRACE(2, Pre, String, 1, 15, Index, 0, "");
  EXPECT_TRACE(3, Post, String, 1, 15, Root, 0, "");
  EXPECT_TRACE(4, Pre, String, 1, 18, Index, 1, "");
  EXPECT_TRACE(5, Post, String, 1, 18, Root, 0, "");
  EXPECT_TRACE(6, Pre, String, 1, 21, Index, 2, "");
  EXPECT_TRACE(7, Post, String, 1, 21, Root, 0, "");
  EXPECT_TRACE(8, Post, Array, 1, 22, Root, 0, "");
  EXPECT_TRACE(9, Pre, Array, 2, 1, Property, 0, "first");
  EXPECT_TRACE(10, Pre, String, 1, 15, Index, 0, "");
  EXPECT_TRACE(11, Post, String, 1, 15, Root, 0, "");
  EXPECT_TRACE(12, Pre, String, 1, 18, Index, 1, "");
  EXPECT_TRACE(13, Post, String, 1, 18, Root, 0, "");
  EXPECT_TRACE(14, Pre, String, 1, 21, Index, 2, "");
  EXPECT_TRACE(15, Post, String, 1, 21, Root, 0, "");
  EXPECT_TRACE(16, Post, Array, 2, 12, Root, 0, "");
  EXPECT_TRACE(17, Pre, Array, 3, 1, Property, 0, "second");
  EXPECT_TRACE(18, Pre, String, 1, 15, Index, 0, "");
  EXPECT_TRACE(19, Post, String, 1, 15, Root, 0, "");
  EXPECT_TRACE(20, Pre, String, 1, 18, Index, 1, "");
  EXPECT_TRACE(21, Post, String, 1, 18, Root, 0, "");
  EXPECT_TRACE(22, Pre, String, 1, 21, Index, 2, "");
  EXPECT_TRACE(23, Post, String, 1, 21, Root, 0, "");
  EXPECT_TRACE(24, Post, Array, 3, 13, Root, 0, "");
  EXPECT_TRACE(25, Post, Object, 4, 0, Root, 0, "");
}

TEST(yaml_nested_anchor_and_alias) {
  const auto *const input{"outer:\n  inner: &val 42\n  ref: *val"};
  PARSE_YAML_WITH_TRACES(document, input, 8);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Object, 1, 1, Property, 0, "outer");
  EXPECT_TRACE(2, Pre, Integer, 2, 3, Property, 0, "inner");
  EXPECT_TRACE(3, Post, Integer, 2, 16, Root, 0, "");
  EXPECT_TRACE(4, Pre, Integer, 3, 3, Property, 0, "ref");
  EXPECT_TRACE(5, Post, Integer, 3, 11, Root, 0, "");
  EXPECT_TRACE(6, Post, Object, 4, 0, Root, 0, "");
  EXPECT_TRACE(7, Post, Object, 4, 0, Root, 0, "");
}

TEST(decimal_large_integer) {
  const auto *const input{"123456789012345678901234567890"};
  PARSE_YAML_WITH_TRACES(document, input, 2);
  EXPECT_TRACE(0, Pre, Decimal, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Post, Decimal, 1, 30, Root, 0, "");
}

TEST(decimal_high_precision_real) {
  const auto *const input{"3.141592653589793238462643383279"};
  PARSE_YAML_WITH_TRACES(document, input, 2);
  EXPECT_TRACE(0, Pre, Decimal, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Post, Decimal, 1, 32, Root, 0, "");
}

TEST(decimal_in_object) {
  const auto *const input{"large: 999999999999999999999999999999"};
  PARSE_YAML_WITH_TRACES(document, input, 4);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Decimal, 1, 1, Property, 0, "large");
  EXPECT_TRACE(2, Post, Decimal, 1, 37, Root, 0, "");
  EXPECT_TRACE(3, Post, Object, 2, 0, Root, 0, "");
}

TEST(scalar_alias_pre_post_balance) {
  const auto *const input{"anchor: &node foo\nalias: *node"};
  PARSE_YAML_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, String, 1, 1, Property, 0, "anchor");
  EXPECT_TRACE(2, Post, String, 1, 17, Root, 0, "");
  EXPECT_TRACE(3, Pre, String, 2, 1, Property, 0, "alias");
  EXPECT_TRACE(4, Post, String, 2, 12, Root, 0, "");
  EXPECT_TRACE(5, Post, Object, 3, 0, Root, 0, "");
}

TEST(parse_stream_in_place_with_callback) {
  std::istringstream stream{"foo: 1\n"};
  sourcemeta::core::JSON output{nullptr};
  std::size_t events{0};
  sourcemeta::core::parse_yaml(
      stream, output,
      [&events](const sourcemeta::core::JSON::ParsePhase,
                const sourcemeta::core::JSON::Type, const std::uint64_t,
                const std::uint64_t, const sourcemeta::core::JSON::ParseContext,
                const std::size_t,
                const sourcemeta::core::JSON::String &) { events += 1; });
  EXPECT_TRUE(output.is_object());
  EXPECT_EQ(output.size(), 1);
  EXPECT_EQ(output.at("foo").to_integer(), 1);
  EXPECT_EQ(events, 4);
}

TEST(parse_file_stream_multi_document_with_callback) {
  auto stream{sourcemeta::core::read_file(std::filesystem::path{STUBS_PATH} /
                                          "multi_document_objects.yaml")};
  sourcemeta::core::JSON output{nullptr};
  std::size_t events{0};
  // The tally below is shared by every call that follows, which a free
  // function cannot hold and inlining would copy once per call
  // NOLINTNEXTLINE(custom-avoid-named-lambda)
  const auto callback{
      [&events](const sourcemeta::core::JSON::ParsePhase,
                const sourcemeta::core::JSON::Type, const std::uint64_t,
                const std::uint64_t, const sourcemeta::core::JSON::ParseContext,
                const std::size_t,
                const sourcemeta::core::JSON::String &) { events += 1; }};

  sourcemeta::core::parse_yaml(stream, output, callback);
  EXPECT_EQ(output, sourcemeta::core::parse_json(R"JSON({ "foo": 1 })JSON"));
  EXPECT_EQ(events, 4);

  sourcemeta::core::parse_yaml(stream, output, callback);
  EXPECT_EQ(output, sourcemeta::core::parse_json(R"JSON({ "bar": 2 })JSON"));
  EXPECT_EQ(events, 8);

  sourcemeta::core::parse_yaml(stream, output, callback);
  EXPECT_EQ(output, sourcemeta::core::parse_json(R"JSON({ "baz": 3 })JSON"));
  EXPECT_EQ(events, 12);

  EXPECT_EQ(stream.peek(), EOF);
}

TEST(read_in_place_with_callback_invalid) {
  sourcemeta::core::JSON output{nullptr};
  try {
    sourcemeta::core::read_yaml(
        std::filesystem::path{STUBS_PATH} / "invalid.yaml", output, nullptr);
    FAIL();
  } catch (const sourcemeta::core::YAMLFileParseError &error) {
    EXPECT_EQ(error.path(), std::filesystem::path{STUBS_PATH} / "invalid.yaml");
    EXPECT_EQ(error.line(), 2);
    EXPECT_EQ(error.column(), 0);
  }
}

TEST(read_yaml_or_json_in_place_falls_back_to_yaml) {
  sourcemeta::core::JSON output{nullptr};
  sourcemeta::core::read_yaml_or_json(std::filesystem::path{STUBS_PATH} /
                                          "test_no_extension_yaml",
                                      output, nullptr);
  const auto expected{
      sourcemeta::core::parse_json(R"JSON({ "foo": "bar", "baz": 2 })JSON")};
  EXPECT_EQ(output, expected);
}

TEST(parse_stream_with_roundtrip_and_callback) {
  std::istringstream stream{"foo: 1\n"};
  sourcemeta::core::YAMLRoundTrip metadata;
  sourcemeta::core::JSON output{nullptr};
  std::size_t events{0};
  sourcemeta::core::parse_yaml(
      stream, metadata, output,
      [&events](const sourcemeta::core::JSON::ParsePhase,
                const sourcemeta::core::JSON::Type, const std::uint64_t,
                const std::uint64_t, const sourcemeta::core::JSON::ParseContext,
                const std::size_t,
                const sourcemeta::core::JSON::String &) { events += 1; });
  EXPECT_TRUE(output.is_object());
  EXPECT_EQ(output.size(), 1);
  EXPECT_EQ(output.at("foo").to_integer(), 1);
  EXPECT_EQ(events, 4);
  EXPECT_TRUE(metadata.styles.contains(sourcemeta::core::Pointer{"foo"}));
}

TEST(parse_stream_multi_document_with_roundtrip_and_callback) {
  auto stream{sourcemeta::core::read_file(std::filesystem::path{STUBS_PATH} /
                                          "multi_document_objects.yaml")};
  sourcemeta::core::JSON output{nullptr};
  std::size_t events{0};
  // The tally below is shared by every call that follows, which a free
  // function cannot hold and inlining would copy once per call
  // NOLINTNEXTLINE(custom-avoid-named-lambda)
  const auto callback{
      [&events](const sourcemeta::core::JSON::ParsePhase,
                const sourcemeta::core::JSON::Type, const std::uint64_t,
                const std::uint64_t, const sourcemeta::core::JSON::ParseContext,
                const std::size_t,
                const sourcemeta::core::JSON::String &) { events += 1; }};

  sourcemeta::core::YAMLRoundTrip first;
  sourcemeta::core::parse_yaml(stream, first, output, callback);
  EXPECT_EQ(output, sourcemeta::core::parse_json(R"JSON({ "foo": 1 })JSON"));
  EXPECT_EQ(events, 4);

  sourcemeta::core::YAMLRoundTrip second;
  sourcemeta::core::parse_yaml(stream, second, output, callback);
  EXPECT_EQ(output, sourcemeta::core::parse_json(R"JSON({ "bar": 2 })JSON"));
  EXPECT_EQ(events, 8);

  sourcemeta::core::YAMLRoundTrip third;
  sourcemeta::core::parse_yaml(stream, third, output, callback);
  EXPECT_EQ(output, sourcemeta::core::parse_json(R"JSON({ "baz": 3 })JSON"));
  EXPECT_EQ(events, 12);

  EXPECT_EQ(stream.peek(), EOF);
  EXPECT_TRUE(second.explicit_document_start);
  EXPECT_TRUE(third.explicit_document_start);
}

TEST(parse_in_place_with_roundtrip_and_callback) {
  const std::string input{"foo: 1\n"};
  sourcemeta::core::YAMLRoundTrip metadata;
  sourcemeta::core::JSON output{nullptr};
  std::size_t events{0};
  sourcemeta::core::parse_yaml(
      input, metadata, output,
      [&events](const sourcemeta::core::JSON::ParsePhase,
                const sourcemeta::core::JSON::Type, const std::uint64_t,
                const std::uint64_t, const sourcemeta::core::JSON::ParseContext,
                const std::size_t,
                const sourcemeta::core::JSON::String &) { events += 1; });
  EXPECT_TRUE(output.is_object());
  EXPECT_EQ(output.size(), 1);
  EXPECT_EQ(output.at("foo").to_integer(), 1);
  EXPECT_EQ(events, 4);
}

// An empty node that carries an anchor is still a node, and used to be
// returned without being announced at all, while the same node without the
// anchor was announced like any other.
TEST(yaml_anchored_empty_node_at_the_end_of_the_stream) {
  std::istringstream input{"a: &x"};
  PARSE_YAML_WITH_TRACES(document, input, 4);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Null, 1, 4, Property, 0, "a");
  EXPECT_TRACE(2, Post, Null, 1, 4, Root, 0, "");
  EXPECT_TRACE(3, Post, Object, 2, 0, Root, 0, "");
}

// A tag can make an empty node stand for something other than null, so what is
// announced has to be what the node came back as. Announcing null regardless
// told whoever is listening a different type from the value they received.
TEST(yaml_anchored_empty_string_node_at_the_end_of_the_stream) {
  std::istringstream input{"a: !!str &x"};
  PARSE_YAML_WITH_TRACES(document, input, 4);
  EXPECT_TRUE(document.at("a").is_string());
  EXPECT_EQ(document.at("a"), sourcemeta::core::JSON{""});
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, String, 1, 4, Property, 0, "a");
  EXPECT_TRACE(2, Post, String, 1, 4, Root, 0, "");
  EXPECT_TRACE(3, Post, Object, 2, 0, Root, 0, "");
}

// Only the document the caller gets is announced, so the documents checked
// after it are silent
TEST(callback_hears_nothing_of_the_documents_after_the_first) {
  const auto *const input{"a\n...\nb\n"};
  PARSE_YAML_WITH_TRACES(document, input, 2);
  EXPECT_TRACE(0, Pre, String, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Post, String, 1, 1, Root, 0, "");
  EXPECT_EQ(document, sourcemeta::core::JSON{"a"});
}

// An alias replays the records of the node it names. The first of them is
// announced against the position the alias holds, which for a sequence entry
// is its index, while the line and column stay those of the anchored node
TEST(sequence_alias_pre_post_balance) {
  const auto *const input{"- &node foo\n- *node"};
  PARSE_YAML_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Array, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, String, 1, 9, Index, 0, "");
  EXPECT_TRACE(2, Post, String, 1, 11, Root, 0, "");
  EXPECT_TRACE(3, Pre, String, 1, 9, Index, 1, "");
  EXPECT_TRACE(4, Post, String, 2, 7, Root, 0, "");
  EXPECT_TRACE(5, Post, Array, 3, 0, Root, 0, "");
}

// A pair of a flow sequence names its value by the key of the pair, which
// carries no position of its own, so the replay keeps the one it was given
TEST(flow_sequence_pair_alias_pre_post_balance) {
  const auto *const input{"a: &node foo\nb: [? k : *node]"};
  PARSE_YAML_WITH_TRACES(document, input, 8);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, String, 1, 1, Property, 0, "a");
  EXPECT_TRACE(2, Post, String, 1, 12, Root, 0, "");
  EXPECT_TRACE(3, Pre, Array, 2, 1, Property, 0, "b");
  EXPECT_TRACE(4, Pre, String, 1, 1, Property, 0, "k");
  EXPECT_TRACE(5, Post, String, 2, 15, Root, 0, "");
  EXPECT_TRACE(6, Post, Array, 2, 16, Root, 0, "");
  EXPECT_TRACE(7, Post, Object, 3, 0, Root, 0, "");
}

// An alias stands for the node its anchor names, and announces itself by
// replaying what that node announced. A key is not announced as a node of its
// own, so an alias to an anchored key had nothing to replay and went unheard
TEST(flow_mapping_anchored_key_alias_is_announced) {
  const auto *const input{"{&k a: 1, b: *k}"};
  PARSE_YAML_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Integer, 1, 5, Property, 0, "a");
  EXPECT_TRACE(2, Post, Integer, 1, 8, Root, 0, "");
  EXPECT_TRACE(3, Pre, String, 1, 11, Property, 0, "b");
  EXPECT_TRACE(4, Post, String, 1, 15, Root, 0, "");
  EXPECT_TRACE(5, Post, Object, 1, 16, Root, 0, "");
}

TEST(block_mapping_anchored_explicit_key_alias_is_announced) {
  const auto *const input{"? &k a\n: 1\nb: *k"};
  PARSE_YAML_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Integer, 1, 6, Property, 0, "a");
  EXPECT_TRACE(2, Post, Integer, 2, 3, Root, 0, "");
  EXPECT_TRACE(3, Pre, String, 3, 1, Property, 0, "b");
  EXPECT_TRACE(4, Post, String, 3, 5, Root, 0, "");
  EXPECT_TRACE(5, Post, Object, 4, 0, Root, 0, "");
}

TEST(block_mapping_anchored_first_key_alias_is_announced) {
  const auto *const input{"&k a: 1\nb: *k"};
  PARSE_YAML_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Object, 1, 4, Root, 0, "");
  EXPECT_TRACE(1, Pre, Integer, 1, 4, Property, 0, "a");
  EXPECT_TRACE(2, Post, Integer, 1, 7, Root, 0, "");
  EXPECT_TRACE(3, Pre, String, 2, 1, Property, 0, "b");
  EXPECT_TRACE(4, Post, String, 2, 5, Root, 0, "");
  EXPECT_TRACE(5, Post, Object, 3, 0, Root, 0, "");
}

// An anchor on a key that holds nothing names the empty node, so what the
// alias announces is the null that node resolves to
TEST(block_mapping_anchored_empty_key_alias_is_announced) {
  const auto *const input{"&k : 1\nb: *k"};
  PARSE_YAML_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Object, 1, 4, Root, 0, "");
  EXPECT_TRACE(1, Pre, Integer, 1, 6, Property, 0, "");
  EXPECT_TRACE(2, Post, Integer, 1, 6, Root, 0, "");
  EXPECT_TRACE(3, Pre, Null, 2, 1, Property, 0, "b");
  EXPECT_TRACE(4, Post, Null, 2, 5, Root, 0, "");
  EXPECT_TRACE(5, Post, Object, 3, 0, Root, 0, "");
}

// A callback that holds nothing hears nothing, so the records an anchored key
// files for a later alias to replay are not built at all. Resolving the alias
// does not rest on them
TEST(anchored_key_with_a_callback_that_holds_nothing) {
  sourcemeta::core::JSON output{nullptr};
  sourcemeta::core::parse_yaml("&k a: 1\nb: *k", output, nullptr);
  EXPECT_TRUE(output.is_object());
  EXPECT_EQ(output.size(), 2);
  EXPECT_EQ(output.at("a").to_integer(), 1);
  EXPECT_EQ(output.at("b").to_string(), "a");
}
