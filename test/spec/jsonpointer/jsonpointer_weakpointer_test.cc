#include <sourcemeta/core/json.h>
#include <sourcemeta/core/jsonpointer.h>
#include <sourcemeta/core/test.h>
#include <sourcemeta/core/uri.h>

#include <functional>    // std::reference_wrapper, std::cref
#include <string>        // std::string
#include <string_view>   // std::string_view
#include <type_traits>   // std::is_*_v
#include <unordered_map> // std::unordered_map
#include <unordered_set> // std::unordered_set

// A weak pointer refers to these by address, so they need real storage
// NOLINTBEGIN(cert-err58-cpp,bugprone-throwing-static-initialization)
static const std::string FOO = "foo";
static const std::string BAR = "bar";
static const std::string BAZ = "baz";
static const std::string QUX = "qux";

// NOLINTEND(cert-err58-cpp,bugprone-throwing-static-initialization)

TEST(general_traits) {
  EXPECT_TRUE(std::is_default_constructible_v<sourcemeta::core::WeakPointer>);
  EXPECT_TRUE(
      std::is_nothrow_default_constructible_v<sourcemeta::core::WeakPointer>);
  EXPECT_TRUE(std::is_destructible_v<sourcemeta::core::WeakPointer>);
  EXPECT_TRUE(std::is_nothrow_destructible_v<sourcemeta::core::WeakPointer>);
}

TEST(copy_traits) {
  EXPECT_TRUE(std::is_copy_assignable_v<sourcemeta::core::WeakPointer>);
  EXPECT_TRUE(std::is_copy_constructible_v<sourcemeta::core::WeakPointer>);
  EXPECT_FALSE(
      std::is_nothrow_copy_assignable_v<sourcemeta::core::WeakPointer>);
  EXPECT_FALSE(
      std::is_nothrow_copy_constructible_v<sourcemeta::core::WeakPointer>);
}

TEST(move_traits) {
  EXPECT_TRUE(std::is_move_assignable_v<sourcemeta::core::WeakPointer>);
  EXPECT_TRUE(std::is_move_constructible_v<sourcemeta::core::WeakPointer>);
  EXPECT_TRUE(std::is_nothrow_move_assignable_v<sourcemeta::core::WeakPointer>);
  EXPECT_TRUE(
      std::is_nothrow_move_constructible_v<sourcemeta::core::WeakPointer>);
}

TEST(empty) {
  const sourcemeta::core::WeakPointer pointer;
  EXPECT_EQ(pointer.size(), 0);
  EXPECT_TRUE(pointer.empty());
}

TEST(store_a_const_ref) {
  const sourcemeta::core::WeakPointer pointer{std::cref(FOO)};

  EXPECT_EQ(pointer.size(), 1);
  EXPECT_FALSE(pointer.empty());
  EXPECT_TRUE(pointer.at(0).is_property());
  EXPECT_EQ(pointer.at(0).to_property(), FOO);
}

TEST(one_fragment_back) {
  const sourcemeta::core::WeakPointer pointer{std::cref(FOO)};

  EXPECT_EQ(pointer.size(), 1);
  EXPECT_TRUE(pointer.back().is_property());
  EXPECT_EQ(pointer.back().to_property(), FOO);
}

TEST(multiple_fragments_mixed) {
  const sourcemeta::core::WeakPointer pointer{std::cref(FOO), 2,
                                              std::cref(BAR)};
  EXPECT_EQ(pointer.size(), 3);
  EXPECT_FALSE(pointer.empty());
  EXPECT_TRUE(pointer.at(0).is_property());
  EXPECT_TRUE(pointer.at(1).is_index());
  EXPECT_TRUE(pointer.at(2).is_property());
  EXPECT_EQ(pointer.at(0).to_property(), FOO);
  EXPECT_EQ(pointer.at(1).to_index(), 2);
  EXPECT_EQ(pointer.at(2).to_property(), BAR);
}

TEST(multiple_fragments_back) {
  const sourcemeta::core::WeakPointer pointer{std::cref(FOO), 2,
                                              std::cref(BAR)};
  EXPECT_TRUE(pointer.back().is_property());
  EXPECT_EQ(pointer.back().to_property(), BAR);
}

