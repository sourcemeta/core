#include <sourcemeta/core/io.h>
#include <sourcemeta/core/test.h>

#include <cstdint>     // std::uint32_t, std::uint8_t
#include <filesystem>  // std::filesystem
#include <string_view> // std::string_view

TEST(size) {
  const sourcemeta::core::FileView view{std::filesystem::path{STUBS_DIRECTORY} /
                                        "fileview.bin"};
  EXPECT_EQ(view.size(), 20);
}

TEST(bytes) {
  const sourcemeta::core::FileView view{std::filesystem::path{STUBS_DIRECTORY} /
                                        "fileview.bin"};
  const auto bytes{view.bytes()};
  EXPECT_EQ(bytes.size(), 20);
  EXPECT_EQ(bytes.data(), view.as<std::uint8_t>(0));
  EXPECT_EQ(bytes[0], 0x46);
  EXPECT_EQ(bytes[1], 0x49);
  EXPECT_EQ(bytes[2], 0x57);
  EXPECT_EQ(bytes[3], 0x56);
  EXPECT_EQ(bytes[19], 0xCA);
}

TEST(bytes_on_an_empty_file) {
  const sourcemeta::core::TemporaryDirectory directory{
      std::filesystem::temp_directory_path(), ".fileview-"};
  const auto path{directory.path() / "empty.bin"};
  sourcemeta::core::write_file(path, std::string_view{""});

  const sourcemeta::core::FileView view{path};
  EXPECT_TRUE(view.bytes().empty());
}

TEST(as_header) {
  struct Header {
    std::uint32_t magic;
    std::uint32_t version;
    std::uint32_t count;
  };

  const sourcemeta::core::FileView view{std::filesystem::path{STUBS_DIRECTORY} /
                                        "fileview.bin"};
  const auto *header = view.as<Header>();

  EXPECT_EQ(header->magic, 0x56574946);
  EXPECT_EQ(header->version, 1);
  EXPECT_EQ(header->count, 42);
}

TEST(as_with_offset) {
  struct Data {
    std::uint32_t value1;
    std::uint32_t value2;
  };

  const sourcemeta::core::FileView view{std::filesystem::path{STUBS_DIRECTORY} /
                                        "fileview.bin"};
  const auto *data = view.as<Data>(12);

  EXPECT_EQ(data->value1, 0xDEADBEEF);
  EXPECT_EQ(data->value2, 0xCAFEBABE);
}

TEST(file_not_found) {
  try {
    const sourcemeta::core::FileView view{
        std::filesystem::path{STUBS_DIRECTORY} / "nonexistent.bin"};
    FAIL();
  } catch (const sourcemeta::core::FileViewError &error) {
    EXPECT_EQ(error.path(),
              std::filesystem::path{STUBS_DIRECTORY} / "nonexistent.bin");
  }
}

TEST(empty_file_does_not_throw) {
  const sourcemeta::core::TemporaryDirectory directory{
      std::filesystem::temp_directory_path(), ".fileview-"};
  const auto path{directory.path() / "empty.bin"};
  sourcemeta::core::write_file(path, std::string_view{""});

  const sourcemeta::core::FileView view{path};
  EXPECT_EQ(view.size(), 0);
}

// A directory opens for reading, reports a size the standard leaves
// unspecified, and on at least one widely used filesystem reports zero, which
// the empty-view shortcut would otherwise hand back as a view of nothing.
TEST(directory_throws) {
  const sourcemeta::core::TemporaryDirectory directory{
      std::filesystem::temp_directory_path(), ".fileview-"};

  try {
    const sourcemeta::core::FileView view{directory.path()};
    FAIL();
  } catch (const sourcemeta::core::FileViewError &error) {
    EXPECT_EQ(error.path(), directory.path());
    EXPECT_STREQ(error.what(), "Could not map a directory into memory");
  }
}

// A character device reports a size that says nothing about what can be read
// from it, which the empty-view shortcut would otherwise hand back as a view of
// nothing. Windows has no such path to name here, and the kind of file it
// refuses is settled from the handle rather than from a mode.
#if !defined(_WIN32)
TEST(character_device_throws) {
  try {
    const sourcemeta::core::FileView view{std::filesystem::path{"/dev/zero"}};
    FAIL();
  } catch (const sourcemeta::core::FileViewError &error) {
    EXPECT_EQ(error.path(), std::filesystem::path{"/dev/zero"});
    EXPECT_STREQ(error.what(), "Could not map this kind of file into memory");
  }
}
#endif
