#include <sourcemeta/core/io.h>
#include <sourcemeta/core/json.h>
#include <sourcemeta/core/test.h>

#include <cstdint> // std::uint64_t
#include <sstream> // std::istringstream
#include <string>  // std::string, std::string_literals

TEST(true) {
  std::istringstream input{"true"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_boolean());
  EXPECT_TRUE(document.to_boolean());
}

TEST(false) {
  std::istringstream input{"false"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_boolean());
  EXPECT_FALSE(document.to_boolean());
}

TEST(true_equality) {
  std::istringstream input_1{"true"};
  std::istringstream input_2{"   true    "};
  std::istringstream input_3{"false"};
  const sourcemeta::core::JSON document_1 =
      sourcemeta::core::parse_json(input_1);
  const sourcemeta::core::JSON document_2 =
      sourcemeta::core::parse_json(input_2);
  const sourcemeta::core::JSON document_3 =
      sourcemeta::core::parse_json(input_3);
  EXPECT_EQ(document_1, document_2);
  EXPECT_FALSE(document_1 == document_3);
  EXPECT_FALSE(document_2 == document_3);
}

TEST(false_equality) {
  std::istringstream input_1{"false"};
  std::istringstream input_2{"   false    "};
  std::istringstream input_3{"true"};
  const sourcemeta::core::JSON document_1 =
      sourcemeta::core::parse_json(input_1);
  const sourcemeta::core::JSON document_2 =
      sourcemeta::core::parse_json(input_2);
  const sourcemeta::core::JSON document_3 =
      sourcemeta::core::parse_json(input_3);
  EXPECT_EQ(document_1, document_2);
  EXPECT_FALSE(document_1 == document_3);
  EXPECT_FALSE(document_2 == document_3);
}

TEST(true_with_spacing) {
  std::istringstream input{"   true   "};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_boolean());
  EXPECT_TRUE(document.to_boolean());
}

TEST(false_with_spacing) {
  std::istringstream input{"   false   "};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_boolean());
  EXPECT_FALSE(document.to_boolean());
}

TEST(null) {
  std::istringstream input{"null"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_null());
}

TEST(null_with_spacing) {
  std::istringstream input{"   null   "};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_null());
}

TEST(null_equality) {
  std::istringstream input_1{"null"};
  std::istringstream input_2{"   null    "};
  std::istringstream input_3{"true"};
  const sourcemeta::core::JSON document_1 =
      sourcemeta::core::parse_json(input_1);
  const sourcemeta::core::JSON document_2 =
      sourcemeta::core::parse_json(input_2);
  const sourcemeta::core::JSON document_3 =
      sourcemeta::core::parse_json(input_3);
  EXPECT_EQ(document_1, document_2);
  EXPECT_FALSE(document_1 == document_3);
  EXPECT_FALSE(document_2 == document_3);
}

TEST(string_empty) {
  std::istringstream input{"\"\""};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_string());
  EXPECT_EQ(document.size(), 0);
  EXPECT_EQ(sourcemeta::core::JSON::size(document.to_string()), 0);
  EXPECT_EQ(document.to_string(), "");
}

TEST(string_with_null) {
  std::istringstream input{R"("foo \u0000 bar")"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_string());
  EXPECT_EQ(document.size(), 9);
  EXPECT_EQ(sourcemeta::core::JSON::size(document.to_string()), 9);

  // See https://stackoverflow.com/a/164274
  using namespace std::string_literals;
  EXPECT_EQ(document.to_string(), "foo \0 bar"s);
}

TEST(string_foo) {
  std::istringstream input{"\"foo\""};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_string());
  EXPECT_EQ(document.size(), 3);
  EXPECT_EQ(sourcemeta::core::JSON::size(document.to_string()), 3);
  EXPECT_EQ(document.to_string(), "foo");
}

TEST(string_foo_with_spacing) {
  std::istringstream input{"      \"foo\"     "};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_string());
  EXPECT_EQ(document.size(), 3);
  EXPECT_EQ(sourcemeta::core::JSON::size(document.to_string()), 3);
  EXPECT_EQ(document.to_string(), "foo");
}

TEST(string_foo_padded) {
  std::istringstream input{"\"   foo   \""};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_string());
  EXPECT_EQ(document.size(), 9);
  EXPECT_EQ(sourcemeta::core::JSON::size(document.to_string()), 9);
  EXPECT_EQ(document.to_string(), "   foo   ");
}

TEST(string_escape_quote) {
  std::istringstream input{R"("foo\"bar")"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_string());
  EXPECT_EQ(document.size(), 7);
  EXPECT_EQ(sourcemeta::core::JSON::size(document.to_string()), 7);
  EXPECT_EQ(document.to_string(), "foo\"bar");
}

TEST(empty_array) {
  std::istringstream input{"[]"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 0);
}

TEST(empty_array_with_inner_space) {
  std::istringstream input{"[            ]"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 0);
}

TEST(array_one_null_item) {
  std::istringstream input{"[null]"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.at(0).is_null());
}

TEST(array_one_boolean_item) {
  std::istringstream input{"[true]"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.at(0).is_boolean());
  EXPECT_TRUE(document.at(0).to_boolean());
}

TEST(array_one_boolean_item_with_inner_space) {
  std::istringstream input{"[   true     ]"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.at(0).is_boolean());
  EXPECT_TRUE(document.at(0).to_boolean());
}

TEST(array_one_boolean_item_with_padding) {
  std::istringstream input{"   [ true  ]   "};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.at(0).is_boolean());
  EXPECT_TRUE(document.at(0).to_boolean());
}

TEST(array_one_nested_null_item) {
  std::istringstream input{"[[null]]"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.at(0).is_array());
  EXPECT_EQ(document.at(0).size(), 1);
  EXPECT_TRUE(document.at(0).at(0).is_null());
}

TEST(array_one_nested_nested_null_item) {
  std::istringstream input{"[[[null]]]"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.at(0).is_array());
  EXPECT_EQ(document.at(0).size(), 1);
  EXPECT_TRUE(document.at(0).at(0).is_array());
  EXPECT_EQ(document.at(0).at(0).size(), 1);
  EXPECT_TRUE(document.at(0).at(0).at(0).is_null());
}

TEST(array_nested_nested_string) {
  std::istringstream input{"[[[\"nested\"]]]"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.at(0).is_array());
  EXPECT_EQ(document.at(0).size(), 1);
  EXPECT_TRUE(document.at(0).at(0).is_array());
  EXPECT_EQ(document.at(0).at(0).size(), 1);
  EXPECT_TRUE(document.at(0).at(0).at(0).is_string());
  EXPECT_EQ(document.at(0).at(0).at(0).to_string(), "nested");
}

TEST(array_false_true_false) {
  std::istringstream input{"[false,true,false]"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 3);
  EXPECT_TRUE(document.at(0).is_boolean());
  EXPECT_TRUE(document.at(1).is_boolean());
  EXPECT_TRUE(document.at(2).is_boolean());
  EXPECT_FALSE(document.at(0).to_boolean());
  EXPECT_TRUE(document.at(1).to_boolean());
  EXPECT_FALSE(document.at(2).to_boolean());
}

TEST(array_foo_bar_baz) {
  std::istringstream input{R"(["foo","bar","baz"])"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 3);
  EXPECT_TRUE(document.at(0).is_string());
  EXPECT_TRUE(document.at(1).is_string());
  EXPECT_TRUE(document.at(2).is_string());
  EXPECT_EQ(document.at(0).to_string(), "foo");
  EXPECT_EQ(document.at(1).to_string(), "bar");
  EXPECT_EQ(document.at(2).to_string(), "baz");
}

TEST(array_mixed_boolean_nested) {
  std::istringstream input{"[false,[true],false]"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 3);
  EXPECT_TRUE(document.at(0).is_boolean());
  EXPECT_TRUE(document.at(1).is_array());
  EXPECT_TRUE(document.at(2).is_boolean());
  EXPECT_FALSE(document.at(0).to_boolean());
  EXPECT_EQ(document.at(1).size(), 1);
  EXPECT_TRUE(document.at(1).at(0).is_boolean());
  EXPECT_TRUE(document.at(1).at(0).to_boolean());
  EXPECT_FALSE(document.at(2).to_boolean());
}

