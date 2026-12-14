#include <sourcemeta/core/http_baggage.h>
#include <sourcemeta/core/test.h>

#include <optional>    // std::optional
#include <string>      // std::string
#include <string_view> // std::string_view
#include <vector>      // std::vector

namespace {

struct Property {
  std::string_view name{};
  std::optional<std::string_view> value{};
};

// One visitor stands for every case, so the walk is instantiated once rather
// than once per test, and the reference it holds survives the copy the walk
// takes
struct Collect {
  std::vector<Property> &properties;

  auto operator()(const std::string_view name,
                  const std::optional<std::string_view> value) const -> void {
    this->properties.push_back({.name = name, .value = value});
  }
};

} // namespace

TEST(a_bare_entry_and_an_entry_with_a_value) {
  std::vector<Property> properties;
  EXPECT_TRUE(sourcemeta::core::http_parse_baggage_properties(
      "property1;propertyKey=propertyValue", Collect{properties}));
  EXPECT_EQ(properties.size(), 2);
  EXPECT_EQ(properties.at(0).name, "property1");
  EXPECT_FALSE(properties.at(0).value.has_value());
  EXPECT_EQ(properties.at(1).name, "propertyKey");
  EXPECT_TRUE(properties.at(1).value.has_value());
  EXPECT_EQ(properties.at(1).value.value(), "propertyValue");
}

// An entry may be a bare key, which is not the same as one whose value is
// empty, so the value is absent rather than empty in the first case
// https://www.w3.org/TR/baggage/#property
TEST(a_bare_key_reports_no_value) {
  std::vector<Property> properties;
  EXPECT_TRUE(sourcemeta::core::http_parse_baggage_properties(
      "flag", Collect{properties}));
  EXPECT_EQ(properties.size(), 1);
  EXPECT_EQ(properties.at(0).name, "flag");
  EXPECT_FALSE(properties.at(0).value.has_value());
}

TEST(an_empty_value_reports_a_present_empty_value) {
  std::vector<Property> properties;
  EXPECT_TRUE(sourcemeta::core::http_parse_baggage_properties(
      "flag=", Collect{properties}));
  EXPECT_EQ(properties.size(), 1);
  EXPECT_EQ(properties.at(0).name, "flag");
  EXPECT_TRUE(properties.at(0).value.has_value());
  EXPECT_TRUE(properties.at(0).value.value().empty());
}

// Whitespace around a property key or value is not part of it
// https://www.w3.org/TR/baggage/#property
TEST(whitespace_is_not_reported) {
  std::vector<Property> properties;
  EXPECT_TRUE(sourcemeta::core::http_parse_baggage_properties(
      " k = v ", Collect{properties}));
  EXPECT_EQ(properties.size(), 1);
  EXPECT_EQ(properties.at(0).name, "k");
  EXPECT_TRUE(properties.at(0).value.has_value());
  EXPECT_EQ(properties.at(0).value.value(), "v");
}

TEST(several_entries_are_reported_in_order) {
  std::vector<Property> properties;
  EXPECT_TRUE(sourcemeta::core::http_parse_baggage_properties(
      "one;two=2;three", Collect{properties}));
  EXPECT_EQ(properties.size(), 3);
  EXPECT_EQ(properties.at(0).name, "one");
  EXPECT_FALSE(properties.at(0).value.has_value());
  EXPECT_EQ(properties.at(1).name, "two");
  EXPECT_TRUE(properties.at(1).value.has_value());
  EXPECT_EQ(properties.at(1).value.value(), "2");
  EXPECT_EQ(properties.at(2).name, "three");
  EXPECT_FALSE(properties.at(2).value.has_value());
}

// The set is checked before anything is visited, as elsewhere in this header
TEST(a_malformed_key_visits_nothing) {
  std::vector<Property> properties;
  EXPECT_FALSE(sourcemeta::core::http_parse_baggage_properties(
      "one;k(x)=v", Collect{properties}));
  EXPECT_TRUE(properties.empty());
}

TEST(a_malformed_value_visits_nothing) {
  std::vector<Property> properties;
  EXPECT_FALSE(sourcemeta::core::http_parse_baggage_properties(
      "k=%ZZ", Collect{properties}));
  EXPECT_TRUE(properties.empty());
}

// A value is checked only where an equals sign names one, so a bare key
// alongside a malformed value is still refused for the value
TEST(a_bare_key_before_a_malformed_value_visits_nothing) {
  std::vector<Property> properties;
  EXPECT_FALSE(sourcemeta::core::http_parse_baggage_properties(
      "flag;k=%ZZ", Collect{properties}));
  EXPECT_TRUE(properties.empty());
}

TEST(an_empty_entry_visits_nothing) {
  std::vector<Property> properties;
  EXPECT_FALSE(sourcemeta::core::http_parse_baggage_properties(
      "one;;two", Collect{properties}));
  EXPECT_TRUE(properties.empty());
}

// The views borrow the input rather than copying it
TEST(the_entries_borrow_the_input) {
  const std::string input{"k=v"};
  std::vector<Property> properties;
  EXPECT_TRUE(sourcemeta::core::http_parse_baggage_properties(
      input, Collect{properties}));
  EXPECT_EQ(properties.size(), 1);
  EXPECT_EQ(properties.at(0).name.data(), input.data());
  EXPECT_TRUE(properties.at(0).value.has_value());
  EXPECT_EQ(properties.at(0).value.value().data(), input.data() + 2);
}

// The repetition that carries properties may run zero times, so the empty set
// a member without any hands over is a set of no entries and parses
// https://www.w3.org/TR/baggage/#definition
TEST(an_empty_set_parses_and_visits_nothing) {
  std::vector<Property> properties;
  EXPECT_TRUE(
      sourcemeta::core::http_parse_baggage_properties("", Collect{properties}));
  EXPECT_TRUE(properties.empty());
}

// Running the repetition zero times leaves nothing at all, not whitespace, so
// a set of only whitespace is not the same thing: reaching one means a
// semicolon was followed by nothing a property could be
// https://www.w3.org/TR/baggage/#definition
TEST(a_whitespace_only_set_is_rejected) {
  std::vector<Property> properties;
  EXPECT_FALSE(sourcemeta::core::http_parse_baggage_properties(
      " ", Collect{properties}));
  EXPECT_TRUE(properties.empty());
}
