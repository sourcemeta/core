#include <sourcemeta/core/process.h>
#include <sourcemeta/core/test.h>

#include <dirent.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <spawn.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

#include <array>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <string_view>
#include <utility>

namespace {
// Each fault applies to one call in the invoking thread. All other calls go
// through to libc, including the retry and cleanup paths under test.
struct Scenario {
  std::string_view data{};
  int next_error{0};
  int read_error{0};
  int failed_read_descriptor{-1};
  int write_error{0};
  int poll_error{0};
  int flags_call{0};
  int duplicate{-1};
  int unavailable{-1};
  bool retried_failed_read{false};
  bool zero_write{false};
  bool interrupt_wait{false};
  bool fail_directory{false};
  bool fail_mask{false};
  bool fail_pending{false};
  bool fail_limit{false};
  bool unlimited{false};
  bool empty_directory{false};
};

auto current() -> Scenario & {
  static thread_local Scenario state;
  return state;
}
} // namespace

// GNU ld requires the exact __wrap_ and __real_ symbol names.
// NOLINTBEGIN(bugprone-reserved-identifier,cert-dcl37-c,cert-dcl51-cpp,readability-identifier-naming)
extern "C" {
auto __real_read(int, void *, size_t) -> ssize_t;

auto __wrap_read(int descriptor, void *buffer, size_t size) -> ssize_t {
  if (descriptor == current().failed_read_descriptor) {
    current().retried_failed_read = true;
  }
  if (current().read_error != 0) {
    const auto error = std::exchange(current().read_error, 0);
    if (error == EIO) {
      current().failed_read_descriptor = descriptor;
    }
    errno = error;
    return -1;
  }
  if (current().data.data() != nullptr) {
    const auto count = current().data.copy(static_cast<char *>(buffer), size);
    current().data.remove_prefix(count);
    current().read_error = std::exchange(current().next_error, 0);
    return static_cast<ssize_t>(count);
  }
  return __real_read(descriptor, buffer, size);
}

auto __real_write(int, const void *, size_t) -> ssize_t;

auto __wrap_write(int descriptor, const void *buffer, size_t size) -> ssize_t {
  if (std::exchange(current().zero_write, false)) {
    return 0;
  }
  if (current().write_error != 0) {
    const auto error = std::exchange(current().write_error, 0);
    if (error == EPIPE) {
      if (std::raise(SIGPIPE) != 0) {
        std::abort();
      }
    }
    errno = error;
    return -1;
  }
  return __real_write(descriptor, buffer, size);
}

auto __real_poll(pollfd *, nfds_t, int) -> int;

auto __wrap_poll(pollfd *fds, nfds_t count, int timeout) -> int {
  if (current().poll_error != 0) {
    errno = std::exchange(current().poll_error, 0);
    return -1;
  }
  return __real_poll(fds, count, timeout);
}

auto __real_waitpid(pid_t, int *, int) -> pid_t;

auto __wrap_waitpid(pid_t pid, int *status, int options) -> pid_t {
  if (std::exchange(current().interrupt_wait, false)) {
    errno = EINTR;
    return -1;
  }
  return __real_waitpid(pid, status, options);
}

auto __real_fcntl(int, int, ...) -> int;

auto __wrap_fcntl(int descriptor, int command, ...) -> int {
  if (current().flags_call > 0) {
    current().flags_call -= 1;
    if (current().flags_call == 0) {
      errno = EBADF;
      return -1;
    }
  }
  if (command == F_GETFL) {
    return __real_fcntl(descriptor, command);
  }
  va_list arguments;
  va_start(arguments, command);
  const int value = va_arg(arguments, int);
  va_end(arguments);
  return __real_fcntl(descriptor, command, value);
}

auto __real_pthread_sigmask(int, const sigset_t *, sigset_t *) -> int;

auto __wrap_pthread_sigmask(int how, const sigset_t *set, sigset_t *previous)
    -> int {
  if (std::exchange(current().fail_mask, false)) {
    return EINVAL;
  }
  return __real_pthread_sigmask(how, set, previous);
}

auto __real_sigpending(sigset_t *) -> int;

auto __wrap_sigpending(sigset_t *set) -> int {
  if (std::exchange(current().fail_pending, false)) {
    errno = EFAULT;
    return -1;
  }
  return __real_sigpending(set);
}

auto __real_posix_spawn_file_actions_adddup2(posix_spawn_file_actions_t *, int,
                                             int) -> int;

auto __wrap_posix_spawn_file_actions_adddup2(
    posix_spawn_file_actions_t *actions, int from, int destination) -> int {
  if (current().duplicate == destination) {
    current().duplicate = -1;
    return ENOMEM;
  }
  return __real_posix_spawn_file_actions_adddup2(actions, from, destination);
}

auto __real_posix_spawn_file_actions_addchdir_np(posix_spawn_file_actions_t *,
                                                 const char *) -> int;

auto __wrap_posix_spawn_file_actions_addchdir_np(
    posix_spawn_file_actions_t *actions, const char *path) -> int {
  if (std::exchange(current().fail_directory, false)) {
    return ENOMEM;
  }
  return __real_posix_spawn_file_actions_addchdir_np(actions, path);
}

auto __real_sysconf(int) -> long;

auto __wrap_sysconf(int name) -> long {
  if (name == current().unavailable) {
    current().unavailable = -1;
    return -1;
  }
  return __real_sysconf(name);
}

auto __real_getrlimit(int, rlimit *) -> int;

auto __wrap_getrlimit(int resource, rlimit *limit) -> int {
  if (std::exchange(current().fail_limit, false)) {
    errno = EINVAL;
    return -1;
  }
  if (std::exchange(current().unlimited, false)) {
    *limit = {.rlim_cur = RLIM_INFINITY, .rlim_max = RLIM_INFINITY};
    return 0;
  }
  return __real_getrlimit(resource, limit);
}

auto __real_readdir(DIR *) -> dirent *;

auto __wrap_readdir(DIR *directory) -> dirent * {
  if (std::exchange(current().empty_directory, false)) {
    return nullptr;
  }
  return __real_readdir(directory);
}
}

