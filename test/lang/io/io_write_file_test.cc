#include <sourcemeta/core/io.h>
#include <sourcemeta/core/test.h>

#include <array>        // std::array
#include <cstddef>      // std::byte
#include <filesystem>   // std::filesystem
#include <fstream>      // std::ifstream, std::istreambuf_iterator,
                        // std::ofstream
#include <ios>          // std::ios::binary
#include <ostream>      // std::ostream
#include <span>         // std::span
#include <stdexcept>    // std::runtime_error
#include <string>       // std::string
#include <string_view>  // std::string_view
#include <system_error> // std::error_code

class IOWriteFileTest {
public:
  IOWriteFileTest(const IOWriteFileTest &) = delete;
  IOWriteFileTest(IOWriteFileTest &&) = delete;
  auto operator=(const IOWriteFileTest &) -> IOWriteFileTest & = delete;
  auto operator=(IOWriteFileTest &&) -> IOWriteFileTest & = delete;

protected:
  IOWriteFileTest() {
    std::filesystem::create_directories(this->workspace_);
  }

  ~IOWriteFileTest() {
    std::error_code error;
    std::filesystem::remove_all(this->workspace_, error);
  }

  // The tests are always sequential, so using the same path is safe
  std::filesystem::path workspace_{std::filesystem::path{BUILD_DIRECTORY} /
                                   "sourcemeta_core_io_write_test"};
};

TEST_F(IOWriteFileTest, string_view_creates_file) {
  const auto path{this->workspace_ / "out.txt"};
  sourcemeta::core::write_file(path, "hello");
  EXPECT_TRUE(std::filesystem::exists(path));
  EXPECT_EQ(sourcemeta::core::read_file_to_string(path), "hello");
}

TEST_F(IOWriteFileTest, empty_contents) {
  const auto path{this->workspace_ / "out.txt"};
  sourcemeta::core::write_file(path, "");
  EXPECT_TRUE(std::filesystem::exists(path));
  EXPECT_EQ(std::filesystem::file_size(path), 0);
}

TEST_F(IOWriteFileTest, byte_span_creates_file) {
  const auto path{this->workspace_ / "out.bin"};
  constexpr std::array<std::byte, 5> BYTES{{std::byte{0x48}, std::byte{0x65},
                                            std::byte{0x6c}, std::byte{0x6c},
                                            std::byte{0x6f}}};
  sourcemeta::core::write_file(path, std::span<const std::byte>{BYTES});
  EXPECT_TRUE(std::filesystem::exists(path));
  EXPECT_EQ(sourcemeta::core::read_file_to_string(path), "Hello");
}

TEST_F(IOWriteFileTest, callback_variant) {
  const auto path{this->workspace_ / "out.txt"};
  sourcemeta::core::write_file(path, [](std::ostream &stream) -> void {
    stream << "first";
    stream << " ";
    stream << "second";
  });
  EXPECT_EQ(sourcemeta::core::read_file_to_string(path), "first second");
}

TEST_F(IOWriteFileTest, creates_parent_directories) {
  const auto path{this->workspace_ / "a" / "b" / "c" / "deep.txt"};
  sourcemeta::core::write_file(path, "nested");
  EXPECT_TRUE(std::filesystem::exists(path));
  EXPECT_EQ(sourcemeta::core::read_file_to_string(path), "nested");
}

TEST_F(IOWriteFileTest, overwrites_existing_file) {
  const auto path{this->workspace_ / "out.txt"};
  sourcemeta::core::write_file(path, "original");
  sourcemeta::core::write_file(path, "replacement");
  EXPECT_EQ(sourcemeta::core::read_file_to_string(path), "replacement");
}

TEST_F(IOWriteFileTest, binary_writes_preserve_exact_bytes) {
  const auto path{this->workspace_ / "out.txt"};
  sourcemeta::core::write_file(path, "line one\nline two\n");

  std::ifstream stream{path, std::ios::binary};
  std::string actual;
  actual.assign(std::istreambuf_iterator<char>{stream},
                std::istreambuf_iterator<char>{});
  EXPECT_EQ(actual, "line one\nline two\n");
}

TEST_F(IOWriteFileTest, no_staging_file_created) {
  const auto path{this->workspace_ / "out.txt"};
  auto staging{path};
  staging += ".tmp";

  sourcemeta::core::write_file(path, "done");

  EXPECT_TRUE(std::filesystem::exists(path));
  EXPECT_FALSE(std::filesystem::exists(staging));
}

TEST_F(IOWriteFileTest, exception_in_callback_leaves_partial_file) {
  const auto path{this->workspace_ / "out.txt"};

  try {
    sourcemeta::core::write_file(path, [&path](std::ostream &stream) -> void {
      stream << "partial";
      if (!path.empty()) {
        throw std::runtime_error{"boom"};
      }
    });
    FAIL();
  } catch (const std::runtime_error &) {
    EXPECT_TRUE(std::filesystem::exists(path));
    EXPECT_EQ(sourcemeta::core::read_file_to_string(path), "partial");
  } catch (...) {
    FAIL();
  }
}

TEST_F(IOWriteFileTest, exception_in_callback_truncates_existing_file) {
  const auto path{this->workspace_ / "out.txt"};
  sourcemeta::core::write_file(path, "original");

  try {
    sourcemeta::core::write_file(path, [&path](std::ostream &) -> void {
      if (!path.empty()) {
        throw std::runtime_error{"boom"};
      }
    });
    FAIL();
  } catch (const std::runtime_error &) {
    EXPECT_TRUE(std::filesystem::exists(path));
    EXPECT_EQ(std::filesystem::file_size(path), 0);
  } catch (...) {
    FAIL();
  }
}

// POSIX permission bits don't map cleanly to Windows ACLs
#if !defined(_WIN32)
TEST_F(IOWriteFileTest, read_only_parent_throws_permission_error) {
  const auto read_only_dir{this->workspace_ / "locked"};
  std::filesystem::create_directory(read_only_dir);
  std::filesystem::permissions(read_only_dir,
                               std::filesystem::perms::owner_read |
                                   std::filesystem::perms::owner_exec,
                               std::filesystem::perm_options::replace);
  const auto path{read_only_dir / "out.txt"};

  // A process that bypasses the mode bits, such as one running as root, and a
  // filesystem that ignores them at all, both still write here. What the mode
  // amounts to is settled by trying it rather than by assuming
  const auto probe_path{read_only_dir / "probe.txt"};
  std::ofstream probe{probe_path};
  if (probe.is_open()) {
    probe.close();
    std::filesystem::remove(probe_path);
    sourcemeta::core::write_file(path, "written");
    EXPECT_EQ(sourcemeta::core::read_file_to_string(path), "written");
    return;
  }

  try {
    sourcemeta::core::write_file(path, "written");
    FAIL();
  } catch (const sourcemeta::core::IOFilePermissionError &error) {
    EXPECT_STREQ(error.what(), "Permission denied");
    EXPECT_EQ(error.path(), path);
  } catch (...) {
    FAIL();
  }
}
#endif

// A path that names a directory refuses the open for a reason of its own, and
// what the standard library raised for it is what reaches the caller, since
// only a refusal over permissions carries a meaning worth restating
TEST_F(IOWriteFileTest, path_that_names_a_directory) {
  const auto path{this->workspace_ / "folder"};
  std::filesystem::create_directories(path);
  try {
    sourcemeta::core::write_file(path, "hello");
    FAIL();
  } catch (const sourcemeta::core::IOFilePermissionError &) {
    FAIL();
  } catch (const std::exception &error) {
    EXPECT_FALSE(std::string_view{error.what()}.empty());
  }
}