TEST(array_nested_double) {
  std::istringstream input{"[true,[false,[true]]]"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 2);
  EXPECT_TRUE(document.at(0).is_boolean());
  EXPECT_TRUE(document.at(0).to_boolean());
  EXPECT_TRUE(document.at(1).is_array());
  EXPECT_EQ(document.at(1).size(), 2);
  EXPECT_TRUE(document.at(1).at(0).is_boolean());
  EXPECT_FALSE(document.at(1).at(0).to_boolean());
  EXPECT_TRUE(document.at(1).at(1).is_array());
  EXPECT_EQ(document.at(1).at(1).size(), 1);
  EXPECT_TRUE(document.at(1).at(1).at(0).is_boolean());
  EXPECT_TRUE(document.at(1).at(1).at(0).to_boolean());
}

TEST(array_nested_double_with_spacing) {
  std::istringstream input{"   [   true  ,  [ false  ,  [ true] ] ]"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 2);
  EXPECT_TRUE(document.at(0).is_boolean());
  EXPECT_TRUE(document.at(0).to_boolean());
  EXPECT_TRUE(document.at(1).is_array());
  EXPECT_EQ(document.at(1).size(), 2);
  EXPECT_TRUE(document.at(1).at(0).is_boolean());
  EXPECT_FALSE(document.at(1).at(0).to_boolean());
  EXPECT_TRUE(document.at(1).at(1).is_array());
  EXPECT_EQ(document.at(1).at(1).size(), 1);
  EXPECT_TRUE(document.at(1).at(1).at(0).is_boolean());
  EXPECT_TRUE(document.at(1).at(1).at(0).to_boolean());
}

TEST(array_mixed_boolean_nested_with_spaces) {
  std::istringstream input{"  [   false  ,  [ true]    ,   false ]   "};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 3);
  EXPECT_TRUE(document.at(0).is_boolean());
  EXPECT_TRUE(document.at(1).is_array());
  EXPECT_TRUE(document.at(2).is_boolean());
  EXPECT_FALSE(document.at(0).to_boolean());
  EXPECT_EQ(document.at(1).size(), 1);
  EXPECT_TRUE(document.at(1).at(0).is_boolean());
  EXPECT_TRUE(document.at(1).at(0).to_boolean());
  EXPECT_FALSE(document.at(2).to_boolean());
}

TEST(array_one_string_item) {
  std::istringstream input{"[\"foo\"]"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.at(0).is_string());
  EXPECT_EQ(document.at(0).to_string(), "foo");
}

TEST(array_one_positive_integer_item) {
  std::istringstream input{"[5]"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.at(0).is_integer());
  EXPECT_EQ(document.at(0).to_integer(), 5);
}

TEST(array_one_negative_integer_item) {
  std::istringstream input{"[-5]"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.at(0).is_integer());
  EXPECT_EQ(document.at(0).to_integer(), -5);
}

TEST(array_one_positive_real_item) {
  std::istringstream input{"[5.5]"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.at(0).is_real());
  EXPECT_EQ(document.at(0).to_real(), 5.5);
}

TEST(array_one_negative_real_item) {
  std::istringstream input{"[-5.5]"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.at(0).is_real());
  EXPECT_EQ(document.at(0).to_real(), -5.5);
}

TEST(array_comma_within_string) {
  std::istringstream input{"[\"foo,bar\"]"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.at(0).is_string());
  EXPECT_EQ(document.at(0).to_string(), "foo,bar");
}

TEST(array_with_stringified_array) {
  std::istringstream input{"[\"[false,true]\"]"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.at(0).is_string());
  EXPECT_EQ(document.at(0).to_string(), "[false,true]");
}

TEST(array_equality) {
  std::istringstream input_1{"[ 1, 2, 3 ]"};
  std::istringstream input_2{"    [   1, 2    ,3]    "};
  std::istringstream input_3{"   [1,2,2]"};
  const sourcemeta::core::JSON document_1 =
      sourcemeta::core::parse_json(input_1);
  const sourcemeta::core::JSON document_2 =
      sourcemeta::core::parse_json(input_2);
  const sourcemeta::core::JSON document_3 =
      sourcemeta::core::parse_json(input_3);
  EXPECT_EQ(document_1, document_2);
  EXPECT_FALSE(document_1 == document_3);
  EXPECT_FALSE(document_2 == document_3);
}

TEST(single_exponential_number_element) {
  std::istringstream input{"[3e2]"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.at(0).is_decimal());
  EXPECT_EQ(document.at(0).to_decimal(), sourcemeta::core::Decimal{"300"});
}

TEST(object_equality) {
  std::istringstream input_1{"{\"foo\":1}"};
  std::istringstream input_2{"   {   \"foo\"   :  1  }    "};
  std::istringstream input_3{"{\"foo\":2}"};
  const sourcemeta::core::JSON document_1 =
      sourcemeta::core::parse_json(input_1);
  const sourcemeta::core::JSON document_2 =
      sourcemeta::core::parse_json(input_2);
  const sourcemeta::core::JSON document_3 =
      sourcemeta::core::parse_json(input_3);
  EXPECT_EQ(document_1, document_2);
  EXPECT_FALSE(document_1 == document_3);
  EXPECT_FALSE(document_2 == document_3);
}

TEST(object_single_null) {
  std::istringstream input{"{\"foo\":null}"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.defines("foo"));
  EXPECT_TRUE(document.at("foo").is_null());
}

TEST(object_single_null_with_spaces) {
  std::istringstream input{"   {   \"foo\"   :   null  }  "};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.defines("foo"));
  EXPECT_TRUE(document.at("foo").is_null());
}

TEST(object_multiple_null) {
  std::istringstream input{R"({"foo":null,"bar":null,"baz":null})"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.size(), 3);
  EXPECT_TRUE(document.defines("foo"));
  EXPECT_TRUE(document.defines("bar"));
  EXPECT_TRUE(document.defines("baz"));
  EXPECT_TRUE(document.at("foo").is_null());
  EXPECT_TRUE(document.at("bar").is_null());
  EXPECT_TRUE(document.at("baz").is_null());
}

TEST(array_with_object_size_1) {
  std::istringstream input{"[ { \"foo\": null } ]"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.at(0).is_object());
  EXPECT_TRUE(document.at(0).defines("foo"));
  EXPECT_TRUE(document.at(0).at("foo").is_null());
}

TEST(array_with_object_size_2) {
  std::istringstream input{R"([ { "foo": false, "bar": true } ])"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.at(0).is_object());
  EXPECT_EQ(document.at(0).size(), 2);
  EXPECT_TRUE(document.at(0).defines("foo"));
  EXPECT_TRUE(document.at(0).defines("bar"));
  EXPECT_TRUE(document.at(0).at("foo").is_boolean());
  EXPECT_TRUE(document.at(0).at("bar").is_boolean());
  EXPECT_FALSE(document.at(0).at("foo").to_boolean());
  EXPECT_TRUE(document.at(0).at("bar").to_boolean());
}

TEST(array_with_empty_object) {
  std::istringstream input{"[{}]"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.at(0).is_object());
  EXPECT_EQ(document.at(0).size(), 0);
}

TEST(array_escaped_quote_within_string_element) {
  std::istringstream input{R"(["foo\"bar"])"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.at(0).is_string());
  EXPECT_EQ(document.at(0).to_string(), "foo\"bar");
}

TEST(object_with_array) {
  std::istringstream input{"{ \"foo\": [null] }"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.defines("foo"));
  EXPECT_TRUE(document.at("foo").is_array());
  EXPECT_EQ(document.at("foo").size(), 1);
  EXPECT_TRUE(document.at("foo").at(0).is_null());
}

TEST(object_with_array_two_elements) {
  std::istringstream input{"{ \"foo\": [false, true] }"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.defines("foo"));
  EXPECT_TRUE(document.at("foo").is_array());
  EXPECT_EQ(document.at("foo").size(), 2);
  EXPECT_TRUE(document.at("foo").at(0).is_boolean());
  EXPECT_TRUE(document.at("foo").at(1).is_boolean());
  EXPECT_FALSE(document.at("foo").at(0).to_boolean());
  EXPECT_TRUE(document.at("foo").at(1).to_boolean());
}

TEST(object_with_object) {
  std::istringstream input{R"({ "foo": { "bar": null } })"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.defines("foo"));
  EXPECT_TRUE(document.at("foo").is_object());
  EXPECT_EQ(document.at("foo").size(), 1);
  EXPECT_TRUE(document.at("foo").defines("bar"));
  EXPECT_TRUE(document.at("foo").at("bar").is_null());
}

TEST(object_with_positive_integer) {
  std::istringstream input{"{ \"foo\": 5 }"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.defines("foo"));
  EXPECT_TRUE(document.at("foo").is_integer());
  EXPECT_EQ(document.at("foo").to_integer(), 5);
}

