#include <sourcemeta/core/json.h>
#include <sourcemeta/core/jsonpointer.h>
#include <sourcemeta/core/test.h>
#include <sourcemeta/core/yaml.h>

#include <sstream> // std::ostringstream

TEST(null) {
  const sourcemeta::core::JSON document{nullptr};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "null\n");
}

TEST(true_value) {
  const sourcemeta::core::JSON document{true};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "true\n");
}

TEST(false_value) {
  const sourcemeta::core::JSON document{false};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "false\n");
}

TEST(integer_positive) {
  const sourcemeta::core::JSON document{42};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "42\n");
}

TEST(integer_negative) {
  const sourcemeta::core::JSON document{-7};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "-7\n");
}

TEST(integer_zero) {
  const sourcemeta::core::JSON document{0};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "0\n");
}

TEST(integer_large) {
  const sourcemeta::core::JSON document{9999999};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "9999999\n");
}

TEST(integer_large_negative) {
  const sourcemeta::core::JSON document{-9999999};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "-9999999\n");
}

TEST(real_zero) {
  const sourcemeta::core::JSON document{0.0};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "0.0\n");
}

TEST(real_positive_fractional) {
  const sourcemeta::core::JSON document{3.14};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "3.14\n");
}

TEST(real_negative_fractional) {
  const sourcemeta::core::JSON document{-2.5};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "-2.5\n");
}

TEST(real_positive_whole) {
  const sourcemeta::core::JSON document{5.0};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "5.0\n");
}

TEST(real_negative_whole) {
  const sourcemeta::core::JSON document{-10.0};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "-10.0\n");
}

TEST(real_large_whole) {
  const sourcemeta::core::JSON document{1000000.0};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "1000000.0\n");
}

TEST(real_small_fractional) {
  const sourcemeta::core::JSON document{0.001};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "0.001\n");
}

TEST(real_one) {
  const sourcemeta::core::JSON document{1.0};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "1.0\n");
}

TEST(real_negative_one) {
  const sourcemeta::core::JSON document{-1.0};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "-1.0\n");
}

TEST(real_large_fractional) {
  const sourcemeta::core::JSON document{1234.56};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "1234.56\n");
}

TEST(real_half) {
  const sourcemeta::core::JSON document{0.5};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "0.5\n");
}

TEST(decimal_large_integer) {
  const sourcemeta::core::JSON document{
      sourcemeta::core::Decimal{static_cast<std::int64_t>(1000000)}};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "1.000000e+6\n");
}

TEST(decimal_high_precision_real) {
  const sourcemeta::core::JSON document{
      sourcemeta::core::Decimal{"3.14159265358979"}};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "3.14159265358979\n");
}

TEST(decimal_small_fraction) {
  const sourcemeta::core::JSON document{sourcemeta::core::Decimal{"0.001"}};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "0.001\n");
}

TEST(decimal_in_object) {
  auto document{sourcemeta::core::JSON::make_object()};
  document.assign("value",
                  sourcemeta::core::JSON{sourcemeta::core::Decimal{42}});
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "value: 4.2e+1\n");
}

TEST(decimal_in_array) {
  auto document{sourcemeta::core::JSON::make_array()};
  document.push_back(sourcemeta::core::JSON{sourcemeta::core::Decimal{42}});
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "- 4.2e+1\n");
}

TEST(decimal_negative) {
  const sourcemeta::core::JSON document{
      sourcemeta::core::Decimal{static_cast<std::int64_t>(-42)}};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "-4.2e+1\n");
}

TEST(real_in_object) {
  const auto document{
      sourcemeta::core::parse_json(R"JSON({ "pi": 3.14 })JSON")};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "pi: 3.14\n");
}

TEST(real_in_array) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ 1.5, 2.5 ])JSON")};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "- 1.5\n- 2.5\n");
}

TEST(sequence_mixed_with_real) {
  const auto document{
      sourcemeta::core::parse_json(R"JSON([ 1, 2.5, "three" ])JSON")};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "- 1\n- 2.5\n- three\n");
}

TEST(plain_string) {
  const sourcemeta::core::JSON document{"hello"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "hello\n");
}

TEST(plain_string_with_dash_in_middle) {
  const sourcemeta::core::JSON document{"foo-bar"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "foo-bar\n");
}

TEST(plain_string_with_colon_no_space) {
  const sourcemeta::core::JSON document{"http://example.com"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "http://example.com\n");
}