TEST(build_with_emplace_back) {
  sourcemeta::core::WeakPointer pointer;
  EXPECT_EQ(pointer.size(), 0);
  auto &result_1{pointer.emplace_back(std::cref(FOO))};
  EXPECT_TRUE(result_1.is_property());
  EXPECT_EQ(result_1.to_property(), FOO);

  auto &result_2{pointer.emplace_back(1)};
  EXPECT_TRUE(result_2.is_index());
  EXPECT_EQ(result_2.to_index(), 1);

  EXPECT_EQ(pointer.size(), 2);
  EXPECT_TRUE(pointer.at(0).is_property());
  EXPECT_TRUE(pointer.at(1).is_index());
  EXPECT_EQ(pointer.at(0).to_property(), FOO);
  EXPECT_EQ(pointer.at(1).to_index(), 1);
}

TEST(equality_empty) {
  const sourcemeta::core::WeakPointer pointer_1;
  const sourcemeta::core::WeakPointer pointer_2;
  EXPECT_EQ(pointer_1, pointer_2);
}

TEST(equality_true) {
  const sourcemeta::core::WeakPointer pointer_1{std::cref(FOO), 1,
                                                std::cref(BAR)};
  const sourcemeta::core::WeakPointer pointer_2{std::cref(FOO), 1,
                                                std::cref(BAR)};
  EXPECT_EQ(pointer_1, pointer_2);
}

TEST(equality_false) {
  const sourcemeta::core::WeakPointer pointer_1{std::cref(FOO), 1,
                                                std::cref(BAR)};
  const sourcemeta::core::WeakPointer pointer_2{std::cref(FOO), 3,
                                                std::cref(BAR)};
  EXPECT_FALSE(pointer_1 == pointer_2);
}

TEST(pop_back_non_empty) {
  sourcemeta::core::WeakPointer pointer{std::cref(FOO), std::cref(BAR)};

  pointer.pop_back();
  EXPECT_EQ(pointer.size(), 1);
  EXPECT_TRUE(pointer.at(0).is_property());
  EXPECT_EQ(pointer.at(0).to_property(), "foo");
}

TEST(ordering_less_than) {
  const sourcemeta::core::WeakPointer pointer_1{std::cref(FOO), std::cref(BAR)};
  const sourcemeta::core::WeakPointer pointer_2{std::cref(FOO)};
  const sourcemeta::core::WeakPointer pointer_3{std::cref(BAZ)};
  EXPECT_TRUE(pointer_2 < pointer_1);
  EXPECT_TRUE(pointer_3 < pointer_1);
  EXPECT_TRUE(pointer_3 < pointer_2);
}

TEST(pop_back_zero_empty) {
  sourcemeta::core::WeakPointer pointer{};
  pointer.pop_back(0);
  EXPECT_EQ(pointer.size(), 0);
}

TEST(pop_back_many_subset) {
  sourcemeta::core::WeakPointer pointer{std::cref(FOO), std::cref(BAR),
                                        std::cref(BAZ)};
  pointer.pop_back(2);
  EXPECT_EQ(pointer.size(), 1);
  EXPECT_TRUE(pointer.at(0).is_property());
  EXPECT_EQ(pointer.at(0).to_property(), "foo");
}

TEST(pop_back_many_all) {
  sourcemeta::core::WeakPointer pointer{std::cref(FOO), std::cref(BAR),
                                        std::cref(BAZ)};
  pointer.pop_back(3);
  EXPECT_EQ(pointer.size(), 0);
}

TEST(push_back_pointer_copy) {
  sourcemeta::core::WeakPointer pointer{std::cref(FOO), std::cref(BAR)};
  const sourcemeta::core::WeakPointer other{std::cref(BAZ), std::cref(QUX)};
  pointer.push_back(other);
  EXPECT_EQ(pointer.size(), 4);
  EXPECT_TRUE(pointer.at(0).is_property());
  EXPECT_EQ(pointer.at(0).to_property(), "foo");
  EXPECT_TRUE(pointer.at(1).is_property());
  EXPECT_EQ(pointer.at(1).to_property(), "bar");
  EXPECT_TRUE(pointer.at(2).is_property());
  EXPECT_EQ(pointer.at(2).to_property(), "baz");
  EXPECT_TRUE(pointer.at(3).is_property());
  EXPECT_EQ(pointer.at(3).to_property(), "qux");
}

