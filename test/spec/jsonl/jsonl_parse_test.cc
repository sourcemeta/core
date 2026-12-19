#include <sourcemeta/core/jsonl.h>
#include <sourcemeta/core/test.h>

#include <sstream> // std::istringstream
#include <utility> // std::move
#include <vector>  // std::vector

TEST(empty) {
  std::istringstream stream{""};
  std::vector<sourcemeta::core::JSON> result;
  for (const auto &document : sourcemeta::core::JSONL{stream}) {
    result.push_back(document);
  }

  EXPECT_TRUE(result.empty());
}

TEST(blank) {
  std::istringstream stream{"    "};
  std::vector<sourcemeta::core::JSON> result;
  for (const auto &document : sourcemeta::core::JSONL{stream}) {
    result.push_back(document);
  }

  EXPECT_TRUE(result.empty());
}

TEST(integers_n) {
  std::string input{"1\n2\n3\n4"};
  std::istringstream stream{input};
  std::vector<sourcemeta::core::JSON> result;
  for (const auto &document : sourcemeta::core::JSONL{stream}) {
    result.push_back(document);
  }

  EXPECT_EQ(result.size(), 4);
  EXPECT_TRUE(result.at(0).is_integer());
  EXPECT_TRUE(result.at(1).is_integer());
  EXPECT_TRUE(result.at(2).is_integer());
  EXPECT_TRUE(result.at(3).is_integer());
  EXPECT_EQ(result.at(0).to_integer(), 1);
  EXPECT_EQ(result.at(1).to_integer(), 2);
  EXPECT_EQ(result.at(2).to_integer(), 3);
  EXPECT_EQ(result.at(3).to_integer(), 4);
}

TEST(whitespace_before_after_within) {
  std::string input{" \t\r   1  \r\r\n2  \t\n3   \n4   \t\r   "};
  std::istringstream stream{input};
  std::vector<sourcemeta::core::JSON> result;
  for (const auto &document : sourcemeta::core::JSONL{stream}) {
    result.push_back(document);
  }

  EXPECT_EQ(result.size(), 4);
  EXPECT_TRUE(result.at(0).is_integer());
  EXPECT_TRUE(result.at(1).is_integer());
  EXPECT_TRUE(result.at(2).is_integer());
  EXPECT_TRUE(result.at(3).is_integer());
  EXPECT_EQ(result.at(0).to_integer(), 1);
  EXPECT_EQ(result.at(1).to_integer(), 2);
  EXPECT_EQ(result.at(2).to_integer(), 3);
  EXPECT_EQ(result.at(3).to_integer(), 4);
}

TEST(integers_n_trailing_n) {
  std::string input{"1\n2\n3\n4\n"};
  std::istringstream stream{input};
  std::vector<sourcemeta::core::JSON> result;
  for (const auto &document : sourcemeta::core::JSONL{stream}) {
    result.push_back(document);
  }

  EXPECT_EQ(result.size(), 4);
  EXPECT_TRUE(result.at(0).is_integer());
  EXPECT_TRUE(result.at(1).is_integer());
  EXPECT_TRUE(result.at(2).is_integer());
  EXPECT_TRUE(result.at(3).is_integer());
  EXPECT_EQ(result.at(0).to_integer(), 1);
  EXPECT_EQ(result.at(1).to_integer(), 2);
  EXPECT_EQ(result.at(2).to_integer(), 3);
  EXPECT_EQ(result.at(3).to_integer(), 4);
}

TEST(integers_n_trailing_rn) {
  std::string input{"1\n2\n3\n4\r\n"};
  std::istringstream stream{input};
  std::vector<sourcemeta::core::JSON> result;
  for (const auto &document : sourcemeta::core::JSONL{stream}) {
    result.push_back(document);
  }

  EXPECT_EQ(result.size(), 4);
  EXPECT_TRUE(result.at(0).is_integer());
  EXPECT_TRUE(result.at(1).is_integer());
  EXPECT_TRUE(result.at(2).is_integer());
  EXPECT_TRUE(result.at(3).is_integer());
  EXPECT_EQ(result.at(0).to_integer(), 1);
  EXPECT_EQ(result.at(1).to_integer(), 2);
  EXPECT_EQ(result.at(2).to_integer(), 3);
  EXPECT_EQ(result.at(3).to_integer(), 4);
}

TEST(integers_rn) {
  std::string input{"1\r\n2\r\n3\r\n4"};
  std::istringstream stream{input};
  std::vector<sourcemeta::core::JSON> result;
  for (const auto &document : sourcemeta::core::JSONL{stream}) {
    result.push_back(document);
  }

  EXPECT_EQ(result.size(), 4);
  EXPECT_TRUE(result.at(0).is_integer());
  EXPECT_TRUE(result.at(1).is_integer());
  EXPECT_TRUE(result.at(2).is_integer());
  EXPECT_TRUE(result.at(3).is_integer());
  EXPECT_EQ(result.at(0).to_integer(), 1);
  EXPECT_EQ(result.at(1).to_integer(), 2);
  EXPECT_EQ(result.at(2).to_integer(), 3);
  EXPECT_EQ(result.at(3).to_integer(), 4);
}