TEST(plain_string_with_dot) {
  const sourcemeta::core::JSON document{"file.txt"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "file.txt\n");
}

TEST(plain_string_with_underscore) {
  const sourcemeta::core::JSON document{"my_var"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "my_var\n");
}

TEST(plain_string_with_slash) {
  const sourcemeta::core::JSON document{"path/to/file"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "path/to/file\n");
}

TEST(plain_string_with_quotes_inside) {
  const sourcemeta::core::JSON document{"say \"hello\""};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "say \"hello\"\n");
}

TEST(plain_string_with_backslash) {
  const sourcemeta::core::JSON document{"back\\slash"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "back\\slash\n");
}

TEST(plain_string_with_parentheses) {
  const sourcemeta::core::JSON document{"foo(bar)"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "foo(bar)\n");
}

TEST(plain_string_with_equals) {
  const sourcemeta::core::JSON document{"a=b"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "a=b\n");
}

TEST(plain_string_single_char) {
  const sourcemeta::core::JSON document{"x"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "x\n");
}

TEST(string_quoting_true_lowercase) {
  const sourcemeta::core::JSON document{"true"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"true\"\n");
}

TEST(string_quoting_True) {
  const sourcemeta::core::JSON document{"True"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"True\"\n");
}

TEST(string_quoting_TRUE) {
  const sourcemeta::core::JSON document{"TRUE"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"TRUE\"\n");
}

TEST(string_quoting_false_lowercase) {
  const sourcemeta::core::JSON document{"false"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"false\"\n");
}

TEST(string_quoting_False) {
  const sourcemeta::core::JSON document{"False"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"False\"\n");
}

TEST(string_quoting_FALSE) {
  const sourcemeta::core::JSON document{"FALSE"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"FALSE\"\n");
}

TEST(string_quoting_null_lowercase) {
  const sourcemeta::core::JSON document{"null"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"null\"\n");
}

TEST(string_quoting_Null) {
  const sourcemeta::core::JSON document{"Null"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"Null\"\n");
}

TEST(string_quoting_NULL) {
  const sourcemeta::core::JSON document{"NULL"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"NULL\"\n");
}

TEST(string_quoting_tilde) {
  const sourcemeta::core::JSON document{"~"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"~\"\n");
}

TEST(string_quoting_integer) {
  const sourcemeta::core::JSON document{"42"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"42\"\n");
}

TEST(string_quoting_negative_integer) {
  const sourcemeta::core::JSON document{"-7"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"-7\"\n");
}

TEST(string_quoting_float) {
  const sourcemeta::core::JSON document{"3.14"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"3.14\"\n");
}

TEST(string_quoting_scientific) {
  const sourcemeta::core::JSON document{"1e10"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"1e10\"\n");
}

TEST(string_quoting_hex) {
  const sourcemeta::core::JSON document{"0xFF"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"0xFF\"\n");
}

TEST(string_quoting_octal) {
  const sourcemeta::core::JSON document{"0o77"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"0o77\"\n");
}

TEST(string_quoting_positive_sign) {
  const sourcemeta::core::JSON document{"+5"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"+5\"\n");
}

TEST(string_quoting_zero) {
  const sourcemeta::core::JSON document{"0"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"0\"\n");
}

TEST(string_quoting_inf) {
  const sourcemeta::core::JSON document{".inf"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\".inf\"\n");
}

TEST(string_quoting_Inf) {
  const sourcemeta::core::JSON document{".Inf"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\".Inf\"\n");
}

TEST(string_quoting_negative_inf) {
  const sourcemeta::core::JSON document{"-.inf"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"-.inf\"\n");
}

TEST(string_quoting_nan) {
  const sourcemeta::core::JSON document{".nan"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\".nan\"\n");
}

TEST(string_quoting_NaN) {
  const sourcemeta::core::JSON document{".NaN"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\".NaN\"\n");
}

TEST(string_quoting_document_start) {
  const sourcemeta::core::JSON document{"---"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"---\"\n");
}

TEST(string_quoting_document_end) {
  const sourcemeta::core::JSON document{"..."};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"...\"\n");
}

TEST(string_quoting_document_start_with_space) {
  const sourcemeta::core::JSON document{"--- foo"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"--- foo\"\n");
}

TEST(string_quoting_document_end_with_space) {
  const sourcemeta::core::JSON document{"... foo"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"... foo\"\n");
}

TEST(string_four_dashes_plain) {
  const sourcemeta::core::JSON document{"----"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "----\n");
}

