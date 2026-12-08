#include <sourcemeta/core/io.h>
#include <sourcemeta/core/test.h>

#include <system_error> // std::errc

TEST(test_txt) {
  const auto path{sourcemeta::core::canonical(
      std::filesystem::path{STUBS_DIRECTORY} / "test.txt")};
  EXPECT_EQ(path, std::filesystem::path{STUBS_DIRECTORY} / "test.txt");
}

TEST(not_exists) {
  const auto path{std::filesystem::path{STUBS_DIRECTORY} / "foo.txt"};
  try {
    sourcemeta::core::canonical(path);
    FAIL();
  } catch (const sourcemeta::core::IOFileNotFoundError &error) {
    EXPECT_EQ(error.path(), path);
  } catch (...) {
    FAIL();
  }
}

// Creating symlinks on Windows requires elevated privileges, which CI
// runners typically lack.
#if !defined(_WIN32)
TEST(unmapped_error_surfaces_as_filesystem_error) {
  const auto loop_path{std::filesystem::path{BUILD_DIRECTORY} /
                       "sourcemeta_core_io_canonical_loop"};
  std::filesystem::remove(loop_path);
  // A symlink pointing at itself produces a loop error which is neither
  // no_such_file_or_directory nor any of the other mapped categories.
  std::filesystem::create_symlink(loop_path, loop_path);

  try {
    sourcemeta::core::canonical(loop_path);
    FAIL();
  } catch (const std::filesystem::filesystem_error &error) {
    EXPECT_EQ(error.path1(), loop_path);
  }

  std::filesystem::remove(loop_path);
}
#endif

// On Windows, resolving through a file reports path not found, which the
// canonicalization helpers convert to a file not found error instead
#if !defined(_WIN32)
TEST(file_as_intermediate_directory_throws) {
  const auto path{std::filesystem::path{STUBS_DIRECTORY} / "test.txt" /
                  "child"};
  try {
    sourcemeta::core::canonical(path);
    FAIL();
  } catch (const std::filesystem::filesystem_error &error) {
    // The standard library words this one, so what it reported is named
    // through its code instead
    EXPECT_EQ(error.code(), std::errc::not_a_directory);
  }
}
#endif