TEST(push_back_pointer_move) {
  sourcemeta::core::WeakPointer pointer{std::cref(FOO), std::cref(BAR)};
  sourcemeta::core::WeakPointer other{std::cref(BAZ), std::cref(QUX)};

  pointer.push_back(std::move(other));
  EXPECT_EQ(pointer.size(), 4);
  EXPECT_TRUE(pointer.at(0).is_property());
  EXPECT_EQ(pointer.at(0).to_property(), "foo");
  EXPECT_TRUE(pointer.at(1).is_property());
  EXPECT_EQ(pointer.at(1).to_property(), "bar");
  EXPECT_TRUE(pointer.at(2).is_property());
  EXPECT_EQ(pointer.at(2).to_property(), "baz");
  EXPECT_TRUE(pointer.at(3).is_property());
  EXPECT_EQ(pointer.at(3).to_property(), "qux");

  // TODO: we should assert that other has been moved
}

TEST(push_back_empty_rvalue_pointer_is_noop) {
  sourcemeta::core::WeakPointer pointer{std::cref(FOO)};
  pointer.push_back(sourcemeta::core::WeakPointer{});
  EXPECT_EQ(pointer.size(), 1);
  EXPECT_TRUE(pointer.at(0).is_property());
  EXPECT_EQ(pointer.at(0).to_property(), "foo");
}

TEST(push_back_single_token_rvalue_pointer) {
  sourcemeta::core::WeakPointer pointer{std::cref(FOO)};
  pointer.push_back(sourcemeta::core::WeakPointer{std::cref(BAR)});
  EXPECT_EQ(pointer.size(), 2);
  EXPECT_TRUE(pointer.at(0).is_property());
  EXPECT_EQ(pointer.at(0).to_property(), "foo");
  EXPECT_TRUE(pointer.at(1).is_property());
  EXPECT_EQ(pointer.at(1).to_property(), "bar");
}

TEST(initial_with_one_token) {
  const sourcemeta::core::WeakPointer pointer{std::cref(FOO)};
  const sourcemeta::core::WeakPointer result{pointer.initial()};
  EXPECT_EQ(result.size(), 0);
}

TEST(initial_with_two_tokens) {
  sourcemeta::core::WeakPointer pointer{std::cref(FOO), std::cref(BAR)};
  const sourcemeta::core::WeakPointer result{pointer.initial()};
  EXPECT_EQ(result.size(), 1);
  EXPECT_TRUE(pointer.at(0).is_property());
  EXPECT_EQ(pointer.at(0).to_property(), "foo");
}

TEST(initial_with_three_tokens) {
  sourcemeta::core::WeakPointer pointer{std::cref(FOO), std::cref(BAR),
                                        std::cref(BAZ)};
  const sourcemeta::core::WeakPointer result{pointer.initial()};
  EXPECT_EQ(result.size(), 2);
  EXPECT_TRUE(pointer.at(0).is_property());
  EXPECT_EQ(pointer.at(0).to_property(), "foo");
  EXPECT_TRUE(pointer.at(1).is_property());
  EXPECT_EQ(pointer.at(1).to_property(), "bar");
}

TEST(push_back_property_copy) {
  sourcemeta::core::WeakPointer pointer{std::cref(FOO)};
  const sourcemeta::core::WeakPointer other{std::cref(BAR)};
  pointer.push_back(other.back().to_property());
  EXPECT_EQ(pointer.size(), 2);
  EXPECT_TRUE(pointer.at(0).is_property());
  EXPECT_EQ(pointer.at(0).to_property(), "foo");
  EXPECT_TRUE(pointer.at(1).is_property());
  EXPECT_EQ(pointer.at(1).to_property(), "bar");
}

TEST(push_back_property_move) {
  sourcemeta::core::WeakPointer pointer{std::cref(FOO)};
  pointer.push_back(std::cref(BAR));
  EXPECT_EQ(pointer.size(), 2);
  EXPECT_TRUE(pointer.at(0).is_property());
  EXPECT_EQ(pointer.at(0).to_property(), "foo");
  EXPECT_TRUE(pointer.at(1).is_property());
  EXPECT_EQ(pointer.at(1).to_property(), "bar");
}

TEST(push_back_index_copy) {
  sourcemeta::core::WeakPointer pointer{std::cref(FOO)};
  const sourcemeta::core::WeakPointer other{0};
  pointer.push_back(other.back().to_index());
  EXPECT_EQ(pointer.size(), 2);
  EXPECT_TRUE(pointer.at(0).is_property());
  EXPECT_EQ(pointer.at(0).to_property(), "foo");
  EXPECT_TRUE(pointer.at(1).is_index());
  EXPECT_EQ(pointer.at(1).to_index(), 0);
}

