// A program for the script runner to run. It does only what a script asks of
// it, so that a fixture can exercise a command without depending on any real
// tool being present

#include <sourcemeta/core/gzip.h>
#include <sourcemeta/core/io.h>
#include <sourcemeta/core/numeric.h>
#include <sourcemeta/core/options.h>
#include <sourcemeta/core/process.h>

#include <algorithm>    // std::ranges::replace
#include <cstddef>      // std::size_t
#include <cstdint>      // std::uint8_t
#include <cstdio>       // stdout
#include <cstdlib>      // EXIT_SUCCESS, EXIT_FAILURE, std::getenv, std::free
#include <filesystem>   // std::filesystem
#include <iostream>     // std::cin, std::cout, std::cerr
#include <map>          // std::map
#include <string>       // std::string, std::stoi
#include <string_view>  // std::string_view
#include <system_error> // std::errc
#include <utility>      // std::move

#if defined(_WIN32)
#include <fcntl.h> // _O_BINARY
#include <io.h>    // _setmode, _fileno
#endif

// Read a variable of the environment this program was started with. The
// standard way of doing so is deprecated by one toolchain over a hazard that
// does not arise here, as the value is copied before anything else can run
static auto inherited(const std::string &name) -> std::string {
#if defined(_MSC_VER)
  char *value{nullptr};
  std::size_t size{0};
  if (::_dupenv_s(&value, &size, name.c_str()) != 0 || value == nullptr) {
    return {};
  }

  std::string result{value};
  std::free(value);
  return result;
#else
  const char *const value{std::getenv(name.c_str())};
  return value == nullptr ? std::string{} : std::string{value};
#endif
}

// Emit an arbitrary byte, so that a fixture can hand the runner something that
// is not text at all. Whether it did so is reported, as an odd number of
// digits would otherwise quietly emit one byte fewer than the fixture meant
static auto write_bytes(const std::string_view hex) -> bool {
  if (hex.size() % 2 != 0) {
    return false;
  }

  for (std::size_t index{0}; index < hex.size(); index += 2) {
    std::cout.put(static_cast<char>(
        std::stoi(std::string{hex.substr(index, 2)}, nullptr, 16)));
  }

  return true;
}

auto main(int argc, char *argv[]) -> int {
#if defined(_WIN32)
  // Say exactly what the fixture asked for. The standard output of a program is
  // otherwise in text mode here, which turns every line feed into a carriage
  // return and a line feed, so a fixture asking for one of its own would get
  // two
  _setmode(_fileno(stdout), _O_BINARY);
#endif

  sourcemeta::core::Options application;
  application.option("out", {});
  application.option("err", {});
  application.option("code", {});
  application.option("env", {});
  application.option("bytes", {});
  application.option("crlf", {});
  application.option("gunzip", {});
  application.option("unterminated", {});
  application.option("launch-without-path", {});
  application.option("filesystem-status", {});
  application.option("filesystem-create-directories", {});
  application.flag("cat", {});
  application.flag("pwd", {});
  application.parse(argc, argv);

  // Launch with an explicit environment instead of removing a variable by
  // name in a shell: Windows can spell its inherited search path as Path.
  if (application.contains("launch-without-path")) {
    std::map<std::string_view, std::string> values;
    for (const auto *const name : {"SYSTEMROOT", "COMSPEC", "TEMP", "TMP",
                                   "TMPDIR", "LLVM_PROFILE_FILE"}) {
      auto value{inherited(name)};
      if (!value.empty()) {
        values.emplace(name, std::move(value));
      }
    }

    std::map<std::string_view, std::string_view> environment;
    for (const auto &entry : values) {
      environment.emplace(entry.first, entry.second);
    }

    const auto output{sourcemeta::core::spawn_and_capture(
        std::string{application.at("launch-without-path").front()},
        application.positional(), {.environment = environment})};
    std::cout << output.standard_output;
    std::cerr << output.standard_error;
    return output.exit_code.value_or(EXIT_FAILURE);
  }

  // Obtain the native diagnostic independently of the runner. The filesystem
  // tests still compare the complete TAP output, without assuming a particular
  // standard library's exception wording.
  if (application.contains("filesystem-status")) {
    try {
      [[maybe_unused]] const auto directory{std::filesystem::is_directory(
          std::string{application.at("filesystem-status").front()})};
    } catch (const std::filesystem::filesystem_error &error) {
      if (error.code() == std::errc::too_many_symbolic_link_levels) {
        std::cout << error.what() << "\n";
        return EXIT_SUCCESS;
      }
    }

    return EXIT_FAILURE;
  }

  if (application.contains("filesystem-create-directories")) {
    try {
      std::filesystem::create_directories(
          std::string{application.at("filesystem-create-directories").front()});
    } catch (const std::filesystem::filesystem_error &error) {
      if (error.code() == std::errc::not_a_directory) {
        std::cout << error.what() << "\n";
        return EXIT_SUCCESS;
      }
    }

    return EXIT_FAILURE;
  }

  for (const auto line : application.at("out")) {
    std::cout << line << "\n";
  }

  if (application.contains("pwd")) {
    auto directory{std::filesystem::current_path().string()};
    std::ranges::replace(directory, '\\', '/');
    std::cout << directory << "\n";
  }

  for (const auto name : application.at("env")) {
    std::cout << name << "=" << inherited(std::string{name}) << "\n";
  }

  for (const auto line : application.at("crlf")) {
    std::cout << line << "\r\n";
  }

  for (const auto hex : application.at("bytes")) {
    if (!write_bytes(hex)) {
      std::cerr << "not a whole number of bytes: " << hex << "\n";
      return EXIT_FAILURE;
    }
  }

  for (const auto name : application.at("gunzip")) {
    auto stream{sourcemeta::core::read_file(std::string{name})};
    const auto compressed{sourcemeta::core::read_to_string(stream)};
    std::cout << sourcemeta::core::gunzip(
        reinterpret_cast<const std::uint8_t *>(compressed.data()),
        compressed.size());
  }

  // Written without a closing terminator, which no command of the language
  // produces but a program under test certainly can
  for (const auto name : application.at("unterminated")) {
    sourcemeta::core::write_file(std::filesystem::path{std::string{name}},
                                 std::string_view{"gamma\nbeta\nalpha"});
  }

  if (application.contains("cat")) {
    std::cout << std::cin.rdbuf();
  }

  for (const auto argument : application.positional()) {
    std::cout << "argument: " << argument << "\n";
  }

  for (const auto line : application.at("err")) {
    std::cerr << line << "\n";
  }

  std::cout.flush();
  std::cerr.flush();

  if (application.contains("code")) {
    const auto code{
        sourcemeta::core::to_int64_t(application.at("code").front())};
    if (!code.has_value()) {
      std::cerr << "not an exit code: " << application.at("code").front()
                << "\n";
      return EXIT_FAILURE;
    }

    return static_cast<int>(code.value());
  }

  return EXIT_SUCCESS;
}
