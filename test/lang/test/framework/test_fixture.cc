#include <sourcemeta/core/test.h>

namespace {
// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
int live_instances{0};
} // namespace

class ExampleFixture {
public:
  ExampleFixture(const ExampleFixture &) = delete;
  ExampleFixture(ExampleFixture &&) = delete;
  auto operator=(const ExampleFixture &) -> ExampleFixture & = delete;
  auto operator=(ExampleFixture &&) -> ExampleFixture & = delete;

protected:
  ExampleFixture() {
    live_instances += 1;
  }

  ~ExampleFixture() {
    live_instances -= 1;
  }

  auto expect_constructed_member() const -> void {
    EXPECT_EQ(this->value_, 42);
  }

  int value_{42};
};

// An assertion that a fixture raises while it is being built counts towards
// the test it was built for, as the snapshot the runner takes spans the whole
// body of the registration
class CheckingFixture {
protected:
  CheckingFixture() {
    EXPECT_EQ(live_instances, 0);
  }
};

TEST_F(ExampleFixture, sees_constructed_member) {
  EXPECT_EQ(this->value_, 42);
  EXPECT_EQ(live_instances, 1);
}

TEST_F(ExampleFixture, teardown_runs_between_tests) {
  EXPECT_EQ(this->value_, 42);
  EXPECT_EQ(live_instances, 1);
}

TEST_F(ExampleFixture, checks_through_a_fixture_method) {
  this->expect_constructed_member();
}

TEST_F(CheckingFixture, checks_while_being_built) {
}
