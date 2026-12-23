#include <sourcemeta/core/json.h>
#include <sourcemeta/core/test.h>

#include <cstddef>       // std::size_t
#include <cstdint>       // std::int64_t
#include <functional>    // std::reference_wrapper, std::cref
#include <limits>        // std::numeric_limits
#include <stdexcept>     // std::out_of_range
#include <string>        // std::string
#include <type_traits>   // std::is_*_v
#include <unordered_map> // std::unordered_map
#include <unordered_set> // std::unordered_set
#include <utility>       // std::move

class ClassMemberInitializerList {
public:
  ClassMemberInitializerList(sourcemeta::core::JSON document)
      : data_{std::move(document)} {
  }

  [[nodiscard]] auto get() const -> const sourcemeta::core::JSON & {
    return this->data_;
  }

private:
  const sourcemeta::core::JSON data_;
};

TEST(general_traits) {
  EXPECT_FALSE(std::is_default_constructible_v<sourcemeta::core::JSON>);
  EXPECT_TRUE(std::is_destructible_v<sourcemeta::core::JSON>);
  EXPECT_TRUE(std::is_nothrow_destructible_v<sourcemeta::core::JSON>);
}

// BIG WARNING! Increase this number will make projects like Blaze slower,
// as it will affect cache lines when dealing with JSON documents
TEST(size) {
  // The union's largest member is std::string, whose size varies across
  // standard library implementations (24 on libc++, 32 on libstdc++).
  // The Type enum (1 byte) is padded to 8 bytes for alignment.
  EXPECT_EQ(sizeof(sourcemeta::core::JSON), sizeof(std::string) + 8);
}

// BIG WARNING! The padding this asserts is load-bearing, and removing it was
// measured to be a net loss. The hash is built out of the 128-bit integer
// type, so where that type is native it carries a 16-byte alignment and the
// entry pays padding to place the hash on it. That alignment is what lets a
// lookup compare the hash as two 16-byte halves, one pair of loads and one
// branch each, and it also keeps every hash at an offset within its cache line
// where a comparison never straddles one. Storing the hash as 64-bit words
// instead removes the padding and speeds up wide scans by 2% to 5%, but costs
// 8% to 94% on narrow objects and on lookups that carry a scan offset, which
// are the common cases. The sizes themselves are not asserted here, as
// std::string is 24 bytes on libc++ and 32 on libstdc++
TEST(object_entry_layout) {
  EXPECT_TRUE((std::is_same_v<sourcemeta::core::JSON::Object::hash_type::type,
                              sourcemeta::core::uint128_t>));
  EXPECT_EQ(sizeof(sourcemeta::core::JSON::Object::hash_type),
            2 * sizeof(sourcemeta::core::uint128_t));

  // The entry holds the key, the value and the hash, and nothing else beyond
  // the padding that aligning the hash forces
  const auto alignment{alignof(sourcemeta::core::JSON::Object::hash_type)};
  const auto before_hash{sizeof(sourcemeta::core::JSON::String) +
                         sizeof(sourcemeta::core::JSON)};
  const auto hash_offset{((before_hash + alignment - 1) / alignment) *
                         alignment};
  EXPECT_EQ(sizeof(sourcemeta::core::JSON::Object::Entry),
            hash_offset + sizeof(sourcemeta::core::JSON::Object::hash_type));
}

TEST(copy_traits) {
  EXPECT_TRUE(std::is_copy_assignable_v<sourcemeta::core::JSON>);
  EXPECT_TRUE(std::is_copy_constructible_v<sourcemeta::core::JSON>);
  EXPECT_FALSE(std::is_nothrow_copy_assignable_v<sourcemeta::core::JSON>);
  EXPECT_FALSE(std::is_nothrow_copy_constructible_v<sourcemeta::core::JSON>);
}

TEST(move_traits) {
  EXPECT_TRUE(std::is_move_assignable_v<sourcemeta::core::JSON>);
  EXPECT_TRUE(std::is_move_constructible_v<sourcemeta::core::JSON>);
}

TEST(copy_equivalence_assignment) {
  sourcemeta::core::JSON document{sourcemeta::core::JSON::Array{}};
  document.push_back(sourcemeta::core::JSON{1});
  sourcemeta::core::JSON object = sourcemeta::core::JSON::make_object();
  object.assign("foo", sourcemeta::core::JSON{1.2});
  document.push_back(object);
  document.push_back(sourcemeta::core::JSON{3});
  sourcemeta::core::JSON copy = document;
  EXPECT_EQ(document, copy);
}

TEST(from_size_t) {
  const std::size_t value{5};
  const sourcemeta::core::JSON document{value};
  EXPECT_TRUE(document.is_integer());
  EXPECT_EQ(document.to_integer(), 5);
}

TEST(compare_int_less_than_int) {
  const sourcemeta::core::JSON left{3};
  const sourcemeta::core::JSON right{4};
  EXPECT_TRUE(left < right);
  EXPECT_FALSE(right < left);
}

TEST(compare_int_greater_than_int) {
  const sourcemeta::core::JSON left{4};
  const sourcemeta::core::JSON right{3};
  EXPECT_FALSE(left < right);
  EXPECT_TRUE(right < left);
}

TEST(compare_int_equal_int) {
  const sourcemeta::core::JSON left{4};
  const sourcemeta::core::JSON right{4};
  EXPECT_FALSE(left < right);
  EXPECT_FALSE(right < left);
}