TEST(push_back_index_move) {
  sourcemeta::core::WeakPointer pointer{std::cref(FOO)};
  pointer.push_back(0);
  EXPECT_EQ(pointer.size(), 2);
  EXPECT_TRUE(pointer.at(0).is_property());
  EXPECT_EQ(pointer.at(0).to_property(), "foo");
  EXPECT_TRUE(pointer.at(1).is_index());
  EXPECT_EQ(pointer.at(1).to_index(), 0);
}

TEST(push_back_pointer) {
  const sourcemeta::core::Pointer pointer{BAR, BAZ};
  sourcemeta::core::WeakPointer destination{std::cref(FOO)};
  destination.push_back(pointer);
  EXPECT_EQ(destination.size(), 3);
  EXPECT_TRUE(destination.at(0).is_property());
  EXPECT_EQ(destination.at(0).to_property(), "foo");
  EXPECT_TRUE(destination.at(1).is_property());
  EXPECT_EQ(destination.at(1).to_property(), "bar");
  EXPECT_TRUE(destination.at(2).is_property());
  EXPECT_EQ(destination.at(2).to_property(), "baz");
}

TEST(try_get_complex_true) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "foo": {
      "bar": [ 1, 2, { "baz": "qux" } ]
    }
  })JSON")};

  const sourcemeta::core::WeakPointer pointer{std::cref(FOO), std::cref(BAR), 2,
                                              std::cref(BAZ)};

  const auto *const result{sourcemeta::core::try_get(document, pointer)};
  EXPECT_TRUE(result);
  EXPECT_EQ(*result, document.at("foo").at("bar").at(2).at("baz"));
}

TEST(try_get_complex_false) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "foo": {
      "bar": [ 1, 2, { "baz": "qux" } ]
    }
  })JSON")};

  const sourcemeta::core::WeakPointer pointer{std::cref(FOO), 2,
                                              std::cref(BAZ)};

  const auto *const result{sourcemeta::core::try_get(document, pointer)};
  EXPECT_FALSE(result);
}

TEST(try_get_property_against_an_array) {
  const auto document{sourcemeta::core::parse_json(R"JSON([ 1, 2 ])JSON")};

  const sourcemeta::core::WeakPointer pointer{std::cref(FOO)};

  const auto *const result{sourcemeta::core::try_get(document, pointer)};
  EXPECT_FALSE(result);
}

TEST(try_get_property_that_the_object_does_not_define) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "foo": 1
  })JSON")};

  const sourcemeta::core::WeakPointer pointer{std::cref(QUX)};

  const auto *const result{sourcemeta::core::try_get(document, pointer)};
  EXPECT_FALSE(result);
}

TEST(try_get_index_against_a_scalar) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "foo": 5
  })JSON")};

  const sourcemeta::core::WeakPointer pointer{std::cref(FOO), 1};

  const auto *const result{sourcemeta::core::try_get(document, pointer)};
  EXPECT_FALSE(result);
}

TEST(try_get_index_past_the_end_of_an_array) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "foo": [ 1, 2 ]
  })JSON")};

  const sourcemeta::core::WeakPointer pointer{std::cref(FOO), 5};

  const auto *const result{sourcemeta::core::try_get(document, pointer)};
  EXPECT_FALSE(result);
}

TEST(get_mutable_empty_pointer) {
  auto document{sourcemeta::core::parse_json(R"JSON({
    "foo": { "bar": 1 }
  })JSON")};

  const sourcemeta::core::WeakPointer pointer;
  sourcemeta::core::JSON &result{sourcemeta::core::get(document, pointer)};
  EXPECT_TRUE(result.is_object());
  EXPECT_TRUE(result.defines("foo"));
}

TEST(get_mutable_nested) {
  auto document{sourcemeta::core::parse_json(R"JSON({
    "foo": {
      "bar": [ 1, 2, { "baz": "qux" } ]
    }
  })JSON")};

  const sourcemeta::core::WeakPointer pointer{std::cref(FOO), std::cref(BAR), 2,
                                              std::cref(BAZ)};
  sourcemeta::core::JSON &result{sourcemeta::core::get(document, pointer)};
  EXPECT_TRUE(result.is_string());
  EXPECT_EQ(result.to_string(), "qux");

  // Verify we can modify through the reference
  result = sourcemeta::core::JSON{"modified"};
  EXPECT_EQ(document.at("foo").at("bar").at(2).at("baz").to_string(),
            "modified");
}