TEST(empty_object) {
  std::istringstream input{"{}"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.size(), 0);
}

TEST(empty_object_with_spacing) {
  std::istringstream input{"{      }"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.size(), 0);
}

TEST(object_string_value_with_comma) {
  std::istringstream input{R"({"foo":"bar,baz"})"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.defines("foo"));
  EXPECT_TRUE(document.at("foo").is_string());
  EXPECT_EQ(document.at("foo").to_string(), "bar,baz");
}

TEST(object_string_value_with_escaped_quote) {
  std::istringstream input{R"({"foo":"bar\"baz"})"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.defines("foo"));
  EXPECT_TRUE(document.at("foo").is_string());
  EXPECT_EQ(document.at("foo").to_string(), "bar\"baz");
}

TEST(object_empty_string_key) {
  std::istringstream input{R"({"":"foo"})"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.defines(""));
  EXPECT_TRUE(document.at("").is_string());
  EXPECT_EQ(document.at("").to_string(), "foo");
}

TEST(object_string_key_with_comma) {
  std::istringstream input{R"({"foo,bar":"baz"})"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.defines("foo,bar"));
  EXPECT_TRUE(document.at("foo,bar").is_string());
  EXPECT_EQ(document.at("foo,bar").to_string(), "baz");
}

TEST(object_string_key_with_space) {
  std::istringstream input{R"({"foo bar":"baz"})"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.defines("foo bar"));
  EXPECT_TRUE(document.at("foo bar").is_string());
  EXPECT_EQ(document.at("foo bar").to_string(), "baz");
}

TEST(object_string_value_with_stringified) {
  std::istringstream input{R"({"foo":"{\"x\":1}"})"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.defines("foo"));
  EXPECT_TRUE(document.at("foo").is_string());
  EXPECT_EQ(document.at("foo").to_string(), "{\"x\":1}");
}

TEST(object_one_true_boolean_element_with_space) {
  std::istringstream input{"    {   \"foo\"   :   true  }    "};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.defines("foo"));
  EXPECT_TRUE(document.at("foo").is_boolean());
  EXPECT_TRUE(document.at("foo").to_boolean());
}

TEST(object_two_boolean_values_with_space) {
  std::istringstream input{
      R"({   "foo"  :   true    ,     "bar"   :   false})"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.size(), 2);
  EXPECT_TRUE(document.defines("foo"));
  EXPECT_TRUE(document.defines("bar"));
  EXPECT_TRUE(document.at("foo").is_boolean());
  EXPECT_TRUE(document.at("foo").to_boolean());
  EXPECT_TRUE(document.at("bar").is_boolean());
  EXPECT_FALSE(document.at("bar").to_boolean());
}

TEST(object_one_array_element_with_space) {
  std::istringstream input{"{   \"foo\"   :  [  true  ,  false   ]   }"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.defines("foo"));
  EXPECT_TRUE(document.at("foo").is_array());
  EXPECT_EQ(document.at("foo").size(), 2);
  EXPECT_TRUE(document.at("foo").at(0).is_boolean());
  EXPECT_TRUE(document.at("foo").at(1).is_boolean());
  EXPECT_TRUE(document.at("foo").at(0).to_boolean());
  EXPECT_FALSE(document.at("foo").at(1).to_boolean());
}

TEST(object_minified_nested) {
  std::istringstream input{R"({"foo":{"bar":true}})"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.defines("foo"));
  EXPECT_TRUE(document.at("foo").is_object());
  EXPECT_EQ(document.at("foo").size(), 1);
  EXPECT_TRUE(document.at("foo").defines("bar"));
}

TEST(object_empty_nested_with_new_line_before_end) {
  std::istringstream input("{\"x\":{}\n}");
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.defines("x"));
  EXPECT_TRUE(document.at("x").is_object());
  EXPECT_EQ(document.at("x").size(), 0);
}

TEST(zero_integer) {
  std::istringstream input{"0"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_integer());
  EXPECT_EQ(document.to_integer(), 0);
}

TEST(minus_zero_integer) {
  std::istringstream input{"-0"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_integer());
  EXPECT_EQ(document.to_integer(), 0);
}

TEST(positive_single_digit_positive_integer) {
  std::istringstream input{"1"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_integer());
  EXPECT_EQ(document.to_integer(), 1);
}

TEST(positive_multi_digit_positive_integer) {
  std::istringstream input{"1234"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_integer());
  EXPECT_EQ(document.to_integer(), 1234);
}

TEST(positive_single_digit_negative_integer) {
  std::istringstream input{"-1"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_integer());
  EXPECT_EQ(document.to_integer(), -1);
}

TEST(positive_multi_digit_negative_integer) {
  std::istringstream input{"-1234"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_integer());
  EXPECT_EQ(document.to_integer(), -1234);
}

TEST(positive_large_integer) {
  std::istringstream input{"12391239123"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_integer());
  EXPECT_EQ(document.to_integer(), 12391239123);
}

TEST(positive_real_trailing_zeroes) {
  std::istringstream input{"1.50000"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_real());
  EXPECT_EQ(document.to_real(), 1.5);
}

TEST(negative_real_trailing_zeroes) {
  std::istringstream input{"-1.50000"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_real());
  EXPECT_EQ(document.to_real(), -1.5);
}

TEST(positive_real) {
  std::istringstream input{"1.5"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_real());
  EXPECT_EQ(document.to_real(), 1.5);
}

TEST(negative_real) {
  std::istringstream input{"-1.5"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_real());
  EXPECT_EQ(document.to_real(), -1.5);
}

TEST(decimal_long_small_decimal) {
  std::istringstream input{
      "0.00000000000000000000000000000000000000000000000000000000000000000000"
      "1"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(),
            sourcemeta::core::Decimal{
                "0.000000000000000000000000000000000000000000000000000000000000"
                "00000000"
                "1"});
}

TEST(decimal_subnormal_decimal) {
  std::istringstream input{"0." + std::string(309, '0') + "5"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(),
            sourcemeta::core::Decimal{"0." + std::string(309, '0') + "5"});
}

TEST(decimal_underflowing_decimal) {
  std::istringstream input{"0." + std::string(400, '0') + "1"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(),
            sourcemeta::core::Decimal{"0." + std::string(400, '0') + "1"});
}

TEST(real_leading_decimal_zero) {
  std::istringstream input{"1.125"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_real());
  EXPECT_EQ(document.to_real(), 1.125);
}

TEST(real_multi_left_digit_positive_real) {
  std::istringstream input{"1234.5"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_real());
  EXPECT_EQ(document.to_real(), 1234.5);
}

TEST(real_multi_left_digit_negative_real) {
  std::istringstream input{"-1234.5"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_real());
  EXPECT_EQ(document.to_real(), -1234.5);
}

TEST(decimal_long_positive_real) {
  std::istringstream input{"1234.56789"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"1234.56789"});
}

TEST(decimal_long_negative_real) {
  std::istringstream input{"-1234.56789"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"-1234.56789"});
}

TEST(single_digit_positive_real_integer) {
  std::istringstream input{"1.0"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_real());
  EXPECT_EQ(document.to_real(), 1.0);
}

TEST(single_digit_positive_real_integer_trailing_zero) {
  std::istringstream input{"1.0000000"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_real());
  EXPECT_EQ(document.to_real(), 1.0);
}

TEST(single_digit_negative_real_integer) {
  std::istringstream input{"-1.0"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_real());
  EXPECT_EQ(document.to_real(), -1.0);
}

TEST(single_digit_negative_real_integer_trailing_zero) {
  std::istringstream input{"-1.0000000"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_real());
  EXPECT_EQ(document.to_real(), -1.0);
}

TEST(leading_zero_real_number) {
  std::istringstream input{"-0.125"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_real());
  EXPECT_EQ(document.to_real(), -0.125);
}

TEST(zero_integer_with_exponent) {
  std::istringstream input{"0e2"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"0e2"});
}

TEST(zero_real_with_exponent) {
  std::istringstream input{"0.0e2"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"0.0e2"});
}

TEST(large_negative_exponential_number) {
  std::istringstream input{"-1.0e10"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"-1.0e10"});
}

TEST(large_positive_exponential_number_with_plus_exponent) {
  std::istringstream input{"1.0e+10"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"1.0e+10"});
}

TEST(large_negative_exponential_number_with_plus_exponent) {
  std::istringstream input{"-1.0e+10"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"-1.0e+10"});
}