// NOLINTEND(bugprone-reserved-identifier,cert-dcl37-c,cert-dcl51-cpp,readability-identifier-naming)

namespace {
constexpr std::string_view STAT_RECORD{
    "1 (a ) b) S 0 0 0 0 0 0 0 0 0 0 10 5 0 0 0 0 0 0 20 4096 1\n"};

auto expected_cpu_time() -> std::chrono::nanoseconds {
  return std::chrono::nanoseconds{15000000000LL / sysconf(_SC_CLK_TCK)};
}
} // namespace

TEST(proc_stat_does_not_report_measurements_from_malformed_records) {
  for (const std::string_view record :
       {"no command", "1 (x)  ", "1 (x) S", "1 (x) S\n",
        "1 (x) S 0 0 0 0 0 0 0 0 0 0 10 bad"}) {
    current() = {.data = record};
    const auto usage = sourcemeta::core::process_usage();
    current() = {};
    EXPECT_FALSE(usage.cpu_time.has_value());
    EXPECT_FALSE(usage.virtual_bytes.has_value());
    EXPECT_FALSE(usage.resident_bytes.has_value());
  }
}

TEST(proc_stat_does_not_report_measurements_from_full_malformed_buffer) {
  const std::string full(1024, 'x');
  current() = {.data = full};
  const auto usage = sourcemeta::core::process_usage();
  current() = {};
  EXPECT_FALSE(usage.cpu_time.has_value());
  EXPECT_FALSE(usage.virtual_bytes.has_value());
  EXPECT_FALSE(usage.resident_bytes.has_value());
}