TEST(compare_int_less_than_real) {
  const sourcemeta::core::JSON left{3};
  const sourcemeta::core::JSON right{4.3};
  EXPECT_TRUE(left < right);
  EXPECT_FALSE(right < left);
}

TEST(compare_int_greater_than_real) {
  const sourcemeta::core::JSON left{4};
  const sourcemeta::core::JSON right{3.8};
  EXPECT_FALSE(left < right);
  EXPECT_TRUE(right < left);
}

TEST(compare_int_equal_real) {
  const sourcemeta::core::JSON left{4};
  const sourcemeta::core::JSON right{4.0};
  EXPECT_FALSE(left < right);
  EXPECT_FALSE(right < left);
}

TEST(compare_real_less_than_int) {
  const sourcemeta::core::JSON left{3.8};
  const sourcemeta::core::JSON right{4};
  EXPECT_TRUE(left < right);
  EXPECT_FALSE(right < left);
}

TEST(compare_real_greater_than_int) {
  const sourcemeta::core::JSON left{4.2};
  const sourcemeta::core::JSON right{3};
  EXPECT_FALSE(left < right);
  EXPECT_TRUE(right < left);
}

TEST(compare_real_equal_int) {
  const sourcemeta::core::JSON left{4.0};
  const sourcemeta::core::JSON right{4};
  EXPECT_FALSE(left < right);
  EXPECT_FALSE(right < left);
}

TEST(compare_real_less_than_real) {
  const sourcemeta::core::JSON left{3.8};
  const sourcemeta::core::JSON right{4.1};
  EXPECT_TRUE(left < right);
  EXPECT_FALSE(right < left);
}

TEST(compare_real_greater_than_real) {
  const sourcemeta::core::JSON left{4.2};
  const sourcemeta::core::JSON right{3.9};
  EXPECT_FALSE(left < right);
  EXPECT_TRUE(right < left);
}

TEST(compare_real_equal_real) {
  const sourcemeta::core::JSON left{4.2};
  const sourcemeta::core::JSON right{4.2};
  EXPECT_FALSE(left < right);
  EXPECT_FALSE(right < left);
}

TEST(compare_false_true) {
  const sourcemeta::core::JSON left{false};
  const sourcemeta::core::JSON right{true};
  EXPECT_TRUE(left < right);
  EXPECT_FALSE(right < left);
}

TEST(compare_false_false) {
  const sourcemeta::core::JSON left{false};
  const sourcemeta::core::JSON right{false};
  EXPECT_FALSE(left < right);
  EXPECT_FALSE(right < left);
}

TEST(compare_true_true) {
  const sourcemeta::core::JSON left{true};
  const sourcemeta::core::JSON right{true};
  EXPECT_FALSE(left < right);
  EXPECT_FALSE(right < left);
}

TEST(compare_bool_int) {
  const sourcemeta::core::JSON left{true};
  const sourcemeta::core::JSON right{0};
  EXPECT_TRUE(left < right);
  EXPECT_FALSE(right < left);
}

TEST(compare_bool_real) {
  const sourcemeta::core::JSON left{true};
  const sourcemeta::core::JSON right{4.5};
  EXPECT_TRUE(left < right);
  EXPECT_FALSE(right < left);
}

TEST(compare_int_array) {
  const sourcemeta::core::JSON left{4};
  const sourcemeta::core::JSON right = sourcemeta::core::parse_json("[1,2,3]");
  EXPECT_TRUE(left < right);
  EXPECT_FALSE(right < left);
}

TEST(compare_array_array_same) {
  const sourcemeta::core::JSON left = sourcemeta::core::parse_json("[1,2,3]");
  const sourcemeta::core::JSON right = sourcemeta::core::parse_json("[1,2,3]");
  EXPECT_FALSE(left < right);
  EXPECT_FALSE(right < left);
}

TEST(compare_array_array_different) {
  const sourcemeta::core::JSON left = sourcemeta::core::parse_json("[1,2]");
  const sourcemeta::core::JSON right = sourcemeta::core::parse_json("[1,2,3]");
  EXPECT_TRUE(left < right);
  EXPECT_FALSE(right < left);
}

TEST(compare_array_array_different_same_size) {
  const sourcemeta::core::JSON left = sourcemeta::core::parse_json("[1,3,4]");
  const sourcemeta::core::JSON right = sourcemeta::core::parse_json("[1,2,3]");
  EXPECT_FALSE(left < right);
  EXPECT_TRUE(right < left);
}

TEST(compare_object_object_same) {
  const sourcemeta::core::JSON left =
      sourcemeta::core::parse_json("{\"foo\":1}");
  const sourcemeta::core::JSON right =
      sourcemeta::core::parse_json("{\"foo\":1}");
  EXPECT_FALSE(left < right);
  EXPECT_FALSE(right < left);
}

TEST(compare_object_object_different_same_size) {
  const sourcemeta::core::JSON left =
      sourcemeta::core::parse_json("{\"foo\":1}");
  const sourcemeta::core::JSON right =
      sourcemeta::core::parse_json("{\"foo\":2}");
  EXPECT_TRUE(left < right);
  EXPECT_FALSE(right < left);
}

