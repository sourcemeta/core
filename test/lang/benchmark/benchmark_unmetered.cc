#include <sourcemeta/core/benchmark.h>

#include <sys/resource.h> // getrlimit, setrlimit, rlimit, RLIMIT_NOFILE

#include <cstdlib> // std::abort

namespace {

// The platform answers how much processor time was consumed through a file, so
// a program that may not open any gets no answer
auto set_descriptor_limit(const rlim_t value) -> rlim_t {
  rlimit limit{};
  if (getrlimit(RLIMIT_NOFILE, &limit) != 0) {
    std::abort();
  }

  const auto previous{limit.rlim_cur};
  limit.rlim_cur = value;
  if (setrlimit(RLIMIT_NOFILE, &limit) != 0) {
    std::abort();
  }

  return previous;
}

} // namespace

BENCHMARK(unmetered_start) {
  const auto previous{set_descriptor_limit(0)};
  for (auto iteration : state) {
    set_descriptor_limit(previous);
  }
}

BENCHMARK(unmetered_finish) {
  rlim_t previous{0};
  for (auto iteration : state) {
    previous = set_descriptor_limit(0);
  }

  set_descriptor_limit(previous);
}