TEST(proc_stat_retries_interrupted_read) {
  current() = {.data = STAT_RECORD, .read_error = EINTR};
  const auto usage = sourcemeta::core::process_usage();
  const auto fault = std::exchange(current(), {});
  EXPECT_EQ(fault.read_error, 0);
  EXPECT_EQ(usage.cpu_time.value(), expected_cpu_time());
  EXPECT_EQ(usage.virtual_bytes.value(), 4096U);
  EXPECT_EQ(usage.resident_bytes.value(),
            static_cast<std::uint64_t>(sysconf(_SC_PAGESIZE)));
}

TEST(proc_stat_without_clock_ticks_still_reports_memory) {
  current() = {.data = STAT_RECORD, .unavailable = _SC_CLK_TCK};
  const auto usage = sourcemeta::core::process_usage();
  current() = {};
  EXPECT_FALSE(usage.cpu_time.has_value());
  EXPECT_EQ(usage.virtual_bytes.value(), 4096U);
  EXPECT_EQ(usage.resident_bytes.value(),
            static_cast<std::uint64_t>(sysconf(_SC_PAGESIZE)));
}

TEST(proc_stat_without_page_size_still_reports_cpu_and_virtual_memory) {
  current() = {.data = STAT_RECORD, .unavailable = _SC_PAGESIZE};
  const auto usage = sourcemeta::core::process_usage();
  current() = {};
  EXPECT_EQ(usage.cpu_time.value(), expected_cpu_time());
  EXPECT_EQ(usage.virtual_bytes.value(), 4096U);
  EXPECT_FALSE(usage.resident_bytes.has_value());
}

TEST(proc_stat_read_error_releases_descriptor) {
  current() = {};
  const auto before = sourcemeta::core::process_descriptors();
  current() = {.read_error = EIO};
  const auto usage = sourcemeta::core::process_usage();
  current() = {};
  EXPECT_FALSE(usage.cpu_time.has_value());
  EXPECT_FALSE(usage.virtual_bytes.has_value());
  EXPECT_FALSE(usage.resident_bytes.has_value());
  EXPECT_EQ(sourcemeta::core::process_descriptors().open.value(),
            before.open.value());
}

TEST(boot_time_read_error_releases_descriptor) {
  current() = {};
  const auto before = sourcemeta::core::process_descriptors();
  current() = {.read_error = EIO};
  const auto start = sourcemeta::core::process_start_time();
  current() = {};
  EXPECT_FALSE(start.has_value());
  EXPECT_EQ(sourcemeta::core::process_descriptors().open.value(),
            before.open.value());
}

TEST(process_start_ticks_read_error_releases_descriptor) {
  current() = {};
  const auto before = sourcemeta::core::process_descriptors();
  current() = {.data = "btime 1\n", .next_error = EIO};
  const auto start = sourcemeta::core::process_start_time();
  current() = {};
  EXPECT_FALSE(start.has_value());
  EXPECT_EQ(sourcemeta::core::process_descriptors().open.value(),
            before.open.value());
}

TEST(start_time_requires_valid_boot_time) {
  for (const std::string_view record :
       {"\nbt\nbtime x", "btime 999999999999999999999", "cpu 1\n"}) {
    current() = {.data = record};
    const auto start = sourcemeta::core::process_start_time();
    current() = {};
    EXPECT_FALSE(start.has_value());
  }
}

TEST(start_time_requires_process_start_ticks) {
  current() = {.data = "btime 1\n"};
  const auto start = sourcemeta::core::process_start_time();
  current() = {};
  EXPECT_FALSE(start.has_value());
}

TEST(start_time_requires_clock_frequency) {
  current() = {.unavailable = _SC_CLK_TCK};
  const auto start = sourcemeta::core::process_start_time();
  current() = {};
  EXPECT_FALSE(start.has_value());
}

TEST(start_time_retries_interrupted_boot_time_read) {
  current() = {};
  const auto before = sourcemeta::core::process_start_time();
  current() = {.read_error = EINTR};
  const auto after = sourcemeta::core::process_start_time();
  const auto fault = std::exchange(current(), {});
  EXPECT_EQ(fault.read_error, 0);
  EXPECT_EQ(after.value(), before.value());
}