TEST(string_four_dots_plain) {
  const sourcemeta::core::JSON document{"...."};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "....\n");
}

TEST(string_quoting_trailing_colon) {
  const sourcemeta::core::JSON document{"foo:"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"foo:\"\n");
}

TEST(string_quoting_just_colon) {
  const sourcemeta::core::JSON document{":"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\":\"\n");
}

TEST(string_quoting_colon_space) {
  const sourcemeta::core::JSON document{"foo: bar"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"foo: bar\"\n");
}

TEST(string_plain_colon_no_space) {
  const sourcemeta::core::JSON document{"a:b:c"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "a:b:c\n");
}

TEST(string_quoting_starts_with_ampersand) {
  const sourcemeta::core::JSON document{"&foo"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"&foo\"\n");
}

TEST(string_quoting_starts_with_asterisk) {
  const sourcemeta::core::JSON document{"*foo"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"*foo\"\n");
}

TEST(string_quoting_starts_with_open_bracket) {
  const sourcemeta::core::JSON document{"[foo"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"[foo\"\n");
}

TEST(string_quoting_starts_with_close_bracket) {
  const sourcemeta::core::JSON document{"]foo"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"]foo\"\n");
}

TEST(string_quoting_starts_with_open_brace) {
  const sourcemeta::core::JSON document{"{foo"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"{foo\"\n");
}

TEST(string_quoting_starts_with_close_brace) {
  const sourcemeta::core::JSON document{"}foo"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"}foo\"\n");
}

TEST(string_quoting_starts_with_hash) {
  const sourcemeta::core::JSON document{"#comment"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"#comment\"\n");
}

TEST(string_quoting_starts_with_comma) {
  const sourcemeta::core::JSON document{",foo"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\",foo\"\n");
}

TEST(string_quoting_starts_with_exclamation) {
  const sourcemeta::core::JSON document{"!tag"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"!tag\"\n");
}

TEST(string_quoting_starts_with_pipe) {
  const sourcemeta::core::JSON document{"|literal"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"|literal\"\n");
}

TEST(string_quoting_starts_with_greater) {
  const sourcemeta::core::JSON document{">folded"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\">folded\"\n");
}

TEST(string_quoting_starts_with_single_quote) {
  const sourcemeta::core::JSON document{"'hello'"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"'hello'\"\n");
}

TEST(string_quoting_starts_with_double_quote) {
  const sourcemeta::core::JSON document{"\"hello\""};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"\\\"hello\\\"\"\n");
}

TEST(string_quoting_starts_with_percent) {
  const sourcemeta::core::JSON document{"%TAG"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"%TAG\"\n");
}

TEST(string_quoting_starts_with_at) {
  const sourcemeta::core::JSON document{"@foo"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"@foo\"\n");
}

TEST(string_quoting_starts_with_backtick) {
  const sourcemeta::core::JSON document{"`foo"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"`foo\"\n");
}

TEST(string_quoting_dash_space) {
  const sourcemeta::core::JSON document{"- item"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"- item\"\n");
}

TEST(string_quoting_question_space) {
  const sourcemeta::core::JSON document{"? key"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"? key\"\n");
}

TEST(string_quoting_colon_space_start) {
  const sourcemeta::core::JSON document{": value"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\": value\"\n");
}

TEST(string_quoting_lone_dash) {
  const sourcemeta::core::JSON document{"-"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"-\"\n");
}

TEST(string_quoting_lone_question) {
  const sourcemeta::core::JSON document{"?"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"?\"\n");
}

TEST(string_empty) {
  const sourcemeta::core::JSON document{""};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"\"\n");
}

TEST(string_quoting_leading_space) {
  const sourcemeta::core::JSON document{" hello"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\" hello\"\n");
}

TEST(string_quoting_trailing_space) {
  const sourcemeta::core::JSON document{"hello "};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"hello \"\n");
}

TEST(string_quoting_all_spaces) {
  const sourcemeta::core::JSON document{"   "};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"   \"\n");
}

TEST(string_quoting_newline) {
  const sourcemeta::core::JSON document{"line1\nline2"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"line1\\nline2\"\n");
}

TEST(string_quoting_tab) {
  const sourcemeta::core::JSON document{"col1\tcol2"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"col1\\tcol2\"\n");
}

TEST(string_quoting_carriage_return) {
  const sourcemeta::core::JSON document{"line1\rline2"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"line1\\rline2\"\n");
}