TEST(compare_object_object_different) {
  const sourcemeta::core::JSON left =
      sourcemeta::core::parse_json("{\"foo\":1}");
  const sourcemeta::core::JSON right =
      sourcemeta::core::parse_json(R"({"foo":1, "bar":2})");
  EXPECT_TRUE(left < right);
  EXPECT_FALSE(right < left);
}

TEST(compare_int_operator_less_than_or_equal_int) {
  const sourcemeta::core::JSON left{3};
  const sourcemeta::core::JSON right{4};
  EXPECT_TRUE(left <= right);
  EXPECT_FALSE(right <= left);
}

TEST(compare_int_operator_greater_than_int) {
  const sourcemeta::core::JSON left{5};
  const sourcemeta::core::JSON right{4};
  EXPECT_TRUE(left > right);
  EXPECT_FALSE(right > left);
}

TEST(compare_int_operator_greater_than_int_equal) {
  const sourcemeta::core::JSON left{5};
  const sourcemeta::core::JSON right{5};
  EXPECT_FALSE(left > right);
}

TEST(compare_int_operator_greater_than_or_equal_int) {
  const sourcemeta::core::JSON left{5};
  const sourcemeta::core::JSON right{4};
  EXPECT_TRUE(left >= right);
  EXPECT_FALSE(right >= left);
}

TEST(compare_int_operator_not_equal_int) {
  const sourcemeta::core::JSON left{5};
  const sourcemeta::core::JSON right{4};
  EXPECT_NE(left, right);
}

TEST(set_null) {
  sourcemeta::core::JSON document{true};
  EXPECT_FALSE(document.is_null());
  EXPECT_TRUE(document.is_boolean());
  document.into(sourcemeta::core::JSON{nullptr});
  EXPECT_TRUE(document.is_null());
  EXPECT_FALSE(document.is_boolean());
}

TEST(set_const_null) {
  sourcemeta::core::JSON document{true};
  EXPECT_FALSE(document.is_null());
  EXPECT_TRUE(document.is_boolean());
  const sourcemeta::core::JSON new_value{nullptr};
  document.into(new_value);
  EXPECT_TRUE(document.is_null());
  EXPECT_FALSE(document.is_boolean());
}

TEST(set_negative_integer) {
  sourcemeta::core::JSON document{true};
  EXPECT_TRUE(document.is_boolean());
  document.into(sourcemeta::core::JSON{-4});
  EXPECT_TRUE(document.is_integer());
  EXPECT_FALSE(document.is_real());
  EXPECT_EQ(document.to_integer(), -4);
}

TEST(set_negative_real) {
  sourcemeta::core::JSON document{true};
  EXPECT_TRUE(document.is_boolean());
  document.into(sourcemeta::core::JSON{-4.3});
  EXPECT_FALSE(document.is_integer());
  EXPECT_TRUE(document.is_real());
  EXPECT_EQ(document.to_real(), -4.3);
}

TEST(set_negative_integral_real) {
  sourcemeta::core::JSON document{true};
  EXPECT_TRUE(document.is_boolean());
  document.into(sourcemeta::core::JSON{-4.0});
  EXPECT_FALSE(document.is_integer());
  EXPECT_TRUE(document.is_real());
}

TEST(set_positive_integer) {
  sourcemeta::core::JSON document{true};
  EXPECT_TRUE(document.is_boolean());
  document.into(sourcemeta::core::JSON{4});
  EXPECT_TRUE(document.is_integer());
  EXPECT_FALSE(document.is_real());
}

TEST(set_positive_real) {
  sourcemeta::core::JSON document{true};
  EXPECT_TRUE(document.is_boolean());
  document.into(sourcemeta::core::JSON{4.3});
  EXPECT_FALSE(document.is_integer());
  EXPECT_TRUE(document.is_real());
}

TEST(set_positive_integral_real) {
  sourcemeta::core::JSON document{true};
  EXPECT_TRUE(document.is_boolean());
  document.into(sourcemeta::core::JSON{4.0});
  EXPECT_FALSE(document.is_integer());
  EXPECT_TRUE(document.is_real());
}

TEST(into_string_from_boolean) {
  sourcemeta::core::JSON document{false};
  EXPECT_FALSE(document.is_string());
  document.into(sourcemeta::core::JSON{"foo"});
  EXPECT_TRUE(document.is_string());
  EXPECT_EQ(document.to_string(), "foo");
}

TEST(into_string_from_string) {
  sourcemeta::core::JSON document{"foo"};
  EXPECT_TRUE(document.is_string());
  EXPECT_EQ(document.to_string(), "foo");
  document.into(sourcemeta::core::JSON{"bar"});
  EXPECT_TRUE(document.is_string());
  EXPECT_EQ(document.to_string(), "bar");
}

TEST(to_ostream) {
  const auto document{sourcemeta::core::JSON::make_array(
      {sourcemeta::core::JSON{1}, sourcemeta::core::JSON{2},
       sourcemeta::core::JSON{3}, sourcemeta::core::JSON{4}})};
  std::ostringstream stream;
  stream << document;
#ifdef NDEBUG
  EXPECT_EQ(stream.str(), "[1,2,3,4]");
#else
  EXPECT_EQ(stream.str(), "[ 1, 2, 3, 4 ]");
#endif
}

TEST(class_member_initializer_list) {
  const sourcemeta::core::JSON document{5};
  EXPECT_TRUE(document.is_integer());
  const ClassMemberInitializerList container{document};
  EXPECT_TRUE(container.get().is_integer());
  EXPECT_EQ(container.get().to_integer(), 5);
  EXPECT_EQ(container.get(), document);
}