TEST(empty_descriptor_listing_does_not_underflow) {
  current() = {.empty_directory = true};
  const auto descriptors = sourcemeta::core::process_descriptors();
  current() = {};
  EXPECT_EQ(descriptors.open.value(), 0U);
}

TEST(descriptor_limit_query_failure_still_reports_open_descriptors) {
  current() = {};
  const auto before = sourcemeta::core::process_descriptors();
  current() = {.fail_limit = true};
  const auto descriptors = sourcemeta::core::process_descriptors();
  current() = {};
  EXPECT_EQ(descriptors.open.value(), before.open.value());
  EXPECT_FALSE(descriptors.maximum.has_value());
}

TEST(unlimited_descriptor_ceiling_has_no_maximum) {
  current() = {};
  const auto before = sourcemeta::core::process_descriptors();
  current() = {.unlimited = true};
  const auto descriptors = sourcemeta::core::process_descriptors();
  current() = {};
  EXPECT_EQ(descriptors.open.value(), before.open.value());
  EXPECT_FALSE(descriptors.maximum.has_value());
}

TEST(spawn_non_blocking_setup_failure_releases_all_pipes) {
  current() = {};
  const auto before = sourcemeta::core::process_descriptors();
  for (int call = 1; call <= 6; ++call) {
    current() = {.flags_call = call};
    EXPECT_THROW(sourcemeta::core::spawn_and_capture("/bin/true", {}),
                 sourcemeta::core::ProcessSpawnError,
                 "Process terminated abnormally");
    const auto fault = std::exchange(current(), {});
    EXPECT_EQ(fault.flags_call, 0);
    EXPECT_EQ(sourcemeta::core::process_descriptors().open.value(),
              before.open.value());
  }
}

TEST(spawn_duplication_failure_releases_all_pipes) {
  current() = {};
  const auto before = sourcemeta::core::process_descriptors();
  for (const int target : {STDIN_FILENO, STDOUT_FILENO, STDERR_FILENO}) {
    current() = {.duplicate = target};
    EXPECT_THROW(sourcemeta::core::spawn_and_capture("/bin/true", {}),
                 sourcemeta::core::ProcessSpawnError,
                 "Process terminated abnormally");
    const auto fault = std::exchange(current(), {});
    EXPECT_EQ(fault.duplicate, -1);
    EXPECT_EQ(sourcemeta::core::process_descriptors().open.value(),
              before.open.value());
  }
}

TEST(spawn_directory_setup_failure_releases_all_pipes) {
  current() = {};
  const auto before = sourcemeta::core::process_descriptors();
  current() = {.fail_directory = true};
  EXPECT_THROW(sourcemeta::core::spawn_and_capture("/bin/true", {}),
               sourcemeta::core::ProcessSpawnError,
               "Process terminated abnormally");
  const auto fault = std::exchange(current(), {});
  EXPECT_FALSE(fault.fail_directory);
  EXPECT_EQ(sourcemeta::core::process_descriptors().open.value(),
            before.open.value());
}

TEST(transfer_retries_transient_read_errors_without_losing_bytes) {
  for (const int error : {EINTR, EAGAIN}) {
    current() = {.read_error = error};
    const auto result = sourcemeta::core::spawn_and_capture(
        "/bin/cat", {}, {.standard_input = "payload"});
    const auto fault = std::exchange(current(), {});
    EXPECT_EQ(fault.read_error, 0);
    EXPECT_EQ(result.exit_code.value(), 0);
    EXPECT_EQ(result.standard_output, "payload");
    EXPECT_EQ(result.standard_error, "");
  }
}

TEST(transfer_retries_transient_write_errors_without_losing_bytes) {
  for (const int error : {EINTR, EAGAIN}) {
    current() = {.write_error = error};
    const auto result = sourcemeta::core::spawn_and_capture(
        "/bin/cat", {}, {.standard_input = "payload"});
    const auto fault = std::exchange(current(), {});
    EXPECT_EQ(fault.write_error, 0);
    EXPECT_EQ(result.exit_code.value(), 0);
    EXPECT_EQ(result.standard_output, "payload");
    EXPECT_EQ(result.standard_error, "");
  }
}