TEST(string_quoting_space_hash) {
  const sourcemeta::core::JSON document{"foo #bar"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"foo #bar\"\n");
}

TEST(empty_object) {
  const auto document{sourcemeta::core::parse_json(R"JSON({})JSON")};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "{}\n");
}

TEST(empty_array) {
  const auto document{sourcemeta::core::parse_json(R"JSON([])JSON")};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "[]\n");
}

TEST(mapping_string_value_needs_quoting) {
  const auto document{
      sourcemeta::core::parse_json(R"JSON({ "key": "true" })JSON")};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "key: \"true\"\n");
}

TEST(mapping_key_needs_quoting) {
  const auto document{
      sourcemeta::core::parse_json(R"JSON({ "null": "value" })JSON")};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"null\": value\n");
}

TEST(mapping_with_empty_nested_object) {
  const auto document{sourcemeta::core::parse_json(R"JSON({ "foo": {} })JSON")};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "foo: {}\n");
}

TEST(mapping_with_empty_nested_array) {
  const auto document{sourcemeta::core::parse_json(R"JSON({ "foo": [] })JSON")};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "foo: []\n");
}

TEST(mapping_with_null_value) {
  const auto document{
      sourcemeta::core::parse_json(R"JSON({ "key": null })JSON")};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "key: null\n");
}

TEST(mapping_with_boolean_value) {
  const auto document{
      sourcemeta::core::parse_json(R"JSON({ "enabled": true })JSON")};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "enabled: true\n");
}

TEST(mapping_with_integer_value) {
  const auto document{
      sourcemeta::core::parse_json(R"JSON({ "count": 42 })JSON")};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "count: 42\n");
}

TEST(mapping_single_key) {
  const auto document{
      sourcemeta::core::parse_json(R"JSON({ "only": "one" })JSON")};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "only: one\n");
}

TEST(mapping_key_with_trailing_colon) {
  const auto document{
      sourcemeta::core::parse_json(R"JSON({ "foo:": "bar" })JSON")};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"foo:\": bar\n");
}

TEST(mapping_key_with_space) {
  const auto document{
      sourcemeta::core::parse_json(R"JSON({ "my key": "value" })JSON")};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "my key: value\n");
}

TEST(mapping_key_empty_string) {
  const auto document{
      sourcemeta::core::parse_json(R"JSON({ "": "value" })JSON")};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"\": value\n");
}

TEST(sequence_with_empty_object) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ {} ])JSON")};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "- {}\n");
}

TEST(sequence_with_empty_array) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ [] ])JSON")};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "- []\n");
}

TEST(sequence_single_null) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ null ])JSON")};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "- null\n");
}

TEST(sequence_single_boolean) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ true ])JSON")};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "- true\n");
}

TEST(sequence_single_integer) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ 99 ])JSON")};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "- 99\n");
}

TEST(sequence_single_string) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ "hello" ])JSON")};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "- hello\n");
}

TEST(sequence_mixed_types) {
  const auto document{
      sourcemeta::core::parse_json(R"JSON([ 1, "two", true, null ])JSON")};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "- 1\n- two\n- true\n- null\n");
}

TEST(sequence_with_quoted_strings) {
  const auto document{
      sourcemeta::core::parse_json(R"JSON([ "true", "42", "null" ])JSON")};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "- \"true\"\n- \"42\"\n- \"null\"\n");
}

TEST(string_with_carriage_return) {
  const sourcemeta::core::JSON document{"a\rb"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"a\\rb\"\n");
}

TEST(string_with_tab) {
  const sourcemeta::core::JSON document{"a\tb"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"a\\tb\"\n");
}

TEST(string_with_null_byte) {
  const sourcemeta::core::JSON document{std::string{"a\0b", 3}};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"a\\0b\"\n");
}

TEST(string_with_control_byte) {
  const sourcemeta::core::JSON document{std::string{"a\x01"
                                                    "b",
                                                    3}};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"a\\x01b\"\n");
}

// YAML 1.2.2 section 5.7 escapes a byte one at a time, which would take the
// bytes of a character apart and leave them standing for other characters, so
// the sequence is written out whole
TEST(string_with_a_multibyte_character) {
  const sourcemeta::core::JSON document{std::string{"caf\xC3\xA9\x01", 6}};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"caf\xC3\xA9\\x01\"\n");
}

TEST(string_with_quote_backslash_and_newline) {
  const sourcemeta::core::JSON document{"a\"b\\c\nd"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"a\\\"b\\\\c\\nd\"\n");
}