TEST(number_exponential_notation_plus_after_e) {
  std::istringstream input{"3E+2"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"3E+2"});
}

TEST(exponential_notation_integer_1_upper) {
  std::istringstream input{"2E0"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"2E0"});
}

TEST(exponential_notation_integer_2_upper) {
  std::istringstream input{"3E2"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"3E2"});
}

TEST(exponential_notation_integer_3_upper) {
  std::istringstream input{"4.321768E3"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"4.321768E3"});
}

TEST(exponential_notation_integer_4_upper) {
  std::istringstream input{"-5.3E4"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"-5.3E4"});
}

TEST(exponential_notation_integer_5_upper) {
  std::istringstream input{"6.72E9"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"6.72E9"});
}

TEST(exponential_notation_integer_6_upper) {
  std::istringstream input{"5E-1"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"5E-1"});
}

TEST(exponential_notation_integer_7_upper) {
  std::istringstream input{"9.5E2"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"9.5E2"});
}

TEST(exponential_notation_integer_8_upper) {
  std::istringstream input{"5E-1"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"5E-1"});
}

TEST(exponential_notation_integer_1_lower) {
  std::istringstream input{"2e0"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"2e0"});
}

TEST(exponential_notation_integer_2_lower) {
  std::istringstream input{"3e2"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"3e2"});
}

TEST(exponential_notation_integer_3_lower) {
  std::istringstream input{"4.321768e3"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"4.321768e3"});
}

TEST(exponential_notation_integer_4_lower) {
  std::istringstream input{"-5.3e4"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"-5.3e4"});
}

TEST(exponential_notation_integer_5_lower) {
  std::istringstream input{"6.72e9"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"6.72e9"});
}

TEST(exponential_notation_integer_6_lower) {
  std::istringstream input{"5e-1"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"5e-1"});
}

TEST(exponential_notation_integer_7_lower) {
  std::istringstream input{"9.5e2"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"9.5e2"});
}

TEST(exponential_notation_integer_8_lower) {
  std::istringstream input{"5e-1"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"5e-1"});
}

TEST(exponential_notation_integer_1_real) {
  std::istringstream input{"2.0e0"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"2.0e0"});
}

TEST(exponential_notation_integer_2_real) {
  std::istringstream input{"3.0e2"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"3.0e2"});
}

TEST(exponential_notation_integer_3_real) {
  std::istringstream input{"5.0e-1"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"5.0e-1"});
}

TEST(integer_equality) {
  std::istringstream input_1{"5"};
  std::istringstream input_2{"   5    "};
  std::istringstream input_3{" 5.1 "};
  const sourcemeta::core::JSON document_1 =
      sourcemeta::core::parse_json(input_1);
  const sourcemeta::core::JSON document_2 =
      sourcemeta::core::parse_json(input_2);
  const sourcemeta::core::JSON document_3 =
      sourcemeta::core::parse_json(input_3);
  EXPECT_EQ(document_1, document_2);
  EXPECT_FALSE(document_1 == document_3);
  EXPECT_FALSE(document_2 == document_3);
}

TEST(real_equality) {
  std::istringstream input_1{"5.1"};
  std::istringstream input_2{"   5.1    "};
  std::istringstream input_3{" 5 "};
  const sourcemeta::core::JSON document_1 =
      sourcemeta::core::parse_json(input_1);
  const sourcemeta::core::JSON document_2 =
      sourcemeta::core::parse_json(input_2);
  const sourcemeta::core::JSON document_3 =
      sourcemeta::core::parse_json(input_3);
  EXPECT_EQ(document_1, document_2);
  EXPECT_FALSE(document_1 == document_3);
  EXPECT_FALSE(document_2 == document_3);
}

TEST(integer_real_equal) {
  std::istringstream left{"1"};
  std::istringstream right{"1.0"};
  const sourcemeta::core::JSON document_1 = sourcemeta::core::parse_json(left);
  const sourcemeta::core::JSON document_2 = sourcemeta::core::parse_json(right);
  EXPECT_EQ(document_1, document_2);
  EXPECT_EQ(document_2, document_1);
  EXPECT_FALSE(document_1 != document_2);
  EXPECT_FALSE(document_2 != document_1);
}

TEST(string_escaped_quotes) {
  std::istringstream input{R"("\"foo\"")"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_string());
  EXPECT_EQ(document.size(), 5);
  EXPECT_EQ(document.to_string(), "\"foo\"");
}

TEST(string_escaped_reverse_solidus) {
  std::istringstream input{R"("foo\\bar")"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_string());
  EXPECT_EQ(document.size(), 7);
  EXPECT_EQ(document.to_string(), "foo\\bar");
}

TEST(string_escaped_solidus) {
  std::istringstream input{R"("foo\/bar")"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_string());
  EXPECT_EQ(document.size(), 7);
  EXPECT_EQ(document.to_string(), "foo/bar");
}

TEST(string_escaped_backspace) {
  std::istringstream input{R"("foo\bbar")"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_string());
  EXPECT_EQ(document.size(), 7);
  EXPECT_EQ(document.to_string(), "foo\bbar");
}

TEST(string_escaped_form_feed) {
  std::istringstream input{R"("foo\fbar")"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_string());
  EXPECT_EQ(document.size(), 7);
  EXPECT_EQ(document.to_string(), "foo\fbar");
}

TEST(string_escaped_line_feed) {
  std::istringstream input{R"("foo\nbar")"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_string());
  EXPECT_EQ(document.size(), 7);
  EXPECT_EQ(document.to_string(), "foo\nbar");
}

TEST(string_escaped_carriage_return) {
  std::istringstream input{R"("foo\rbar")"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_string());
  EXPECT_EQ(document.size(), 7);
  EXPECT_EQ(document.to_string(), "foo\rbar");
}

TEST(string_escaped_tab) {
  std::istringstream input{R"("foo\tbar")"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_string());
  EXPECT_EQ(document.size(), 7);
  EXPECT_EQ(document.to_string(), "foo\tbar");
}

TEST(string_unicode_code_points) {
  std::istringstream input{R"("\u002F")"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_string());
  EXPECT_EQ(document.size(), 1);
  EXPECT_EQ(document.to_string(), "\u002F");
}

TEST(string_unicode_length_surrogates) {
  // See https://en.wikipedia.org/wiki/UTF-8#Surrogates
  // https://unicodeplus.com/U+D83D
  // https://unicodeplus.com/U+DCA9
  std::istringstream input{R"("\uD83D\uDCA9")"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_string());
  EXPECT_EQ(document.size(), 1);
  EXPECT_EQ(document.byte_size(), 4);
}

TEST(string_unicode_code_point_equality) {
  std::istringstream input_1{R"("\u002F")"};
  std::istringstream input_2{R"("\u002f")"};
  std::istringstream input_3{R"("\/")"};
  std::istringstream input_4{"\"/\""};

  const sourcemeta::core::JSON document_1 =
      sourcemeta::core::parse_json(input_1);
  const sourcemeta::core::JSON document_2 =
      sourcemeta::core::parse_json(input_2);
  const sourcemeta::core::JSON document_3 =
      sourcemeta::core::parse_json(input_3);
  const sourcemeta::core::JSON document_4 =
      sourcemeta::core::parse_json(input_4);

  EXPECT_EQ(document_1.to_string(), document_2.to_string());
  EXPECT_EQ(document_2.to_string(), document_3.to_string());
  EXPECT_EQ(document_3.to_string(), document_4.to_string());
}

TEST(string_equality) {
  std::istringstream input_1{"\"foo\""};
  std::istringstream input_2{"   \"foo\"    "};
  std::istringstream input_3{"\"fo\""};
  const sourcemeta::core::JSON document_1 =
      sourcemeta::core::parse_json(input_1);
  const sourcemeta::core::JSON document_2 =
      sourcemeta::core::parse_json(input_2);
  const sourcemeta::core::JSON document_3 =
      sourcemeta::core::parse_json(input_3);
  EXPECT_EQ(document_1, document_2);
  EXPECT_FALSE(document_1 == document_3);
  EXPECT_FALSE(document_2 == document_3);
}

