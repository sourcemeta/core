#include <sourcemeta/core/json.h>
#include <sourcemeta/core/test.h>

#include <tuple>  // std::tuple, std::get
#include <vector> // std::vector

#define PARSE_WITH_TRACES(result, input, expected_size)                        \
  std::vector<std::tuple<sourcemeta::core::JSON::ParsePhase,                   \
                         sourcemeta::core::JSON::Type, std::uint64_t,          \
                         std::uint64_t, sourcemeta::core::JSON::ParseContext,  \
                         std::size_t, std::string>>                            \
      traces;                                                                  \
  sourcemeta::core::JSON result{nullptr};                                      \
  sourcemeta::core::parse_json(                                                \
      input, result,                                                           \
      [&traces](const sourcemeta::core::JSON::ParsePhase phase,                \
                const sourcemeta::core::JSON::Type type,                       \
                const std::uint64_t line, const std::uint64_t column,          \
                const sourcemeta::core::JSON::ParseContext context,            \
                const std::size_t index,                                       \
                const sourcemeta::core::JSON::String &property) {              \
        traces.emplace_back(phase, type, line, column, context, index,         \
                            std::string{property});                            \
      });                                                                      \
  EXPECT_EQ(traces.size(), expected_size)

#define READ_WITH_TRACES(result, input, expected_size)                         \
  std::vector<std::tuple<sourcemeta::core::JSON::ParsePhase,                   \
                         sourcemeta::core::JSON::Type, std::uint64_t,          \
                         std::uint64_t, sourcemeta::core::JSON::ParseContext,  \
                         std::size_t, std::string>>                            \
      traces;                                                                  \
  sourcemeta::core::JSON result{nullptr};                                      \
  sourcemeta::core::read_json(                                                 \
      input, result,                                                           \
      [&traces](const sourcemeta::core::JSON::ParsePhase phase,                \
                const sourcemeta::core::JSON::Type type,                       \
                const std::uint64_t line, const std::uint64_t column,          \
                const sourcemeta::core::JSON::ParseContext context,            \
                const std::size_t index,                                       \
                const sourcemeta::core::JSON::String &property) {              \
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

TEST(true) {
  const auto *const input{"true"};
  PARSE_WITH_TRACES(document, input, 2);
  EXPECT_TRACE(0, Pre, Boolean, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Post, Boolean, 1, 4, Root, 0, "");
}

TEST(true_with_padding) {
  const auto *const input{"  true  "};
  PARSE_WITH_TRACES(document, input, 2);
  EXPECT_TRACE(0, Pre, Boolean, 1, 3, Root, 0, "");
  EXPECT_TRACE(1, Post, Boolean, 1, 6, Root, 0, "");
}

TEST(false) {
  const auto *const input{"false"};
  PARSE_WITH_TRACES(document, input, 2);
  EXPECT_TRACE(0, Pre, Boolean, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Post, Boolean, 1, 5, Root, 0, "");
}

TEST(null) {
  const auto *const input{"null"};
  PARSE_WITH_TRACES(document, input, 2);
  EXPECT_TRACE(0, Pre, Null, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Post, Null, 1, 4, Root, 0, "");
}

TEST(empty_string) {
  const auto *const input{"\"\""};
  PARSE_WITH_TRACES(document, input, 2);
  EXPECT_TRACE(0, Pre, String, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Post, String, 1, 2, Root, 0, "");
}

TEST(non_empty_string) {
  const auto *const input{"\"foo\""};
  PARSE_WITH_TRACES(document, input, 2);
  EXPECT_TRACE(0, Pre, String, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Post, String, 1, 5, Root, 0, "");
}

TEST(integer) {
  const auto *const input{"1234"};
  PARSE_WITH_TRACES(document, input, 2);
  EXPECT_TRACE(0, Pre, Integer, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Post, Integer, 1, 4, Root, 0, "");
}

TEST(real) {
  const auto *const input{"3.5"};
  PARSE_WITH_TRACES(document, input, 2);
  EXPECT_TRACE(0, Pre, Real, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Post, Real, 1, 3, Root, 0, "");
}

TEST(empty_array) {
  const auto *const input{"[]"};
  PARSE_WITH_TRACES(document, input, 2);
  EXPECT_TRACE(0, Pre, Array, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Post, Array, 1, 2, Root, 0, "");
}

TEST(array_booleans) {
  const auto *const input{"[\n  true,\n  false\n]"};

  PARSE_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Array, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Boolean, 2, 3, Index, 0, "");
  EXPECT_TRACE(2, Post, Boolean, 2, 6, Root, 0, "");
  EXPECT_TRACE(3, Pre, Boolean, 3, 3, Index, 1, "");
  EXPECT_TRACE(4, Post, Boolean, 3, 7, Root, 0, "");
  EXPECT_TRACE(5, Post, Array, 4, 1, Root, 0, "");
}

TEST(array_nulls) {
  const auto *const input{"[\n  null,\n  null\n]"};
  PARSE_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Array, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Null, 2, 3, Index, 0, "");
  EXPECT_TRACE(2, Post, Null, 2, 6, Root, 0, "");
  EXPECT_TRACE(3, Pre, Null, 3, 3, Index, 1, "");
  EXPECT_TRACE(4, Post, Null, 3, 6, Root, 0, "");
  EXPECT_TRACE(5, Post, Array, 4, 1, Root, 0, "");
}