TEST(integers_rn_trailing_rn) {
  std::string input{"1\r\n2\r\n3\r\n4\r\n"};
  std::istringstream stream{input};
  std::vector<sourcemeta::core::JSON> result;
  for (const auto &document : sourcemeta::core::JSONL{stream}) {
    result.push_back(document);
  }

  EXPECT_EQ(result.size(), 4);
  EXPECT_TRUE(result.at(0).is_integer());
  EXPECT_TRUE(result.at(1).is_integer());
  EXPECT_TRUE(result.at(2).is_integer());
  EXPECT_TRUE(result.at(3).is_integer());
  EXPECT_EQ(result.at(0).to_integer(), 1);
  EXPECT_EQ(result.at(1).to_integer(), 2);
  EXPECT_EQ(result.at(2).to_integer(), 3);
  EXPECT_EQ(result.at(3).to_integer(), 4);
}

TEST(integers_rn_trailing_n) {
  std::string input{"1\r\n2\r\n3\r\n4\n"};
  std::istringstream stream{input};
  std::vector<sourcemeta::core::JSON> result;
  for (const auto &document : sourcemeta::core::JSONL{stream}) {
    result.push_back(document);
  }

  EXPECT_EQ(result.size(), 4);
  EXPECT_TRUE(result.at(0).is_integer());
  EXPECT_TRUE(result.at(1).is_integer());
  EXPECT_TRUE(result.at(2).is_integer());
  EXPECT_TRUE(result.at(3).is_integer());
  EXPECT_EQ(result.at(0).to_integer(), 1);
  EXPECT_EQ(result.at(1).to_integer(), 2);
  EXPECT_EQ(result.at(2).to_integer(), 3);
  EXPECT_EQ(result.at(3).to_integer(), 4);
}

TEST(integers_mixed) {
  std::string input{"1\r\n2\n3\r\n4\n"};
  std::istringstream stream{input};
  std::vector<sourcemeta::core::JSON> result;
  for (const auto &document : sourcemeta::core::JSONL{stream}) {
    result.push_back(document);
  }

  EXPECT_EQ(result.size(), 4);
  EXPECT_TRUE(result.at(0).is_integer());
  EXPECT_TRUE(result.at(1).is_integer());
  EXPECT_TRUE(result.at(2).is_integer());
  EXPECT_TRUE(result.at(3).is_integer());
  EXPECT_EQ(result.at(0).to_integer(), 1);
  EXPECT_EQ(result.at(1).to_integer(), 2);
  EXPECT_EQ(result.at(2).to_integer(), 3);
  EXPECT_EQ(result.at(3).to_integer(), 4);
}