// https://datatracker.ietf.org/doc/html/rfc8259#section-13
TEST(rfc8259_example_1) {
  std::istringstream input{
      "{\n"
      "\"Image\": {\n"
      "\"Width\":  800,\n"
      "\"Height\": 600,\n"
      "\"Title\":  \"View from 15th Floor\",\n"
      "\"Thumbnail\": {\n"
      "\"Url\":    \"http://www.example.com/image/481989943\",\n"
      "\"Height\": 125,\n"
      "\"Width\":  100\n"
      "},\n"
      "\"Animated\" : false,\n"
      "\"IDs\": [116, 943, 234, 38793]\n"
      "}\n"
      "}"};

  const sourcemeta::core::JSON value = sourcemeta::core::parse_json(input);

  // Top level object
  EXPECT_TRUE(value.is_object());
  EXPECT_EQ(value.size(), 1);
  EXPECT_TRUE(value.defines("Image"));

  // Image object
  EXPECT_TRUE(value.at("Image").is_object());
  EXPECT_EQ(value.at("Image").size(), 6);
  EXPECT_TRUE(value.at("Image").defines("Width"));
  EXPECT_TRUE(value.at("Image").defines("Height"));
  EXPECT_TRUE(value.at("Image").defines("Title"));
  EXPECT_TRUE(value.at("Image").defines("Thumbnail"));
  EXPECT_TRUE(value.at("Image").defines("Animated"));
  EXPECT_TRUE(value.at("Image").defines("IDs"));
  EXPECT_TRUE(value.at("Image").at("Width").is_integer());
  EXPECT_TRUE(value.at("Image").at("Height").is_integer());
  EXPECT_TRUE(value.at("Image").at("Title").is_string());
  EXPECT_TRUE(value.at("Image").at("Thumbnail").is_object());
  EXPECT_TRUE(value.at("Image").at("Animated").is_boolean());
  EXPECT_TRUE(value.at("Image").at("IDs").is_array());
  EXPECT_EQ(value.at("Image").at("Width").to_integer(), 800);
  EXPECT_EQ(value.at("Image").at("Height").to_integer(), 600);
  EXPECT_EQ(value.at("Image").at("Title").to_string(), "View from 15th Floor");
  EXPECT_FALSE(value.at("Image").at("Animated").to_boolean());

  // Image.Thumbnail object
  EXPECT_EQ(value.at("Image").at("Thumbnail").size(), 3);
  EXPECT_TRUE(value.at("Image").at("Thumbnail").defines("Url"));
  EXPECT_TRUE(value.at("Image").at("Thumbnail").defines("Height"));
  EXPECT_TRUE(value.at("Image").at("Thumbnail").defines("Width"));
  EXPECT_TRUE(value.at("Image").at("Thumbnail").at("Url").is_string());
  EXPECT_TRUE(value.at("Image").at("Thumbnail").at("Height").is_integer());
  EXPECT_TRUE(value.at("Image").at("Thumbnail").at("Width").is_integer());
  EXPECT_EQ(value.at("Image").at("Thumbnail").at("Url").to_string(),
            "http://www.example.com/image/481989943");
  EXPECT_EQ(value.at("Image").at("Thumbnail").at("Height").to_integer(), 125);
  EXPECT_EQ(value.at("Image").at("Thumbnail").at("Width").to_integer(), 100);

  // Image.IDs array
  EXPECT_EQ(value.at("Image").at("IDs").size(), 4);
  EXPECT_TRUE(value.at("Image").at("IDs").at(0).is_integer());
  EXPECT_TRUE(value.at("Image").at("IDs").at(1).is_integer());
  EXPECT_TRUE(value.at("Image").at("IDs").at(2).is_integer());
  EXPECT_TRUE(value.at("Image").at("IDs").at(3).is_integer());
  EXPECT_EQ(value.at("Image").at("IDs").at(0).to_integer(), 116);
  EXPECT_EQ(value.at("Image").at("IDs").at(1).to_integer(), 943);
  EXPECT_EQ(value.at("Image").at("IDs").at(2).to_integer(), 234);
  EXPECT_EQ(value.at("Image").at("IDs").at(3).to_integer(), 38793);
}

// https://datatracker.ietf.org/doc/html/rfc8259#section-13
TEST(rfc8259_example_2) {
  std::istringstream input{"[\n"
                           "{\n"
                           "\"precision\": \"zip\",\n"
                           "\"Latitude\":  37.7668,\n"
                           "\"Longitude\": -122.3959,\n"
                           "\"Address\":   \"\",\n"
                           "\"City\":      \"SAN FRANCISCO\",\n"
                           "\"State\":     \"CA\",\n"
                           "\"Zip\":       \"94107\",\n"
                           "\"Country\":   \"US\"\n"
                           "},\n"
                           "{\n"
                           "\"precision\": \"zip\",\n"
                           "\"Latitude\":  37.371991,\n"
                           "\"Longitude\": -122.026020,\n"
                           "\"Address\":   \"\",\n"
                           "\"City\":      \"SUNNYVALE\",\n"
                           "\"State\":     \"CA\",\n"
                           "\"Zip\":       \"94085\",\n"
                           "\"Country\":   \"US\"\n"
                           "}\n"
                           "]"};

  const sourcemeta::core::JSON value = sourcemeta::core::parse_json(input);

  // Type and size
  EXPECT_TRUE(value.is_array());
  EXPECT_EQ(value.size(), 2);
  EXPECT_EQ(value.size(), 2);

  // Type and size
  EXPECT_TRUE(value.at(0).is_object());
  EXPECT_EQ(value.at(0).size(), 8);
  EXPECT_EQ(value.at(0).size(), 8);

  // Member keys
  EXPECT_TRUE(value.at(0).defines("precision"));
  EXPECT_TRUE(value.at(0).defines("Latitude"));
  EXPECT_TRUE(value.at(0).defines("Longitude"));
  EXPECT_TRUE(value.at(0).defines("Address"));
  EXPECT_TRUE(value.at(0).defines("City"));
  EXPECT_TRUE(value.at(0).defines("State"));
  EXPECT_TRUE(value.at(0).defines("Zip"));
  EXPECT_TRUE(value.at(0).defines("Country"));

  // Member types
  EXPECT_TRUE(value.at(0).at("precision").is_string());
  EXPECT_TRUE(value.at(0).at("Latitude").is_decimal());
  EXPECT_TRUE(value.at(0).at("Longitude").is_decimal());
  EXPECT_TRUE(value.at(0).at("Address").is_string());
  EXPECT_TRUE(value.at(0).at("City").is_string());
  EXPECT_TRUE(value.at(0).at("State").is_string());
  EXPECT_TRUE(value.at(0).at("Zip").is_string());
  EXPECT_TRUE(value.at(0).at("Country").is_string());

  // Member values
  EXPECT_EQ(value.at(0).at("precision").to_string(), "zip");
  EXPECT_EQ(value.at(0).at("Latitude").to_decimal(),
            sourcemeta::core::Decimal{"37.7668"});
  EXPECT_EQ(value.at(0).at("Longitude").to_decimal(),
            sourcemeta::core::Decimal{"-122.3959"});
  EXPECT_EQ(value.at(0).at("Address").to_string(), "");
  EXPECT_EQ(value.at(0).at("City").to_string(), "SAN FRANCISCO");
  EXPECT_EQ(value.at(0).at("State").to_string(), "CA");
  EXPECT_EQ(value.at(0).at("Zip").to_string(), "94107");
  EXPECT_EQ(value.at(0).at("Country").to_string(), "US");

  // Type and size
  EXPECT_TRUE(value.at(1).is_object());
  EXPECT_EQ(value.at(1).size(), 8);

  // Member keys
  EXPECT_TRUE(value.at(1).defines("precision"));
  EXPECT_TRUE(value.at(1).defines("Latitude"));
  EXPECT_TRUE(value.at(1).defines("Longitude"));
  EXPECT_TRUE(value.at(1).defines("Address"));
  EXPECT_TRUE(value.at(1).defines("City"));
  EXPECT_TRUE(value.at(1).defines("State"));
  EXPECT_TRUE(value.at(1).defines("Zip"));
  EXPECT_TRUE(value.at(1).defines("Country"));

  // Member types
  EXPECT_TRUE(value.at(1).at("precision").is_string());
  EXPECT_TRUE(value.at(1).at("Latitude").is_decimal());
  EXPECT_TRUE(value.at(1).at("Longitude").is_decimal());
  EXPECT_TRUE(value.at(1).at("Address").is_string());
  EXPECT_TRUE(value.at(1).at("City").is_string());
  EXPECT_TRUE(value.at(1).at("State").is_string());
  EXPECT_TRUE(value.at(1).at("Zip").is_string());
  EXPECT_TRUE(value.at(1).at("Country").is_string());

  // Member values
  EXPECT_EQ(value.at(1).at("precision").to_string(), "zip");
  EXPECT_EQ(value.at(1).at("Latitude").to_decimal(),
            sourcemeta::core::Decimal{"37.371991"});
  EXPECT_EQ(value.at(1).at("Longitude").to_decimal(),
            sourcemeta::core::Decimal{"-122.026020"});
  EXPECT_EQ(value.at(1).at("Address").to_string(), "");
  EXPECT_EQ(value.at(1).at("City").to_string(), "SUNNYVALE");
  EXPECT_EQ(value.at(1).at("State").to_string(), "CA");
  EXPECT_EQ(value.at(1).at("Zip").to_string(), "94085");
  EXPECT_EQ(value.at(1).at("Country").to_string(), "US");
}

