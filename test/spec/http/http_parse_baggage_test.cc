#include <sourcemeta/core/http_baggage.h>
#include <sourcemeta/core/test.h>

#include <string>      // std::string
#include <string_view> // std::string_view
#include <vector>      // std::vector

namespace {

struct Member {
  std::string_view key{};
  std::string_view value{};
  std::string_view properties{};
};

// One visitor stands for every case, so the walk is instantiated once rather
// than once per test, and the reference it holds survives the copy the walk
// takes
struct Collect {
  std::vector<Member> &members;

  auto operator()(const std::string_view key, const std::string_view value,
                  const std::string_view properties) const -> void {
    this->members.push_back(
        {.key = key, .value = value, .properties = properties});
  }
};

} // namespace

TEST(three_members_without_properties) {
  std::vector<Member> members;
  EXPECT_TRUE(sourcemeta::core::http_parse_baggage(
      "userId=alice,serverNode=DF%2028,isProduction=false", Collect{members}));
  EXPECT_EQ(members.size(), 3);
  EXPECT_EQ(members.at(0).key, "userId");
  EXPECT_EQ(members.at(0).value, "alice");
  EXPECT_TRUE(members.at(0).properties.empty());
  EXPECT_EQ(members.at(1).key, "serverNode");
  EXPECT_EQ(members.at(1).value, "DF%2028");
  EXPECT_TRUE(members.at(1).properties.empty());
  EXPECT_EQ(members.at(2).key, "isProduction");
  EXPECT_EQ(members.at(2).value, "false");
  EXPECT_TRUE(members.at(2).properties.empty());
}

// A key may repeat and the order of members is significant, so arrival order
// is what is reported
// https://www.w3.org/TR/baggage/#baggage-string
TEST(duplicate_keys_are_reported_in_order) {
  std::vector<Member> members;
  EXPECT_TRUE(
      sourcemeta::core::http_parse_baggage("a=1,a=2,a=3", Collect{members}));
  EXPECT_EQ(members.size(), 3);
  EXPECT_EQ(members.at(0).key, "a");
  EXPECT_EQ(members.at(0).value, "1");
  EXPECT_EQ(members.at(1).key, "a");
  EXPECT_EQ(members.at(1).value, "2");
  EXPECT_EQ(members.at(2).key, "a");
  EXPECT_EQ(members.at(2).value, "3");
}

// The property set is handed over whole, so a caller that does not care about
// it pays nothing, and one that does can walk it
// https://www.w3.org/TR/baggage/#property
TEST(the_property_set_is_reported_whole) {
  std::vector<Member> members;
  EXPECT_TRUE(sourcemeta::core::http_parse_baggage(
      "key1=value1;property1;property2", Collect{members}));
  EXPECT_EQ(members.size(), 1);
  EXPECT_EQ(members.at(0).key, "key1");
  EXPECT_EQ(members.at(0).value, "value1");
  EXPECT_EQ(members.at(0).properties, "property1;property2");
}

TEST(a_member_without_properties_reports_an_empty_set) {
  std::vector<Member> members;
  EXPECT_TRUE(sourcemeta::core::http_parse_baggage("a=1", Collect{members}));
  EXPECT_EQ(members.size(), 1);
  EXPECT_TRUE(members.at(0).properties.empty());
}

// Whitespace around a key or a value is not part of it, so what is reported is
// the member itself
// https://www.w3.org/TR/baggage/#key
TEST(whitespace_is_not_reported) {
  std::vector<Member> members;
  EXPECT_TRUE(sourcemeta::core::http_parse_baggage("  userId = alice  ",
                                                   Collect{members}));
  EXPECT_EQ(members.size(), 1);
  EXPECT_EQ(members.at(0).key, "userId");
  EXPECT_EQ(members.at(0).value, "alice");
}

TEST(an_empty_value_is_reported_as_empty) {
  std::vector<Member> members;
  EXPECT_TRUE(sourcemeta::core::http_parse_baggage("a=", Collect{members}));
  EXPECT_EQ(members.size(), 1);
  EXPECT_EQ(members.at(0).key, "a");
  EXPECT_TRUE(members.at(0).value.empty());
}

