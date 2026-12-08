#include <sourcemeta/core/json.h>
#include <sourcemeta/core/test.h>

#include <bitset>     // std::bitset
#include <cstdint>    // std::uint8_t, std::uint64_t, std::int8_t, std::int64_t
#include <filesystem> // std::filesystem::path, std::filesystem::exists, std::filesystem::last_write_time, std::filesystem::file_time_type
#include <map>        // std::map
#include <optional>   // std::optional, std::nullopt
#include <set>        // std::set
#include <string>     // std::string
#include <string_view>   // std::string_view
#include <tuple>         // std::tuple
#include <unordered_set> // std::unordered_set
#include <utility>       // std::pair, std::make_pair
#include <variant>       // std::variant, std::get
#include <vector>        // std::vector

struct ClassWithCustomMethod {
  [[nodiscard]] auto to_json() const -> sourcemeta::core::JSON {
    return sourcemeta::core::JSON{42};
  }

  static auto from_json([[maybe_unused]] const sourcemeta::core::JSON &value)
      -> std::optional<ClassWithCustomMethod> {
    return ClassWithCustomMethod{};
  }

  auto operator==(const ClassWithCustomMethod &) const noexcept
      -> bool = default;
};

enum class SampleEnum : std::uint8_t { Foo = 0, Bar = 1, Baz = 2 };