TEST(custom_line_column_from_string_stream) {
  std::istringstream input{"[\n  false,\n  true\n]"};
  std::uint64_t line{5};
  std::uint64_t column{2};
  const sourcemeta::core::JSON document =
      sourcemeta::core::parse_json(input, line, column);

  // Line & column get mutated
  EXPECT_EQ(line, 8);
  EXPECT_EQ(column, 1);

  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 2);
  EXPECT_TRUE(document.at(0).is_boolean());
  EXPECT_FALSE(document.at(0).to_boolean());
  EXPECT_TRUE(document.at(1).is_boolean());
  EXPECT_TRUE(document.at(1).to_boolean());
}

TEST(read_json) {
  const sourcemeta::core::JSON document{sourcemeta::core::read_json(
      std::filesystem::path{TEST_DIRECTORY} / "stub_valid.json")};
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.defines("foo"));
  EXPECT_TRUE(document.at("foo").is_integer());
  EXPECT_EQ(document.at("foo").to_integer(), 1);
}

TEST(read_file) {
  auto stream{sourcemeta::core::read_file(
      std::filesystem::path{TEST_DIRECTORY} / "stub_valid.json")};
  const auto document{sourcemeta::core::parse_json(stream)};
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.defines("foo"));
  EXPECT_TRUE(document.at("foo").is_integer());
  EXPECT_EQ(document.at("foo").to_integer(), 1);
}

TEST(read_file_multi_document) {
  auto stream{sourcemeta::core::read_file(
      std::filesystem::path{TEST_DIRECTORY} / "stub_multi_document.json")};

  const auto first{sourcemeta::core::parse_json(stream)};
  EXPECT_EQ(first, sourcemeta::core::parse_json(R"JSON({ "foo": 1 })JSON"));
  EXPECT_TRUE(stream.good());

  const auto second{sourcemeta::core::parse_json(stream)};
  EXPECT_EQ(second, sourcemeta::core::parse_json(R"JSON({ "bar": 2 })JSON"));
  EXPECT_TRUE(stream.good());

  const auto third{sourcemeta::core::parse_json(stream)};
  EXPECT_EQ(third, sourcemeta::core::parse_json(R"JSON({ "baz": 3 })JSON"));
  EXPECT_TRUE(stream.good());

  EXPECT_EQ(sourcemeta::core::read_to_string(stream), "\n");
}

TEST(read_file_multi_document_windows_line_endings) {
  auto stream{sourcemeta::core::read_file(
      std::filesystem::path{TEST_DIRECTORY} / "stub_multi_document_crlf.json")};

  const auto first{sourcemeta::core::parse_json(stream)};
  EXPECT_EQ(first, sourcemeta::core::parse_json(R"JSON({ "foo": 1 })JSON"));
  EXPECT_TRUE(stream.good());

  const auto second{sourcemeta::core::parse_json(stream)};
  EXPECT_EQ(second, sourcemeta::core::parse_json(R"JSON({ "bar": 2 })JSON"));
  EXPECT_TRUE(stream.good());

  const auto third{sourcemeta::core::parse_json(stream)};
  EXPECT_EQ(third, sourcemeta::core::parse_json(R"JSON({ "baz": 3 })JSON"));
  EXPECT_TRUE(stream.good());
}

TEST(big_integer_beyond_64_bit) {
  std::istringstream input{"9223372036854776000"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal().to_string(), "9223372036854776000");
}

TEST(big_negative_integer_beyond_64_bit) {
  std::istringstream input{"-9223372036854776000"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal().to_string(), "-9223372036854776000");
}

TEST(very_large_integer) {
  std::istringstream input{"123456789012345678901234567890"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal().to_string(),
            "123456789012345678901234567890");
}

TEST(big_integer_in_array) {
  std::istringstream input{"[1, 9223372036854776000, 3]"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 3);
  EXPECT_TRUE(document.at(0).is_integer());
  EXPECT_EQ(document.at(0).to_integer(), 1);
  EXPECT_TRUE(document.at(1).is_decimal());
  EXPECT_EQ(document.at(1).to_decimal().to_string(), "9223372036854776000");
  EXPECT_TRUE(document.at(2).is_integer());
  EXPECT_EQ(document.at(2).to_integer(), 3);
}

TEST(big_integer_in_object) {
  std::istringstream input{R"({"big":9223372036854776000,"small":42})"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.size(), 2);
  EXPECT_TRUE(document.at("big").is_decimal());
  EXPECT_EQ(document.at("big").to_decimal().to_string(), "9223372036854776000");
  EXPECT_TRUE(document.at("small").is_integer());
  EXPECT_EQ(document.at("small").to_integer(), 42);
}

TEST(big_real_number) {
  std::istringstream input{"1.234567890123456789012345678901234567890"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
}

TEST(very_small_real_number) {
  std::istringstream input{"0.000000000000000000000000000001"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(),
            sourcemeta::core::Decimal{"0.000000000000000000000000000001"});
}

TEST(big_real_in_array) {
  std::istringstream input{
      "[1.5, 1.234567890123456789012345678901234567890, 2.5]"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 3);
  EXPECT_TRUE(document.at(0).is_real());
  EXPECT_EQ(document.at(0).to_real(), 1.5);
  EXPECT_TRUE(document.at(1).is_decimal());
  EXPECT_TRUE(document.at(2).is_real());
  EXPECT_EQ(document.at(2).to_real(), 2.5);
}

TEST(big_real_in_object) {
  std::istringstream input{
      "{\"pi\":3.14159265358979323846264338327950288419716939937510}"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.size(), 1);
  EXPECT_TRUE(document.at("pi").is_decimal());
}

TEST(big_number_with_exponent) {
  std::istringstream input{"1.5e10"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"1.5e10"});
}

TEST(big_number_with_negative_exponent) {
  std::istringstream input{"1.5e-10"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"1.5e-10"});
}

TEST(scientific_constant_planck) {
  std::istringstream input{"6.62607E-34"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"6.62607E-34"});
}

TEST(scientific_constant_elementary_charge) {
  std::istringstream input{"1.60218E-19"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"1.60218E-19"});
}

TEST(scientific_constant_boltzmann) {
  std::istringstream input{"1.38065E-23"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"1.38065E-23"});
}

TEST(read_json_stub_bigint) {
  const sourcemeta::core::JSON document{sourcemeta::core::read_json(
      std::filesystem::path{TEST_DIRECTORY} / "stub_bigint.json")};
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal().to_string(), "9223372036854776000");
}

TEST(nested_big_integers_and_reals) {
  std::istringstream input{
      "{\"data\":[{\"big_int\":9223372036854776000,"
      "\"big_real\":3.14159265358979323846264338327950288419716939937510}]}"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_object());
  EXPECT_TRUE(document.at("data").is_array());
  EXPECT_EQ(document.at("data").size(), 1);
  EXPECT_TRUE(document.at("data").at(0).is_object());
  EXPECT_EQ(document.at("data").at(0).size(), 2);
  EXPECT_TRUE(document.at("data").at(0).at("big_int").is_decimal());
  EXPECT_EQ(document.at("data").at(0).at("big_int").to_decimal().to_string(),
            "9223372036854776000");
  EXPECT_TRUE(document.at("data").at(0).at("big_real").is_decimal());
}

