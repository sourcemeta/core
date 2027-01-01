#include <sourcemeta/core/stacktrace.h>

#include <array>   // std::array
#include <csignal> // raise, sigaction, sigaltstack, stack_t, SIG*, SA_ONSTACK

#if defined(_MSC_VER)
#define STACKTRACE_TEST_NOINLINE __declspec(noinline)
#else
#define STACKTRACE_TEST_NOINLINE __attribute__((noinline))
#endif

namespace sourcemeta_core_stacktrace_test {

// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
volatile int sink{0};

auto install_from_handler(int) -> void;
auto crash_deepest() -> void;
auto crash_middle() -> void;

STACKTRACE_TEST_NOINLINE auto crash_deepest() -> void {
  // NOLINTNEXTLINE(cert-err33-c)
  ::raise(SIGABRT);
  sink = sink + 1;
}

STACKTRACE_TEST_NOINLINE auto crash_middle() -> void {
  crash_deepest();
  sink = sink + 1;
}

// The system refuses to replace a signal stack from a handler running on it
auto install_from_handler(int) -> void {
  sourcemeta::core::stacktrace_on_crash();
}

// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
alignas(16) std::array<unsigned char, 1 << 16> occupied_stack{};

} // namespace sourcemeta_core_stacktrace_test

auto main() -> int {
  stack_t signal_stack{};
  signal_stack.ss_sp = sourcemeta_core_stacktrace_test::occupied_stack.data();
  signal_stack.ss_size = sourcemeta_core_stacktrace_test::occupied_stack.size();
  signal_stack.ss_flags = 0;
  if (::sigaltstack(&signal_stack, nullptr) != 0) {
    return 0;
  }

  struct sigaction action{};
  action.sa_handler = &sourcemeta_core_stacktrace_test::install_from_handler;
  action.sa_flags = SA_ONSTACK;
  sigemptyset(&action.sa_mask);
  if (::sigaction(SIGUSR1, &action, nullptr) != 0 || ::raise(SIGUSR1) != 0) {
    return 0;
  }

  sourcemeta_core_stacktrace_test::crash_middle();
  return 0;
}