TEST(array_strings) {
  const auto *const input{"[\n  \"foo\",\n  \"bar\"\n]"};
  PARSE_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Array, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, String, 2, 3, Index, 0, "");
  EXPECT_TRACE(2, Post, String, 2, 7, Root, 0, "");
  EXPECT_TRACE(3, Pre, String, 3, 3, Index, 1, "");
  EXPECT_TRACE(4, Post, String, 3, 7, Root, 0, "");
  EXPECT_TRACE(5, Post, Array, 4, 1, Root, 0, "");
}

TEST(array_integers) {
  const auto *const input{"[\n  1,\n  234\n]"};
  PARSE_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Array, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Integer, 2, 3, Index, 0, "");
  EXPECT_TRACE(2, Post, Integer, 2, 3, Root, 0, "");
  EXPECT_TRACE(3, Pre, Integer, 3, 3, Index, 1, "");
  EXPECT_TRACE(4, Post, Integer, 3, 5, Root, 0, "");
  EXPECT_TRACE(5, Post, Array, 4, 1, Root, 0, "");
}

TEST(array_reals) {
  const auto *const input{"[\n  1.0,\n  2.5\n]"};
  PARSE_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Array, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Real, 2, 3, Index, 0, "");
  EXPECT_TRACE(2, Post, Real, 2, 5, Root, 0, "");
  EXPECT_TRACE(3, Pre, Real, 3, 3, Index, 1, "");
  EXPECT_TRACE(4, Post, Real, 3, 5, Root, 0, "");
  EXPECT_TRACE(5, Post, Array, 4, 1, Root, 0, "");
}

TEST(array_empty_objects) {
  const auto *const input{"[\n  {},\n  {}\n]"};
  PARSE_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Array, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Object, 2, 3, Index, 0, "");
  EXPECT_TRACE(2, Post, Object, 2, 4, Root, 0, "");
  EXPECT_TRACE(3, Pre, Object, 3, 3, Index, 1, "");
  EXPECT_TRACE(4, Post, Object, 3, 4, Root, 0, "");
  EXPECT_TRACE(5, Post, Array, 4, 1, Root, 0, "");
}

TEST(array_empty_arrays) {
  const auto *const input{"[\n  [],\n  []\n]"};
  PARSE_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Array, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Array, 2, 3, Index, 0, "");
  EXPECT_TRACE(2, Post, Array, 2, 4, Root, 0, "");
  EXPECT_TRACE(3, Pre, Array, 3, 3, Index, 1, "");
  EXPECT_TRACE(4, Post, Array, 3, 4, Root, 0, "");
  EXPECT_TRACE(5, Post, Array, 4, 1, Root, 0, "");
}