TEST(example_1) {
  std::string input{R"EOF(
    ["Name", "Session", "Score", "Completed"]
    ["Gilbert", "2013", 24, true]
    ["Alexa", "2013", 29, true]
    ["May", "2012B", 14, false]
    ["Deloise", "2012A", 19, true]
  )EOF"};

  std::istringstream stream{input};
  std::vector<sourcemeta::core::JSON> result;
  for (const auto &document : sourcemeta::core::JSONL{stream}) {
    result.push_back(document);
  }

  EXPECT_EQ(result.size(), 5);

  EXPECT_TRUE(result.at(0).is_array());
  EXPECT_TRUE(result.at(1).is_array());
  EXPECT_TRUE(result.at(2).is_array());
  EXPECT_TRUE(result.at(3).is_array());
  EXPECT_TRUE(result.at(4).is_array());

  EXPECT_EQ(result.at(0).size(), 4);
  EXPECT_EQ(result.at(1).size(), 4);
  EXPECT_EQ(result.at(2).size(), 4);
  EXPECT_EQ(result.at(3).size(), 4);
  EXPECT_EQ(result.at(4).size(), 4);

  EXPECT_TRUE(result.at(0).at(0).is_string());
  EXPECT_TRUE(result.at(0).at(1).is_string());
  EXPECT_TRUE(result.at(0).at(2).is_string());
  EXPECT_TRUE(result.at(0).at(3).is_string());

  EXPECT_TRUE(result.at(1).at(0).is_string());
  EXPECT_TRUE(result.at(1).at(1).is_string());
  EXPECT_TRUE(result.at(1).at(2).is_integer());
  EXPECT_TRUE(result.at(1).at(3).is_boolean());

  EXPECT_TRUE(result.at(2).at(0).is_string());
  EXPECT_TRUE(result.at(2).at(1).is_string());
  EXPECT_TRUE(result.at(2).at(2).is_integer());
  EXPECT_TRUE(result.at(2).at(3).is_boolean());

  EXPECT_TRUE(result.at(3).at(0).is_string());
  EXPECT_TRUE(result.at(3).at(1).is_string());
  EXPECT_TRUE(result.at(3).at(2).is_integer());
  EXPECT_TRUE(result.at(3).at(3).is_boolean());

  EXPECT_EQ(result.at(0).at(0).to_string(), "Name");
  EXPECT_EQ(result.at(0).at(1).to_string(), "Session");
  EXPECT_EQ(result.at(0).at(2).to_string(), "Score");
  EXPECT_EQ(result.at(0).at(3).to_string(), "Completed");

  EXPECT_EQ(result.at(1).at(0).to_string(), "Gilbert");
  EXPECT_EQ(result.at(1).at(1).to_string(), "2013");
  EXPECT_EQ(result.at(1).at(2).to_integer(), 24);
  EXPECT_TRUE(result.at(1).at(3).to_boolean());

  EXPECT_EQ(result.at(2).at(0).to_string(), "Alexa");
  EXPECT_EQ(result.at(2).at(1).to_string(), "2013");
  EXPECT_EQ(result.at(2).at(2).to_integer(), 29);
  EXPECT_TRUE(result.at(2).at(3).to_boolean());

  EXPECT_EQ(result.at(3).at(0).to_string(), "May");
  EXPECT_EQ(result.at(3).at(1).to_string(), "2012B");
  EXPECT_EQ(result.at(3).at(2).to_integer(), 14);
  EXPECT_FALSE(result.at(3).at(3).to_boolean());

  EXPECT_EQ(result.at(4).at(0).to_string(), "Deloise");
  EXPECT_EQ(result.at(4).at(1).to_string(), "2012A");
  EXPECT_EQ(result.at(4).at(2).to_integer(), 19);
  EXPECT_TRUE(result.at(4).at(3).to_boolean());
}

TEST(example_2) {
  std::string input{R"EOF(
    {"name": "Gilbert", "wins": [["straight", "7♣"], ["one pair", "10♥"]]}
    {"name": "Alexa", "wins": [["two pair", "4♠"], ["two pair", "9♠"]]}
    {"name": "May", "wins": []}
    {"name": "Deloise", "wins": [["three of a kind", "5♣"]]}
  )EOF"};

  std::istringstream stream{input};
  std::vector<sourcemeta::core::JSON> result;
  for (const auto &document : sourcemeta::core::JSONL{stream}) {
    result.push_back(document);
  }

  EXPECT_EQ(result.size(), 4);

  EXPECT_TRUE(result.at(0).is_object());
  EXPECT_TRUE(result.at(1).is_object());
  EXPECT_TRUE(result.at(2).is_object());
  EXPECT_TRUE(result.at(3).is_object());

  EXPECT_EQ(result.at(0).size(), 2);
  EXPECT_EQ(result.at(1).size(), 2);
  EXPECT_EQ(result.at(2).size(), 2);
  EXPECT_EQ(result.at(3).size(), 2);

  EXPECT_TRUE(result.at(0).defines("name"));
  EXPECT_TRUE(result.at(0).defines("wins"));
  EXPECT_TRUE(result.at(1).defines("name"));
  EXPECT_TRUE(result.at(1).defines("wins"));
  EXPECT_TRUE(result.at(2).defines("name"));
  EXPECT_TRUE(result.at(2).defines("wins"));
  EXPECT_TRUE(result.at(3).defines("name"));
  EXPECT_TRUE(result.at(3).defines("wins"));

  EXPECT_TRUE(result.at(0).at("name").is_string());
  EXPECT_TRUE(result.at(1).at("name").is_string());
  EXPECT_TRUE(result.at(2).at("name").is_string());
  EXPECT_TRUE(result.at(3).at("name").is_string());

  EXPECT_TRUE(result.at(0).at("wins").is_array());
  EXPECT_TRUE(result.at(1).at("wins").is_array());
  EXPECT_TRUE(result.at(2).at("wins").is_array());
  EXPECT_TRUE(result.at(3).at("wins").is_array());

  EXPECT_EQ(result.at(0).at("wins").size(), 2);
  EXPECT_EQ(result.at(1).at("wins").size(), 2);
  EXPECT_EQ(result.at(2).at("wins").size(), 0);
  EXPECT_EQ(result.at(3).at("wins").size(), 1);

  EXPECT_TRUE(result.at(0).at("wins").at(0).is_array());
  EXPECT_TRUE(result.at(0).at("wins").at(1).is_array());
  EXPECT_TRUE(result.at(1).at("wins").at(0).is_array());
  EXPECT_TRUE(result.at(1).at("wins").at(1).is_array());
  EXPECT_TRUE(result.at(3).at("wins").at(0).is_array());
}