TEST(try_at) {
  const sourcemeta::core::JSON document =
      sourcemeta::core::parse_json("{\"foo\":5}");
  EXPECT_TRUE(document.is_object());
  const auto *const result = document.try_at("foo");
  EXPECT_TRUE(result);
  EXPECT_EQ(result->to_integer(), 5);
}

TEST(try_at_fail) {
  const sourcemeta::core::JSON document =
      sourcemeta::core::parse_json("{\"foo\":5}");
  EXPECT_TRUE(document.is_object());
  const auto *const result = document.try_at("boo");
  EXPECT_FALSE(result);
}

TEST(try_at_mutable) {
  sourcemeta::core::JSON document = sourcemeta::core::parse_json("{\"foo\":5}");
  EXPECT_TRUE(document.is_object());
  auto *const result = document.try_at("foo");
  EXPECT_TRUE(result);
  EXPECT_EQ(result->to_integer(), 5);
  result->into(sourcemeta::core::JSON{7});
  EXPECT_EQ(document.at("foo").to_integer(), 7);
}

TEST(try_at_mutable_fail) {
  sourcemeta::core::JSON document = sourcemeta::core::parse_json("{\"foo\":5}");
  EXPECT_TRUE(document.is_object());
  auto *const result = document.try_at("boo");
  EXPECT_FALSE(result);
}

TEST(try_at_mutable_string_view) {
  sourcemeta::core::JSON document = sourcemeta::core::parse_json("{\"foo\":5}");
  EXPECT_TRUE(document.is_object());
  const sourcemeta::core::JSON::StringView key{"foo"};
  auto *const result = document.try_at(key);
  EXPECT_TRUE(result);
  EXPECT_EQ(result->to_integer(), 5);
  result->into(sourcemeta::core::JSON{7});
  EXPECT_EQ(document.at("foo").to_integer(), 7);
}

TEST(try_at_mutable_with_hash) {
  sourcemeta::core::JSON document = sourcemeta::core::parse_json("{\"foo\":5}");
  EXPECT_TRUE(document.is_object());
  auto *const result = document.try_at("foo", document.as_object().hash("foo"));
  EXPECT_TRUE(result);
  EXPECT_EQ(result->to_integer(), 5);
  result->into(sourcemeta::core::JSON{7});
  EXPECT_EQ(document.at("foo").to_integer(), 7);
}

TEST(try_at_mutable_with_hash_fail) {
  sourcemeta::core::JSON document = sourcemeta::core::parse_json("{\"foo\":5}");
  EXPECT_TRUE(document.is_object());
  auto *const result = document.try_at("boo", document.as_object().hash("boo"));
  EXPECT_FALSE(result);
}

TEST(try_at_mutable_string_view_with_hash) {
  sourcemeta::core::JSON document = sourcemeta::core::parse_json("{\"foo\":5}");
  EXPECT_TRUE(document.is_object());
  const sourcemeta::core::JSON::StringView key{"foo"};
  auto *const result = document.try_at(key, document.as_object().hash(key));
  EXPECT_TRUE(result);
  EXPECT_EQ(result->to_integer(), 5);
  result->into(sourcemeta::core::JSON{7});
  EXPECT_EQ(document.at("foo").to_integer(), 7);
}

TEST(unordered_set_with_custom_hash) {
  std::unordered_set<sourcemeta::core::JSON,
                     sourcemeta::core::HashJSON<sourcemeta::core::JSON>>
      value;
  value.insert(sourcemeta::core::JSON{"foo"});
  value.insert(sourcemeta::core::JSON{"bar"});
  value.insert(sourcemeta::core::JSON{"baz"});
  value.insert(sourcemeta::core::JSON{"bar"});

  EXPECT_EQ(value.size(), 3);
  EXPECT_TRUE(value.contains(sourcemeta::core::JSON{"foo"}));
  EXPECT_TRUE(value.contains(sourcemeta::core::JSON{"bar"}));
  EXPECT_TRUE(value.contains(sourcemeta::core::JSON{"baz"}));
}

// The same numeric value in different representations is a single element, so
// the hash and the equality must agree for the container to deduplicate it
TEST(unordered_set_deduplicates_equal_numbers_across_representations) {
  std::unordered_set<sourcemeta::core::JSON,
                     sourcemeta::core::HashJSON<sourcemeta::core::JSON>>
      value;
  value.insert(sourcemeta::core::JSON{1000});
  value.insert(sourcemeta::core::JSON{1000.0});
  EXPECT_EQ(value.size(), 1);
  EXPECT_TRUE(value.contains(sourcemeta::core::JSON{1000}));
  EXPECT_TRUE(value.contains(sourcemeta::core::JSON{1000.0}));
  EXPECT_TRUE(value.cbegin()->is_integer());
  EXPECT_EQ(value.cbegin()->to_integer(), 1000);
}