TEST(empty_object) {
  const auto *const input{"{}"};
  PARSE_WITH_TRACES(document, input, 2);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Post, Object, 1, 2, Root, 0, "");
}

TEST(object_booleans) {
  const auto *const input{"{\n  \"foo\": true,\n  \"bar\": false\n}"};
  PARSE_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Boolean, 2, 3, Property, 0, "foo");
  EXPECT_TRACE(2, Post, Boolean, 2, 13, Root, 0, "");
  EXPECT_TRACE(3, Pre, Boolean, 3, 3, Property, 0, "bar");
  EXPECT_TRACE(4, Post, Boolean, 3, 14, Root, 0, "");
  EXPECT_TRACE(5, Post, Object, 4, 1, Root, 0, "");
}

TEST(object_nulls) {
  const auto *const input{"{\n  \"foo\": null,\n  \"bar\": null\n}"};
  PARSE_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Null, 2, 3, Property, 0, "foo");
  EXPECT_TRACE(2, Post, Null, 2, 13, Root, 0, "");
  EXPECT_TRACE(3, Pre, Null, 3, 3, Property, 0, "bar");
  EXPECT_TRACE(4, Post, Null, 3, 13, Root, 0, "");
  EXPECT_TRACE(5, Post, Object, 4, 1, Root, 0, "");
}

TEST(object_strings) {
  const auto *const input{"{\n  \"foo\": \"baz\",\n  \"bar\": \"qux\"\n}"};
  PARSE_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, String, 2, 3, Property, 0, "foo");
  EXPECT_TRACE(2, Post, String, 2, 14, Root, 0, "");
  EXPECT_TRACE(3, Pre, String, 3, 3, Property, 0, "bar");
  EXPECT_TRACE(4, Post, String, 3, 14, Root, 0, "");
  EXPECT_TRACE(5, Post, Object, 4, 1, Root, 0, "");
}

TEST(object_integers) {
  const auto *const input{"{\n  \"foo\": 1,\n  \"bar\": 234\n}"};
  PARSE_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Integer, 2, 3, Property, 0, "foo");
  EXPECT_TRACE(2, Post, Integer, 2, 10, Root, 0, "");
  EXPECT_TRACE(3, Pre, Integer, 3, 3, Property, 0, "bar");
  EXPECT_TRACE(4, Post, Integer, 3, 12, Root, 0, "");
  EXPECT_TRACE(5, Post, Object, 4, 1, Root, 0, "");
}

TEST(object_reals) {
  const auto *const input{"{\n  \"foo\": 1.0,\n  \"bar\": 2.5\n}"};
  PARSE_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Real, 2, 3, Property, 0, "foo");
  EXPECT_TRACE(2, Post, Real, 2, 12, Root, 0, "");
  EXPECT_TRACE(3, Pre, Real, 3, 3, Property, 0, "bar");
  EXPECT_TRACE(4, Post, Real, 3, 12, Root, 0, "");
  EXPECT_TRACE(5, Post, Object, 4, 1, Root, 0, "");
}

TEST(object_empty_arrays) {
  const auto *const input{"{\n  \"foo\": [],\n  \"bar\": []\n}"};
  PARSE_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Array, 2, 3, Property, 0, "foo");
  EXPECT_TRACE(2, Post, Array, 2, 11, Root, 0, "");
  EXPECT_TRACE(3, Pre, Array, 3, 3, Property, 0, "bar");
  EXPECT_TRACE(4, Post, Array, 3, 11, Root, 0, "");
  EXPECT_TRACE(5, Post, Object, 4, 1, Root, 0, "");
}

