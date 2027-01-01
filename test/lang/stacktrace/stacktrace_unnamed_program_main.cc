#include <sourcemeta/core/stacktrace.h>

#include <csignal> // raise, SIGABRT

auto main(int, char *argv[]) -> int {
  // Some systems report the main program under the name it was started with,
  // which a program is free to take away
  argv[0] = nullptr;
  sourcemeta::core::stacktrace_on_crash();
  // NOLINTNEXTLINE(cert-err33-c)
  ::raise(SIGABRT);
  return 0;
}
