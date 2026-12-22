#include <sourcemeta/core/mustache.h>
#include <sourcemeta/core/test.h>

#include <string> // std::string

TEST(empty_template) {
  const sourcemeta::core::Mustache mustache{""};
  EXPECT_TRUE(sourcemeta::core::Mustache::is_mustache(""));
  EXPECT_TRUE(mustache.empty());
  EXPECT_EQ(mustache.size(), 0);
  EXPECT_EQ(mustache.tokens().size(), 0);
  EXPECT_TRUE(mustache.begin() == mustache.end());
  EXPECT_EQ(mustache.source(), "");
  EXPECT_EQ(mustache.literal_bytes(), 0);
  EXPECT_EQ(mustache.names().size(), 0);
  EXPECT_EQ(mustache.segments().size(), 0);
  EXPECT_EQ(mustache.partials().size(), 0);
  EXPECT_TRUE(mustache.features().none());
}

TEST(literal_only) {
  const sourcemeta::core::Mustache mustache{"Hello"};
  EXPECT_TRUE(sourcemeta::core::Mustache::is_mustache("Hello"));
  EXPECT_FALSE(mustache.empty());
  EXPECT_EQ(mustache.size(), 1);
  EXPECT_EQ(mustache.tokens().size(), 1);
  EXPECT_EQ(mustache.end() - mustache.begin(), 1);
  EXPECT_EQ(mustache.source(), "Hello");
  EXPECT_EQ(mustache.literal_bytes(), 5);
  EXPECT_TRUE(mustache.at(0).type ==
              sourcemeta::core::MustacheTokenType::Literal);
  EXPECT_FALSE(mustache.at(0).standalone);
  EXPECT_EQ(mustache.at(0).offset, 0);
  EXPECT_EQ(mustache.at(0).length, 5);
  EXPECT_EQ(mustache.text(mustache.at(0)), "Hello");
}

TEST(iteration_matches_at) {
  const sourcemeta::core::Mustache mustache{"Hello, {{subject}}!"};
  EXPECT_EQ(mustache.size(), 3);
  auto iterator{mustache.begin()};
  EXPECT_TRUE(&*iterator == &mustache.at(0));
  ++iterator;
  EXPECT_TRUE(&*iterator == &mustache.at(1));
  ++iterator;
  EXPECT_TRUE(&*iterator == &mustache.at(2));
  ++iterator;
  EXPECT_TRUE(iterator == mustache.end());
  EXPECT_TRUE(&mustache.tokens()[1] == &mustache.at(1));
}

TEST(views_the_source) {
  const std::string source{"Hello, {{subject}}!"};
  const sourcemeta::core::Mustache mustache{source};
  EXPECT_TRUE(mustache.source().data() == source.data());
  EXPECT_TRUE(mustache.text(mustache.at(0)).data() == source.data());
}

TEST(literal_bytes_sums_literals) {
  const sourcemeta::core::Mustache mustache{"ab{{x}}cde{{#y}}f{{/y}}"};
  EXPECT_EQ(mustache.literal_bytes(), 6);
}

TEST(literal_bytes_excludes_standalone_lines) {
  const sourcemeta::core::Mustache mustache{"a\n  {{#x}}\nb\n{{/x}}\n"};
  EXPECT_EQ(mustache.literal_bytes(), 4);
}

TEST(token_size) {
  EXPECT_EQ(sizeof(sourcemeta::core::MustacheToken), 16);
}