TEST(object_empty_objects) {
  const auto *const input{"{\n  \"foo\": {},\n  \"bar\": {}\n}"};
  PARSE_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Object, 2, 3, Property, 0, "foo");
  EXPECT_TRACE(2, Post, Object, 2, 11, Root, 0, "");
  EXPECT_TRACE(3, Pre, Object, 3, 3, Property, 0, "bar");
  EXPECT_TRACE(4, Post, Object, 3, 11, Root, 0, "");
  EXPECT_TRACE(5, Post, Object, 4, 1, Root, 0, "");
}

TEST(complex_1) {
  const auto *const input{R"JSON([
  {
    "foo": {
      "bar": 3
    }
  }
])JSON"};

  PARSE_WITH_TRACES(document, input, 8);
  EXPECT_TRACE(0, Pre, Array, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Object, 2, 3, Index, 0, "");
  EXPECT_TRACE(2, Pre, Object, 3, 5, Property, 0, "foo");
  EXPECT_TRACE(3, Pre, Integer, 4, 7, Property, 0, "bar");
  EXPECT_TRACE(4, Post, Integer, 4, 14, Root, 0, "");
  EXPECT_TRACE(5, Post, Object, 5, 5, Root, 0, "");
  EXPECT_TRACE(6, Post, Object, 6, 3, Root, 0, "");
  EXPECT_TRACE(7, Post, Array, 7, 1, Root, 0, "");
}

TEST(read_json_stub_valid) {
  const auto input{std::filesystem::path{TEST_DIRECTORY} / "stub_valid.json"};
  READ_WITH_TRACES(document, input, 4);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Integer, 1, 3, Property, 0, "foo");
  EXPECT_TRACE(2, Post, Integer, 1, 10, Root, 0, "");
  EXPECT_TRACE(3, Post, Object, 1, 12, Root, 0, "");
}

TEST(decimal_simple) {
  const auto *const input{"9223372036854776000"};
  PARSE_WITH_TRACES(document, input, 2);
  EXPECT_TRACE(0, Pre, Decimal, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Post, Decimal, 1, 19, Root, 0, "");
}

TEST(decimal_negative) {
  const auto *const input{"-9223372036854776000"};
  PARSE_WITH_TRACES(document, input, 2);
  EXPECT_TRACE(0, Pre, Decimal, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Post, Decimal, 1, 20, Root, 0, "");
}

TEST(decimal_in_array) {
  const auto *const input{"[1, 9223372036854776000, 3]"};
  PARSE_WITH_TRACES(document, input, 8);
  EXPECT_TRACE(0, Pre, Array, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Integer, 1, 2, Index, 0, "");
  EXPECT_TRACE(2, Post, Integer, 1, 2, Root, 0, "");
  EXPECT_TRACE(3, Pre, Decimal, 1, 5, Index, 1, "");
  EXPECT_TRACE(4, Post, Decimal, 1, 23, Root, 0, "");
  EXPECT_TRACE(5, Pre, Integer, 1, 26, Index, 2, "");
  EXPECT_TRACE(6, Post, Integer, 1, 26, Root, 0, "");
  EXPECT_TRACE(7, Post, Array, 1, 27, Root, 0, "");
}

TEST(decimal_in_object) {
  const auto *const input{"{\"big\":9223372036854776000}"};
  PARSE_WITH_TRACES(document, input, 4);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Decimal, 1, 2, Property, 0, "big");
  EXPECT_TRACE(2, Post, Decimal, 1, 26, Root, 0, "");
  EXPECT_TRACE(3, Post, Object, 1, 27, Root, 0, "");
}

TEST(decimals_mixed_in_object) {
  const auto *const input{R"({"big":9223372036854776000,"small":42})"};
  PARSE_WITH_TRACES(document, input, 6);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Decimal, 1, 2, Property, 0, "big");
  EXPECT_TRACE(2, Post, Decimal, 1, 26, Root, 0, "");
  EXPECT_TRACE(3, Pre, Integer, 1, 28, Property, 0, "small");
  EXPECT_TRACE(4, Post, Integer, 1, 37, Root, 0, "");
  EXPECT_TRACE(5, Post, Object, 1, 38, Root, 0, "");
}