TEST(transfer_retries_interrupted_poll_without_losing_bytes) {
  current() = {.poll_error = EINTR};
  const auto result = sourcemeta::core::spawn_and_capture(
      "/bin/cat", {}, {.standard_input = "payload"});
  const auto fault = std::exchange(current(), {});
  EXPECT_EQ(fault.poll_error, 0);
  EXPECT_EQ(result.exit_code.value(), 0);
  EXPECT_EQ(result.standard_output, "payload");
  EXPECT_EQ(result.standard_error, "");
}

TEST(interrupted_wait_preserves_child_exit_code) {
  current() = {.interrupt_wait = true};
  const std::array<std::string_view, 2> arguments{{"-c", "exit 23"}};
  const auto result = sourcemeta::core::spawn("/bin/sh", arguments);
  const auto fault = std::exchange(current(), {});
  EXPECT_FALSE(fault.interrupt_wait);
  EXPECT_EQ(result, 23);
}

TEST(failed_poll_reports_a_spawn_error) {
  current() = {.poll_error = EIO};
  EXPECT_THROW(sourcemeta::core::spawn_and_capture("/bin/true", {}),
               sourcemeta::core::ProcessSpawnError,
               "Process terminated abnormally");
  const auto fault = std::exchange(current(), {});
  EXPECT_EQ(fault.poll_error, 0);
}

TEST(broken_input_pipe_does_not_kill_the_caller) {
  current() = {.write_error = EPIPE};
  const auto result = sourcemeta::core::spawn_and_capture(
      "/bin/cat", {}, {.standard_input = "payload"});
  const auto fault = std::exchange(current(), {});
  EXPECT_EQ(fault.write_error, 0);
  EXPECT_EQ(result.exit_code.value(), 0);
  EXPECT_EQ(result.standard_output, "");
  EXPECT_EQ(result.standard_error, "");
}

TEST(failed_signal_mask_does_not_prevent_waiting_for_a_child) {
  current() = {.fail_mask = true};
  const std::array<std::string_view, 2> arguments{{"-c", "exit 23"}};
  const auto result = sourcemeta::core::spawn("/bin/sh", arguments);
  const auto fault = std::exchange(current(), {});
  EXPECT_FALSE(fault.fail_mask);
  EXPECT_EQ(result, 23);
}

TEST(failed_pending_signal_query_does_not_prevent_waiting_for_a_child) {
  current() = {.fail_pending = true};
  const std::array<std::string_view, 2> arguments{{"-c", "exit 23"}};
  const auto result = sourcemeta::core::spawn("/bin/sh", arguments);
  const auto fault = std::exchange(current(), {});
  EXPECT_FALSE(fault.fail_pending);
  EXPECT_EQ(result, 23);
}

TEST(permanent_pipe_read_error_closes_the_affected_stream_without_retry) {
  current() = {.read_error = EIO};
  const auto result = sourcemeta::core::spawn_and_capture("/bin/true", {});
  const auto fault = std::exchange(current(), {});
  EXPECT_NE(fault.failed_read_descriptor, -1);
  EXPECT_FALSE(fault.retried_failed_read);
  EXPECT_EQ(result.exit_code.value(), 0);
  EXPECT_EQ(result.standard_output, "");
  EXPECT_EQ(result.standard_error, "");
}

TEST(zero_length_write_closes_input_instead_of_spinning) {
  current() = {.zero_write = true};
  const auto result = sourcemeta::core::spawn_and_capture(
      "/bin/cat", {}, {.standard_input = "payload"});
  const auto fault = std::exchange(current(), {});
  EXPECT_FALSE(fault.zero_write);
  EXPECT_EQ(result.exit_code.value(), 0);
  EXPECT_EQ(result.standard_output, "");
  EXPECT_EQ(result.standard_error, "");
}
