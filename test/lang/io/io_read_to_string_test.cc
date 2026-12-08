#include <sourcemeta/core/io.h>
#include <sourcemeta/core/test.h>

#include <algorithm>    // std::ranges::remove
#include <filesystem>   // std::filesystem
#include <fstream>      // std::ofstream
#include <iostream>     // std::cin
#include <sstream>      // std::istringstream
#include <string>       // std::string, std::char_traits
#include <system_error> // std::error_code

#if !defined(_WIN32)
#include <sys/stat.h> // mkfifo, S_IRUSR, S_IWUSR

#include <thread> // std::thread
#endif

class IOReadFileToStringTest {
public:
  IOReadFileToStringTest(const IOReadFileToStringTest &) = delete;
  IOReadFileToStringTest(IOReadFileToStringTest &&) = delete;
  auto operator=(const IOReadFileToStringTest &)
      -> IOReadFileToStringTest & = delete;
  auto operator=(IOReadFileToStringTest &&)
      -> IOReadFileToStringTest & = delete;

protected:
  IOReadFileToStringTest() {
    std::filesystem::create_directories(this->workspace_);
  }

  ~IOReadFileToStringTest() {
    std::error_code error;
    std::filesystem::remove_all(this->workspace_, error);
  }

  // The tests are always sequential, so using the same path is safe
  std::filesystem::path workspace_{
      std::filesystem::path{BUILD_DIRECTORY} /
      "sourcemeta_core_io_read_file_to_string_test"};
};

TEST(empty_stream) {
  std::istringstream stream{""};
  EXPECT_EQ(sourcemeta::core::read_to_string(stream), "");
}

TEST(single_line) {
  std::istringstream stream{"hello"};
  EXPECT_EQ(sourcemeta::core::read_to_string(stream), "hello");
}

TEST(multiple_lines) {
  std::istringstream stream{"line one\nline two\nline three"};
  EXPECT_EQ(sourcemeta::core::read_to_string(stream),
            "line one\nline two\nline three");
}

TEST(large_input) {
  const std::string payload(8192, 'a');
  std::istringstream stream{payload};
  EXPECT_EQ(sourcemeta::core::read_to_string(stream), payload);
}

TEST(leaves_stream_at_eof) {
  std::istringstream stream{"hello"};
  sourcemeta::core::read_to_string(stream);
  EXPECT_EQ(stream.peek(), std::char_traits<char>::eof());
}

TEST(stub_text_file) {
  const auto path{std::filesystem::path{STUBS_DIRECTORY} / "test.txt"};
  auto contents{sourcemeta::core::read_file_to_string(path)};
  contents.erase(std::ranges::remove(contents, '\r').begin(), contents.end());
  EXPECT_EQ(contents, "Hello World\n");
}

TEST(directory) {
  const std::filesystem::path path{STUBS_DIRECTORY};
  try {
    sourcemeta::core::read_file_to_string(path);
    FAIL();
  } catch (const sourcemeta::core::IOIsADirectoryError &error) {
    EXPECT_EQ(error.path(), path);
  } catch (...) {
    FAIL();
  }
}

TEST(missing_file_throws) {
  const auto path{std::filesystem::path{STUBS_DIRECTORY} / "no-such-file.txt"};
  try {
    sourcemeta::core::read_file_to_string(path);
    FAIL();
  } catch (const sourcemeta::core::IOFileNotFoundError &error) {
    EXPECT_EQ(error.path(), path);
  } catch (...) {
    FAIL();
  }
}

TEST_F(IOReadFileToStringTest, freshly_written_file) {
  const auto path{this->workspace_ / "payload.txt"};
  {
    std::ofstream stream{path};
    stream << "first line\nsecond line\n";
  }
  auto contents{sourcemeta::core::read_file_to_string(path)};
  contents.erase(std::ranges::remove(contents, '\r').begin(), contents.end());
  EXPECT_EQ(contents, "first line\nsecond line\n");
}

TEST_F(IOReadFileToStringTest, empty_file) {
  const auto path{this->workspace_ / "empty.txt"};
  const std::ofstream stream{path};
  EXPECT_EQ(sourcemeta::core::read_file_to_string(path), "");
}

#if !defined(_WIN32)
TEST_F(IOReadFileToStringTest, fifo) {
  // The release below is what this type exists for, and every use builds one
  // by naming its fields, which declaring any handover operation would
  // take away
  // NOLINTNEXTLINE(cppcoreguidelines-special-member-functions)
  struct ThreadJoiner {
    std::thread &thread;

    ~ThreadJoiner() {
      if (thread.joinable()) {
        thread.join();
      }
    }
  };

  const auto path{this->workspace_ / "fifo"};
  std::filesystem::remove(path);
  EXPECT_EQ(::mkfifo(path.c_str(), S_IRUSR | S_IWUSR), 0);
  std::thread writer{[&path] {
    std::ofstream stream{path};
    stream << "piped payload\nsecond line\n";
  }};
  ThreadJoiner joiner{writer};
  auto contents{sourcemeta::core::read_file_to_string(path)};
  contents.erase(std::ranges::remove(contents, '\r').begin(), contents.end());
  EXPECT_EQ(contents, "piped payload\nsecond line\n");
}
#endif

TEST(read_stdin_drains_the_standard_input) {
  std::istringstream stream{"line one\nline two"};
  auto *const original{std::cin.rdbuf(stream.rdbuf())};
  const auto result{sourcemeta::core::read_stdin()};
  std::cin.rdbuf(original);
  std::cin.clear();
  EXPECT_EQ(result, "line one\nline two");
}
