#include <sourcemeta/core/gzip.h>
#include <sourcemeta/core/test.h>

#include <cstdint> // std::uint8_t
#include <string>  // std::string
#include <vector>  // std::vector

namespace {

auto compress(const std::string &input, const int level)
    -> std::vector<std::uint8_t> {
  const auto output{sourcemeta::core::gzip(
      reinterpret_cast<const std::uint8_t *>(input.data()), input.size(),
      level)};
  return {output.cbegin(), output.cend()};
}

} // namespace

TEST(compress_output_header_identifies_deflate_member) {
  const auto compressed{compress("hello world", 6)};
  EXPECT_GE(compressed.size(), 18);
  EXPECT_EQ(compressed.at(0), 0x1f);
  EXPECT_EQ(compressed.at(1), 0x8b);
  EXPECT_EQ(compressed.at(2), 0x08);
  EXPECT_EQ(compressed.at(3) & 0xe0, 0);
}

TEST(compress_output_header_has_no_flags) {
  const auto compressed{compress("hello world", 6)};
  EXPECT_EQ(compressed.at(3), 0x00);
}

TEST(compress_output_header_has_no_modification_time) {
  const auto compressed{compress("hello world", 6)};
  const std::vector<std::uint8_t> modification_time{compressed.cbegin() + 4,
                                                    compressed.cbegin() + 8};
  const std::vector<std::uint8_t> expected{0x00, 0x00, 0x00, 0x00};
  EXPECT_EQ(modification_time, expected);
}

TEST(compress_output_header_at_level_0_marks_fastest_algorithm) {
  const auto compressed{compress("hello world", 0)};
  EXPECT_EQ(compressed.at(8), 0x04);
}

TEST(compress_output_header_at_level_1_marks_fastest_algorithm) {
  const auto compressed{compress("hello world", 1)};
  EXPECT_EQ(compressed.at(8), 0x04);
}

TEST(compress_output_header_at_level_6_marks_neither_fastest_nor_maximum) {
  const auto compressed{compress("hello world", 6)};
  EXPECT_EQ(compressed.at(8), 0x00);
}

TEST(compress_output_header_at_level_9_marks_maximum_compression) {
  const auto compressed{compress("hello world", 9)};
  EXPECT_EQ(compressed.at(8), 0x02);
}

TEST(compress_output_header_at_level_12_marks_maximum_compression) {
  const auto compressed{compress("hello world", 12)};
  EXPECT_EQ(compressed.at(8), 0x02);
}

TEST(compress_output_header_marks_unknown_operating_system) {
  const auto compressed{compress("hello world", 6)};
  EXPECT_EQ(compressed.at(9), 0xff);
}

TEST(compress_output_trailer_of_empty_input) {
  const auto compressed{compress("", 1)};
  const std::vector<std::uint8_t> trailer{compressed.cend() - 8,
                                          compressed.cend()};
  const std::vector<std::uint8_t> expected{0x00, 0x00, 0x00, 0x00,
                                           0x00, 0x00, 0x00, 0x00};
  EXPECT_EQ(trailer, expected);
}

TEST(compress_output_trailer_of_hello_world_at_level_0) {
  const auto compressed{compress("hello world", 0)};
  const std::vector<std::uint8_t> trailer{compressed.cend() - 8,
                                          compressed.cend()};
  const std::vector<std::uint8_t> expected{0x85, 0x11, 0x4a, 0x0d,
                                           0x0b, 0x00, 0x00, 0x00};
  EXPECT_EQ(trailer, expected);
}

TEST(compress_output_trailer_of_hello_world_at_level_1) {
  const auto compressed{compress("hello world", 1)};
  const std::vector<std::uint8_t> trailer{compressed.cend() - 8,
                                          compressed.cend()};
  const std::vector<std::uint8_t> expected{0x85, 0x11, 0x4a, 0x0d,
                                           0x0b, 0x00, 0x00, 0x00};
  EXPECT_EQ(trailer, expected);
}

TEST(compress_output_trailer_of_hello_world_at_level_12) {
  const auto compressed{compress("hello world", 12)};
  const std::vector<std::uint8_t> trailer{compressed.cend() - 8,
                                          compressed.cend()};
  const std::vector<std::uint8_t> expected{0x85, 0x11, 0x4a, 0x0d,
                                           0x0b, 0x00, 0x00, 0x00};
  EXPECT_EQ(trailer, expected);
}

TEST(compress_output_trailer_of_crc32_check_string) {
  const auto compressed{compress("123456789", 6)};
  const std::vector<std::uint8_t> trailer{compressed.cend() - 8,
                                          compressed.cend()};
  const std::vector<std::uint8_t> expected{0x26, 0x39, 0xf4, 0xcb,
                                           0x09, 0x00, 0x00, 0x00};
  EXPECT_EQ(trailer, expected);
}

TEST(compress_output_trailer_of_pangram) {
  const auto compressed{
      compress("The quick brown fox jumps over the lazy dog", 9)};
  const std::vector<std::uint8_t> trailer{compressed.cend() - 8,
                                          compressed.cend()};
  const std::vector<std::uint8_t> expected{0x39, 0xa3, 0x4f, 0x41,
                                           0x2b, 0x00, 0x00, 0x00};
  EXPECT_EQ(trailer, expected);
}

TEST(compress_output_trailer_size_spans_multiple_bytes) {
  const auto compressed{compress(std::string(70000, 'z'), 1)};
  const std::vector<std::uint8_t> size{compressed.cend() - 4,
                                       compressed.cend()};
  const std::vector<std::uint8_t> expected{0x70, 0x11, 0x01, 0x00};
  EXPECT_EQ(size, expected);
}

TEST(compress_output_of_empty_input_at_level_0_is_a_single_stored_block) {
  const auto compressed{compress("", 0)};
  const std::vector<std::uint8_t> expected{
      0x1f, 0x8b, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0xff, 0x01, 0x00,
      0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
  EXPECT_EQ(compressed, expected);
}

// The largest input a single stored block can carry
TEST(compress_output_of_65535_bytes_at_level_0_is_a_single_stored_block) {
  const auto compressed{compress(std::string(65535, 'z'), 0)};
  EXPECT_EQ(compressed.size(), 65558);
  const std::vector<std::uint8_t> block{compressed.cbegin() + 10,
                                        compressed.cbegin() + 15};
  const std::vector<std::uint8_t> expected{0x01, 0xff, 0xff, 0x00, 0x00};
  EXPECT_EQ(block, expected);
}

TEST(compress_output_of_65536_bytes_at_level_0_splits_into_two_stored_blocks) {
  const auto compressed{compress(std::string(65536, 'z'), 0)};
  EXPECT_EQ(compressed.size(), 65564);
  const std::vector<std::uint8_t> first{compressed.cbegin() + 10,
                                        compressed.cbegin() + 15};
  const std::vector<std::uint8_t> first_expected{0x00, 0xff, 0xff, 0x00, 0x00};
  EXPECT_EQ(first, first_expected);
  const std::vector<std::uint8_t> second{compressed.cbegin() + 65550,
                                         compressed.cbegin() + 65556};
  const std::vector<std::uint8_t> second_expected{0x01, 0x01, 0x00,
                                                  0xfe, 0xff, 0x7a};
  EXPECT_EQ(second, second_expected);
}
