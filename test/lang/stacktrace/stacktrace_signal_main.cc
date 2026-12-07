#include <sourcemeta/core/stacktrace.h>

#include <csignal> // raise

#if defined(_MSC_VER)
#define STACKTRACE_TEST_NOINLINE __declspec(noinline)
#else
#define STACKTRACE_TEST_NOINLINE __attribute__((noinline))
#endif

namespace sourcemeta_core_stacktrace_test {

// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
volatile int sink{0};

auto crash_deepest() -> void;
auto crash_middle() -> void;

STACKTRACE_TEST_NOINLINE auto crash_deepest() -> void {
  // NOLINTNEXTLINE(cert-err33-c)
  ::raise(STACKTRACE_TEST_SIGNAL);
  sink = sink + 1;
}

STACKTRACE_TEST_NOINLINE auto crash_middle() -> void {
  crash_deepest();
  sink = sink + 1;
}

} // namespace sourcemeta_core_stacktrace_test

auto main() -> int {
  sourcemeta::core::stacktrace_on_crash();
  // Asking twice leaves the same handler in place, which a program that links
  // more than one component asking for it relies on
  sourcemeta::core::stacktrace_on_crash();
  sourcemeta_core_stacktrace_test::crash_middle();
  return 0;
}