TEST(decimal_big_real) {
  const auto *const input{
      "3.14159265358979323846264338327950288419716939937510"};
  PARSE_WITH_TRACES(document, input, 2);
  EXPECT_TRACE(0, Pre, Decimal, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Post, Decimal, 1, 52, Root, 0, "");
}

TEST(nested_decimals) {
  const auto *const input{R"({"data":[{"big_int":9223372036854776000}]})"};
  PARSE_WITH_TRACES(document, input, 8);
  EXPECT_TRACE(0, Pre, Object, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Pre, Array, 1, 2, Property, 0, "data");
  EXPECT_TRACE(2, Pre, Object, 1, 10, Index, 0, "");
  EXPECT_TRACE(3, Pre, Decimal, 1, 11, Property, 0, "big_int");
  EXPECT_TRACE(4, Post, Decimal, 1, 39, Root, 0, "");
  EXPECT_TRACE(5, Post, Object, 1, 40, Root, 0, "");
  EXPECT_TRACE(6, Post, Array, 1, 41, Root, 0, "");
  EXPECT_TRACE(7, Post, Object, 1, 42, Root, 0, "");
}

TEST(read_json_stub_bigint) {
  const auto input{std::filesystem::path{TEST_DIRECTORY} / "stub_bigint.json"};
  READ_WITH_TRACES(document, input, 2);
  EXPECT_TRACE(0, Pre, Decimal, 1, 1, Root, 0, "");
  EXPECT_TRACE(1, Post, Decimal, 1, 19, Root, 0, "");
}

// A trailing-content failure must leave the output untouched, since the value
// is parsed into a temporary and only moved out on success.
TEST(trailing_content_leaves_output_untouched) {
  sourcemeta::core::JSON output{"sentinel"};
  const auto callback =
      [](const sourcemeta::core::JSON::ParsePhase,
         const sourcemeta::core::JSON::Type, const std::uint64_t,
         const std::uint64_t, const sourcemeta::core::JSON::ParseContext,
         const std::size_t, const sourcemeta::core::JSON::String &) {};
  try {
    sourcemeta::core::parse_json("1 x", output, callback);
    FAIL();
  } catch (const sourcemeta::core::JSONParseError &) {
    EXPECT_TRUE(output.is_string());
    EXPECT_EQ(output.to_string(), "sentinel");
  }
}

// An empty input has no buffer of its own to point at, so the cursor starts on
// a literal instead, and the document it would hold is missing rather than
// malformed
TEST(empty_input_with_a_callback) {
  sourcemeta::core::JSON result{nullptr};
  try {
    sourcemeta::core::parse_json(
        "", result,
        [](const sourcemeta::core::JSON::ParsePhase,
           const sourcemeta::core::JSON::Type, const std::uint64_t,
           const std::uint64_t, const sourcemeta::core::JSON::ParseContext,
           const std::size_t, const sourcemeta::core::JSON::String &) {});
    FAIL();
  } catch (const sourcemeta::core::JSONParseError &error) {
    EXPECT_EQ(error.line(), 1);
    EXPECT_EQ(error.column(), 1);
  }
}

TEST(empty_input_with_a_callback_and_a_position) {
  sourcemeta::core::JSON result{nullptr};
  std::uint64_t line{1};
  std::uint64_t column{0};
  try {
    sourcemeta::core::parse_json(
        "", line, column, result,
        [](const sourcemeta::core::JSON::ParsePhase,
           const sourcemeta::core::JSON::Type, const std::uint64_t,
           const std::uint64_t, const sourcemeta::core::JSON::ParseContext,
           const std::size_t, const sourcemeta::core::JSON::String &) {});
    FAIL();
  } catch (const sourcemeta::core::JSONParseError &error) {
    EXPECT_EQ(error.line(), 1);
    EXPECT_EQ(error.column(), 1);
  }
}