TEST(get_mutable_from_pointer_conversion) {
  auto document{sourcemeta::core::parse_json(R"JSON({
    "foo": { "bar": 1 }
  })JSON")};

  const sourcemeta::core::Pointer pointer{"foo", "bar"};
  sourcemeta::core::JSON &result{sourcemeta::core::get(
      document, sourcemeta::core::to_weak_pointer(pointer))};
  EXPECT_TRUE(result.is_integer());
  EXPECT_EQ(result.to_integer(), 1);

  // Verify we can modify through the reference
  result = sourcemeta::core::JSON{42};
  EXPECT_EQ(document.at("foo").at("bar").to_integer(), 42);
}

TEST(to_pointer) {
  const sourcemeta::core::WeakPointer weak{std::cref(FOO), 0};
  const sourcemeta::core::Pointer pointer{sourcemeta::core::to_pointer(weak)};

  EXPECT_EQ(weak.size(), 2);
  EXPECT_TRUE(weak.at(0).is_property());
  EXPECT_EQ(weak.at(0).to_property(), "foo");
  EXPECT_TRUE(weak.at(1).is_index());
  EXPECT_EQ(weak.at(1).to_index(), 0);

  EXPECT_EQ(pointer.size(), 2);
  EXPECT_TRUE(pointer.at(0).is_property());
  EXPECT_EQ(pointer.at(0).to_property(), "foo");
  EXPECT_TRUE(pointer.at(1).is_index());
  EXPECT_EQ(pointer.at(1).to_index(), 0);
}

TEST(to_weak_pointer) {
  const sourcemeta::core::Pointer pointer{"foo", 1, "baz"};
  const auto result{sourcemeta::core::to_weak_pointer(pointer)};
  EXPECT_EQ(result.size(), 3);

  EXPECT_TRUE(result.at(0).is_property());
  EXPECT_EQ(result.at(0).to_property(), "foo");

  EXPECT_TRUE(result.at(1).is_index());
  EXPECT_EQ(result.at(1).to_index(), 1);

  EXPECT_TRUE(result.at(2).is_property());
  EXPECT_EQ(result.at(2).to_property(), "baz");
}

TEST(hash_unordered_set) {
  std::unordered_set<sourcemeta::core::WeakPointer,
                     sourcemeta::core::WeakPointer::Hasher>
      set;

  // Test empty pointer
  const sourcemeta::core::WeakPointer empty{};
  // Test single token
  const sourcemeta::core::WeakPointer single{std::cref(FOO)};
  // Test two tokens
  const sourcemeta::core::WeakPointer two{std::cref(FOO), std::cref(BAR)};
  // Test three or more tokens
  const sourcemeta::core::WeakPointer three{std::cref(FOO), std::cref(BAR),
                                            std::cref(BAZ)};
  const sourcemeta::core::WeakPointer four{std::cref(FOO), std::cref(BAR),
                                           std::cref(BAZ), 1};
  // Duplicate to test deduplication
  const sourcemeta::core::WeakPointer two_dup{std::cref(FOO), std::cref(BAR)};

  set.insert(empty);
  set.insert(single);
  set.insert(two);
  set.insert(three);
  set.insert(four);
  set.insert(two_dup);

  EXPECT_EQ(set.size(), 5);
  EXPECT_TRUE(set.contains(empty));
  EXPECT_TRUE(set.contains(single));
  EXPECT_TRUE(set.contains(two));
  EXPECT_TRUE(set.contains(three));
  EXPECT_TRUE(set.contains(four));
  EXPECT_TRUE(set.contains(two_dup));
}

TEST(hash_unordered_map) {
  std::unordered_map<sourcemeta::core::WeakPointer, int,
                     sourcemeta::core::WeakPointer::Hasher>
      map;

  // Test empty pointer
  const sourcemeta::core::WeakPointer empty{};
  // Test single token
  const sourcemeta::core::WeakPointer single{std::cref(FOO)};
  // Test two tokens
  const sourcemeta::core::WeakPointer two{std::cref(FOO), 0};
  // Test three or more tokens
  const sourcemeta::core::WeakPointer four{std::cref(FOO), std::cref(BAR),
                                           std::cref(BAZ), 1};

  map[empty] = 0;
  map[single] = 1;
  map[two] = 2;
  map[four] = 4;

  EXPECT_EQ(map.size(), 4);
  EXPECT_EQ(map.at(empty), 0);
  EXPECT_EQ(map.at(single), 1);
  EXPECT_EQ(map.at(two), 2);
  EXPECT_EQ(map.at(four), 4);
}