TEST(quotes_uppercase_hex_lookalike) {
  const sourcemeta::core::JSON document{"0X1"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"0X1\"\n");
}

TEST(quotes_uppercase_exponent_lookalike) {
  const sourcemeta::core::JSON document{"1E5"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"1E5\"\n");
}

TEST(quotes_positive_exponent_lookalike) {
  const sourcemeta::core::JSON document{"1e+5"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"1e+5\"\n");
}

TEST(quotes_negative_exponent_lookalike) {
  const sourcemeta::core::JSON document{"1e-5"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"1e-5\"\n");
}

TEST(quotes_uppercase_positive_infinity) {
  const sourcemeta::core::JSON document{".INF"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\".INF\"\n");
}

TEST(quotes_signed_positive_infinity) {
  const sourcemeta::core::JSON document{"+.inf"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"+.inf\"\n");
}

TEST(quotes_signed_negative_infinity) {
  const sourcemeta::core::JSON document{"-.Inf"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"-.Inf\"\n");
}

TEST(quotes_uppercase_nan) {
  const sourcemeta::core::JSON document{".NAN"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\".NAN\"\n");
}

TEST(quotes_document_marker_with_tab) {
  const sourcemeta::core::JSON document{"---\t"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"---\\t\"\n");
}

// Production 163 makes an indentation indicator a single digit from one to
// nine. A document that asked for an indicator of its own, laid out at a width
// that no digit can express, used to be written with the character one past
// the digits instead of giving up on block style.
TEST(block_scalar_with_an_explicit_indicator_laid_out_beyond_one_digit) {
  sourcemeta::core::YAMLRoundTrip roundtrip;
  const auto document{
      sourcemeta::core::parse_yaml("foo: |2\n  bar\n", roundtrip)};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, roundtrip, 10);
  EXPECT_EQ(stream.str(), "foo: \"bar\\n\"\n");
}

// The rule that decides how a decimal is written is what keeps reading the
// output again from recovering a double instead, and it is written out once in
// each of the two writers. Holding them to the same answer here is what shows
// that the two copies have not drifted apart.
TEST(decimal_an_inexact_dotted_number_is_written_as_json_writes_it) {
  const auto document{sourcemeta::core::parse_json("3.14")};
  std::ostringstream json_stream;
  sourcemeta::core::stringify(document, json_stream);
  std::ostringstream yaml_stream;
  sourcemeta::core::stringify_yaml(document, yaml_stream);
  EXPECT_EQ(yaml_stream.str(), json_stream.str() + "\n");
}

TEST(decimal_an_integral_number_in_exponent_form_is_written_as_json_writes_it) {
  const auto document{sourcemeta::core::parse_json("9007199254740993e0")};
  std::ostringstream json_stream;
  sourcemeta::core::stringify(document, json_stream);
  std::ostringstream yaml_stream;
  sourcemeta::core::stringify_yaml(document, yaml_stream);
  EXPECT_EQ(yaml_stream.str(), json_stream.str() + "\n");
}

TEST(decimal_a_large_number_in_exponent_form_is_written_as_json_writes_it) {
  const auto document{sourcemeta::core::parse_json("1e300")};
  std::ostringstream json_stream;
  sourcemeta::core::stringify(document, json_stream);
  std::ostringstream yaml_stream;
  sourcemeta::core::stringify_yaml(document, yaml_stream);
  EXPECT_EQ(yaml_stream.str(), json_stream.str() + "\n");
}

TEST(
    decimal_a_dotted_number_the_format_holds_exactly_is_written_as_json_writes_it) {
  const auto document{sourcemeta::core::parse_json("0.5")};
  std::ostringstream json_stream;
  sourcemeta::core::stringify(document, json_stream);
  std::ostringstream yaml_stream;
  sourcemeta::core::stringify_yaml(document, yaml_stream);
  EXPECT_EQ(yaml_stream.str(), json_stream.str() + "\n");
}

TEST(string_quoting_uppercase_octal) {
  const sourcemeta::core::JSON document{"0O77"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"0O77\"\n");
}

TEST(string_binary_prefix_plain) {
  const sourcemeta::core::JSON document{"0b1"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "0b1\n");
}

TEST(string_exponent_followed_by_a_point_plain) {
  const sourcemeta::core::JSON document{"1e5.5"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "1e5.5\n");
}

TEST(string_two_exponents_plain) {
  const sourcemeta::core::JSON document{"1e5e5"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "1e5e5\n");
}

