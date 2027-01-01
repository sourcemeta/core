#include <sourcemeta/core/stacktrace.h>

#include <csignal> // raise, SIGABRT

#if defined(_MSC_VER)
#define STACKTRACE_TEST_NOINLINE __declspec(noinline)
#else
#define STACKTRACE_TEST_NOINLINE __attribute__((noinline))
#endif

namespace sourcemeta_core_stacktrace_test {

// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
volatile int sink{0};

auto crash_below(const int remaining) -> void;

// The work after the call keeps each level on the stack rather than letting
// the call replace it
STACKTRACE_TEST_NOINLINE auto crash_below(const int remaining) -> void {
  if (remaining == 0) {
    // NOLINTNEXTLINE(cert-err33-c)
    ::raise(SIGABRT);
  } else {
    crash_below(remaining - 1);
  }

  sink = sink + 1;
}

} // namespace sourcemeta_core_stacktrace_test

auto main() -> int {
  sourcemeta::core::stacktrace_on_crash();
  sourcemeta_core_stacktrace_test::crash_below(200);
  return 0;
}