TEST(iterator_member_access) {
  std::istringstream stream{"{\"foo\":1}\n{\"foo\":2}"};
  sourcemeta::core::JSONL parser{stream};
  auto iterator{parser.begin()};
  EXPECT_TRUE(iterator->is_object());
  EXPECT_EQ(iterator->at("foo").to_integer(), 1);
  ++iterator;
  EXPECT_TRUE(iterator->is_object());
  EXPECT_EQ(iterator->at("foo").to_integer(), 2);
}

// The end of the sequence is an iterator over no stream, so comparing it
// against one that has a stream answers from which side the comparison is
// written as much as from where the two stand
TEST(iterator_comparison_against_the_end_from_either_side) {
  std::istringstream stream{"{ \"a\": 1 }\n{ \"b\": 2 }"};
  sourcemeta::core::JSONL parser{stream};
  const auto first{parser.cbegin()};
  const auto last{parser.cend()};
  EXPECT_EQ(first, first);
  EXPECT_EQ(last, last);
  EXPECT_FALSE(first == last);
  EXPECT_FALSE(last == first);
  EXPECT_NE(first, last);
  EXPECT_NE(last, first);
}

TEST(iterator_comparison_of_two_positions_of_one_stream) {
  std::istringstream stream{"{ \"a\": 1 }\n{ \"b\": 2 }"};
  sourcemeta::core::JSONL parser{stream};
  auto first{parser.cbegin()};
  const auto last{parser.cend()};
  EXPECT_NE(first, last);
  ++first;
  EXPECT_NE(first, last);
  ++first;
  EXPECT_EQ(first, last);
}

// An iterator holds the document it last read, and that is what a comparison
// weighs, so two of them that each read a document of their own out of one
// stream are unequal where those documents differ
TEST(iterator_comparison_of_two_iterators_over_one_stream) {
  std::istringstream stream{"{ \"a\": 1 }\n{ \"b\": 2 }"};
  sourcemeta::core::JSONL parser{stream};
  const auto first{parser.cbegin()};
  const auto second{parser.cbegin()};
  EXPECT_FALSE(first == second);
  EXPECT_EQ((*first).at("a").to_integer(), 1);
  EXPECT_EQ((*second).at("b").to_integer(), 2);
}

TEST(move_construct_an_iterator_mid_stream) {
  std::istringstream stream{"1\n2\n3"};
  sourcemeta::core::JSONL documents{stream};
  auto iterator{documents.begin()};
  ++iterator;
  auto moved{std::move(iterator)};
  EXPECT_EQ((*moved).to_integer(), 2);
  ++moved;
  EXPECT_EQ((*moved).to_integer(), 3);
}

TEST(a_move_constructed_from_iterator_is_the_end) {
  std::istringstream stream{"1\n2\n3"};
  sourcemeta::core::JSONL documents{stream};
  auto iterator{documents.begin()};
  ++iterator;
  auto moved{std::move(iterator)};
  // Reading the one that was handed over is the point of this expectation
  // NOLINTNEXTLINE(bugprone-use-after-move)
  EXPECT_TRUE(iterator == documents.end());
}

TEST(move_assign_an_iterator_mid_stream) {
  std::istringstream stream{"1\n2\n3"};
  sourcemeta::core::JSONL documents{stream};
  auto iterator{documents.begin()};
  ++iterator;
  auto destination{documents.end()};
  destination = std::move(iterator);
  EXPECT_EQ((*destination).to_integer(), 2);
  ++destination;
  EXPECT_EQ((*destination).to_integer(), 3);
}

// A move of an iterator onto itself, spelled through a reference as the
// compiler turns away a move of a name onto that same name. The iterator is
// left standing, since the operator answers a handover to itself by doing
// nothing
TEST(move_assign_an_iterator_to_itself) {
  std::istringstream stream{"1\n2\n3"};
  sourcemeta::core::JSONL documents{stream};
  auto iterator{documents.begin()};
  ++iterator;
  auto &alias{iterator};
  iterator = std::move(alias);
  EXPECT_EQ((*iterator).to_integer(), 2);
  ++iterator;
  EXPECT_EQ((*iterator).to_integer(), 3);
}

TEST(a_move_assigned_from_iterator_is_the_end) {
  std::istringstream stream{"1\n2\n3"};
  sourcemeta::core::JSONL documents{stream};
  auto iterator{documents.begin()};
  ++iterator;
  auto destination{documents.end()};
  destination = std::move(iterator);
  // Reading the one that was handed over is the point of this expectation
  // NOLINTNEXTLINE(bugprone-use-after-move)
  EXPECT_TRUE(iterator == documents.end());
}