TEST(string_quoting_exponent_without_digits) {
  const sourcemeta::core::JSON document{"1e"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"1e\"\n");
}

TEST(string_quoting_positive_Inf) {
  const sourcemeta::core::JSON document{"+.Inf"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"+.Inf\"\n");
}

TEST(string_quoting_positive_INF) {
  const sourcemeta::core::JSON document{"+.INF"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"+.INF\"\n");
}

TEST(string_quoting_negative_INF) {
  const sourcemeta::core::JSON document{"-.INF"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"-.INF\"\n");
}

TEST(string_two_dashes_then_another_character_plain) {
  const sourcemeta::core::JSON document{"--x"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "--x\n");
}

TEST(string_point_then_another_character_plain) {
  const sourcemeta::core::JSON document{".x."};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), ".x.\n");
}

TEST(string_two_points_then_another_character_plain) {
  const sourcemeta::core::JSON document{"..x"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "..x\n");
}

TEST(string_quoting_keeps_a_multi_byte_character_as_it_stands) {
  const sourcemeta::core::JSON document{"#\xC3\xA9"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"#\xC3\xA9\"\n");
}

// Only a flow collection is recorded while reading, as a block collection is
// what the writer falls back to, so metadata that was built rather than read
// is what says so, and it is written as one
TEST(roundtrip_block_collection_style) {
  const auto document{sourcemeta::core::parse_json(R"JSON({"a":1})JSON")};
  sourcemeta::core::YAMLRoundTrip roundtrip;
  roundtrip.styles[sourcemeta::core::Pointer{}].collection =
      sourcemeta::core::YAMLRoundTrip::CollectionStyle::Block;
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, roundtrip);
  EXPECT_EQ(stream.str(), "a: 1\n");
}

TEST(roundtrip_block_collection_style_on_an_entry) {
  const auto document{sourcemeta::core::parse_json(R"JSON({"a":{"b":1}})JSON")};
  sourcemeta::core::YAMLRoundTrip roundtrip;
  roundtrip.styles[sourcemeta::core::Pointer{"a"}].collection =
      sourcemeta::core::YAMLRoundTrip::CollectionStyle::Block;
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, roundtrip);
  EXPECT_EQ(stream.str(), "a:\n  b: 1\n");
}

// A tag names the kind of value its node holds, so one recorded without that
// kind says nothing about the value the document now holds
TEST(roundtrip_tag_without_a_recorded_type) {
  const auto document{sourcemeta::core::parse_json(R"JSON({"a":1})JSON")};
  sourcemeta::core::YAMLRoundTrip roundtrip;
  roundtrip.styles[sourcemeta::core::Pointer{"a"}].tag = "!!int";
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, roundtrip);
  EXPECT_EQ(stream.str(), "a: 1\n");
}

// Annotations recorded against a position in a sequence stand for what is
// written there, which a recorded size is what settles, so one that records no
// size leaves them standing
TEST(roundtrip_sequence_without_a_recorded_size) {
  const auto document{sourcemeta::core::parse_json(R"JSON({"a":[1,2]})JSON")};
  sourcemeta::core::YAMLRoundTrip roundtrip;
  roundtrip.styles[sourcemeta::core::Pointer{"a"}].comment_inline = "# x";
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, roundtrip);
  EXPECT_EQ(stream.str(), "a: # x\n  - 1\n  - 2\n");
}

// A plain style says how a scalar was written, while the text it was written
// with is what reproduces it, so a style recorded without that text leaves the
// value to be written out afresh
TEST(roundtrip_plain_style_without_recorded_content) {
  const auto document{sourcemeta::core::parse_json(R"JSON({"a":1})JSON")};
  sourcemeta::core::YAMLRoundTrip roundtrip;
  roundtrip.styles[sourcemeta::core::Pointer{}].collection =
      sourcemeta::core::YAMLRoundTrip::CollectionStyle::Flow;
  roundtrip.styles[sourcemeta::core::Pointer{"a"}].scalar =
      sourcemeta::core::YAMLRoundTrip::ScalarStyle::Plain;
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, roundtrip);
  EXPECT_EQ(stream.str(), "{a: 1}\n");
}

// A block scalar style recorded on its own leaves the chomping to what the
// value needs and the content to the value itself
TEST(roundtrip_block_scalar_style_on_its_own) {
  const auto document{sourcemeta::core::parse_json(R"JSON({"a":"x\n"})JSON")};
  sourcemeta::core::YAMLRoundTrip roundtrip;
  roundtrip.styles[sourcemeta::core::Pointer{"a"}].scalar =
      sourcemeta::core::YAMLRoundTrip::ScalarStyle::Literal;
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, roundtrip);
  EXPECT_EQ(stream.str(), "a: |\n  x\n");
}