TEST(unordered_set_deduplicates_integer_real_and_decimal) {
  std::unordered_set<sourcemeta::core::JSON,
                     sourcemeta::core::HashJSON<sourcemeta::core::JSON>>
      value;
  value.insert(sourcemeta::core::JSON{static_cast<std::int64_t>(1000)});
  value.insert(sourcemeta::core::JSON{1000.0});
  value.insert(sourcemeta::core::JSON{sourcemeta::core::Decimal{"1000"}});
  EXPECT_EQ(value.size(), 1);
  EXPECT_TRUE(
      value.contains(sourcemeta::core::JSON{static_cast<std::int64_t>(1000)}));
  EXPECT_TRUE(value.contains(sourcemeta::core::JSON{1000.0}));
  EXPECT_TRUE(value.contains(
      sourcemeta::core::JSON{sourcemeta::core::Decimal{"1000"}}));
  EXPECT_TRUE(value.cbegin()->is_integer());
  EXPECT_EQ(value.cbegin()->to_integer(), 1000);
}

// A lookup through any representation finds an element stored under another
TEST(unordered_set_finds_equal_number_across_representations) {
  std::unordered_set<sourcemeta::core::JSON,
                     sourcemeta::core::HashJSON<sourcemeta::core::JSON>>
      value;
  value.insert(sourcemeta::core::JSON{static_cast<std::int64_t>(1000)});
  EXPECT_TRUE(value.contains(sourcemeta::core::JSON{1000.0}));
  EXPECT_TRUE(value.contains(
      sourcemeta::core::JSON{sourcemeta::core::Decimal{"1000"}}));
}

TEST(unordered_set_keeps_distinct_numbers_separate) {
  std::unordered_set<sourcemeta::core::JSON,
                     sourcemeta::core::HashJSON<sourcemeta::core::JSON>>
      value;
  value.insert(sourcemeta::core::JSON{static_cast<std::int64_t>(1000)});
  value.insert(sourcemeta::core::JSON{1001.0});
  value.insert(sourcemeta::core::JSON{sourcemeta::core::Decimal{"1002"}});
  EXPECT_EQ(value.size(), 3);
  EXPECT_TRUE(
      value.contains(sourcemeta::core::JSON{static_cast<std::int64_t>(1000)}));
  EXPECT_TRUE(value.contains(sourcemeta::core::JSON{1001.0}));
  EXPECT_TRUE(value.contains(
      sourcemeta::core::JSON{sourcemeta::core::Decimal{"1002"}}));
}

// A map keyed by JSON must treat equal numbers across representations as one
// key
TEST(unordered_map_deduplicates_equal_number_keys) {
  std::unordered_map<sourcemeta::core::JSON, int,
                     sourcemeta::core::HashJSON<sourcemeta::core::JSON>>
      value;
  value.emplace(sourcemeta::core::JSON{static_cast<std::int64_t>(1000)}, 1);
  value.emplace(sourcemeta::core::JSON{1000.0}, 2);
  value.emplace(sourcemeta::core::JSON{sourcemeta::core::Decimal{"1000"}}, 3);
  EXPECT_EQ(value.size(), 1);
  // The first of the three took the key, so the two after it changed nothing
  EXPECT_EQ(value.at(sourcemeta::core::JSON{static_cast<std::int64_t>(1000)}),
            1);
  EXPECT_EQ(value.at(sourcemeta::core::JSON{1000.0}), 1);
  EXPECT_EQ(value.at(sourcemeta::core::JSON{sourcemeta::core::Decimal{"1000"}}),
            1);
}

TEST(unordered_map_finds_equal_number_key_across_representations) {
  std::unordered_map<sourcemeta::core::JSON, int,
                     sourcemeta::core::HashJSON<sourcemeta::core::JSON>>
      value;
  value.emplace(sourcemeta::core::JSON{static_cast<std::int64_t>(1000)}, 42);
  EXPECT_TRUE(value.contains(sourcemeta::core::JSON{1000.0}));
  EXPECT_TRUE(value.contains(
      sourcemeta::core::JSON{sourcemeta::core::Decimal{"1000"}}));
  EXPECT_EQ(value.at(sourcemeta::core::JSON{1000.0}), 42);
  EXPECT_EQ(value.at(sourcemeta::core::JSON{sourcemeta::core::Decimal{"1000"}}),
            42);
}

TEST(unordered_map_keeps_distinct_number_keys_separate) {
  std::unordered_map<sourcemeta::core::JSON, int,
                     sourcemeta::core::HashJSON<sourcemeta::core::JSON>>
      value;
  value.emplace(sourcemeta::core::JSON{static_cast<std::int64_t>(1000)}, 1);
  value.emplace(sourcemeta::core::JSON{1001.0}, 2);
  EXPECT_EQ(value.size(), 2);
  EXPECT_EQ(value.at(sourcemeta::core::JSON{static_cast<std::int64_t>(1000)}),
            1);
  EXPECT_EQ(value.at(sourcemeta::core::JSON{1001.0}), 2);
}

// Equal values must hash equally, otherwise hash-based containers and the hash
// prefilter in equality checks would treat them as different
TEST(equal_integral_number_representations_hash_equally) {
  const sourcemeta::core::JSON as_integer{static_cast<std::int64_t>(1000)};
  const sourcemeta::core::JSON as_real{1000.0};
  const sourcemeta::core::JSON as_decimal{sourcemeta::core::Decimal{"1000"}};
  EXPECT_EQ(as_integer, as_real);
  EXPECT_EQ(as_integer, as_decimal);
  EXPECT_EQ(as_real, as_decimal);
  EXPECT_EQ(as_integer.fast_hash(), as_real.fast_hash());
  EXPECT_EQ(as_integer.fast_hash(), as_decimal.fast_hash());
  EXPECT_EQ(as_real.fast_hash(), as_decimal.fast_hash());
}