TEST(double_precision_below_2_53_with_fraction_point_1) {
  std::istringstream input{"9007199254740991.1"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_FALSE(document.is_integral());
}

TEST(double_precision_below_2_53_with_fraction_point_5) {
  std::istringstream input{"9007199254740991.5"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_FALSE(document.is_integral());
}

TEST(double_precision_below_2_53_with_fraction_point_9) {
  std::istringstream input{"9007199254740991.9"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_FALSE(document.is_integral());
}

TEST(double_precision_at_2_53_with_fraction_point_1) {
  std::istringstream input{"9007199254740992.1"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_FALSE(document.is_integral());
}

TEST(double_precision_at_2_53_with_fraction_point_5) {
  std::istringstream input{"9007199254740992.5"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_FALSE(document.is_integral());
}

TEST(double_precision_at_2_53_with_fraction_point_9) {
  std::istringstream input{"9007199254740992.9"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_FALSE(document.is_integral());
}

TEST(double_precision_above_2_53_with_fraction_point_1) {
  std::istringstream input{"9007199254740993.1"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_FALSE(document.is_integral());
}

TEST(double_precision_above_2_53_with_fraction_point_5) {
  std::istringstream input{"9007199254740993.5"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_FALSE(document.is_integral());
}

TEST(double_precision_above_2_53_with_fraction_point_9) {
  std::istringstream input{"9007199254740993.9"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_FALSE(document.is_integral());
}

TEST(double_precision_10_16_with_fraction_point_1) {
  std::istringstream input{"10000000000000000.1"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_FALSE(document.is_integral());
}

TEST(double_precision_10_16_with_fraction_point_5) {
  std::istringstream input{"10000000000000000.5"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_FALSE(document.is_integral());
}

TEST(double_precision_10_16_with_many_fractional_digits) {
  std::istringstream input{"10000000000000000.123456789"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_FALSE(document.is_integral());
}

TEST(double_precision_10_17_with_fraction) {
  std::istringstream input{"100000000000000000.1"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_FALSE(document.is_integral());
}

TEST(double_precision_10_20_with_fraction) {
  std::istringstream input{"100000000000000000000.1"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_FALSE(document.is_integral());
}

TEST(double_precision_10_35_with_fraction) {
  std::istringstream input{"99999999999999999999999999999999999.1"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_FALSE(document.is_integral());
}

TEST(double_precision_9e15_with_fraction) {
  std::istringstream input{"9000000000000000.1"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_FALSE(document.is_integral());
}

TEST(double_precision_5e16_with_fraction) {
  std::istringstream input{"50000000000000000.1"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_FALSE(document.is_integral());
}

TEST(double_precision_below_2_53_with_point_0) {
  std::istringstream input{"123456789012345.0"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_TRUE(document.is_integral());
}

TEST(double_precision_at_2_53_with_point_0) {
  std::istringstream input{"9007199254740992.0"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_TRUE(document.is_integral());
}

TEST(double_precision_above_2_53_with_point_0) {
  std::istringstream input{"10000000000000000.0"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_TRUE(document.is_integral());
}

TEST(double_precision_10_20_with_point_0) {
  std::istringstream input{"100000000000000000000.0"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_TRUE(document.is_integral());
}

TEST(double_precision_small_number_with_fraction) {
  std::istringstream input{"123.456"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_FALSE(document.is_integral());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"123.456"});
}

TEST(double_precision_medium_number_with_fraction) {
  std::istringstream input{"123456789.123"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_FALSE(document.is_integral());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"123456789.123"});
}

TEST(double_precision_10_14_with_fraction) {
  std::istringstream input{"100000000000000.5"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_FALSE(document.is_integral());
}

TEST(double_precision_10_15_with_fraction) {
  std::istringstream input{"1000000000000000.5"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_FALSE(document.is_integral());
}

TEST(parse_string_view) {
  const std::string_view input{"[ 1, 2, 3 ]"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 3);
  EXPECT_EQ(document.at(0).to_integer(), 1);
  EXPECT_EQ(document.at(1).to_integer(), 2);
  EXPECT_EQ(document.at(2).to_integer(), 3);
}

TEST(parse_string_view_subview) {
  const std::string buffer{"prefix[ 1, 2, 3 ]suffix"};
  const std::string_view view{buffer.data() + 6, 11};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(view);
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 3);
  EXPECT_EQ(document.at(0).to_integer(), 1);
  EXPECT_EQ(document.at(1).to_integer(), 2);
  EXPECT_EQ(document.at(2).to_integer(), 3);
}

TEST(parse_string_view_with_line_column) {
  const std::string_view input{"[ 1, 2, 3 ]"};
  std::uint64_t line{1};
  std::uint64_t column{0};
  const sourcemeta::core::JSON document =
      sourcemeta::core::parse_json(input, line, column);
  EXPECT_TRUE(document.is_array());
}

TEST(parse_default_string_view_does_not_invoke_ub) {
  const std::string_view input{};
  EXPECT_EQ(input.data(), nullptr);
  try {
    sourcemeta::core::parse_json(input);
    FAIL();
  } catch (const sourcemeta::core::JSONParseError &error) {
    EXPECT_EQ(error.line(), 1);
    EXPECT_EQ(error.column(), 1);
  }
}

TEST(parse_default_string_view_with_line_column_does_not_invoke_ub) {
  const std::string_view input{};
  std::uint64_t line{1};
  std::uint64_t column{0};
  try {
    sourcemeta::core::parse_json(input, line, column);
    FAIL();
  } catch (const sourcemeta::core::JSONParseError &error) {
    EXPECT_EQ(error.line(), 1);
    EXPECT_EQ(error.column(), 1);
  }
}

TEST(parse_in_place_stream_with_positions_and_callback) {
  std::istringstream stream{"{ \"foo\": 1 }"};
  std::uint64_t line{1};
  std::uint64_t column{0};
  sourcemeta::core::JSON output{nullptr};
  std::size_t events{0};
  sourcemeta::core::parse_json(
      stream, line, column, output,
      [&events](const sourcemeta::core::JSON::ParsePhase,
                const sourcemeta::core::JSON::Type, const std::uint64_t,
                const std::uint64_t, const sourcemeta::core::JSON::ParseContext,
                const std::size_t,
                const sourcemeta::core::JSON::String &) { events += 1; });
  EXPECT_TRUE(output.is_object());
  EXPECT_EQ(output.size(), 1);
  EXPECT_EQ(output.at("foo").to_integer(), 1);
  EXPECT_EQ(line, 1);
  EXPECT_EQ(column, 12);
  EXPECT_EQ(events, 4);
}

TEST(parse_in_place_string_with_positions_and_callback) {
  const std::string input{"[ 1, 2 ]"};
  std::uint64_t line{1};
  std::uint64_t column{0};
  sourcemeta::core::JSON output{nullptr};
  std::size_t events{0};
  sourcemeta::core::parse_json(
      input, line, column, output,
      [&events](const sourcemeta::core::JSON::ParsePhase,
                const sourcemeta::core::JSON::Type, const std::uint64_t,
                const std::uint64_t, const sourcemeta::core::JSON::ParseContext,
                const std::size_t,
                const sourcemeta::core::JSON::String &) { events += 1; });
  EXPECT_TRUE(output.is_array());
  EXPECT_EQ(output.size(), 2);
  EXPECT_EQ(output.at(0).to_integer(), 1);
  EXPECT_EQ(output.at(1).to_integer(), 2);
  EXPECT_EQ(line, 1);
  EXPECT_EQ(column, 8);
  EXPECT_EQ(events, 6);
}

TEST(parse_in_place_stream_with_callback) {
  std::istringstream stream{"\"hello\""};
  sourcemeta::core::JSON output{nullptr};
  std::size_t events{0};
  sourcemeta::core::parse_json(
      stream, output,
      [&events](const sourcemeta::core::JSON::ParsePhase,
                const sourcemeta::core::JSON::Type, const std::uint64_t,
                const std::uint64_t, const sourcemeta::core::JSON::ParseContext,
                const std::size_t,
                const sourcemeta::core::JSON::String &) { events += 1; });
  EXPECT_TRUE(output.is_string());
  EXPECT_EQ(output.to_string(), "hello");
  EXPECT_EQ(events, 2);
}

TEST(parse_root_decimal_with_callback) {
  const std::string input{"3.14159265358979323846"};
  sourcemeta::core::JSON output{nullptr};
  std::size_t events{0};
  sourcemeta::core::parse_json(
      input, output,
      [&events](const sourcemeta::core::JSON::ParsePhase,
                const sourcemeta::core::JSON::Type, const std::uint64_t,
                const std::uint64_t, const sourcemeta::core::JSON::ParseContext,
                const std::size_t,
                const sourcemeta::core::JSON::String &) { events += 1; });
  EXPECT_TRUE(output.is_decimal());
  EXPECT_EQ(output.to_decimal(),
            sourcemeta::core::Decimal{"3.14159265358979323846"});
  EXPECT_EQ(events, 2);
}

TEST(parse_root_real_with_callback) {
  const std::string input{"1.5"};
  sourcemeta::core::JSON output{nullptr};
  std::size_t events{0};
  sourcemeta::core::parse_json(
      input, output,
      [&events](const sourcemeta::core::JSON::ParsePhase,
                const sourcemeta::core::JSON::Type, const std::uint64_t,
                const std::uint64_t, const sourcemeta::core::JSON::ParseContext,
                const std::size_t,
                const sourcemeta::core::JSON::String &) { events += 1; });
  EXPECT_TRUE(output.is_real());
  EXPECT_EQ(output.to_real(), 1.5);
  EXPECT_EQ(events, 2);
}

TEST(parse_high_precision_decimal_root) {
  const auto result{sourcemeta::core::parse_json("3.14159265358979323846")};
  EXPECT_TRUE(result.is_decimal());
  EXPECT_EQ(result.to_decimal(),
            sourcemeta::core::Decimal{"3.14159265358979323846"});
}

TEST(parse_exponent_number_root) {
  const auto result{sourcemeta::core::parse_json("1e309")};
  EXPECT_TRUE(result.is_decimal());
  EXPECT_EQ(result.to_decimal(), sourcemeta::core::Decimal{"1e309"});
}

TEST(real_binary_fraction_is_stored_as_a_real) {
  std::istringstream input{"0.5"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_real());
  EXPECT_EQ(document.to_real(), 0.5);
}

TEST(real_integral_valued_fraction_is_stored_as_a_real) {
  std::istringstream input{"2.0"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_real());
  EXPECT_EQ(document.to_real(), 2.0);
}

TEST(real_fraction_with_trailing_zeros_is_stored_as_a_real) {
  std::istringstream input{"1.500"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_real());
  EXPECT_EQ(document.to_real(), 1.5);
}

TEST(decimal_inexact_fraction_is_stored_as_a_decimal) {
  std::istringstream input{"3.14"};
  const sourcemeta::core::JSON document = sourcemeta::core::parse_json(input);
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal(), sourcemeta::core::Decimal{"3.14"});
}

TEST(decimal_inexact_fraction_equals_its_exponent_spelling) {
  const auto left{sourcemeta::core::parse_json("3.14")};
  const auto right{sourcemeta::core::parse_json("314e-2")};
  EXPECT_EQ(left, right);
}

TEST(real_binary_fraction_equals_its_exponent_spelling) {
  const auto left{sourcemeta::core::parse_json("0.5")};
  const auto right{sourcemeta::core::parse_json("5e-1")};
  EXPECT_EQ(left, right);
}

TEST(top_level_number_starting_with_eight) {
  std::istringstream input{"87"};
  const auto document{sourcemeta::core::parse_json(input)};
  EXPECT_TRUE(document.is_integer());
  EXPECT_EQ(document.to_integer(), 87);
}

TEST(object_value_number_starting_with_seven) {
  std::istringstream input{R"({ "a": 76 })"};
  const auto document{sourcemeta::core::parse_json(input)};
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.at("a").to_integer(), 76);
}

TEST(object_value_number_starting_with_eight) {
  std::istringstream input{R"({ "a": 85 })"};
  const auto document{sourcemeta::core::parse_json(input)};
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.at("a").to_integer(), 85);
}

TEST(array_element_number_starting_with_seven) {
  std::istringstream input{"[ 74 ]"};
  const auto document{sourcemeta::core::parse_json(input)};
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.at(0).to_integer(), 74);
}

TEST(array_element_number_starting_with_eight) {
  std::istringstream input{"[ 83 ]"};
  const auto document{sourcemeta::core::parse_json(input)};
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.at(0).to_integer(), 83);
}

TEST(top_level_number_starting_with_seven) {
  std::istringstream input{"78"};
  const auto document{sourcemeta::core::parse_json(input)};
  EXPECT_TRUE(document.is_integer());
  EXPECT_EQ(document.to_integer(), 78);
}

// The whitespace after a document is skipped before the input is held to
// having nothing else in it, and RFC 8259 Section 2 counts the tabulation and
// the carriage return among it
TEST(trailing_tabulation_after_a_document) {
  const auto document{sourcemeta::core::parse_json("1\t")};
  EXPECT_TRUE(document.is_integer());
  EXPECT_EQ(document.to_integer(), 1);
}

TEST(trailing_carriage_return_after_a_document) {
  const auto document{sourcemeta::core::parse_json("1\r")};
  EXPECT_TRUE(document.is_integer());
  EXPECT_EQ(document.to_integer(), 1);
}

TEST(integer_five_at_the_top_level) {
  std::uint64_t line{1};
  std::uint64_t column{0};
  EXPECT_EQ(sourcemeta::core::parse_json("5").to_integer(), 5);
  EXPECT_EQ(sourcemeta::core::parse_json("5", line, column).to_integer(), 5);
}

TEST(integer_six_at_the_top_level) {
  std::uint64_t line{1};
  std::uint64_t column{0};
  EXPECT_EQ(sourcemeta::core::parse_json("6").to_integer(), 6);
  EXPECT_EQ(sourcemeta::core::parse_json("6", line, column).to_integer(), 6);
}

TEST(integer_seven_at_the_top_level) {
  std::uint64_t line{1};
  std::uint64_t column{0};
  EXPECT_EQ(sourcemeta::core::parse_json("7").to_integer(), 7);
  EXPECT_EQ(sourcemeta::core::parse_json("7", line, column).to_integer(), 7);
}

TEST(integer_eight_at_the_top_level) {
  std::uint64_t line{1};
  std::uint64_t column{0};
  EXPECT_EQ(sourcemeta::core::parse_json("8").to_integer(), 8);
  EXPECT_EQ(sourcemeta::core::parse_json("8", line, column).to_integer(), 8);
}

TEST(integers_five_to_eight_within_an_array) {
  std::uint64_t line{1};
  std::uint64_t column{0};
  const auto document{sourcemeta::core::parse_json("[ 5, 6, 7, 8 ]")};
  EXPECT_TRUE(document.is_array());
  EXPECT_EQ(document.size(), 4);
  EXPECT_EQ(document.at(0).to_integer(), 5);
  EXPECT_EQ(document.at(1).to_integer(), 6);
  EXPECT_EQ(document.at(2).to_integer(), 7);
  EXPECT_EQ(document.at(3).to_integer(), 8);
  const auto counted{
      sourcemeta::core::parse_json("[ 5, 6, 7, 8 ]", line, column)};
  EXPECT_EQ(counted.size(), 4);
}

TEST(integers_five_to_eight_within_an_object) {
  std::uint64_t line{1};
  std::uint64_t column{0};
  const auto *const input{R"JSON({ "a": 5, "b": 6, "c": 7, "d": 8 })JSON"};
  const auto document{sourcemeta::core::parse_json(input)};
  EXPECT_TRUE(document.is_object());
  EXPECT_EQ(document.at("a").to_integer(), 5);
  EXPECT_EQ(document.at("b").to_integer(), 6);
  EXPECT_EQ(document.at("c").to_integer(), 7);
  EXPECT_EQ(document.at("d").to_integer(), 8);
  const auto counted{sourcemeta::core::parse_json(input, line, column)};
  EXPECT_EQ(counted.size(), 4);
}

TEST(real_with_a_fraction_of_only_zeros) {
  std::uint64_t line{1};
  std::uint64_t column{0};
  const auto document{sourcemeta::core::parse_json("0.000")};
  EXPECT_TRUE(document.is_real());
  EXPECT_EQ(document.to_real(), 0.0);
  const auto counted{sourcemeta::core::parse_json("0.000", line, column)};
  EXPECT_TRUE(counted.is_real());
}

TEST(number_with_a_leading_zero_and_a_significant_fraction) {
  std::uint64_t line{1};
  std::uint64_t column{0};
  // A fraction no double holds exactly is kept as it was written rather than
  // rounded into one
  const auto document{sourcemeta::core::parse_json("0.0025")};
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document.to_decimal().to_string(), "0.0025");
  const auto counted{sourcemeta::core::parse_json("0.0025", line, column)};
  EXPECT_TRUE(counted.is_decimal());
}

TEST(integer_zero_at_the_end_of_the_input) {
  std::uint64_t line{1};
  std::uint64_t column{0};
  EXPECT_EQ(sourcemeta::core::parse_json("0").to_integer(), 0);
  EXPECT_EQ(sourcemeta::core::parse_json("0", line, column).to_integer(), 0);
}