// Recorded content stands for the value it was captured from, so content
// recorded without that value is not written back
TEST(roundtrip_block_content_without_a_recorded_value) {
  const auto document{sourcemeta::core::parse_json(R"JSON({"a":"x\n"})JSON")};
  sourcemeta::core::YAMLRoundTrip roundtrip;
  auto &style{roundtrip.styles[sourcemeta::core::Pointer{"a"}]};
  style.scalar = sourcemeta::core::YAMLRoundTrip::ScalarStyle::Literal;
  style.block_content = "y\n";
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, roundtrip);
  EXPECT_EQ(stream.str(), "a: |\n  x\n");
}

// Reading records an unindented sequence only for the value of a mapping key,
// which always stands at least one nesting level in, so one recorded for the
// root node has no level to give back
TEST(roundtrip_unindented_sequence_on_the_root_node) {
  const auto document{sourcemeta::core::parse_json(R"JSON([1])JSON")};
  sourcemeta::core::YAMLRoundTrip roundtrip;
  roundtrip.styles[sourcemeta::core::Pointer{}].unindented_sequence = true;
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, roundtrip, 4);
  EXPECT_EQ(stream.str(), "- 1\n");
}

TEST(roundtrip_unindented_sequence_on_a_sequence_item) {
  const auto document{sourcemeta::core::parse_json(R"JSON([[1]])JSON")};
  sourcemeta::core::YAMLRoundTrip roundtrip;
  roundtrip.styles[sourcemeta::core::Pointer{0}].unindented_sequence = true;
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, roundtrip, 4);
  EXPECT_EQ(stream.str(), "- - 1\n");
}

// A document that carries a directive is closed off from it by a start marker,
// which reading always records, and which is written out even where only the
// directive says the document has one
TEST(roundtrip_directive_without_a_recorded_start_marker) {
  const auto document{sourcemeta::core::parse_json(R"JSON({"a":1})JSON")};
  sourcemeta::core::YAMLRoundTrip roundtrip;
  roundtrip.document_prefix.emplace_back("%YAML 1.2");
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, roundtrip);
  EXPECT_EQ(stream.str(), "%YAML 1.2\n---\na: 1\n");
}

// A key read as a block scalar is recorded under no style of its own, as what
// one stands for cannot be written back on the one line a key takes, so one
// that says so is written out afresh
TEST(roundtrip_key_recorded_as_a_block_scalar) {
  const auto document{sourcemeta::core::parse_json(R"JSON({"a":1})JSON")};
  sourcemeta::core::YAMLRoundTrip roundtrip;
  roundtrip.key_styles[sourcemeta::core::Pointer{"a"}] =
      sourcemeta::core::YAMLRoundTrip::ScalarStyle::Literal;
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, roundtrip);
  EXPECT_EQ(stream.str(), "a: 1\n");
}

// A single-quoted scalar carries no control character other than a tab, so a
// key that says it was read as one and holds another is quoted the other way
TEST(roundtrip_single_quoted_key_that_cannot_be_single_quoted) {
  const std::string input{R"JSON({"a\u0001b":1})JSON"};
  const auto document{sourcemeta::core::parse_json(input)};
  sourcemeta::core::YAMLRoundTrip roundtrip;
  roundtrip.key_styles[sourcemeta::core::Pointer{"a\u0001b"}] =
      sourcemeta::core::YAMLRoundTrip::ScalarStyle::SingleQuoted;
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, roundtrip);
  EXPECT_EQ(stream.str(), "\"a\\x01b\": 1\n");
}

// The order of the two block scalar indicators is recorded alongside the
// indentation one, so an order recorded without one to write has nothing to
// put in front of the chomping
TEST(roundtrip_indicator_order_without_an_indentation_indicator) {
  const auto document{sourcemeta::core::parse_json(R"JSON({"a":"x\n"})JSON")};
  sourcemeta::core::YAMLRoundTrip roundtrip;
  auto &style{roundtrip.styles[sourcemeta::core::Pointer{"a"}]};
  style.scalar = sourcemeta::core::YAMLRoundTrip::ScalarStyle::Literal;
  style.indent_before_chomping = true;
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, roundtrip);
  EXPECT_EQ(stream.str(), "a: |\n  x\n");
}

