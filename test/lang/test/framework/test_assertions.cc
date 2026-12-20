#include <sourcemeta/core/test.h>

#include <stdexcept>

namespace {

// Compares but does not stream, which is what it takes to reach the arm that
// stands in for a value it cannot describe
struct Opaque {
  int value{0};

  auto operator==(const Opaque &other) const -> bool {
    return this->value == other.value;
  }
};

auto throwing_int() -> int {
  throw std::runtime_error{"boom"};
}

auto throwing_double() -> double {
  throw std::runtime_error{"boom"};
}

auto throwing_cstr() -> const char * {
  throw std::runtime_error{"boom"};
}

auto throwing_bool() -> bool {
  throw std::runtime_error{"boom"};
}

} // namespace

TEST(truth) {
  EXPECT_TRUE(1 == 2);
}

TEST(falsehood) {
  EXPECT_FALSE(1 == 1);
}

// A condition the compiler can fold leaves no branch to measure, so these two
// read through a volatile to keep the comparison at run time
TEST(runtime_truth) {
  volatile bool held{false};
  EXPECT_TRUE(held);
}

TEST(runtime_falsehood) {
  volatile bool held{true};
  EXPECT_FALSE(held);
}

TEST(double_approximate) {
  EXPECT_DOUBLE_EQ(1.0, 2.0);
}

TEST(float_approximate) {
  EXPECT_FLOAT_EQ(1.0F, 2.0F);
}

TEST(absent_string) {
  EXPECT_STREQ(nullptr, "beta");
}

TEST(absent_expected_string) {
  EXPECT_STREQ("alpha", nullptr);
}

TEST(unprintable) {
  const Opaque actual{1};
  const Opaque expected{2};
  EXPECT_EQ(actual, expected);
}

TEST(throwing_eq_operand_counted) {
  const auto before{sourcemeta::core::test_assertions.load()};
  bool caught{false};
  try {
    EXPECT_EQ(throwing_int(), 1);
  } catch (const std::runtime_error &) {
    caught = true;
  }
  if (!caught || sourcemeta::core::test_assertions.load() != before + 1) {
    FAIL();
  }
}

TEST(throwing_double_eq_operand_counted) {
  const auto before{sourcemeta::core::test_assertions.load()};
  bool caught{false};
  try {
    EXPECT_DOUBLE_EQ(throwing_double(), 1.0);
  } catch (const std::runtime_error &) {
    caught = true;
  }
  if (!caught || sourcemeta::core::test_assertions.load() != before + 1) {
    FAIL();
  }
}

TEST(throwing_streq_operand_counted) {
  const auto before{sourcemeta::core::test_assertions.load()};
  bool caught{false};
  try {
    EXPECT_STREQ(throwing_cstr(), "a");
  } catch (const std::runtime_error &) {
    caught = true;
  }
  if (!caught || sourcemeta::core::test_assertions.load() != before + 1) {
    FAIL();
  }
}

TEST(throwing_true_operand_counted) {
  const auto before{sourcemeta::core::test_assertions.load()};
  bool caught{false};
  try {
    EXPECT_TRUE(throwing_bool());
  } catch (const std::runtime_error &) {
    caught = true;
  }
  if (!caught || sourcemeta::core::test_assertions.load() != before + 1) {
    FAIL();
  }
}
