#include <sourcemeta/core/test.h>

TEST(mismatch) {
  EXPECT_EQ(1 + 1, 3);
}

TEST(explicit_failure) {
  FAIL();
}