// A member added to a flow mapping after it was read is written in the flow
// style the mapping was read with, with nothing recorded of its own
TEST(roundtrip_sequence_added_to_a_flow_mapping) {
  auto document{sourcemeta::core::parse_json(R"JSON({"a":1})JSON")};
  sourcemeta::core::YAMLRoundTrip roundtrip;
  roundtrip.styles[sourcemeta::core::Pointer{}].collection =
      sourcemeta::core::YAMLRoundTrip::CollectionStyle::Flow;
  document.assign("b", sourcemeta::core::parse_json(R"JSON([1,2])JSON"));
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, roundtrip);
  EXPECT_EQ(stream.str(), "{a: 1, b: [1, 2]}\n");
}

// Production 163 makes an indentation indicator a single digit from one to
// nine. Content that needs no indicator of its own keeps its block style at a
// width no digit can express, as nothing has to be written for it
TEST(block_scalar_without_an_indicator_laid_out_beyond_one_digit) {
  sourcemeta::core::YAMLRoundTrip roundtrip;
  const auto document{
      sourcemeta::core::parse_yaml("foo: |\n  bar\n", roundtrip)};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, roundtrip, 10);
  EXPECT_EQ(stream.str(), "foo: |\n          bar\n");
}

// Content whose first line opens with a space needs an indicator for its
// indentation to be read back, so at a width no digit can express it gives up
// on block style and is quoted instead
TEST(block_scalar_defeating_detection_laid_out_beyond_one_digit) {
  sourcemeta::core::YAMLRoundTrip roundtrip;
  auto document{sourcemeta::core::parse_yaml("foo: |\n  bar\n", roundtrip)};
  document.assign("foo", sourcemeta::core::JSON{" x\n"});
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, roundtrip, 10);
  EXPECT_EQ(stream.str(), "foo: \" x\\n\"\n");
}

// A comment recorded against a position in a sequence stands for what is
// written there, so one against a block scalar is dropped once the sequence
// holds more items than it was read with
TEST(block_scalar_item_in_a_sequence_that_grew) {
  sourcemeta::core::YAMLRoundTrip roundtrip;
  auto document{sourcemeta::core::parse_yaml("- | # c\n  bar\n", roundtrip)};
  document.push_back(sourcemeta::core::JSON{"x"});
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, roundtrip);
  EXPECT_EQ(stream.str(), "- |\n  bar\n- x\n");
}

TEST(roundtrip_key_recorded_as_a_folded_block_scalar) {
  const auto document{sourcemeta::core::parse_json(R"JSON({"a":1})JSON")};
  sourcemeta::core::YAMLRoundTrip roundtrip;
  roundtrip.key_styles[sourcemeta::core::Pointer{"a"}] =
      sourcemeta::core::YAMLRoundTrip::ScalarStyle::Folded;
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, roundtrip);
  EXPECT_EQ(stream.str(), "a: 1\n");
}

// Reading a key records the text it was quoted with together with the style it
// was read under, and metadata holding the one without the other still has to
// settle on a quote to write the key back with
TEST(roundtrip_quoted_key_content_without_a_recorded_style) {
  const auto document{sourcemeta::core::parse_json(R"JSON({"a":1})JSON")};
  sourcemeta::core::YAMLRoundTrip roundtrip;
  roundtrip.key_quoted_contents[sourcemeta::core::Pointer{"a"}] = "a";
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, roundtrip);
  EXPECT_EQ(stream.str(), "\"a\": 1\n");
}

TEST(double_quoted_scalar_with_multi_byte_characters) {
  const sourcemeta::core::JSON document{"caf\xc3\xa9\x01"};
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream);
  EXPECT_EQ(stream.str(), "\"caf\xc3\xa9\\x01\"\n");
}

// A tag that was read after an anchor keeps the space that separated the two,
// and metadata naming such a tag with no anchor beside it leaves that space out
TEST(tag_recorded_after_an_anchor_that_is_absent) {
  const sourcemeta::core::JSON document{"foo"};
  sourcemeta::core::YAMLRoundTrip metadata;
  auto &style{metadata.styles[sourcemeta::core::Pointer{}]};
  style.tag = "!!str";
  style.tag_type = sourcemeta::core::JSON::Type::String;
  std::ostringstream stream;
  sourcemeta::core::stringify_yaml(document, stream, metadata);
  EXPECT_EQ(stream.str(), "!!str foo\n");
}
