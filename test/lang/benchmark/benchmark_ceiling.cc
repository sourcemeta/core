#include <sourcemeta/core/benchmark.h>

#include <chrono> // std::chrono::milliseconds

// However many iterations it is asked for, this finishes at once, which is what
// a loop that the compiler managed to remove looks like. The machine pausing
// this program halfway through would look like work instead, so a run that took
// any noticeable time is taken again
BENCHMARK(costs_nothing) {
  const auto iterations{state.iterations()};
  while (!state.measured() ||
         state.real_time() >= std::chrono::milliseconds{1}) {
    state = sourcemeta::core::BenchmarkState{iterations};
    [[maybe_unused]] const auto last{state.end()};
    [[maybe_unused]] const auto running{state.begin() != state.begin()};
  }
}
