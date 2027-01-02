#include <sourcemeta/core/benchmark.h>
#include <sourcemeta/core/test.h>

TEST(comparing_again_after_the_end_does_not_restate_the_time) {
  sourcemeta::core::BenchmarkState state{1};
  auto position{state.begin()};
  const auto last{state.end()};
  EXPECT_TRUE(position != last);
  EXPECT_FALSE(state.measured());
  ++position;
  EXPECT_FALSE(position != last);
  EXPECT_TRUE(state.measured());
  const auto real_time{state.real_time()};
  const auto cpu_time{state.cpu_time()};
  EXPECT_FALSE(position != last);
  EXPECT_TRUE(state.measured());
  EXPECT_EQ(state.real_time(), real_time);
  EXPECT_TRUE(state.cpu_time() == cpu_time);
}

TEST(comparing_sentinels_does_not_finish_the_run) {
  sourcemeta::core::BenchmarkState state{1};
  const auto last{state.end()};
  EXPECT_FALSE(last != sourcemeta::core::BenchmarkState::Iterator{});
  EXPECT_FALSE(state.measured());
}