// Only the first equals sign separates, so the rest belongs to the value
// https://www.w3.org/TR/baggage/#value
TEST(a_value_carrying_an_equals_sign_is_reported_whole) {
  std::vector<Member> members;
  EXPECT_TRUE(sourcemeta::core::http_parse_baggage("a=b=c", Collect{members}));
  EXPECT_EQ(members.size(), 1);
  EXPECT_EQ(members.at(0).key, "a");
  EXPECT_EQ(members.at(0).value, "b=c");
}

// The whole input is checked before anything is visited, so a caller never
// propagates a pair out of a value it then discards
TEST(a_malformed_value_visits_nothing) {
  std::vector<Member> members;
  EXPECT_FALSE(
      sourcemeta::core::http_parse_baggage("a=1,novalue", Collect{members}));
  EXPECT_TRUE(members.empty());
}

TEST(an_empty_field_value_visits_nothing) {
  std::vector<Member> members;
  EXPECT_FALSE(sourcemeta::core::http_parse_baggage("", Collect{members}));
  EXPECT_TRUE(members.empty());
}

// The views borrow the input rather than copying it
TEST(the_members_borrow_the_input) {
  const std::string value{"userId=alice"};
  std::vector<Member> members;
  EXPECT_TRUE(sourcemeta::core::http_parse_baggage(value, Collect{members}));
  EXPECT_EQ(members.size(), 1);
  EXPECT_EQ(members.at(0).key.data(), value.data());
  EXPECT_EQ(members.at(0).value.data(), value.data() + 7);
}

// A member boundary is a comma and a property boundary is a semicolon, so a
// value carrying both must not let one stand in for the other
// https://www.w3.org/TR/baggage/#definition
TEST(a_property_set_does_not_run_past_its_member) {
  std::vector<Member> members;
  EXPECT_TRUE(
      sourcemeta::core::http_parse_baggage("a=1;p,b=2", Collect{members}));
  EXPECT_EQ(members.size(), 2);
  EXPECT_EQ(members.at(0).key, "a");
  EXPECT_EQ(members.at(0).value, "1");
  EXPECT_EQ(members.at(0).properties, "p");
  EXPECT_EQ(members.at(1).key, "b");
  EXPECT_EQ(members.at(1).value, "2");
  EXPECT_TRUE(members.at(1).properties.empty());
}

TEST(a_member_after_a_property_set_is_still_reached) {
  std::vector<Member> members;
  EXPECT_TRUE(
      sourcemeta::core::http_parse_baggage("a=1,b=2;p", Collect{members}));
  EXPECT_EQ(members.size(), 2);
  EXPECT_EQ(members.at(0).key, "a");
  EXPECT_EQ(members.at(0).value, "1");
  EXPECT_TRUE(members.at(0).properties.empty());
  EXPECT_EQ(members.at(1).key, "b");
  EXPECT_EQ(members.at(1).value, "2");
  EXPECT_EQ(members.at(1).properties, "p");
}

// The empty set a member without properties hands over still points into the
// input, since every view this reports borrows it
TEST(an_empty_property_set_borrows_the_input) {
  const std::string value{"a=1"};
  std::vector<Member> members;
  EXPECT_TRUE(sourcemeta::core::http_parse_baggage(value, Collect{members}));
  EXPECT_EQ(members.size(), 1);
  EXPECT_TRUE(members.at(0).properties.empty());
  EXPECT_EQ(members.at(0).properties.data(), value.data() + 3);
}

// The worked example states its own decomposition, so the members have to
// reproduce it, including the middle member that carries no properties. A
// property set is handed over as it stands, padding and all, since trimming
// each entry is what walking the set does
// https://www.w3.org/TR/baggage/#example
TEST(the_worked_example_decomposes_as_stated) {
  std::vector<Member> members;
  EXPECT_TRUE(sourcemeta::core::http_parse_baggage(
      "key1=value1;property1;property2, key2 = value2, key3=value3; "
      "propertyKey=propertyValue",
      Collect{members}));
  EXPECT_EQ(members.size(), 3);
  EXPECT_EQ(members.at(0).key, "key1");
  EXPECT_EQ(members.at(0).value, "value1");
  EXPECT_EQ(members.at(0).properties, "property1;property2");
  EXPECT_EQ(members.at(1).key, "key2");
  EXPECT_EQ(members.at(1).value, "value2");
  EXPECT_TRUE(members.at(1).properties.empty());
  EXPECT_EQ(members.at(2).key, "key3");
  EXPECT_EQ(members.at(2).value, "value3");
  EXPECT_EQ(members.at(2).properties, " propertyKey=propertyValue");
}
