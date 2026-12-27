#include <sourcemeta/core/process.h>
#include <sourcemeta/core/test.h>

#include <dirent.h>  // DIR, dirent, readdir
#include <fcntl.h>   // fcntl, F_GETFL
#include <poll.h>    // poll, pollfd, nfds_t
#include <pthread.h> // pthread_sigmask
#include <spawn.h> // posix_spawn_file_actions_t, posix_spawn_file_actions_adddup2, posix_spawn_file_actions_addchdir_np
#include <sys/resource.h> // getrlimit, rlimit, RLIM_INFINITY
#include <unistd.h> // read, write, sysconf, ssize_t, _SC_CLK_TCK, _SC_PAGESIZE, STDIN_FILENO, STDOUT_FILENO, STDERR_FILENO

#include <array> // std::array
#include <cerrno> // errno, EIO, EBADF, EINTR, EAGAIN, EINVAL, EFAULT, ENOMEM, EPIPE
#include <chrono>      // std::chrono::nanoseconds
#include <csignal>     // sigpending, sigset_t
#include <cstdarg>     // va_list, va_start, va_arg, va_end
#include <cstddef>     // std::size_t
#include <cstdint>     // std::uint64_t
#include <string>      // std::string
#include <string_view> // std::string_view
#include <utility>     // std::exchange

namespace {
// These tests run sequentially. Each injected error is consumed once, so
// retries and cleanup go through to libc.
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
  bool fail_directory{false};
  bool fail_mask{false};
  bool fail_pending{false};
  bool fail_limit{false};
  bool unlimited{false};
  bool empty_directory{false};
};

auto current() -> Scenario & {
  static Scenario state;
  return state;
}

constexpr std::string_view STAT_RECORD{
    "1 (a ) b) S 0 0 0 0 0 0 0 0 0 0 10 5 0 0 0 0 0 0 20 4096 1\n"};

auto expected_cpu_time() -> std::chrono::nanoseconds {
  return std::chrono::nanoseconds{15000000000LL / sysconf(_SC_CLK_TCK)};
}

struct ProcStatWithoutUsage {
  std::string_view name;
  std::string_view record;
  std::size_t padding{0};
};

struct MissingStartTime {
  std::string_view name;
  std::string_view record;
};

struct NonBlockingSetupFailure {
  std::string_view name;
  int call;
};

struct DuplicationFailure {
  std::string_view name;
  int target;
};

struct ReadRetry {
  std::string_view name;
  int error;
};

struct WriteRetry {
  std::string_view name;
  int error;
};
} // namespace

// The relocatable link redirects only Process references to these symbols.
// NOLINTBEGIN(bugprone-reserved-identifier,cert-dcl37-c,cert-dcl51-cpp,readability-identifier-naming)
extern "C" {
auto __wrap_read(int descriptor, void *buffer, std::size_t size) -> ssize_t {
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
  return ::read(descriptor, buffer, size);
}

auto __wrap_write(int descriptor, const void *buffer, std::size_t size)
    -> ssize_t {
  if (std::exchange(current().zero_write, false)) {
    return 0;
  }
  if (current().write_error != 0) {
    const auto error = std::exchange(current().write_error, 0);
    errno = error;
    return -1;
  }
  return ::write(descriptor, buffer, size);
}

auto __wrap_poll(pollfd *fds, nfds_t count, int timeout) -> int {
  if (current().poll_error != 0) {
    errno = std::exchange(current().poll_error, 0);
    return -1;
  }
  return ::poll(fds, count, timeout);
}

auto __wrap_fcntl(int descriptor, int command, ...) -> int {
  if (current().flags_call > 0) {
    current().flags_call -= 1;
    if (current().flags_call == 0) {
      errno = EBADF;
      return -1;
    }
  }
  if (command == F_GETFL) {
    return ::fcntl(descriptor, command);
  }
  va_list arguments;
  va_start(arguments, command);
  const int value = va_arg(arguments, int);
  va_end(arguments);
  return ::fcntl(descriptor, command, value);
}

auto __wrap_pthread_sigmask(int how, const sigset_t *set, sigset_t *previous)
    -> int {
  if (std::exchange(current().fail_mask, false)) {
    return EINVAL;
  }
  return ::pthread_sigmask(how, set, previous);
}

auto __wrap_sigpending(sigset_t *set) -> int {
  if (std::exchange(current().fail_pending, false)) {
    errno = EFAULT;
    return -1;
  }
  return ::sigpending(set);
}

auto __wrap_posix_spawn_file_actions_adddup2(
    posix_spawn_file_actions_t *actions, int from, int destination) -> int {
  if (current().duplicate == destination) {
    current().duplicate = -1;
    return ENOMEM;
  }
  return ::posix_spawn_file_actions_adddup2(actions, from, destination);
}

auto __wrap_posix_spawn_file_actions_addchdir_np(
    posix_spawn_file_actions_t *actions, const char *path) -> int {
  if (std::exchange(current().fail_directory, false)) {
    return ENOMEM;
  }
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
  return ::posix_spawn_file_actions_addchdir_np(actions, path);
#pragma GCC diagnostic pop
}

auto __wrap_sysconf(int name) -> long {
  if (name == current().unavailable) {
    current().unavailable = -1;
    return -1;
  }
  return ::sysconf(name);
}

auto __wrap_getrlimit(int resource, rlimit *limit) -> int {
  if (std::exchange(current().fail_limit, false)) {
    errno = EINVAL;
    return -1;
  }
  if (std::exchange(current().unlimited, false)) {
    *limit = {.rlim_cur = RLIM_INFINITY, .rlim_max = RLIM_INFINITY};
    return 0;
  }
  return ::getrlimit(resource, limit);
}

auto __wrap_readdir(DIR *directory) -> dirent * {
  if (std::exchange(current().empty_directory, false)) {
    return nullptr;
  }
  return ::readdir(directory);
}
}