TEST(equal_zero_representations_hash_equally) {
  const sourcemeta::core::JSON as_integer{static_cast<std::int64_t>(0)};
  const sourcemeta::core::JSON as_real{0.0};
  const sourcemeta::core::JSON as_decimal{sourcemeta::core::Decimal{"0"}};
  EXPECT_EQ(as_integer, as_real);
  EXPECT_EQ(as_integer, as_decimal);
  EXPECT_EQ(as_real, as_decimal);
  EXPECT_EQ(as_integer.fast_hash(), as_real.fast_hash());
  EXPECT_EQ(as_integer.fast_hash(), as_decimal.fast_hash());
  EXPECT_EQ(as_real.fast_hash(), as_decimal.fast_hash());
}

TEST(equal_negative_integral_representations_hash_equally) {
  const sourcemeta::core::JSON as_integer{static_cast<std::int64_t>(-1000)};
  const sourcemeta::core::JSON as_real{-1000.0};
  const sourcemeta::core::JSON as_decimal{sourcemeta::core::Decimal{"-1000"}};
  EXPECT_EQ(as_integer, as_real);
  EXPECT_EQ(as_integer, as_decimal);
  EXPECT_EQ(as_real, as_decimal);
  EXPECT_EQ(as_integer.fast_hash(), as_real.fast_hash());
  EXPECT_EQ(as_integer.fast_hash(), as_decimal.fast_hash());
  EXPECT_EQ(as_real.fast_hash(), as_decimal.fast_hash());
}

// A power of two that is exactly representable as a real, so the integer and
// real forms are genuinely equal and must hash equally
TEST(equal_large_integral_representations_hash_equally) {
  const sourcemeta::core::JSON as_integer{
      static_cast<std::int64_t>(4503599627370496)};
  const sourcemeta::core::JSON as_real{4503599627370496.0};
  const sourcemeta::core::JSON as_decimal{
      sourcemeta::core::Decimal{"4503599627370496"}};
  EXPECT_EQ(as_integer, as_real);
  EXPECT_EQ(as_integer, as_decimal);
  EXPECT_EQ(as_real, as_decimal);
  EXPECT_EQ(as_integer.fast_hash(), as_real.fast_hash());
  EXPECT_EQ(as_integer.fast_hash(), as_decimal.fast_hash());
  EXPECT_EQ(as_real.fast_hash(), as_decimal.fast_hash());
}

TEST(equal_fractional_representations_hash_equally) {
  const sourcemeta::core::JSON as_real{0.25};
  const sourcemeta::core::JSON as_decimal{sourcemeta::core::Decimal{"0.25"}};
  EXPECT_EQ(as_real, as_decimal);
  EXPECT_EQ(as_real.fast_hash(), as_decimal.fast_hash());
}

// Values that are not equal are free to hash apart and must never compare equal
TEST(distinct_numbers_are_not_equal_across_representations) {
  const sourcemeta::core::JSON integer_thousand{
      static_cast<std::int64_t>(1000)};
  const sourcemeta::core::JSON real_thousand_and_one{1001.0};
  const sourcemeta::core::JSON decimal_thousand_and_two{
      sourcemeta::core::Decimal{"1002"}};
  EXPECT_FALSE(integer_thousand == real_thousand_and_one);
  EXPECT_FALSE(integer_thousand == decimal_thousand_and_two);
  EXPECT_FALSE(real_thousand_and_one == decimal_thousand_and_two);
}

TEST(unordered_set_with_reference_wrapper) {
  const sourcemeta::core::JSON foo{"foo"};
  const sourcemeta::core::JSON bar{"bar"};
  const sourcemeta::core::JSON baz{"baz"};
  const sourcemeta::core::JSON bar_duplicate{"bar"};

  std::unordered_set<std::reference_wrapper<const sourcemeta::core::JSON>,
                     sourcemeta::core::HashJSON<
                         std::reference_wrapper<const sourcemeta::core::JSON>>,
                     sourcemeta::core::EqualJSON<
                         std::reference_wrapper<const sourcemeta::core::JSON>>>
      value;
  value.insert(std::cref(foo));
  value.insert(std::cref(bar));
  value.insert(std::cref(baz));
  value.insert(std::cref(bar_duplicate));

  EXPECT_EQ(value.size(), 3);
  EXPECT_TRUE(value.contains(std::cref(foo)));
  EXPECT_TRUE(value.contains(std::cref(bar)));
  EXPECT_TRUE(value.contains(std::cref(baz)));
  EXPECT_TRUE(value.contains(std::cref(bar_duplicate)));
}

TEST(unordered_map_with_reference_wrapper) {
  const sourcemeta::core::JSON foo{"foo"};
  const sourcemeta::core::JSON bar{"bar"};
  const sourcemeta::core::JSON bar_duplicate{"bar"};

  std::unordered_map<std::reference_wrapper<const sourcemeta::core::JSON>,
                     std::size_t,
                     sourcemeta::core::HashJSON<
                         std::reference_wrapper<const sourcemeta::core::JSON>>,
                     sourcemeta::core::EqualJSON<
                         std::reference_wrapper<const sourcemeta::core::JSON>>>
      value;
  value.emplace(std::cref(foo), 1);
  value.emplace(std::cref(bar), 2);
  value.emplace(std::cref(bar_duplicate), 3);

  EXPECT_EQ(value.size(), 2);
  EXPECT_EQ(value.at(std::cref(foo)), 1);
  EXPECT_EQ(value.at(std::cref(bar)), 2);
  EXPECT_EQ(value.at(std::cref(bar_duplicate)), 2);
}