TEST(hash_empty_consistency) {
  const sourcemeta::core::WeakPointer::Hasher hasher;
  const sourcemeta::core::WeakPointer empty_1{};
  const sourcemeta::core::WeakPointer empty_2{};
  EXPECT_EQ(hasher(empty_1), hasher(empty_2));
}

TEST(hash_single_token_consistency) {
  const sourcemeta::core::WeakPointer::Hasher hasher;
  const sourcemeta::core::WeakPointer single_1{std::cref(FOO)};
  const sourcemeta::core::WeakPointer single_2{std::cref(FOO)};
  const sourcemeta::core::WeakPointer single_3{std::cref(BAR)};
  EXPECT_EQ(hasher(single_1), hasher(single_2));
  EXPECT_NE(hasher(single_1), hasher(single_3));
}

TEST(hash_two_token_consistency) {
  const sourcemeta::core::WeakPointer::Hasher hasher;
  const sourcemeta::core::WeakPointer two_1{std::cref(FOO), std::cref(BAR)};
  const sourcemeta::core::WeakPointer two_2{std::cref(FOO), std::cref(BAR)};
  const sourcemeta::core::WeakPointer two_3{std::cref(FOO), std::cref(BAZ)};
  EXPECT_EQ(hasher(two_1), hasher(two_2));
  EXPECT_NE(hasher(two_1), hasher(two_3));
}

// The hash is taken from the first, the middle and the last token, each of
// which contributes its own hash as a property and its value as an index
TEST(hash_of_indexes_only) {
  const sourcemeta::core::WeakPointer::Hasher hasher;
  const sourcemeta::core::WeakPointer indexes_1{1, 2, 3};
  const sourcemeta::core::WeakPointer indexes_2{1, 2, 3};
  const sourcemeta::core::WeakPointer indexes_3{1, 2, 4};
  EXPECT_EQ(hasher(indexes_1), hasher(indexes_2));
  EXPECT_NE(hasher(indexes_1), hasher(indexes_3));
}

TEST(hash_three_token_consistency) {
  const sourcemeta::core::WeakPointer::Hasher hasher;
  const sourcemeta::core::WeakPointer multi_1{std::cref(FOO), std::cref(BAR),
                                              1};
  const sourcemeta::core::WeakPointer multi_2{std::cref(FOO), std::cref(BAR),
                                              1};
  const sourcemeta::core::WeakPointer multi_3{std::cref(FOO), std::cref(BAZ),
                                              1};
  EXPECT_EQ(hasher(multi_1), hasher(multi_2));
  EXPECT_NE(hasher(multi_1), hasher(multi_3));
}

TEST(hash_reference_wrapper_unordered_map) {
  const sourcemeta::core::WeakPointer pointer_1{std::cref(FOO), std::cref(BAR)};
  const sourcemeta::core::WeakPointer pointer_2{std::cref(BAZ)};
  const sourcemeta::core::WeakPointer pointer_3{std::cref(FOO), std::cref(BAR),
                                                std::cref(BAZ)};

  std::unordered_map<
      std::reference_wrapper<const sourcemeta::core::WeakPointer>, int,
      sourcemeta::core::WeakPointer::Hasher,
      sourcemeta::core::WeakPointer::Comparator>
      map;

  map.emplace(std::cref(pointer_1), 1);
  map.emplace(std::cref(pointer_2), 2);
  map.emplace(std::cref(pointer_3), 3);

  EXPECT_EQ(map.size(), 3);
  EXPECT_TRUE(map.contains(pointer_1));
  EXPECT_TRUE(map.contains(pointer_2));
  EXPECT_TRUE(map.contains(pointer_3));
  EXPECT_EQ(map.at(pointer_1), 1);
  EXPECT_EQ(map.at(pointer_2), 2);
  EXPECT_EQ(map.at(pointer_3), 3);

  const sourcemeta::core::WeakPointer lookup{std::cref(FOO), std::cref(BAR)};
  EXPECT_TRUE(map.contains(lookup));
  EXPECT_EQ(map.at(lookup), 1);

  const sourcemeta::core::WeakPointer missing{std::cref(QUX)};
  EXPECT_FALSE(map.contains(missing));
}

