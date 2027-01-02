#include <sourcemeta/core/benchmark.h>

// However many iterations it is asked for, this finishes at once, which is what
// a loop that the compiler managed to remove looks like
BENCHMARK(costs_nothing) {
  [[maybe_unused]] const auto last{state.end()};
  [[maybe_unused]] const auto running{state.begin() != state.begin()};
}