// NOLINTEND(bugprone-reserved-identifier,cert-dcl37-c,cert-dcl51-cpp,readability-identifier-naming)

TEST_TABLE(ProcStatWithoutUsage,
           {.name = "without_command", .record = "no command"},
           {.name = "with_trailing_spaces", .record = "1 (x)  "},
           {.name = "with_only_state", .record = "1 (x) S"},
           {.name = "with_only_state_and_newline", .record = "1 (x) S\n"},
           {.name = "with_invalid_system_time",
            .record = "1 (x) S 0 0 0 0 0 0 0 0 0 0 10 bad"},
           {.name = "full_malformed_buffer", .record = "", .padding = 1024}) {
  std::string record{test_case.record};
  record.append(test_case.padding, 'x');
  current() = {.data = record};
  const auto usage{sourcemeta::core::process_usage()};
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

TEST_TABLE(MissingStartTime,
           {.name = "non_numeric_boot_time", .record = "\nbt\nbtime x"},
           {.name = "overflowing_boot_time",
            .record = "btime 999999999999999999999"},
           {.name = "without_boot_time", .record = "cpu 1\n"},
           {.name = "without_process_start_ticks", .record = "btime 1\n"}) {
  current() = {.data = test_case.record};
  const auto start{sourcemeta::core::process_start_time()};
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

TEST_TABLE(NonBlockingSetupFailure, {.name = "input_get_flags", .call = 1},
           {.name = "input_set_flags", .call = 2},
           {.name = "output_get_flags", .call = 3},
           {.name = "output_set_flags", .call = 4},
           {.name = "error_get_flags", .call = 5},
           {.name = "error_set_flags", .call = 6}) {
  const auto before{sourcemeta::core::process_descriptors()};
  current() = {.flags_call = test_case.call};
  EXPECT_THROW(sourcemeta::core::spawn_and_capture(
                   "/bin/true", {}, {.standard_input = "payload"}),
               sourcemeta::core::ProcessSpawnError,
               "Process terminated abnormally");
  const auto fault{std::exchange(current(), {})};
  EXPECT_EQ(fault.flags_call, 0);
  EXPECT_EQ(sourcemeta::core::process_descriptors().open.value(),
            before.open.value());
}

TEST_TABLE(DuplicationFailure, {.name = "input", .target = STDIN_FILENO},
           {.name = "output", .target = STDOUT_FILENO},
           {.name = "error", .target = STDERR_FILENO}) {
  const auto before{sourcemeta::core::process_descriptors()};
  current() = {.duplicate = test_case.target};
  EXPECT_THROW(sourcemeta::core::spawn_and_capture(
                   "/bin/true", {}, {.standard_input = "payload"}),
               sourcemeta::core::ProcessSpawnError,
               "Process terminated abnormally");
  const auto fault{std::exchange(current(), {})};
  EXPECT_EQ(fault.duplicate, -1);
  EXPECT_EQ(sourcemeta::core::process_descriptors().open.value(),
            before.open.value());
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

TEST_TABLE(ReadRetry, {.name = "interrupted", .error = EINTR},
           {.name = "would_block", .error = EAGAIN}) {
  current() = {.read_error = test_case.error};
  const auto result{sourcemeta::core::spawn_and_capture(
      "/bin/cat", {}, {.standard_input = "payload"})};
  const auto fault{std::exchange(current(), {})};
  EXPECT_EQ(fault.read_error, 0);
  EXPECT_EQ(result.exit_code.value(), 0);
  EXPECT_EQ(result.standard_output, "payload");
  EXPECT_EQ(result.standard_error, "");
}

TEST_TABLE(WriteRetry, {.name = "interrupted", .error = EINTR},
           {.name = "would_block", .error = EAGAIN}) {
  current() = {.write_error = test_case.error};
  const auto result{sourcemeta::core::spawn_and_capture(
      "/bin/cat", {}, {.standard_input = "payload"})};
  const auto fault{std::exchange(current(), {})};
  EXPECT_EQ(fault.write_error, 0);
  EXPECT_EQ(result.exit_code.value(), 0);
  EXPECT_EQ(result.standard_output, "payload");
  EXPECT_EQ(result.standard_error, "");
}

TEST(failed_poll_reports_a_spawn_error) {
  current() = {.poll_error = EIO};
  EXPECT_THROW(sourcemeta::core::spawn_and_capture("/bin/true", {}),
               sourcemeta::core::ProcessSpawnError,
               "Process terminated abnormally");
  const auto fault = std::exchange(current(), {});
  EXPECT_EQ(fault.poll_error, 0);
}

TEST(permanent_pipe_write_error_closes_input_without_retry) {
  current() = {.write_error = EPIPE};
  const auto result{sourcemeta::core::spawn_and_capture(
      "/bin/cat", {}, {.standard_input = "payload"})};
  const auto fault{std::exchange(current(), {})};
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