TEST(slice_from_zero) {
  const sourcemeta::core::WeakPointer pointer{std::cref(FOO), std::cref(BAR),
                                              std::cref(BAZ)};
  const sourcemeta::core::WeakPointer result{pointer.slice(0)};
  EXPECT_EQ(result.size(), 3);
  EXPECT_TRUE(result.at(0).is_property());
  EXPECT_EQ(result.at(0).to_property(), "foo");
  EXPECT_TRUE(result.at(1).is_property());
  EXPECT_EQ(result.at(1).to_property(), "bar");
  EXPECT_TRUE(result.at(2).is_property());
  EXPECT_EQ(result.at(2).to_property(), "baz");
}

TEST(slice_from_one) {
  const sourcemeta::core::WeakPointer pointer{std::cref(FOO), std::cref(BAR),
                                              std::cref(BAZ)};
  const sourcemeta::core::WeakPointer result{pointer.slice(1)};
  EXPECT_EQ(result.size(), 2);
  EXPECT_TRUE(result.at(0).is_property());
  EXPECT_EQ(result.at(0).to_property(), "bar");
  EXPECT_TRUE(result.at(1).is_property());
  EXPECT_EQ(result.at(1).to_property(), "baz");
}

TEST(slice_from_two) {
  const sourcemeta::core::WeakPointer pointer{std::cref(FOO), std::cref(BAR),
                                              std::cref(BAZ)};
  const sourcemeta::core::WeakPointer result{pointer.slice(2)};
  EXPECT_EQ(result.size(), 1);
  EXPECT_TRUE(result.at(0).is_property());
  EXPECT_EQ(result.at(0).to_property(), "baz");
}

TEST(slice_from_end) {
  const sourcemeta::core::WeakPointer pointer{std::cref(FOO), std::cref(BAR),
                                              std::cref(BAZ)};
  const sourcemeta::core::WeakPointer result{pointer.slice(3)};
  EXPECT_EQ(result.size(), 0);
  EXPECT_TRUE(result.empty());
}

TEST(slice_empty_from_zero) {
  const sourcemeta::core::WeakPointer pointer;
  const sourcemeta::core::WeakPointer result{pointer.slice(0)};
  EXPECT_EQ(result.size(), 0);
  EXPECT_TRUE(result.empty());
}

TEST(slice_with_indices) {
  const sourcemeta::core::WeakPointer pointer{std::cref(FOO), 1, std::cref(BAR),
                                              2};
  const sourcemeta::core::WeakPointer result{pointer.slice(1)};
  EXPECT_EQ(result.size(), 3);
  EXPECT_TRUE(result.at(0).is_index());
  EXPECT_EQ(result.at(0).to_index(), 1);
  EXPECT_TRUE(result.at(1).is_property());
  EXPECT_EQ(result.at(1).to_property(), "bar");
  EXPECT_TRUE(result.at(2).is_index());
  EXPECT_EQ(result.at(2).to_index(), 2);
}

TEST(to_uri_empty) {
  const sourcemeta::core::WeakPointer pointer;
  const sourcemeta::core::URI fragment{sourcemeta::core::to_uri(pointer)};
  EXPECT_EQ(fragment.recompose(), "#");
}

TEST(with_property_tokens) {
  const sourcemeta::core::WeakPointer pointer{std::cref(FOO), std::cref(BAR),
                                              std::cref(BAZ)};
  const sourcemeta::core::URI fragment{sourcemeta::core::to_uri(pointer)};
  EXPECT_EQ(fragment.recompose(), "#/foo/bar/baz");
}

TEST(with_index_tokens) {
  const sourcemeta::core::WeakPointer pointer{0, 1, 2};
  const sourcemeta::core::URI fragment{sourcemeta::core::to_uri(pointer)};
  EXPECT_EQ(fragment.recompose(), "#/0/1/2");
}

TEST(with_mixed_tokens) {
  const sourcemeta::core::WeakPointer pointer{std::cref(FOO), 1,
                                              std::cref(BAR)};
  const sourcemeta::core::URI fragment{sourcemeta::core::to_uri(pointer)};
  EXPECT_EQ(fragment.recompose(), "#/foo/1/bar");
}

TEST(with_absolute_base_uri) {
  const sourcemeta::core::WeakPointer pointer{std::cref(FOO), std::cref(BAR)};
  const sourcemeta::core::URI base{"https://www.example.com"};
  const sourcemeta::core::URI fragment{sourcemeta::core::to_uri(pointer, base)};
  EXPECT_EQ(fragment.recompose(), "https://www.example.com/#/foo/bar");
}