TEST(destructs_deeply_nested_array_without_stack_overflow) {
  constexpr std::size_t DEPTH{100000};
  std::string deep;
  deep.reserve((DEPTH * 2) + 1);
  deep.append(DEPTH, '[');
  deep.push_back('0');
  deep.append(DEPTH, ']');
  auto document = sourcemeta::core::parse_json(deep);
  EXPECT_TRUE(document.is_array());
}

TEST(destructs_deeply_nested_object_without_stack_overflow) {
  constexpr std::size_t DEPTH{100000};
  std::string deep;
  deep.reserve((DEPTH * 6) + 1 + DEPTH);
  for (std::size_t index = 0; index < DEPTH; ++index) {
    deep.append("{\"x\":");
  }
  deep.push_back('0');
  deep.append(DEPTH, '}');
  auto document = sourcemeta::core::parse_json(deep);
  EXPECT_TRUE(document.is_object());
}

TEST(copies_deeply_nested_array_without_stack_overflow) {
  constexpr std::size_t DEPTH{100000};
  std::string deep;
  deep.reserve((DEPTH * 2) + 1);
  deep.append(DEPTH, '[');
  deep.push_back('0');
  deep.append(DEPTH, ']');
  auto document = sourcemeta::core::parse_json(deep);
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
  const auto copy = document;
  EXPECT_TRUE(copy.is_array());
}

TEST(copies_deeply_nested_object_without_stack_overflow) {
  constexpr std::size_t DEPTH{100000};
  std::string deep;
  deep.reserve((DEPTH * 6) + 1 + DEPTH);
  for (std::size_t index = 0; index < DEPTH; ++index) {
    deep.append("{\"x\":");
  }
  deep.push_back('0');
  deep.append(DEPTH, '}');
  auto document = sourcemeta::core::parse_json(deep);
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
  const auto copy = document;
  EXPECT_TRUE(copy.is_object());
}

TEST(copy_assigns_deeply_nested_array_without_stack_overflow) {
  constexpr std::size_t DEPTH{100000};
  std::string deep;
  deep.reserve((DEPTH * 2) + 1);
  deep.append(DEPTH, '[');
  deep.push_back('0');
  deep.append(DEPTH, ']');
  const auto source = sourcemeta::core::parse_json(deep);
  auto target = sourcemeta::core::parse_json(deep);
  target = source;
  EXPECT_TRUE(target.is_array());
  EXPECT_TRUE(source.is_array());
}

TEST(copy_assigns_deeply_nested_object_without_stack_overflow) {
  constexpr std::size_t DEPTH{100000};
  std::string deep;
  deep.reserve((DEPTH * 6) + 1 + DEPTH);
  for (std::size_t index = 0; index < DEPTH; ++index) {
    deep.append("{\"x\":");
  }
  deep.push_back('0');
  deep.append(DEPTH, '}');
  const auto source = sourcemeta::core::parse_json(deep);
  auto target = sourcemeta::core::parse_json(deep);
  target = source;
  EXPECT_TRUE(target.is_object());
  EXPECT_TRUE(source.is_object());
}

TEST(move_assigns_deeply_nested_array_without_stack_overflow) {
  constexpr std::size_t DEPTH{100000};
  std::string deep;
  deep.reserve((DEPTH * 2) + 1);
  deep.append(DEPTH, '[');
  deep.push_back('0');
  deep.append(DEPTH, ']');
  auto source = sourcemeta::core::parse_json(deep);
  auto target = sourcemeta::core::parse_json(deep);
  target = std::move(source);
  EXPECT_TRUE(target.is_array());
}

TEST(move_assigns_deeply_nested_object_without_stack_overflow) {
  constexpr std::size_t DEPTH{100000};
  std::string deep;
  deep.reserve((DEPTH * 6) + 1 + DEPTH);
  for (std::size_t index = 0; index < DEPTH; ++index) {
    deep.append("{\"x\":");
  }
  deep.push_back('0');
  deep.append(DEPTH, '}');
  auto source = sourcemeta::core::parse_json(deep);
  auto target = sourcemeta::core::parse_json(deep);
  target = std::move(source);
  EXPECT_TRUE(target.is_object());
}

TEST(direct_list_inits_deeply_nested_array_without_stack_overflow) {
  // On GCC and MSVC, JSON x{other} selects JSON(initializer_list<JSON>) whose
  // single-element workaround invokes operator=(const JSON&)
  constexpr std::size_t DEPTH{100000};
  std::string deep;
  deep.reserve((DEPTH * 2) + 1);
  deep.append(DEPTH, '[');
  deep.push_back('0');
  deep.append(DEPTH, ']');
  auto source = sourcemeta::core::parse_json(deep);
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
  const sourcemeta::core::JSON copy{source};
  EXPECT_TRUE(copy.is_array());
}

TEST(boolean_ordering) {
  EXPECT_LT(sourcemeta::core::JSON{false}, sourcemeta::core::JSON{true});
  EXPECT_FALSE(sourcemeta::core::JSON{true} < sourcemeta::core::JSON{false});
}

