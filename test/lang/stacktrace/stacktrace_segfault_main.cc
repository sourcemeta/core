#include <sourcemeta/core/stacktrace.h>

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
  volatile int *volatile null_pointer{nullptr};
  *null_pointer = 42;
}

STACKTRACE_TEST_NOINLINE auto crash_middle() -> void {
  crash_deepest();
  sink = sink + 1;
}

} // namespace sourcemeta_core_stacktrace_test

auto main() -> int {
  sourcemeta::core::stacktrace_on_crash();
  sourcemeta_core_stacktrace_test::crash_middle();
  return 0;
}