TEST(with_relative_base_uri) {
  const sourcemeta::core::WeakPointer pointer{std::cref(FOO), std::cref(BAR)};
  const sourcemeta::core::URI base{"../baz"};
  const sourcemeta::core::URI fragment{sourcemeta::core::to_uri(pointer, base)};
  EXPECT_EQ(fragment.recompose(), "../baz#/foo/bar");
}

TEST(with_absolute_base_string_view) {
  const sourcemeta::core::WeakPointer pointer{std::cref(FOO), std::cref(BAR)};
  const std::string_view base{"https://www.example.com"};
  const sourcemeta::core::URI fragment{sourcemeta::core::to_uri(pointer, base)};
  EXPECT_EQ(fragment.recompose(), "https://www.example.com/#/foo/bar");
}

TEST(with_empty_base_string_view) {
  const sourcemeta::core::WeakPointer pointer{std::cref(FOO), std::cref(BAR)};
  const std::string_view base{""};
  const sourcemeta::core::URI fragment{sourcemeta::core::to_uri(pointer, base)};
  EXPECT_EQ(fragment.recompose(), "#/foo/bar");
}

TEST(with_relative_base_string_view) {
  const sourcemeta::core::WeakPointer pointer{std::cref(FOO), std::cref(BAR)};
  const std::string_view base{"../baz"};
  const sourcemeta::core::URI fragment{sourcemeta::core::to_uri(pointer, base)};
  EXPECT_EQ(fragment.recompose(), "../baz#/foo/bar");
}

TEST(single_property_token) {
  const sourcemeta::core::WeakPointer pointer{std::cref(FOO)};
  const sourcemeta::core::WeakPointer result{std::cref(FOO), std::cref(BAR)};
  EXPECT_EQ(pointer.concat(std::cref(BAR)), result);
}

TEST(single_index_token) {
  const sourcemeta::core::WeakPointer pointer{std::cref(FOO)};
  const sourcemeta::core::WeakPointer result{std::cref(FOO), 1};
  EXPECT_EQ(pointer.concat(1), result);
}

TEST(multi_property_token) {
  const sourcemeta::core::WeakPointer pointer{std::cref(FOO), std::cref(BAR)};
  const sourcemeta::core::WeakPointer result{std::cref(FOO), std::cref(BAR),
                                             std::cref(BAZ)};
  EXPECT_EQ(pointer.concat(std::cref(BAZ)), result);
}

TEST(multi_index_token) {
  const sourcemeta::core::WeakPointer pointer{std::cref(FOO), std::cref(BAR)};
  const sourcemeta::core::WeakPointer result{std::cref(FOO), std::cref(BAR), 1};
  EXPECT_EQ(pointer.concat(1), result);
}

TEST(multi_multi) {
  const sourcemeta::core::WeakPointer left{std::cref(FOO), std::cref(BAR)};
  const sourcemeta::core::WeakPointer right{std::cref(BAZ), std::cref(QUX)};
  const sourcemeta::core::WeakPointer result{std::cref(FOO), std::cref(BAR),
                                             std::cref(BAZ), std::cref(QUX)};
  EXPECT_EQ(left.concat(right), result);
}

TEST(multi_single) {
  const sourcemeta::core::WeakPointer left{std::cref(FOO), std::cref(BAR)};
  const sourcemeta::core::WeakPointer right{std::cref(BAZ)};
  const sourcemeta::core::WeakPointer result{std::cref(FOO), std::cref(BAR),
                                             std::cref(BAZ)};
  EXPECT_EQ(left.concat(right), result);
}

TEST(multi_empty) {
  const sourcemeta::core::WeakPointer left{std::cref(FOO), std::cref(BAR)};
  const sourcemeta::core::WeakPointer right;
  const sourcemeta::core::WeakPointer result{std::cref(FOO), std::cref(BAR)};
  EXPECT_EQ(left.concat(right), result);
}

TEST(empty_multi) {
  const sourcemeta::core::WeakPointer left;
  const sourcemeta::core::WeakPointer right{std::cref(FOO), std::cref(BAR)};
  const sourcemeta::core::WeakPointer result{std::cref(FOO), std::cref(BAR)};
  EXPECT_EQ(left.concat(right), result);
}