TEST(object_ordering) {
  const auto left{sourcemeta::core::parse_json(R"JSON({ "a": 1 })JSON")};
  const auto right{sourcemeta::core::parse_json(R"JSON({ "b": 2 })JSON")};
  EXPECT_LT(left, right);
  EXPECT_FALSE(right < left);
}

TEST(array_is_not_positive) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ 1 ])JSON")};
  EXPECT_FALSE(document.is_positive());
}

TEST(copy_assign_integer_over_object) {
  auto document{sourcemeta::core::parse_json(R"JSON({ "a": 1 })JSON")};
  const sourcemeta::core::JSON other{42};
  document = other;
  EXPECT_TRUE(document.is_integer());
  EXPECT_EQ(document.to_integer(), 42);
}

TEST(copy_assign_real_over_object) {
  auto document{sourcemeta::core::parse_json(R"JSON({ "a": 1 })JSON")};
  const sourcemeta::core::JSON other{1.5};
  document = other;
  EXPECT_TRUE(document.is_real());
  EXPECT_EQ(document.to_real(), 1.5);
}

TEST(copy_assign_string_over_object) {
  auto document{sourcemeta::core::parse_json(R"JSON({ "a": 1 })JSON")};
  const sourcemeta::core::JSON other{"hello"};
  document = other;
  EXPECT_TRUE(document.is_string());
  EXPECT_EQ(document.to_string(), "hello");
}

TEST(copy_assign_decimal_over_object) {
  auto document{sourcemeta::core::parse_json(R"JSON({ "a": 1 })JSON")};
  const auto other{sourcemeta::core::parse_json("3.14159265358979323846")};
  EXPECT_TRUE(other.is_decimal());
  document = other;
  EXPECT_TRUE(document.is_decimal());
  EXPECT_EQ(document, other);
}

TEST(deep_copy_of_a_nested_object) {
  const auto document{sourcemeta::core::parse_json(
      R"JSON([ { "a": { "b": [ 1, 2 ] } }, 3 ])JSON")};
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
  const sourcemeta::core::JSON copy{document};
  EXPECT_EQ(copy, document);
  EXPECT_EQ(copy.at(0).at("a").at("b").at(1).to_integer(), 2);
}

TEST(add_integer_overflow_promotes_to_decimal) {
  const sourcemeta::core::JSON left{std::numeric_limits<std::int64_t>::min()};
  const sourcemeta::core::JSON right{-1};
  const auto result{left + right};
  EXPECT_TRUE(result.is_decimal());
  EXPECT_EQ(result.to_decimal().to_string(), "-9223372036854775809");
}

TEST(subtract_integer_overflow_promotes_to_decimal) {
  const sourcemeta::core::JSON left{std::numeric_limits<std::int64_t>::max()};
  const sourcemeta::core::JSON right{-1};
  const auto result{left - right};
  EXPECT_TRUE(result.is_decimal());
  EXPECT_EQ(result.to_decimal().to_string(), "9223372036854775808");
}

TEST(copy_self_assignment) {
  sourcemeta::core::JSON value{
      sourcemeta::core::parse_json(R"JSON({ "a": [ 1, 2 ] })JSON")};
  const sourcemeta::core::JSON &alias{value};
  value = alias;
  EXPECT_EQ(value,
            sourcemeta::core::parse_json(R"JSON({ "a": [ 1, 2 ] })JSON"));
}

TEST(move_self_assignment) {
  sourcemeta::core::JSON value{
      sourcemeta::core::parse_json(R"JSON({ "a": [ 1, 2 ] })JSON")};
  // Route through a reference so the compiler cannot statically flag the
  // self-move, while the runtime self-assignment branch is still exercised
  sourcemeta::core::JSON &alias{value};
  value = std::move(alias);
  EXPECT_EQ(value,
            sourcemeta::core::parse_json(R"JSON({ "a": [ 1, 2 ] })JSON"));
}

TEST(null_less_than_null_is_false) {
  EXPECT_FALSE(sourcemeta::core::JSON{nullptr} <
               sourcemeta::core::JSON{nullptr});
}

TEST(real_below_int64_range_throws_on_as_integer) {
  const sourcemeta::core::JSON value{-1e300};
  EXPECT_THROW(value.as_integer(), sourcemeta::core::JSONIntegerRangeError,
               "The real number does not fit in a 64-bit integer");
}

TEST(empty_on_string_returns_false) {
  const sourcemeta::core::JSON value{"abc"};
  EXPECT_FALSE(value.empty());
}

TEST(fast_hash_of_real_below_int64_range) {
  const sourcemeta::core::JSON value{-1e300};
  // A real outside the int64 range falls back to the real type hash
  EXPECT_EQ(value.fast_hash(), 5);
}

TEST(fast_hash_of_real_above_int64_range) {
  const sourcemeta::core::JSON value{1e300};
  EXPECT_EQ(value.fast_hash(), 5);
}

TEST(merge_object_key_over_non_object_source) {
  auto target{sourcemeta::core::parse_json(R"JSON({ "k": { "x": 1 } })JSON")};
  const auto source{sourcemeta::core::parse_json(R"JSON({ "k": 2 })JSON")};
  target.merge(source.as_object());
  EXPECT_EQ(target.at("k").to_integer(), 2);
}
