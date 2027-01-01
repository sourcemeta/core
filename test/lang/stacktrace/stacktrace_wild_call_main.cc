#include <sourcemeta/core/stacktrace.h>

#include <cstdint> // std::uintptr_t

auto main() -> int {
  sourcemeta::core::stacktrace_on_crash();
  // No program has anything to run this close to the start of its memory
  volatile std::uintptr_t address{0x1000};
  // NOLINTNEXTLINE(performance-no-int-to-ptr)
  reinterpret_cast<void (*)()>(address)();
  return 0;
}
