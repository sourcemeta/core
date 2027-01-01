#include <sourcemeta/core/stacktrace.h>

#include <sys/mman.h> // mmap, MAP_*, PROT_READ

#include <cstddef> // std::size_t

auto main() -> int {
  sourcemeta::core::stacktrace_on_crash();
  // Memory that a program can read but that belongs to no library, as the code
  // that a just-in-time compiler writes does
  constexpr std::size_t MAPPING_SIZE{1 << 16};
  void *const mapping{::mmap(nullptr, MAPPING_SIZE, PROT_READ,
                             MAP_PRIVATE | MAP_ANONYMOUS, -1, 0)};
  if (mapping == MAP_FAILED) {
    return 0;
  }

  reinterpret_cast<void (*)()>(mapping)();
  return 0;
}