TEST(class_with_custom_method) {
  const ClassWithCustomMethod value;
  const auto result{sourcemeta::core::to_json(value)};
  const sourcemeta::core::JSON expected{42};
  EXPECT_EQ(result, expected);
  const auto back{sourcemeta::core::from_json<ClassWithCustomMethod>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(object_hash) {
  const auto value{sourcemeta::core::JSON::Object::hash("foo")};
  const auto result{sourcemeta::core::to_json(value)};
  EXPECT_TRUE(result.is_array());
  EXPECT_FALSE(result.empty());
  const auto back{
      sourcemeta::core::from_json<sourcemeta::core::JSON::Object::hash_type>(
          result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(property_set) {
  sourcemeta::core::JSONPropertySet value;
  value.insert("foo");
  value.insert("bar");
  const auto result{sourcemeta::core::to_json(value)};
  const auto expected{
      sourcemeta::core::parse_json(R"JSON([ "bar", "foo" ])JSON")};
  EXPECT_EQ(result, expected);
  const auto back{
      sourcemeta::core::from_json<sourcemeta::core::JSONPropertySet>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(back.value().size(), 2);
  EXPECT_EQ(back.value().at(0).first, "bar");
  EXPECT_EQ(back.value().at(1).first, "foo");
}

TEST(property_set_empty) {
  const sourcemeta::core::JSONPropertySet value;
  const auto result{sourcemeta::core::to_json(value)};
  const auto expected{sourcemeta::core::parse_json(R"JSON([])JSON")};
  EXPECT_EQ(result, expected);
  const auto back{
      sourcemeta::core::from_json<sourcemeta::core::JSONPropertySet>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_TRUE(back.value().empty());
}

TEST(property_set_long_property_name) {
  sourcemeta::core::JSONPropertySet value;
  value.insert("foo");
  // This name is too long for its hash to be perfect, so the round trip has to
  // reproduce a hash that lookups are not allowed to take shortcuts on
  value.insert("x-amazon-apigateway-integration-passthrough-behavior");
  const auto result{sourcemeta::core::to_json(value)};
  const auto expected{sourcemeta::core::parse_json(
      R"JSON([ "foo", "x-amazon-apigateway-integration-passthrough-behavior" ])JSON")};
  EXPECT_EQ(result, expected);
  const auto back{
      sourcemeta::core::from_json<sourcemeta::core::JSONPropertySet>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(back.value().size(), 2);
  EXPECT_EQ(back.value().at(1).first,
            "x-amazon-apigateway-integration-passthrough-behavior");
  EXPECT_EQ(back.value().at(1).second,
            sourcemeta::core::JSON::Object::hash(
                "x-amazon-apigateway-integration-passthrough-behavior"));
}

TEST(property_set_not_an_array) {
  const auto document{sourcemeta::core::parse_json(R"JSON({ "foo": 1 })JSON")};
  const auto result{
      sourcemeta::core::from_json<sourcemeta::core::JSONPropertySet>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(json) {
  const sourcemeta::core::JSON value{true};
  const auto result{sourcemeta::core::to_json(value)};
  const sourcemeta::core::JSON expected{true};
  EXPECT_EQ(result, expected);
  const auto back{sourcemeta::core::from_json<sourcemeta::core::JSON>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(from_constructor) {
  const auto *const value{"foo bar"};
  const auto result{sourcemeta::core::to_json(value)};
  const sourcemeta::core::JSON expected{"foo bar"};
  EXPECT_EQ(result, expected);
  const auto back{sourcemeta::core::from_json<std::string>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(enum_class) {
  const SampleEnum value{SampleEnum::Bar};
  const auto result{sourcemeta::core::to_json(value)};
  const sourcemeta::core::JSON expected{1};
  EXPECT_EQ(result, expected);
  const auto back{sourcemeta::core::from_json<SampleEnum>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(optional_with_value) {
  const std::optional<std::string> value{"foo bar"};
  const auto result{sourcemeta::core::to_json(value)};
  const sourcemeta::core::JSON expected{"foo bar"};
  EXPECT_EQ(result, expected);
  const auto back{
      sourcemeta::core::from_json<std::optional<std::string>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(optional_without_value_1) {
  const std::optional<std::string> value;
  const auto result{sourcemeta::core::to_json(value)};
  const auto expected{sourcemeta::core::parse_json(R"JSON(null)JSON")};
  EXPECT_EQ(result, expected);
  const auto back{
      sourcemeta::core::from_json<std::optional<std::string>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(optional_without_value_2) {
  const std::optional<std::size_t> value;
  const auto result{sourcemeta::core::to_json(value)};
  const auto expected{sourcemeta::core::parse_json(R"JSON(null)JSON")};
  EXPECT_EQ(result, expected);
  const auto back{
      sourcemeta::core::from_json<std::optional<std::size_t>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(optional_tuple_1) {
  using Type =
      std::optional<std::tuple<std::uint64_t, std::uint64_t, std::uint64_t>>;
  const Type value{
      std::tuple<std::uint64_t, std::uint64_t, std::uint64_t>{1, 2, 3}};
  const auto result{sourcemeta::core::to_json(value)};
  const auto expected{sourcemeta::core::parse_json(R"JSON([ 1, 2, 3 ])JSON")};
  EXPECT_EQ(result, expected);
  const auto back{sourcemeta::core::from_json<Type>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(optional_tuple_2) {
  using Type =
      std::optional<std::tuple<std::uint64_t, std::uint64_t, std::uint64_t>>;
  const Type value;
  const auto result{sourcemeta::core::to_json(value)};
  const auto expected{sourcemeta::core::parse_json(R"JSON(null)JSON")};
  EXPECT_EQ(result, expected);
  const auto back{sourcemeta::core::from_json<Type>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(vector_strings_without_iterators) {
  const std::vector<std::string> value{"foo", "bar", "baz"};
  const auto result{sourcemeta::core::to_json(value)};

  const auto expected{sourcemeta::core::parse_json(R"JSON([
    "foo", "bar", "baz"
  ])JSON")};

  EXPECT_EQ(result, expected);
  const auto back{
      sourcemeta::core::from_json<std::vector<std::string>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(vector_paths_without_iterators) {
  const std::vector<std::filesystem::path> value{TEST_DIRECTORY};
  const auto result{sourcemeta::core::to_json(value)};
  EXPECT_EQ(result.size(), 1);
  const auto back{
      sourcemeta::core::from_json<std::vector<std::filesystem::path>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(vector_with_iterators) {
  const std::vector<std::string> value{"foo", "bar", "baz"};
  const auto result{
      sourcemeta::core::to_json<decltype(value)>(value.cbegin(), value.cend())};

  const auto expected{sourcemeta::core::parse_json(R"JSON([
    "foo", "bar", "baz"
  ])JSON")};

  EXPECT_EQ(result, expected);
  const auto back{
      sourcemeta::core::from_json<std::vector<std::string>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(vector_with_iterators_and_transform) {
  const std::vector<std::string> value{"foo", "bar", "baz"};
  const auto result{sourcemeta::core::to_json<decltype(value)>(
      value.cbegin(), value.cend(), [](const auto &subvalue) {
        return sourcemeta::core::JSON{std::string{"$"} + subvalue};
      })};

  const auto expected{sourcemeta::core::parse_json(R"JSON([
    "$foo", "$bar", "$baz"
  ])JSON")};

  EXPECT_EQ(result, expected);
  const auto back{sourcemeta::core::from_json<std::vector<std::string>>(
      result,
      [](const auto &subvalue) { return subvalue.to_string().substr(1); })};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(vector_without_iterators) {
  const std::vector<std::string> value{"foo", "bar", "baz"};
  const auto result{sourcemeta::core::to_json(value)};

  const auto expected{sourcemeta::core::parse_json(R"JSON([
    "foo", "bar", "baz"
  ])JSON")};

  EXPECT_EQ(result, expected);
  const auto back{
      sourcemeta::core::from_json<std::vector<std::string>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(vector_without_iterators_and_transform) {
  const std::vector<std::string> value{"foo", "bar", "baz"};
  const auto result{sourcemeta::core::to_json(value, [](const auto &subvalue) {
    return sourcemeta::core::JSON{std::string{"$"} + subvalue};
  })};

  const auto expected{sourcemeta::core::parse_json(R"JSON([
    "$foo", "$bar", "$baz"
  ])JSON")};

  EXPECT_EQ(result, expected);
  const auto back{sourcemeta::core::from_json<std::vector<std::string>>(
      result,
      [](const auto &subvalue) { return subvalue.to_string().substr(1); })};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(vector_of_pairs) {
  const std::vector<std::pair<std::string, std::size_t>> value{
      {"foo", 1}, {"bar", 2}, {"baz", 3}};
  const auto result{sourcemeta::core::to_json(value)};

  const auto expected{sourcemeta::core::parse_json(R"JSON([
    [ "foo", 1 ],
    [ "bar", 2 ],
    [ "baz", 3 ]
  ])JSON")};

  EXPECT_EQ(result, expected);
  const auto back{sourcemeta::core::from_json<
      std::vector<std::pair<std::string, std::size_t>>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(map_with_iterators) {
  const std::map<std::string, std::size_t> value{
      {"foo", 1}, {"bar", 2}, {"baz", 3}};
  const auto result{
      sourcemeta::core::to_json<decltype(value)>(value.cbegin(), value.cend())};

  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "foo": 1,
    "bar": 2,
    "baz": 3
  })JSON")};

  EXPECT_EQ(result, expected);
  const auto back{
      sourcemeta::core::from_json<std::map<std::string, std::size_t>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(map_without_iterators) {
  const std::map<std::string, std::size_t> value{
      {"foo", 1}, {"bar", 2}, {"baz", 3}};
  const auto result{sourcemeta::core::to_json(value)};

  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "foo": 1,
    "bar": 2,
    "baz": 3
  })JSON")};

  EXPECT_EQ(result, expected);
  const auto back{
      sourcemeta::core::from_json<std::map<std::string, std::size_t>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(map_of_map) {
  const std::map<std::string, std::map<std::string, std::size_t>> value{
      {"foo", {{"bar", 1}, {"baz", 2}}}};
  const auto result{sourcemeta::core::to_json(value)};

  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "foo": {
      "bar": 1,
      "baz": 2
    }
  })JSON")};

  EXPECT_EQ(result, expected);
  const auto back{sourcemeta::core::from_json<
      std::map<std::string, std::map<std::string, std::size_t>>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(map_without_iterators_and_transform) {
  const std::map<std::string, std::size_t> value{
      {"foo", 1}, {"bar", 2}, {"baz", 3}};
  const auto result{sourcemeta::core::to_json(value, [](const auto subvalue) {
    return sourcemeta::core::JSON{subvalue * 2};
  })};

  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "foo": 2,
    "bar": 4,
    "baz": 6
  })JSON")};

  EXPECT_EQ(result, expected);
  const auto back{
      sourcemeta::core::from_json<std::map<std::string, std::size_t>>(
          result,
          [](const auto &subvalue) { return subvalue.to_integer() / 2; })};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(set_without_iterators) {
  const std::set<std::string> value{"foo", "bar", "baz"};
  const auto result{sourcemeta::core::to_json(value)};

  const auto expected{sourcemeta::core::parse_json(R"JSON([
    "bar", "baz", "foo"
  ])JSON")};

  EXPECT_EQ(result, expected);
  const auto back{sourcemeta::core::from_json<std::set<std::string>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(unordered_set_without_iterators) {
  const std::unordered_set<std::string> value{"foo", "bar", "baz"};
  const auto result{sourcemeta::core::to_json(value)};

  const auto expected{sourcemeta::core::parse_json(R"JSON([
    "bar", "baz", "foo"
  ])JSON")};

  EXPECT_EQ(result, expected);
  const auto back{
      sourcemeta::core::from_json<std::unordered_set<std::string>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(unsigned_long_long) {
  const unsigned long long value{15};
  const auto result{sourcemeta::core::to_json(value)};
  const auto expected{sourcemeta::core::JSON{15}};
  EXPECT_EQ(result, expected);
  const auto back{sourcemeta::core::from_json<unsigned long long>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(pair) {
  const std::pair<std::string, std::size_t> value{"foo", 1};
  const auto result{sourcemeta::core::to_json(value)};

  const auto expected{sourcemeta::core::parse_json(R"JSON([
    "foo", 1
  ])JSON")};

  EXPECT_EQ(result, expected);
  const auto back{
      sourcemeta::core::from_json<std::pair<std::string, std::size_t>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(pair_with_pair) {
  const std::pair<sourcemeta::core::JSON::Type,
                  std::pair<sourcemeta::core::JSON::Type, std::size_t>>
      value{sourcemeta::core::JSON::Type::String,
            {sourcemeta::core::JSON::Type::String, 5}};

  const auto result{sourcemeta::core::to_json(value)};
  const auto expected{
      sourcemeta::core::parse_json(R"JSON([ 4, [ 4, 5 ] ])JSON")};
  EXPECT_EQ(result, expected);

  const auto back{sourcemeta::core::from_json<
      std::pair<sourcemeta::core::JSON::Type,
                std::pair<sourcemeta::core::JSON::Type, std::size_t>>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(tuple_1) {
  const std::tuple<std::string> value{"foo"};
  const auto result{sourcemeta::core::to_json(value)};

  const auto expected{sourcemeta::core::parse_json(R"JSON([
    "foo"
  ])JSON")};

  EXPECT_EQ(result, expected);
  const auto back{sourcemeta::core::from_json<std::tuple<std::string>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(tuple_2) {
  const std::tuple<std::string, std::size_t> value{"foo", 1};
  const auto result{sourcemeta::core::to_json(value)};

  const auto expected{sourcemeta::core::parse_json(R"JSON([
    "foo", 1
  ])JSON")};

  EXPECT_EQ(result, expected);
  const auto back{
      sourcemeta::core::from_json<std::tuple<std::string, std::size_t>>(
          result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(tuple_3) {
  const std::tuple<std::string, std::size_t, bool> value{"foo", 1, true};
  const auto result{sourcemeta::core::to_json(value)};

  const auto expected{sourcemeta::core::parse_json(R"JSON([
    "foo", 1, true
  ])JSON")};

  EXPECT_EQ(result, expected);
  const auto back{
      sourcemeta::core::from_json<std::tuple<std::string, std::size_t, bool>>(
          result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(tuple_4) {
  const std::tuple<std::size_t, std::optional<std::size_t>, bool> value{
      1, {}, false};
  const auto result{sourcemeta::core::to_json(value)};

  const auto expected{sourcemeta::core::parse_json(R"JSON([
    1, null, false
  ])JSON")};

  EXPECT_EQ(result, expected);
  const auto back{sourcemeta::core::from_json<
      std::tuple<std::size_t, std::optional<std::size_t>, bool>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(file_time_1) {
  const std::filesystem::path file{std::filesystem::path{TEST_DIRECTORY} /
                                   "stub_valid.json"};
  EXPECT_TRUE(std::filesystem::exists(file));
  const auto value{std::filesystem::last_write_time(file)};
  const auto result{sourcemeta::core::to_json(value)};
  EXPECT_TRUE(result.is_integer());
  const auto back{
      sourcemeta::core::from_json<std::filesystem::file_time_type>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(file_time_2) {
  const std::filesystem::path file{std::filesystem::path{TEST_DIRECTORY} /
                                   "stub_invalid_1.json"};
  EXPECT_TRUE(std::filesystem::exists(file));
  const auto value{std::filesystem::last_write_time(file)};
  const auto result{sourcemeta::core::to_json(value)};
  EXPECT_TRUE(result.is_integer());
  const auto back{
      sourcemeta::core::from_json<std::filesystem::file_time_type>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(file_time_3) {
  const std::filesystem::path file{std::filesystem::path{TEST_DIRECTORY} /
                                   "stub_invalid_2.json"};
  EXPECT_TRUE(std::filesystem::exists(file));
  const auto value{std::filesystem::last_write_time(file)};
  const auto result{sourcemeta::core::to_json(value)};
  EXPECT_TRUE(result.is_integer());
  const auto back{
      sourcemeta::core::from_json<std::filesystem::file_time_type>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(file_time_4) {
  const std::filesystem::path file{std::filesystem::path{TEST_DIRECTORY} /
                                   "stub_bigint.json"};
  EXPECT_TRUE(std::filesystem::exists(file));
  const auto value{std::filesystem::last_write_time(file)};
  const auto result{sourcemeta::core::to_json(value)};
  EXPECT_TRUE(result.is_integer());
  const auto back{
      sourcemeta::core::from_json<std::filesystem::file_time_type>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(file_time_idempotency) {
  const std::filesystem::path file{std::filesystem::path{TEST_DIRECTORY} /
                                   "stub_valid.json"};
  EXPECT_TRUE(std::filesystem::exists(file));

  const auto value_1{std::filesystem::last_write_time(file)};
  const auto result_1{sourcemeta::core::to_json(value_1)};

  const auto value_2{std::filesystem::last_write_time(file)};
  const auto result_2{sourcemeta::core::to_json(value_2)};

  const auto value_3{std::filesystem::last_write_time(file)};
  const auto result_3{sourcemeta::core::to_json(value_3)};

  EXPECT_EQ(result_1, result_2);
  EXPECT_EQ(result_2, result_3);
  EXPECT_EQ(result_3, result_1);
}

TEST(filesystem_path) {
  const std::filesystem::path value{TEST_DIRECTORY};
  const auto result{sourcemeta::core::to_json(value)};
  EXPECT_TRUE(result.is_string());
  const auto back{sourcemeta::core::from_json<std::filesystem::path>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(from_json_invalid_bool) {
  const sourcemeta::core::JSON document{42};
  const auto result{sourcemeta::core::from_json<bool>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_invalid_integer) {
  const sourcemeta::core::JSON document{true};
  const auto result{sourcemeta::core::from_json<int>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_integer_out_of_range_is_rejected) {
  const sourcemeta::core::JSON document{300};
  const auto result{sourcemeta::core::from_json<std::uint8_t>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_integer_negative_into_unsigned_is_rejected) {
  const sourcemeta::core::JSON document{-1};
  const auto result{sourcemeta::core::from_json<std::uint8_t>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_integer_within_range) {
  const sourcemeta::core::JSON document{200};
  const auto result{sourcemeta::core::from_json<std::uint8_t>(document)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 200);
}

TEST(from_json_integer_at_upper_boundary) {
  const sourcemeta::core::JSON document{255};
  const auto result{sourcemeta::core::from_json<std::uint8_t>(document)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), 255);
}

TEST(from_json_integer_just_above_upper_boundary_is_rejected) {
  const sourcemeta::core::JSON document{256};
  const auto result{sourcemeta::core::from_json<std::uint8_t>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_signed_at_lower_boundary) {
  const sourcemeta::core::JSON document{-128};
  const auto result{sourcemeta::core::from_json<std::int8_t>(document)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value(), -128);
}

TEST(from_json_signed_below_lower_boundary_is_rejected) {
  const sourcemeta::core::JSON document{-129};
  const auto result{sourcemeta::core::from_json<std::int8_t>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_invalid_hash_1) {
  const sourcemeta::core::JSON document{true};
  const auto result{
      sourcemeta::core::from_json<sourcemeta::core::JSON::Object::hash_type>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_invalid_hash_2) {
  const auto document{sourcemeta::core::parse_json(R"JSON([
    "foo", "bar", "baz"
  ])JSON")};

  const auto result{
      sourcemeta::core::from_json<sourcemeta::core::JSON::Object::hash_type>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_invalid_hash_3) {
  const auto document{sourcemeta::core::parse_json(R"JSON([
    "foo", "bar", "baz", "qux"
  ])JSON")};

  const auto result{
      sourcemeta::core::from_json<sourcemeta::core::JSON::Object::hash_type>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_invalid_string) {
  const sourcemeta::core::JSON document{true};
  const auto result{sourcemeta::core::from_json<std::string>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_invalid_enum) {
  const sourcemeta::core::JSON document{true};
  const auto result{sourcemeta::core::from_json<SampleEnum>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_invalid_optional) {
  const sourcemeta::core::JSON document{true};
  const auto result{sourcemeta::core::from_json<std::optional<int>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_invalid_vector) {
  const sourcemeta::core::JSON document{true};
  const auto result{sourcemeta::core::from_json<std::vector<bool>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_invalid_vector_transform) {
  const auto document{sourcemeta::core::parse_json(R"JSON([
    "foo", "bar", "baz", true
  ])JSON")};

  const auto result{sourcemeta::core::from_json<std::vector<std::string>>(
      document, [](const auto &entry) {
        return sourcemeta::core::from_json<std::string>(entry);
      })};

  EXPECT_FALSE(result.has_value());
}

TEST(from_json_invalid_map) {
  const sourcemeta::core::JSON document{true};
  const auto result{
      sourcemeta::core::from_json<std::map<std::string, bool>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_invalid_map_transform) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "foo": 1,
    "bar": true
  })JSON")};

  const auto result{sourcemeta::core::from_json<std::map<std::string, int>>(
      document, [](const auto &entry) {
        return sourcemeta::core::from_json<int>(entry);
      })};

  EXPECT_FALSE(result.has_value());
}

TEST(from_json_invalid_pair_type) {
  const auto document{
      sourcemeta::core::parse_json(R"JSON({ "foo": "bar", "baz": 2 })JSON")};
  const auto result{
      sourcemeta::core::from_json<std::pair<std::string, int>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_invalid_pair_size) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ 1 ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::pair<std::string, int>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_invalid_pair_first) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ 1, 2 ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::pair<std::string, int>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_invalid_pair_second) {
  const auto document{
      sourcemeta::core::parse_json(R"JSON([ "foo", "bar" ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::pair<std::string, int>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_invalid_tuple_mono_type) {
  const auto document{
      sourcemeta::core::parse_json(R"JSON({ "foo": "bar" })JSON")};
  const auto result{
      sourcemeta::core::from_json<std::tuple<std::string>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_invalid_tuple_mono_size) {
  const auto document{
      sourcemeta::core::parse_json(R"JSON([ "foo", "bar" ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::tuple<std::string>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_invalid_tuple_mono_element) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ "foo" ])JSON")};
  const auto result{sourcemeta::core::from_json<std::tuple<int>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_invalid_tuple_poly_type) {
  const auto document{sourcemeta::core::parse_json(
      R"JSON({ "foo": "bar", "baz": "qux" })JSON")};
  const auto result{
      sourcemeta::core::from_json<std::tuple<std::string, std::string>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_invalid_tuple_poly_size) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ "foo" ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::tuple<std::string, std::string>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_invalid_tuple_poly_element) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ "foo", 1 ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::tuple<std::string, std::string>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(optional_pair) {
  using Type = std::optional<std::pair<std::string, std::size_t>>;
  const Type value{std::make_pair("foo", 42)};
  const auto result{sourcemeta::core::to_json(value)};
  const auto expected{sourcemeta::core::parse_json(R"JSON([ "foo", 42 ])JSON")};
  EXPECT_EQ(result, expected);
  const auto back{sourcemeta::core::from_json<Type>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(optional_map) {
  using Type = std::optional<std::map<std::string, std::size_t>>;
  const Type value{std::map<std::string, std::size_t>{{"foo", 1}, {"bar", 2}}};
  const auto result{sourcemeta::core::to_json(value)};
  const auto expected{
      sourcemeta::core::parse_json(R"JSON({ "foo": 1, "bar": 2 })JSON")};
  EXPECT_EQ(result, expected);
  const auto back{sourcemeta::core::from_json<Type>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(vector_of_tuples) {
  const std::vector<std::tuple<std::string, std::size_t, bool>> value{
      {"foo", 1, true}, {"bar", 2, false}};
  const auto result{sourcemeta::core::to_json(value)};
  const auto expected{sourcemeta::core::parse_json(R"JSON([
    [ "foo", 1, true ],
    [ "bar", 2, false ]
  ])JSON")};
  EXPECT_EQ(result, expected);
  const auto back{sourcemeta::core::from_json<
      std::vector<std::tuple<std::string, std::size_t, bool>>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(map_of_tuples) {
  const std::map<std::string, std::tuple<std::size_t, bool>> value{
      {"foo", {1, true}}, {"bar", {2, false}}};
  const auto result{sourcemeta::core::to_json(value)};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "foo": [ 1, true ],
    "bar": [ 2, false ]
  })JSON")};
  EXPECT_EQ(result, expected);
  const auto back{sourcemeta::core::from_json<
      std::map<std::string, std::tuple<std::size_t, bool>>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(map_of_pairs) {
  const std::map<std::string, std::pair<std::size_t, bool>> value{
      {"foo", {1, true}}, {"bar", {2, false}}};
  const auto result{sourcemeta::core::to_json(value)};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "foo": [ 1, true ],
    "bar": [ 2, false ]
  })JSON")};
  EXPECT_EQ(result, expected);
  const auto back{sourcemeta::core::from_json<
      std::map<std::string, std::pair<std::size_t, bool>>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(optional_vector_of_tuples) {
  using Type = std::optional<std::vector<std::tuple<std::string, std::size_t>>>;
  const Type value{std::vector<std::tuple<std::string, std::size_t>>{
      {"foo", 1}, {"bar", 2}}};
  const auto result{sourcemeta::core::to_json(value)};
  const auto expected{sourcemeta::core::parse_json(R"JSON([
    [ "foo", 1 ],
    [ "bar", 2 ]
  ])JSON")};
  EXPECT_EQ(result, expected);
  const auto back{sourcemeta::core::from_json<Type>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(pair_with_optional) {
  using Type = std::pair<std::string, std::optional<std::size_t>>;
  const Type value{"foo", 42};
  const auto result{sourcemeta::core::to_json(value)};
  const auto expected{sourcemeta::core::parse_json(R"JSON([ "foo", 42 ])JSON")};
  EXPECT_EQ(result, expected);
  const auto back{sourcemeta::core::from_json<Type>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(tuple_with_pair) {
  using Type = std::tuple<std::string, std::pair<std::size_t, bool>>;
  const Type value{"foo", {42, true}};
  const auto result{sourcemeta::core::to_json(value)};
  const auto expected{
      sourcemeta::core::parse_json(R"JSON([ "foo", [ 42, true ] ])JSON")};
  EXPECT_EQ(result, expected);
  const auto back{sourcemeta::core::from_json<Type>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(decimal) {
  const sourcemeta::core::Decimal value{"123456789012345678901234567890"};
  const auto result{sourcemeta::core::to_json(value)};
  const sourcemeta::core::JSON expected{
      sourcemeta::core::Decimal{"123456789012345678901234567890"}};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.is_decimal());
  const auto back{
      sourcemeta::core::from_json<sourcemeta::core::Decimal>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(optional_decimal_with_value) {
  const std::optional<sourcemeta::core::Decimal> value{
      sourcemeta::core::Decimal{"987654321098765432109876543210"}};
  const auto result{sourcemeta::core::to_json(value)};
  const sourcemeta::core::JSON expected{
      sourcemeta::core::Decimal{"987654321098765432109876543210"}};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.is_decimal());
  const auto back{
      sourcemeta::core::from_json<std::optional<sourcemeta::core::Decimal>>(
          result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(optional_decimal_without_value) {
  const std::optional<sourcemeta::core::Decimal> value;
  const auto result{sourcemeta::core::to_json(value)};
  const auto expected{sourcemeta::core::parse_json(R"JSON(null)JSON")};
  EXPECT_EQ(result, expected);
  const auto back{
      sourcemeta::core::from_json<std::optional<sourcemeta::core::Decimal>>(
          result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_FALSE(back.value().has_value());
}

TEST(vector_of_decimals) {
  const std::vector<sourcemeta::core::Decimal> value{
      sourcemeta::core::Decimal{"123456789012345678901234567890"}};
  const auto result{sourcemeta::core::to_json(value)};

  const auto expected{sourcemeta::core::parse_json(R"JSON([
    123456789012345678901234567890
  ])JSON")};

  EXPECT_EQ(result, expected);
  const auto back{
      sourcemeta::core::from_json<std::vector<sourcemeta::core::Decimal>>(
          result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(map_of_decimals) {
  const std::map<std::string, sourcemeta::core::Decimal> value{
      {"large", sourcemeta::core::Decimal{"999999999999999999999999999999"}}};
  const auto result{sourcemeta::core::to_json(value)};

  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "large": 999999999999999999999999999999
  })JSON")};

  EXPECT_EQ(result, expected);
  const auto back{sourcemeta::core::from_json<
      std::map<std::string, sourcemeta::core::Decimal>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(vector_of_optional_decimals) {
  const std::vector<std::optional<sourcemeta::core::Decimal>> value{
      sourcemeta::core::Decimal{"123456789012345678901234567890"},
      std::nullopt};
  const auto result{sourcemeta::core::to_json(value)};

  const auto expected{sourcemeta::core::parse_json(R"JSON([
    123456789012345678901234567890,
    null
  ])JSON")};

  EXPECT_EQ(result, expected);
  const auto back{sourcemeta::core::from_json<
      std::vector<std::optional<sourcemeta::core::Decimal>>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(bitset_8) {
  const std::bitset<8> value{"10110101"};
  const auto result{sourcemeta::core::to_json(value)};
  const auto expected{sourcemeta::core::JSON{181}};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.is_integer());
  const auto back{sourcemeta::core::from_json<std::bitset<8>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(bitset_16) {
  const std::bitset<16> value{"1011010110110101"};
  const auto result{sourcemeta::core::to_json(value)};
  const auto expected{sourcemeta::core::JSON{46517}};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.is_integer());
  const auto back{sourcemeta::core::from_json<std::bitset<16>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(bitset_32) {
  const std::bitset<32> value{"10110101101101011011010110110101"};
  const auto result{sourcemeta::core::to_json(value)};
  const auto expected{
      sourcemeta::core::JSON{static_cast<std::int64_t>(3048584629)}};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.is_integer());
  const auto back{sourcemeta::core::from_json<std::bitset<32>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(bitset_8_all_zeros) {
  const std::bitset<8> value{"00000000"};
  const auto result{sourcemeta::core::to_json(value)};
  const auto expected{sourcemeta::core::JSON{0}};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.is_integer());
  const auto back{sourcemeta::core::from_json<std::bitset<8>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(bitset_8_all_ones) {
  const std::bitset<8> value{"11111111"};
  const auto result{sourcemeta::core::to_json(value)};
  const auto expected{sourcemeta::core::JSON{255}};
  EXPECT_EQ(result, expected);
  EXPECT_TRUE(result.is_integer());
  const auto back{sourcemeta::core::from_json<std::bitset<8>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(bitset_64) {
  const std::bitset<64> value{
      "1011010110110101101101011011010110110101101101011011010110110101"};
  const auto result{sourcemeta::core::to_json(value)};
  EXPECT_TRUE(result.is_integer());
  const auto back{sourcemeta::core::from_json<std::bitset<64>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(bitset_128) {
  const std::bitset<128> value{
      "1011010110110101101101011011010110110101101101011011010110110101101101"
      "0110110101101101011011010110110101101101011011010110110101"};
  const auto result{sourcemeta::core::to_json(value)};
  EXPECT_TRUE(result.is_string());
  const auto back{sourcemeta::core::from_json<std::bitset<128>>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(variant_first_alternative) {
  using Type = std::variant<std::string, int, bool>;
  const Type value{"hello"};
  const auto result{sourcemeta::core::to_json(value)};
  EXPECT_TRUE(result.is_array());
  EXPECT_EQ(result.size(), 2);
  EXPECT_TRUE(result.at(0).is_integer());
  EXPECT_EQ(result.at(0).to_integer(), 0);
  EXPECT_TRUE(result.at(1).is_string());
  EXPECT_EQ(result.at(1).to_string(), "hello");
  const auto back{sourcemeta::core::from_json<Type>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(variant_second_alternative) {
  using Type = std::variant<std::string, int, bool>;
  const Type value{42};
  const auto result{sourcemeta::core::to_json(value)};
  EXPECT_TRUE(result.is_array());
  EXPECT_EQ(result.size(), 2);
  EXPECT_TRUE(result.at(0).is_integer());
  EXPECT_EQ(result.at(0).to_integer(), 1);
  EXPECT_TRUE(result.at(1).is_integer());
  EXPECT_EQ(result.at(1).to_integer(), 42);
  const auto back{sourcemeta::core::from_json<Type>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(variant_third_alternative) {
  using Type = std::variant<std::string, int, bool>;
  const Type value{true};
  const auto result{sourcemeta::core::to_json(value)};
  EXPECT_TRUE(result.is_array());
  EXPECT_EQ(result.size(), 2);
  EXPECT_TRUE(result.at(0).is_integer());
  EXPECT_EQ(result.at(0).to_integer(), 2);
  EXPECT_TRUE(result.at(1).is_boolean());
  EXPECT_TRUE(result.at(1).to_boolean());
  const auto back{sourcemeta::core::from_json<Type>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(variant_with_enum) {
  using Type = std::variant<SampleEnum, std::string>;
  const Type value{SampleEnum::Baz};
  const auto result{sourcemeta::core::to_json(value)};
  EXPECT_TRUE(result.is_array());
  EXPECT_EQ(result.size(), 2);
  EXPECT_TRUE(result.at(0).is_integer());
  EXPECT_EQ(result.at(0).to_integer(), 0);
  EXPECT_TRUE(result.at(1).is_integer());
  EXPECT_EQ(result.at(1).to_integer(), 2);
  const auto back{sourcemeta::core::from_json<Type>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(variant_from_json_invalid_type) {
  using Type = std::variant<std::string, int>;
  const sourcemeta::core::JSON document{"not-an-array"};
  const auto result{sourcemeta::core::from_json<Type>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(variant_from_json_invalid_size) {
  using Type = std::variant<std::string, int>;
  auto document{sourcemeta::core::JSON::make_array()};
  document.push_back(sourcemeta::core::JSON{0});
  const auto result{sourcemeta::core::from_json<Type>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(variant_from_json_invalid_index_type) {
  using Type = std::variant<std::string, int>;
  auto document{sourcemeta::core::JSON::make_array()};
  document.push_back(sourcemeta::core::JSON{"not-an-index"});
  document.push_back(sourcemeta::core::JSON{"data"});
  const auto result{sourcemeta::core::from_json<Type>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(variant_from_json_index_out_of_range) {
  using Type = std::variant<std::string, int>;
  auto document{sourcemeta::core::JSON::make_array()};
  document.push_back(sourcemeta::core::JSON{99});
  document.push_back(sourcemeta::core::JSON{"data"});
  const auto result{sourcemeta::core::from_json<Type>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(variant_from_json_data_type_mismatch) {
  using Type = std::variant<std::string, int>;
  auto document{sourcemeta::core::JSON::make_array()};
  document.push_back(sourcemeta::core::JSON{0});
  document.push_back(sourcemeta::core::JSON{42});
  const auto result{sourcemeta::core::from_json<Type>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(optional_variant) {
  using Type = std::optional<std::variant<std::string, int>>;
  const Type value{std::variant<std::string, int>{42}};
  const auto result{sourcemeta::core::to_json(value)};
  EXPECT_TRUE(result.is_array());
  EXPECT_EQ(result.size(), 2);
  const auto back{sourcemeta::core::from_json<Type>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(optional_variant_nullopt) {
  using Type = std::optional<std::variant<std::string, int>>;
  const Type value{std::nullopt};
  const auto result{sourcemeta::core::to_json(value)};
  EXPECT_TRUE(result.is_null());
  const auto back{sourcemeta::core::from_json<Type>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_FALSE(back.value().has_value());
}

TEST(vector_of_variants) {
  using Type = std::vector<std::variant<std::string, int>>;
  const Type value{std::string{"hello"}, 42, std::string{"world"}};
  const auto result{sourcemeta::core::to_json(value)};
  EXPECT_TRUE(result.is_array());
  EXPECT_EQ(result.size(), 3);
  const auto back{sourcemeta::core::from_json<Type>(result)};
  EXPECT_TRUE(back.has_value());
  EXPECT_EQ(value, back.value());
}

TEST(to_json_string_view) {
  const std::string_view value{"hello"};
  const auto result{sourcemeta::core::to_json(value)};
  EXPECT_TRUE(result.is_string());
  EXPECT_EQ(result.to_string(), "hello");
}

TEST(to_json_string_view_subview) {
  const std::string buffer{"prefix-hello-suffix"};
  const std::string_view value{buffer.data() + 7, 5};
  const auto result{sourcemeta::core::to_json(value)};
  EXPECT_TRUE(result.is_string());
  EXPECT_EQ(result.to_string(), "hello");
}

TEST(from_json_optional_null_returns_nullopt_inner) {
  const auto result{sourcemeta::core::from_json<std::optional<int>>(
      sourcemeta::core::parse_json("null"))};
  EXPECT_TRUE(result.has_value());
  EXPECT_FALSE(result.value().has_value());
}

TEST(from_json_vector_element_mismatch_fails) {
  const auto result{sourcemeta::core::from_json<std::vector<bool>>(
      sourcemeta::core::parse_json("[1]"))};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_vector_non_array_fails) {
  const auto result{sourcemeta::core::from_json<std::vector<int>>(
      sourcemeta::core::parse_json("5"))};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_map_value_mismatch_fails) {
  const auto result{sourcemeta::core::from_json<std::map<std::string, bool>>(
      sourcemeta::core::parse_json(R"({ "a": 1 })"))};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_map_non_object_fails) {
  const auto result{sourcemeta::core::from_json<std::map<std::string, int>>(
      sourcemeta::core::parse_json("5"))};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_pair_non_array_fails) {
  const auto result{sourcemeta::core::from_json<std::pair<int, int>>(
      sourcemeta::core::parse_json("5"))};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_pair_wrong_size_fails) {
  const auto result{sourcemeta::core::from_json<std::pair<int, int>>(
      sourcemeta::core::parse_json("[1]"))};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_pair_first_mismatch_fails) {
  const auto result{sourcemeta::core::from_json<std::pair<bool, int>>(
      sourcemeta::core::parse_json("[1, 2]"))};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_single_tuple_non_array_fails) {
  const auto result{sourcemeta::core::from_json<std::tuple<int>>(
      sourcemeta::core::parse_json("5"))};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_single_tuple_wrong_size_fails) {
  const auto result{sourcemeta::core::from_json<std::tuple<int>>(
      sourcemeta::core::parse_json("[1, 2]"))};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_tuple_non_array_fails) {
  const auto result{sourcemeta::core::from_json<std::tuple<int, int>>(
      sourcemeta::core::parse_json("5"))};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_tuple_wrong_size_fails) {
  const auto result{sourcemeta::core::from_json<std::tuple<int, int>>(
      sourcemeta::core::parse_json("[1]"))};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_non_array_fails) {
  const auto result{sourcemeta::core::from_json<std::variant<int, bool>>(
      sourcemeta::core::parse_json("5"))};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_wrong_size_fails) {
  const auto result{sourcemeta::core::from_json<std::variant<int, bool>>(
      sourcemeta::core::parse_json("[0]"))};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_non_integer_index_fails) {
  const auto result{sourcemeta::core::from_json<std::variant<int, bool>>(
      sourcemeta::core::parse_json(R"([ "x", 1 ])"))};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_index_out_of_range_fails) {
  const auto result{sourcemeta::core::from_json<std::variant<int, bool>>(
      sourcemeta::core::parse_json("[ 5, 0 ]"))};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_decimal_non_decimal_fails) {
  const auto result{sourcemeta::core::from_json<sourcemeta::core::Decimal>(
      sourcemeta::core::JSON{1.5})};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_object_hash_second_element_non_integer_fails) {
  const auto result{
      sourcemeta::core::from_json<sourcemeta::core::JSON::Object::hash_type>(
          sourcemeta::core::parse_json(R"JSON([ 1, "x", 3, 4 ])JSON"))};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_object_hash_third_element_non_integer_fails) {
  const auto result{
      sourcemeta::core::from_json<sourcemeta::core::JSON::Object::hash_type>(
          sourcemeta::core::parse_json(R"JSON([ 1, 2, "x", 4 ])JSON"))};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_object_hash_fourth_element_non_integer_fails) {
  const auto result{
      sourcemeta::core::from_json<sourcemeta::core::JSON::Object::hash_type>(
          sourcemeta::core::parse_json(R"JSON([ 1, 2, 3, "x" ])JSON"))};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_file_time_non_integer_fails) {
  const auto result{
      sourcemeta::core::from_json<std::filesystem::file_time_type>(
          sourcemeta::core::JSON{"x"})};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_path_non_string_fails) {
  const auto result{sourcemeta::core::from_json<std::filesystem::path>(
      sourcemeta::core::JSON{5})};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_small_bitset_non_integer_fails) {
  const auto result{
      sourcemeta::core::from_json<std::bitset<8>>(sourcemeta::core::JSON{"x"})};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_large_bitset_non_string_fails) {
  const auto result{
      sourcemeta::core::from_json<std::bitset<128>>(sourcemeta::core::JSON{5})};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_vector_with_callback_non_array_fails) {
  const auto result{sourcemeta::core::from_json<std::vector<int>>(
      sourcemeta::core::parse_json(R"JSON({ "foo": 1 })JSON"),
      [](const sourcemeta::core::JSON &item) -> std::optional<int> {
        return sourcemeta::core::from_json<int>(item);
      })};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_map_with_callback_non_object_fails) {
  const auto result{sourcemeta::core::from_json<std::map<std::string, int>>(
      sourcemeta::core::parse_json(R"JSON([ 1, 2 ])JSON"),
      [](const sourcemeta::core::JSON &item) -> std::optional<int> {
        return sourcemeta::core::from_json<int>(item);
      })};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_size_type_out_of_range) {
  const sourcemeta::core::JSON document{-1};
  const auto result{sourcemeta::core::from_json<std::size_t>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_unsigned_long_long_out_of_range) {
  const sourcemeta::core::JSON document{-1};
  const auto result{sourcemeta::core::from_json<unsigned long long>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_bitset_16_invalid) {
  const sourcemeta::core::JSON document{"foo"};
  const auto result{sourcemeta::core::from_json<std::bitset<16>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_bitset_32_invalid) {
  const sourcemeta::core::JSON document{"foo"};
  const auto result{sourcemeta::core::from_json<std::bitset<32>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_bitset_64_invalid) {
  const sourcemeta::core::JSON document{"foo"};
  const auto result{sourcemeta::core::from_json<std::bitset<64>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_json_type_invalid) {
  const sourcemeta::core::JSON document{"foo"};
  const auto result{
      sourcemeta::core::from_json<sourcemeta::core::JSON::Type>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_optional_integer_present) {
  const sourcemeta::core::JSON document{5};
  const auto result{sourcemeta::core::from_json<std::optional<int>>(document)};
  EXPECT_TRUE(result.has_value());
  EXPECT_TRUE(result.value().has_value());
  EXPECT_EQ(result.value().value(), 5);
}

TEST(from_json_optional_decimal_invalid) {
  const sourcemeta::core::JSON document{true};
  const auto result{
      sourcemeta::core::from_json<std::optional<sourcemeta::core::Decimal>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_optional_string_invalid) {
  const sourcemeta::core::JSON document{1};
  const auto result{
      sourcemeta::core::from_json<std::optional<std::string>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_optional_size_type_invalid) {
  const sourcemeta::core::JSON document{true};
  const auto result{
      sourcemeta::core::from_json<std::optional<std::size_t>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_optional_map_null) {
  const sourcemeta::core::JSON document{nullptr};
  const auto result{sourcemeta::core::from_json<
      std::optional<std::map<std::string, std::size_t>>>(document)};
  EXPECT_TRUE(result.has_value());
  EXPECT_FALSE(result.value().has_value());
}

TEST(from_json_optional_map_invalid) {
  const sourcemeta::core::JSON document{1};
  const auto result{sourcemeta::core::from_json<
      std::optional<std::map<std::string, std::size_t>>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_optional_pair_null) {
  const sourcemeta::core::JSON document{nullptr};
  const auto result{sourcemeta::core::from_json<
      std::optional<std::pair<std::string, std::size_t>>>(document)};
  EXPECT_TRUE(result.has_value());
  EXPECT_FALSE(result.value().has_value());
}

TEST(from_json_optional_pair_invalid) {
  const sourcemeta::core::JSON document{1};
  const auto result{sourcemeta::core::from_json<
      std::optional<std::pair<std::string, std::size_t>>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_optional_vector_of_tuples_null) {
  const sourcemeta::core::JSON document{nullptr};
  const auto result{sourcemeta::core::from_json<
      std::optional<std::vector<std::tuple<std::string, std::size_t>>>>(
      document)};
  EXPECT_TRUE(result.has_value());
  EXPECT_FALSE(result.value().has_value());
}

TEST(from_json_optional_vector_of_tuples_invalid) {
  const sourcemeta::core::JSON document{1};
  const auto result{sourcemeta::core::from_json<
      std::optional<std::vector<std::tuple<std::string, std::size_t>>>>(
      document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_optional_tuple_invalid) {
  const sourcemeta::core::JSON document{1};
  const auto result{sourcemeta::core::from_json<std::optional<
      std::tuple<unsigned long long, unsigned long long, unsigned long long>>>(
      document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_optional_variant_invalid) {
  const sourcemeta::core::JSON document{1};
  const auto result{sourcemeta::core::from_json<
      std::optional<std::variant<std::string, int>>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_set_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{
      sourcemeta::core::from_json<std::set<std::string>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_set_with_an_invalid_item) {
  const auto document{sourcemeta::core::parse_json("[ 1 ]")};
  const auto result{
      sourcemeta::core::from_json<std::set<std::string>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_unordered_set_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{
      sourcemeta::core::from_json<std::unordered_set<std::string>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_unordered_set_with_an_invalid_item) {
  const auto document{sourcemeta::core::parse_json("[ 1 ]")};
  const auto result{
      sourcemeta::core::from_json<std::unordered_set<std::string>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_vector_of_strings_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{
      sourcemeta::core::from_json<std::vector<std::string>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_vector_of_strings_with_an_invalid_item) {
  const auto document{sourcemeta::core::parse_json("[ 1 ]")};
  const auto result{
      sourcemeta::core::from_json<std::vector<std::string>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_vector_of_decimals_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{
      sourcemeta::core::from_json<std::vector<sourcemeta::core::Decimal>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_vector_of_decimals_with_an_invalid_item) {
  const auto document{sourcemeta::core::parse_json("[ true ]")};
  const auto result{
      sourcemeta::core::from_json<std::vector<sourcemeta::core::Decimal>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_vector_of_paths_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{
      sourcemeta::core::from_json<std::vector<std::filesystem::path>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_vector_of_paths_with_an_invalid_item) {
  const auto document{sourcemeta::core::parse_json("[ 1 ]")};
  const auto result{
      sourcemeta::core::from_json<std::vector<std::filesystem::path>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_vector_of_integers_from_an_array) {
  const auto document{sourcemeta::core::parse_json("[ 1, 2 ]")};
  const auto result{sourcemeta::core::from_json<std::vector<int>>(document)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value().size(), 2);
  EXPECT_EQ(result.value().at(0), 1);
  EXPECT_EQ(result.value().at(1), 2);
}

TEST(from_json_vector_of_integers_with_an_invalid_item) {
  const auto document{sourcemeta::core::parse_json("[ 1, true ]")};
  const auto result{sourcemeta::core::from_json<std::vector<int>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_vector_of_booleans_with_an_invalid_item) {
  const auto document{sourcemeta::core::parse_json("[ true, 1 ]")};
  const auto result{sourcemeta::core::from_json<std::vector<bool>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_map_of_integers_not_an_object) {
  const sourcemeta::core::JSON document{1};
  const auto result{
      sourcemeta::core::from_json<std::map<std::string, int>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_map_of_integers_with_an_invalid_value) {
  const auto document{sourcemeta::core::parse_json(R"JSON({ "a": true })JSON")};
  const auto result{
      sourcemeta::core::from_json<std::map<std::string, int>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_map_of_size_types_not_an_object) {
  const sourcemeta::core::JSON document{1};
  const auto result{
      sourcemeta::core::from_json<std::map<std::string, std::size_t>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_map_of_size_types_with_an_invalid_value) {
  const auto document{sourcemeta::core::parse_json(R"JSON({ "a": true })JSON")};
  const auto result{
      sourcemeta::core::from_json<std::map<std::string, std::size_t>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_map_of_booleans_not_an_object) {
  const sourcemeta::core::JSON document{1};
  const auto result{
      sourcemeta::core::from_json<std::map<std::string, bool>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_map_of_booleans_with_an_invalid_value) {
  const auto document{sourcemeta::core::parse_json(R"JSON({ "a": 1 })JSON")};
  const auto result{
      sourcemeta::core::from_json<std::map<std::string, bool>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_pair_of_integers_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{sourcemeta::core::from_json<std::pair<int, int>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_pair_of_integers_with_an_invalid_second) {
  const auto document{sourcemeta::core::parse_json("[ 1, true ]")};
  const auto result{sourcemeta::core::from_json<std::pair<int, int>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_pair_of_boolean_and_integer_of_the_wrong_size) {
  const auto document{sourcemeta::core::parse_json("[ true ]")};
  const auto result{
      sourcemeta::core::from_json<std::pair<bool, int>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_pair_of_boolean_and_integer_from_an_array) {
  const auto document{sourcemeta::core::parse_json("[ true, 1 ]")};
  const auto result{
      sourcemeta::core::from_json<std::pair<bool, int>>(document)};
  EXPECT_TRUE(result.has_value());
  EXPECT_TRUE(result.value().first);
  EXPECT_EQ(result.value().second, 1);
}

TEST(from_json_pair_of_string_and_size_type_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{
      sourcemeta::core::from_json<std::pair<std::string, std::size_t>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_pair_of_string_and_size_type_with_an_invalid_first) {
  const auto document{sourcemeta::core::parse_json("[ 1, 1 ]")};
  const auto result{
      sourcemeta::core::from_json<std::pair<std::string, std::size_t>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_tuple_of_one_integer_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{sourcemeta::core::from_json<std::tuple<int>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_tuple_of_one_integer_with_an_invalid_item) {
  const auto document{sourcemeta::core::parse_json("[ true ]")};
  const auto result{sourcemeta::core::from_json<std::tuple<int>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_tuple_of_one_string_with_an_invalid_item) {
  const auto document{sourcemeta::core::parse_json("[ 1 ]")};
  const auto result{
      sourcemeta::core::from_json<std::tuple<std::string>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_tuple_of_string_and_size_type_of_the_wrong_size) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ "a" ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::tuple<std::string, std::size_t>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_tuple_of_three_of_the_wrong_size) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ "a", 1 ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::tuple<std::string, std::size_t, bool>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_of_integer_and_boolean_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{
      sourcemeta::core::from_json<std::variant<int, bool>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_of_integer_and_boolean_of_the_wrong_size) {
  const auto document{sourcemeta::core::parse_json("[ 0 ]")};
  const auto result{
      sourcemeta::core::from_json<std::variant<int, bool>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_of_integer_and_boolean_without_an_index) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ "0", 1 ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::variant<int, bool>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_of_integer_and_boolean_with_an_index_out_of_range) {
  const auto document{sourcemeta::core::parse_json("[ 2, 1 ]")};
  const auto result{
      sourcemeta::core::from_json<std::variant<int, bool>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_of_integer_and_boolean_with_an_invalid_value) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ 0, "x" ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::variant<int, bool>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_of_integer_and_boolean_second_alternative) {
  const auto document{sourcemeta::core::parse_json("[ 1, true ]")};
  const auto result{
      sourcemeta::core::from_json<std::variant<int, bool>>(document)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value().index(), 1);
  EXPECT_TRUE(std::get<bool>(result.value()));
}

TEST(from_json_int8_out_of_range) {
  const sourcemeta::core::JSON document{200};
  const auto result{sourcemeta::core::from_json<std::int8_t>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_uint8_out_of_range) {
  const sourcemeta::core::JSON document{300};
  const auto result{sourcemeta::core::from_json<std::uint8_t>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_vector_with_a_callback_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{sourcemeta::core::from_json<std::vector<int>>(
      document, [](const sourcemeta::core::JSON &item) -> std::optional<int> {
        return item.is_integer() ? std::optional<int>{1} : std::nullopt;
      })};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_vector_with_a_callback_from_an_array) {
  const auto document{sourcemeta::core::parse_json("[ 1, 2 ]")};
  const auto result{sourcemeta::core::from_json<std::vector<int>>(
      document, [](const sourcemeta::core::JSON &item) -> std::optional<int> {
        return item.is_integer() ? std::optional<int>{1} : std::nullopt;
      })};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value().size(), 2);
}

TEST(from_json_vector_with_a_callback_that_refuses_an_item) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ 1, "x" ])JSON")};
  const auto result{sourcemeta::core::from_json<std::vector<int>>(
      document, [](const sourcemeta::core::JSON &item) -> std::optional<int> {
        return item.is_integer() ? std::optional<int>{1} : std::nullopt;
      })};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_map_with_a_callback_not_an_object) {
  const sourcemeta::core::JSON document{1};
  const auto result{sourcemeta::core::from_json<std::map<std::string, int>>(
      document, [](const sourcemeta::core::JSON &item) -> std::optional<int> {
        return item.is_integer() ? std::optional<int>{1} : std::nullopt;
      })};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_map_with_a_callback_from_an_object) {
  const auto document{sourcemeta::core::parse_json(R"JSON({ "a": 1 })JSON")};
  const auto result{sourcemeta::core::from_json<std::map<std::string, int>>(
      document, [](const sourcemeta::core::JSON &item) -> std::optional<int> {
        return item.is_integer() ? std::optional<int>{1} : std::nullopt;
      })};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value().size(), 1);
}

TEST(from_json_map_with_a_callback_that_refuses_a_value) {
  const auto document{sourcemeta::core::parse_json(R"JSON({ "a": "x" })JSON")};
  const auto result{sourcemeta::core::from_json<std::map<std::string, int>>(
      document, [](const sourcemeta::core::JSON &item) -> std::optional<int> {
        return item.is_integer() ? std::optional<int>{1} : std::nullopt;
      })};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_map_of_decimals_not_an_object) {
  const sourcemeta::core::JSON document{1};
  const auto result{sourcemeta::core::from_json<
      std::map<std::string, sourcemeta::core::Decimal>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_map_of_decimals_with_an_invalid_value) {
  const auto document{sourcemeta::core::parse_json(R"JSON({ "a": true })JSON")};
  const auto result{sourcemeta::core::from_json<
      std::map<std::string, sourcemeta::core::Decimal>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_vector_of_pairs_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{sourcemeta::core::from_json<
      std::vector<std::pair<std::string, std::size_t>>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_vector_of_pairs_with_an_invalid_item) {
  const auto document{sourcemeta::core::parse_json("[ 1 ]")};
  const auto result{sourcemeta::core::from_json<
      std::vector<std::pair<std::string, std::size_t>>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_vector_of_tuples_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{sourcemeta::core::from_json<
      std::vector<std::tuple<std::string, std::size_t>>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_vector_of_tuples_with_an_invalid_item) {
  const auto document{sourcemeta::core::parse_json("[ 1 ]")};
  const auto result{sourcemeta::core::from_json<
      std::vector<std::tuple<std::string, std::size_t>>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_vector_of_optionals_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{sourcemeta::core::from_json<
      std::vector<std::optional<sourcemeta::core::Decimal>>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_vector_of_optionals_with_an_invalid_item) {
  const auto document{sourcemeta::core::parse_json("[ true ]")};
  const auto result{sourcemeta::core::from_json<
      std::vector<std::optional<sourcemeta::core::Decimal>>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_pair_of_size_type_and_boolean_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{
      sourcemeta::core::from_json<std::pair<std::size_t, bool>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_pair_of_size_type_and_boolean_with_an_invalid_second) {
  const auto document{sourcemeta::core::parse_json("[ 1, 1 ]")};
  const auto result{
      sourcemeta::core::from_json<std::pair<std::size_t, bool>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_tuple_of_size_type_and_boolean_of_the_wrong_size) {
  const auto document{sourcemeta::core::parse_json("[ 1 ]")};
  const auto result{
      sourcemeta::core::from_json<std::tuple<std::size_t, bool>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_tuple_of_three_unsigned_long_long_of_the_wrong_size) {
  const auto document{sourcemeta::core::parse_json("[ 1, 2 ]")};
  const auto result{sourcemeta::core::from_json<
      std::tuple<unsigned long long, unsigned long long, unsigned long long>>(
      document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_of_string_and_integer_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{
      sourcemeta::core::from_json<std::variant<std::string, int>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_of_string_and_integer_with_an_index_out_of_range) {
  const auto document{sourcemeta::core::parse_json("[ 2, 1 ]")};
  const auto result{
      sourcemeta::core::from_json<std::variant<std::string, int>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_of_string_and_integer_with_an_invalid_value) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ 0, 1 ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::variant<std::string, int>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_of_string_and_integer_second_alternative) {
  const auto document{sourcemeta::core::parse_json("[ 1, 5 ]")};
  const auto result{
      sourcemeta::core::from_json<std::variant<std::string, int>>(document)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value().index(), 1);
  EXPECT_EQ(std::get<int>(result.value()), 5);
}

TEST(from_json_map_of_maps_not_an_object) {
  const sourcemeta::core::JSON document{1};
  const auto result{sourcemeta::core::from_json<
      std::map<std::string, std::map<std::string, std::size_t>>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_map_of_maps_with_an_invalid_value) {
  const auto document{sourcemeta::core::parse_json(R"JSON({ "a": 1 })JSON")};
  const auto result{sourcemeta::core::from_json<
      std::map<std::string, std::map<std::string, std::size_t>>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_map_of_pairs_not_an_object) {
  const sourcemeta::core::JSON document{1};
  const auto result{sourcemeta::core::from_json<
      std::map<std::string, std::pair<std::size_t, bool>>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_map_of_pairs_with_an_invalid_value) {
  const auto document{sourcemeta::core::parse_json(R"JSON({ "a": 1 })JSON")};
  const auto result{sourcemeta::core::from_json<
      std::map<std::string, std::pair<std::size_t, bool>>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_pair_of_string_and_optional_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{sourcemeta::core::from_json<
      std::pair<std::string, std::optional<std::size_t>>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_pair_of_string_and_optional_with_an_invalid_first) {
  const auto document{sourcemeta::core::parse_json("[ 1, null ]")};
  const auto result{sourcemeta::core::from_json<
      std::pair<std::string, std::optional<std::size_t>>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_tuple_of_three_with_an_optional_of_the_wrong_size) {
  const auto document{sourcemeta::core::parse_json("[ 1, null ]")};
  const auto result{sourcemeta::core::from_json<
      std::tuple<std::size_t, std::optional<std::size_t>, bool>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_tuple_of_string_and_size_type_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{
      sourcemeta::core::from_json<std::tuple<std::string, std::size_t>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_of_integer_and_boolean_first_alternative) {
  const auto document{sourcemeta::core::parse_json("[ 0, 5 ]")};
  const auto result{
      sourcemeta::core::from_json<std::variant<int, bool>>(document)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value().index(), 0);
  EXPECT_EQ(std::get<int>(result.value()), 5);
}

TEST(from_json_variant_of_integer_and_boolean_with_an_invalid_second) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ 1, "x" ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::variant<int, bool>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_of_enum_and_string_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{
      sourcemeta::core::from_json<std::variant<SampleEnum, std::string>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_of_enum_and_string_first_alternative) {
  const auto document{sourcemeta::core::parse_json("[ 0, 1 ]")};
  const auto result{
      sourcemeta::core::from_json<std::variant<SampleEnum, std::string>>(
          document)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value().index(), 0);
  EXPECT_EQ(std::get<SampleEnum>(result.value()), SampleEnum::Bar);
}

TEST(from_json_variant_of_enum_and_string_second_alternative) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ 1, "x" ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::variant<SampleEnum, std::string>>(
          document)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value().index(), 1);
  EXPECT_EQ(std::get<std::string>(result.value()), "x");
}

TEST(from_json_variant_of_enum_and_string_with_an_invalid_second) {
  const auto document{sourcemeta::core::parse_json("[ 1, 1 ]")};
  const auto result{
      sourcemeta::core::from_json<std::variant<SampleEnum, std::string>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_of_enum_and_string_with_an_index_out_of_range) {
  const auto document{sourcemeta::core::parse_json("[ 2, 1 ]")};
  const auto result{
      sourcemeta::core::from_json<std::variant<SampleEnum, std::string>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_of_three_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{
      sourcemeta::core::from_json<std::variant<std::string, int, bool>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_of_three_first_alternative) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ 0, "x" ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::variant<std::string, int, bool>>(
          document)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value().index(), 0);
}

TEST(from_json_variant_of_three_second_alternative) {
  const auto document{sourcemeta::core::parse_json("[ 1, 5 ]")};
  const auto result{
      sourcemeta::core::from_json<std::variant<std::string, int, bool>>(
          document)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value().index(), 1);
}

TEST(from_json_variant_of_three_third_alternative) {
  const auto document{sourcemeta::core::parse_json("[ 2, true ]")};
  const auto result{
      sourcemeta::core::from_json<std::variant<std::string, int, bool>>(
          document)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value().index(), 2);
}

TEST(from_json_variant_of_three_with_an_invalid_value) {
  const auto document{sourcemeta::core::parse_json("[ 0, 1 ]")};
  const auto result{
      sourcemeta::core::from_json<std::variant<std::string, int, bool>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_of_three_with_an_index_out_of_range) {
  const auto document{sourcemeta::core::parse_json("[ 3, 1 ]")};
  const auto result{
      sourcemeta::core::from_json<std::variant<std::string, int, bool>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_json_optional_string_without_a_value) {
  const std::optional<std::string> value{std::nullopt};
  const auto result{sourcemeta::core::to_json(value)};
  EXPECT_TRUE(result.is_null());
}

TEST(from_json_vector_of_booleans_from_an_empty_array) {
  const auto document{sourcemeta::core::parse_json("[]")};
  const auto result{sourcemeta::core::from_json<std::vector<bool>>(document)};
  EXPECT_TRUE(result.has_value());
  EXPECT_TRUE(result.value().empty());
}

TEST(from_json_tuple_of_one_integer_from_an_array) {
  const auto document{sourcemeta::core::parse_json("[ 5 ]")};
  const auto result{sourcemeta::core::from_json<std::tuple<int>>(document)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(std::get<0>(result.value()), 5);
}

TEST(from_json_pair_of_type_and_size_type_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{sourcemeta::core::from_json<
      std::pair<sourcemeta::core::JSON::Type, std::size_t>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_pair_of_type_and_size_type_with_an_invalid_second) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ 0, "x" ])JSON")};
  const auto result{sourcemeta::core::from_json<
      std::pair<sourcemeta::core::JSON::Type, std::size_t>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_pair_of_type_and_size_type_from_an_array) {
  const auto document{sourcemeta::core::parse_json("[ 0, 1 ]")};
  const auto result{sourcemeta::core::from_json<
      std::pair<sourcemeta::core::JSON::Type, std::size_t>>(document)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value().second, 1);
}

TEST(from_json_nested_pair_of_types_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{sourcemeta::core::from_json<
      std::pair<sourcemeta::core::JSON::Type,
                std::pair<sourcemeta::core::JSON::Type, std::size_t>>>(
      document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_nested_pair_of_types_with_an_invalid_second) {
  const auto document{sourcemeta::core::parse_json("[ 0, 1 ]")};
  const auto result{sourcemeta::core::from_json<
      std::pair<sourcemeta::core::JSON::Type,
                std::pair<sourcemeta::core::JSON::Type, std::size_t>>>(
      document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_nested_pair_of_types_from_an_array) {
  const auto document{sourcemeta::core::parse_json("[ 0, [ 1, 2 ] ]")};
  const auto result{sourcemeta::core::from_json<
      std::pair<sourcemeta::core::JSON::Type,
                std::pair<sourcemeta::core::JSON::Type, std::size_t>>>(
      document)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value().second.second, 2);
}

TEST(from_json_unsigned_64_bit_from_a_string) {
  const sourcemeta::core::JSON document{"x"};
  const auto result{sourcemeta::core::from_json<std::uint64_t>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_unsigned_8_bit_from_a_string) {
  const sourcemeta::core::JSON document{"x"};
  const auto result{sourcemeta::core::from_json<std::uint8_t>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_signed_8_bit_from_a_string) {
  const sourcemeta::core::JSON document{"x"};
  const auto result{sourcemeta::core::from_json<std::int8_t>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_integer_past_the_target_range) {
  const sourcemeta::core::JSON document{std::int64_t{3000000000}};
  const auto result{sourcemeta::core::from_json<int>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_map_of_booleans_from_an_object) {
  const auto document{sourcemeta::core::parse_json(R"JSON({ "a": true })JSON")};
  const auto result{
      sourcemeta::core::from_json<std::map<std::string, bool>>(document)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value().size(), 1);
  EXPECT_TRUE(result.value().at("a"));
}

TEST(from_json_map_of_integers_from_an_object) {
  const auto document{sourcemeta::core::parse_json(R"JSON({ "a": 2 })JSON")};
  const auto result{
      sourcemeta::core::from_json<std::map<std::string, int>>(document)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value().size(), 1);
  EXPECT_EQ(result.value().at("a"), 2);
}

TEST(from_json_pair_of_string_and_integer_from_an_array) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ "a", 1 ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::pair<std::string, int>>(document)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value().first, "a");
  EXPECT_EQ(result.value().second, 1);
}

TEST(from_json_pair_of_integers_with_an_invalid_first) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ "a", 1 ])JSON")};
  const auto result{sourcemeta::core::from_json<std::pair<int, int>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_pair_of_integers_from_an_array) {
  const auto document{sourcemeta::core::parse_json("[ 1, 2 ]")};
  const auto result{sourcemeta::core::from_json<std::pair<int, int>>(document)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(result.value().first, 1);
  EXPECT_EQ(result.value().second, 2);
}

TEST(from_json_pair_of_boolean_and_integer_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{
      sourcemeta::core::from_json<std::pair<bool, int>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_pair_of_boolean_and_integer_with_an_invalid_second) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ true, "x" ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::pair<bool, int>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_pair_of_string_and_size_type_from_a_longer_array) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ "a", 1, 2 ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::pair<std::string, std::size_t>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_pair_of_string_and_size_type_with_an_invalid_second) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ "a", "b" ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::pair<std::string, std::size_t>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_pair_of_size_type_and_boolean_from_a_longer_array) {
  const auto document{sourcemeta::core::parse_json("[ 1, true, 2 ]")};
  const auto result{
      sourcemeta::core::from_json<std::pair<std::size_t, bool>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_pair_of_size_type_and_boolean_with_an_invalid_first) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ "a", true ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::pair<std::size_t, bool>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_pair_of_type_and_size_type_from_a_longer_array) {
  const auto document{sourcemeta::core::parse_json("[ 0, 1, 2 ]")};
  const auto result{sourcemeta::core::from_json<
      std::pair<sourcemeta::core::JSON::Type, std::size_t>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_pair_of_type_and_size_type_with_an_invalid_first) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ "a", 1 ])JSON")};
  const auto result{sourcemeta::core::from_json<
      std::pair<sourcemeta::core::JSON::Type, std::size_t>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_nested_pair_of_types_from_a_longer_array) {
  const auto document{sourcemeta::core::parse_json("[ 0, [ 1, 2 ], 3 ]")};
  const auto result{sourcemeta::core::from_json<
      std::pair<sourcemeta::core::JSON::Type,
                std::pair<sourcemeta::core::JSON::Type, std::size_t>>>(
      document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_nested_pair_of_types_with_an_invalid_first) {
  const auto document{
      sourcemeta::core::parse_json(R"JSON([ "a", [ 1, 2 ] ])JSON")};
  const auto result{sourcemeta::core::from_json<
      std::pair<sourcemeta::core::JSON::Type,
                std::pair<sourcemeta::core::JSON::Type, std::size_t>>>(
      document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_tuple_of_string_and_size_type_and_boolean_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{
      sourcemeta::core::from_json<std::tuple<std::string, std::size_t, bool>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_tuple_of_size_type_and_boolean_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{
      sourcemeta::core::from_json<std::tuple<std::size_t, bool>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_tuple_of_integers_from_an_array) {
  const auto document{sourcemeta::core::parse_json("[ 1, 2 ]")};
  const auto result{
      sourcemeta::core::from_json<std::tuple<int, int>>(document)};
  EXPECT_TRUE(result.has_value());
  EXPECT_EQ(std::get<0>(result.value()), 1);
  EXPECT_EQ(std::get<1>(result.value()), 2);
}

TEST(to_json_optional_pair_without_a_value) {
  const std::optional<std::pair<std::string, std::size_t>> value{std::nullopt};
  const auto result{sourcemeta::core::to_json(value)};
  EXPECT_TRUE(result.is_null());
}

TEST(to_json_optional_map_without_a_value) {
  const std::optional<std::map<std::string, std::size_t>> value{std::nullopt};
  const auto result{sourcemeta::core::to_json(value)};
  EXPECT_TRUE(result.is_null());
}

TEST(from_json_variant_of_string_and_integer_and_boolean_from_a_longer_array) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ 0, "a", 1 ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::variant<std::string, int, bool>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_of_string_and_integer_and_boolean_without_an_index) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ "0", "a" ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::variant<std::string, int, bool>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_of_string_and_integer_and_boolean_with_a_bad_integer) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ 1, "a" ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::variant<std::string, int, bool>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_of_string_and_integer_and_boolean_with_a_bad_boolean) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ 2, "a" ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::variant<std::string, int, bool>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_of_string_and_integer_with_a_bad_integer) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ 1, "a" ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::variant<std::string, int>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_of_enumeration_and_string_from_a_longer_array) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ 0, 1, 2 ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::variant<SampleEnum, std::string>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_of_enumeration_and_string_without_an_index) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ "0", 1 ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::variant<SampleEnum, std::string>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_variant_of_enumeration_and_string_with_a_bad_enumeration) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ 0, "a" ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::variant<SampleEnum, std::string>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_vector_of_variants_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{
      sourcemeta::core::from_json<std::vector<std::variant<std::string, int>>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_vector_of_variants_with_an_invalid_element) {
  const auto document{
      sourcemeta::core::parse_json(R"JSON([ [ 1, "a" ] ])JSON")};
  const auto result{
      sourcemeta::core::from_json<std::vector<std::variant<std::string, int>>>(
          document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_vector_of_three_element_tuples_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{sourcemeta::core::from_json<
      std::vector<std::tuple<std::string, std::size_t, bool>>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_vector_of_three_element_tuples_with_an_invalid_element) {
  const auto document{
      sourcemeta::core::parse_json(R"JSON([ [ "a", 1 ] ])JSON")};
  const auto result{sourcemeta::core::from_json<
      std::vector<std::tuple<std::string, std::size_t, bool>>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_map_of_tuples_not_an_object) {
  const sourcemeta::core::JSON document{1};
  const auto result{sourcemeta::core::from_json<
      std::map<std::string, std::tuple<std::size_t, bool>>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_map_of_tuples_with_an_invalid_value) {
  const auto document{
      sourcemeta::core::parse_json(R"JSON({ "a": [ 1 ] })JSON")};
  const auto result{sourcemeta::core::from_json<
      std::map<std::string, std::tuple<std::size_t, bool>>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_tuple_of_string_and_pair_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{sourcemeta::core::from_json<
      std::tuple<std::string, std::pair<std::size_t, bool>>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_tuple_of_string_and_pair_from_a_longer_array) {
  const auto document{
      sourcemeta::core::parse_json(R"JSON([ "a", [ 1, true ], 2 ])JSON")};
  const auto result{sourcemeta::core::from_json<
      std::tuple<std::string, std::pair<std::size_t, bool>>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_tuple_of_size_type_and_optional_and_boolean_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{sourcemeta::core::from_json<
      std::tuple<std::size_t, std::optional<std::size_t>, bool>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(to_json_optional_vector_of_tuples_without_a_value) {
  const std::optional<std::vector<std::tuple<std::string, std::size_t>>> value{
      std::nullopt};
  const auto result{sourcemeta::core::to_json(value)};
  EXPECT_TRUE(result.is_null());
}

TEST(from_json_vector_of_strings_with_a_callback_not_an_array) {
  const sourcemeta::core::JSON document{1};
  const auto result{sourcemeta::core::from_json<std::vector<std::string>>(
      document,
      [](const sourcemeta::core::JSON &item) -> std::optional<std::string> {
        return item.is_string() ? std::optional<std::string>{item.to_string()}
                                : std::nullopt;
      })};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_map_of_size_types_with_a_callback_not_an_object) {
  const sourcemeta::core::JSON document{1};
  const auto result{
      sourcemeta::core::from_json<std::map<std::string, std::size_t>>(
          document,
          [](const sourcemeta::core::JSON &item) -> std::optional<std::size_t> {
            return item.is_integer() ? std::optional<std::size_t>{1}
                                     : std::nullopt;
          })};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_map_of_size_types_with_a_callback_that_refuses_a_value) {
  const auto document{sourcemeta::core::parse_json(R"JSON({ "a": "b" })JSON")};
  const auto result{
      sourcemeta::core::from_json<std::map<std::string, std::size_t>>(
          document,
          [](const sourcemeta::core::JSON &item) -> std::optional<std::size_t> {
            return item.is_integer() ? std::optional<std::size_t>{1}
                                     : std::nullopt;
          })};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_pair_of_string_and_optional_from_a_longer_array) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ "a", 1, 2 ])JSON")};
  const auto result{sourcemeta::core::from_json<
      std::pair<std::string, std::optional<std::size_t>>>(document)};
  EXPECT_FALSE(result.has_value());
}

TEST(from_json_pair_of_string_and_optional_with_an_invalid_second) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ "a", "b" ])JSON")};
  const auto result{sourcemeta::core::from_json<
      std::pair<std::string, std::optional<std::size_t>>>(document)};
  EXPECT_FALSE(result.has_value());
}
