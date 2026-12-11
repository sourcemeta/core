#include <sourcemeta/core/gzip.h>
#include <sourcemeta/core/test.h>

#include <cstddef>     // std::size_t
#include <cstdint>     // std::uint8_t
#include <istream>     // std::istream
#include <iterator>    // std::istreambuf_iterator
#include <sstream>     // std::istringstream
#include <string>      // std::string
#include <string_view> // std::string_view
#include <vector>      // std::vector

using namespace std::literals::string_view_literals;

namespace {

auto decompress_stream(const std::vector<std::uint8_t> &input) -> std::string {
  std::istringstream stream{std::string{input.cbegin(), input.cend()}};
  sourcemeta::core::GZIPStreamBuffer buffer{stream};
  std::istream decompressed{&buffer};
  std::string result;
  result.assign(std::istreambuf_iterator<char>(decompressed),
                std::istreambuf_iterator<char>());
  return result;
}

auto decompress_one_shot_error(const std::vector<std::uint8_t> &input)
    -> std::string {
  try {
    sourcemeta::core::gunzip(input.data(), input.size());
  } catch (const sourcemeta::core::GZIPError &error) {
    return error.what();
  }

  FAIL();
}

auto decompress_stream_error(const std::vector<std::uint8_t> &input)
    -> std::string {
  try {
    decompress_stream(input);
  } catch (const sourcemeta::core::GZIPError &error) {
    return error.what();
  }

  FAIL();
}

} // namespace

// Both decompression mechanisms must fail with the same message for every input
#define EXPECT_GZIP_DECOMPRESS_ERROR(input, expected_message)                  \
  EXPECT_EQ(decompress_one_shot_error(input), expected_message);               \
  EXPECT_EQ(decompress_stream_error(input), expected_message)

struct GZIPDecompressError {
  std::string_view name;
  std::string_view value;
  std::string_view message;
};

TEST_TABLE(
    GZIPDecompressError,
    {.name = "invalid_input",
     .value = "this is not gzip data"sv,
     .message = "Invalid gzip magic bytes"},
    {.name = "empty_input", .value = ""sv, .message = "Empty source stream"},
    {.name = "single_identification_byte",
     .value = "\x1f"sv,
     .message = "Unexpected end of source stream"},
    {.name = "identification_bytes_only",
     .value = "\x1f\x8b"sv,
     .message = "Unexpected end of source stream"},
    {.name = "wrong_first_identification_byte",
     .value =
         "\x1e\x8b\b\x00\x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello world\x85\x11J\r\v\x00\x00\x00"sv,
     .message = "Invalid gzip magic bytes"},
    {.name = "wrong_second_identification_byte",
     .value =
         "\x1f\x8c\b\x00\x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello world\x85\x11J\r\v\x00\x00\x00"sv,
     .message = "Invalid gzip magic bytes"},
    {.name = "swapped_identification_bytes",
     .value =
         "\x8b\x1f\b\x00\x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello world\x85\x11J\r\v\x00\x00\x00"sv,
     .message = "Invalid gzip magic bytes"},

    // The first identification byte is read before the stream is known to hold
    // the two that the magic spans, so a lone wrong one is named as the magic
    // rather than as a truncation. RFC 1952 section 2.3.1.2 asks for an error
    // on a wrong identification byte and leaves the order of the two
    // complaints open, so the reference implementation reporting the
    // truncation instead is no less compliant
    {.name = "lone_wrong_first_identification_byte",
     .value = "\x00"sv,
     .message = "Invalid gzip magic bytes"},
    {.name = "reserved_compression_method_0",
     .value =
         "\x1f\x8b\x00\x00\x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello world\x85\x11J\r\v\x00\x00\x00"sv,
     .message = "Unsupported gzip compression method"},
    {.name = "reserved_compression_method_7",
     .value =
         "\x1f\x8b\a\x00\x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello world\x85\x11J\r\v\x00\x00\x00"sv,
     .message = "Unsupported gzip compression method"},
    {.name = "unknown_compression_method_9",
     .value =
         "\x1f\x8b\t\x00\x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello world\x85\x11J\r\v\x00\x00\x00"sv,
     .message = "Unsupported gzip compression method"},
    {.name = "reserved_flag_bit_5",
     .value =
         "\x1f\x8b\b \x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello world\x85\x11J\r\v\x00\x00\x00"sv,
     .message = "Reserved gzip FLG bits must be zero"},
    {.name = "reserved_flag_bit_6",
     .value =
         "\x1f\x8b\b@\x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello world\x85\x11J\r\v\x00\x00\x00"sv,
     .message = "Reserved gzip FLG bits must be zero"},
    {.name = "reserved_flag_bit_7",
     .value =
         "\x1f\x8b\b\x80\x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello world\x85\x11J\r\v\x00\x00\x00"sv,
     .message = "Reserved gzip FLG bits must be zero"},
    {.name = "reserved_flag_bit_alongside_ftext",
     .value =
         "\x1f\x8b\b!\x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello world\x85\x11J\r\v\x00\x00\x00"sv,
     .message = "Reserved gzip FLG bits must be zero"},
    {.name = "header_only",
     .value = "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff"sv,
     .message = "Unexpected end of source stream"},
    {.name = "header_and_trailer_without_blocks",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x00\x00\x00\x00\x00\x00\x00\x00"sv,
     .message = "Stored block LEN/NLEN mismatch"},
    {.name = "truncated_fextra",
     .value = "\x1f\x8b\b\x04\x00\x00\x00\x00\x00\xff"
              "d\x00xxxxxxxxxxxxxxxxxxxx"sv,
     .message = "Unexpected end of source stream"},
    {.name = "fextra_swallowing_rest_of_member",
     .value =
         "\x1f\x8b\b\x04\x00\x00\x00\x00\x00\xff\x18\x00\x01\v\x00\xf4\xffhello world\x85\x11J\r\v\x00\x00\x00"sv,
     .message = "Unexpected end of source stream"},
    {.name = "unterminated_fname",
     .value =
         "\x1f\x8b\b\b\x00\x00\x00\x00\x00\xffnnnnnnnnnnnnnnnnnnnnnnnnnnnnnn"sv,
     .message = "Unexpected end of source stream"},
    {.name = "unterminated_fcomment",
     .value = "\x1f\x8b\b\x10\x00\x00\x00\x00\x00\xff"
              "cccccccccccccccccccccccccccccc"sv,
     .message = "Unexpected end of source stream"},
    {.name = "truncated_fhcrc",
     .value = "\x1f\x8b\b\x02\x00\x00\x00\x00\x00\xff\x90"sv,
     .message = "Unexpected end of source stream"},
    {.name = "fhcrc_mismatch",
     .value =
         "\x1f\x8b\b\x02\x00\x00\x00\x00\x00\xff\x91\xc9\x01\v\x00\xf4\xffhello world\x85\x11J\r\v\x00\x00\x00"sv,
     .message = "FHCRC mismatch"},
    {.name = "missing_trailer",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello world"sv,
     .message = "Unexpected end of source stream"},
    {.name = "trailer_missing_last_byte",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello world\x85\x11J\r\v\x00\x00"sv,
     .message = "Unexpected end of source stream"},
    {.name = "crc32_lowest_bit_mismatch",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello world\x84\x11J\r\v\x00\x00\x00"sv,
     .message = "Gzip member CRC32 mismatch"},
    {.name = "crc32_highest_bit_mismatch",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello world\x85\x11J\x8d\v\x00\x00\x00"sv,
     .message = "Gzip member CRC32 mismatch"},
    {.name = "isize_off_by_one",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello world\x85\x11J\r\f\x00\x00\x00"sv,
     .message = "Gzip member ISIZE mismatch"},
    {.name = "isize_highest_byte_mismatch",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello world\x85\x11J\r\v\x00\x00\x01"sv,
     .message = "Gzip member ISIZE mismatch"},
    {.name = "empty_payload_with_nonzero_crc32",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x01\x00\x00\xff\xff\x01\x00\x00\x00\x00\x00\x00\x00"sv,
     .message = "Gzip member CRC32 mismatch"},
    {.name = "swapped_trailer_fields",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello world\v\x00\x00\x00\x85\x11J\r"sv,
     .message = "Gzip member CRC32 mismatch"},
    {.name = "truncated_compressed_blocks",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x04\xff\x01)\x00\xd6\xffhello world, this"sv,
     .message = "Unexpected end of source stream"},
    {.name = "stored_block_nlen_mismatch",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x01\v\x00\x00\x00hello world\x85\x11J\r\v\x00\x00\x00"sv,
     .message = "Stored block LEN/NLEN mismatch"},
    {.name = "stored_block_nlen_equal_to_len",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x01\xff\x00\xff\x00"
         "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa=\v\xc4\xa2\xff\x00\x00\x00"sv,
     .message = "Stored block LEN/NLEN mismatch"},
    {.name = "stored_block_len_beyond_input",
     .value = "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x01"
              "d\x00\x9b\xff"
              "0123456789\xc6\xc7\x84\xa6\n\x00\x00\x00"sv,
     .message = "Unexpected end of source stream"},
    {.name = "reserved_block_type",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\ahello world\x85\x11J\r\v\x00\x00\x00"sv,
     .message = "Reserved deflate block type"},
    {.name = "reserved_block_type_after_valid_block",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x00\x05\x00\xfa\xffhello\a world\x85\x11J\r\v\x00\x00\x00"sv,
     .message = "Reserved deflate block type"},
    {.name = "missing_final_block",
     .value = "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x00\x05\x00\xfa\xffhello"
              "\x86\xa6\x10"
              "6\x05\x00\x00\x00"sv,
     .message = "Reserved deflate block type"},
    {.name = "fixed_block_match_before_any_output",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x03\x02\x00\x00\x00\x00\x00\x00\x00\x00\x00"sv,
     .message = "Backref distance exceeds bytes available"},

    // The fast decode loop is only entered with at least 32 bytes of input
    // margin and 290 of output margin, so a stream that ends soon after its bad
    // bits is read by the careful loop instead. The filler is never looked at,
    // because the rejection happens first. The trailing four bytes stand in for
    // the uncompressed size the one-shot output capacity is derived from, and
    // are one past the margin rather than equal to it, since a capacity of
    // exactly the margin leaves the loop's output limit at its own start
    {.name =
         "fixed_block_match_before_any_output_leaves_room_for_the_fast_loop",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x03\x02\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00#\x01\x00\x00"sv,
     .message = "Backref distance exceeds bytes available"},
    {.name = "fixed_block_distance_beyond_output",
     .value = "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xffK\x04"
              "B\x00"
              "E\xe5\x98\xad\x04\x00\x00\x00"sv,
     .message = "Backref distance exceeds bytes available"},
    {.name = "match_into_previous_member",
     .value = "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x01\x05\x00\xfa\xffhello"
              "\x86\xa6\x10"
              "6\x05\x00\x00\x00\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x03\x13"
              "\x00\x86\xa6\x10"
              "6\x05\x00\x00\x00"sv,
     .message = "Backref distance exceeds bytes available"},
    {.name = "fixed_block_unassigned_distance_code",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\x03K\x04>\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"sv,
     .message = "Invalid distance code"},
    {.name = "fixed_block_invalid_literal_length_symbol",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\x03\x1b\x03\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"sv,
     .message = "Invalid literal/length code"},
    {.name = "fixed_block_literal_length_symbol_286",
     .value = "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xffK\x1c\x03\x00V\xfa\xc2"
              "4\x03\x01\x00\x00"sv,
     .message = "Invalid literal/length code"},

    // The fast decode loop is only entered with at least 32 bytes of input
    // margin and 290 of output margin, so a stream that ends soon after its bad
    // bits is read by the careful loop instead. The filler is never looked at,
    // because the rejection happens first. The trailing four bytes stand in for
    // the uncompressed size the one-shot output capacity is derived from, and
    // are one past the margin rather than equal to it, since a capacity of
    // exactly the margin leaves the loop's output limit at its own start
    {.name =
         "fixed_block_literal_length_symbol_286_leaves_room_for_the_fast_loop",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xffK\x1c\x03\x00V\xfa\xc2"
         "4\x03\x01\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00#\x01\x00\x00"sv,
     .message = "Invalid literal/length code"},
    {.name = "fixed_block_literal_length_symbol_287",
     .value = "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xffK\x1c\a\x00V\xfa\xc2"
              "4\x03\x01\x00\x00"sv,
     .message = "Invalid literal/length code"},
    {.name = "dynamic_block_287_literal_length_codes",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\xf5\xe0\x01\x90$I\x92$I\x02\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x02\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00 \x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\bC\xbe\xb7\xe8\x01\x00\x00\x00"sv,
     .message = "Too many literal/length codes"},
    {.name = "dynamic_block_288_literal_length_codes",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\xfd\xe0\x01\x90$I\x92$"
         "I\x02\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x02\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00 "
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x80"
         "C\xbe\xb7\xe8\x01\x00\x00\x00"sv,
     .message = "Too many literal/length codes"},
    {.name = "dynamic_block_match_without_distance_codes",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\r\xc0\x01\t\x00\x00\x00\x80 \xff\xaf.\f\x00\x00\x00\x00\x00\x00\x00\x00"sv,
     .message = "Invalid Huffman code"},
    {.name = "dynamic_block_unused_code_of_single_distance_code",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\r\xe0\x01\x90$I\x92$I\x02\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x11\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x10!>w\x80{L\x05\x00\x00\x00"sv,
     .message = "Invalid Huffman code"},

    // The fast decode loop is only entered with at least 32 bytes of input
    // margin and 290 of output margin, so a stream that ends soon after its bad
    // bits is read by the careful loop instead. The filler is never looked at,
    // because the rejection happens first. The trailing four bytes stand in for
    // the uncompressed size the one-shot output capacity is derived from, and
    // are one past the margin rather than equal to it, since a capacity of
    // exactly the margin leaves the loop's output limit at its own start
    {.name = "dynamic_block_unused_code_of_single_distance_code_leaves_room_"
             "for_the_fast_loop",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\r\xe0\x01\x90$I\x92$I\x02\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x11\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x10!>w\x80{L\x05\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00#\x01\x00\x00"sv,
     .message = "Invalid Huffman code"},
    {.name = "dynamic_block_unused_code_of_single_literal_length_code",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x05\xe0\x01\x90$I\x92$I\x02\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00 \x04\x00\x00\x00\x00\x00\x00\x00\x00"sv,
     .message = "Invalid Huffman code"},

    // The fast decode loop is only entered with at least 32 bytes of input
    // margin and 290 of output margin, so a stream that ends soon after its bad
    // bits is read by the careful loop instead. The filler is never looked at,
    // because the rejection happens first. The trailing four bytes stand in for
    // the uncompressed size the one-shot output capacity is derived from, and
    // are one past the margin rather than equal to it, since a capacity of
    // exactly the margin leaves the loop's output limit at its own start
    {.name = "dynamic_block_unused_code_of_single_literal_length_code_leaves_"
             "room_for_the_fast_loop",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x05\xe0\x01\x90$I\x92$I\x02\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00 \x04\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00#\x01\x00\x00"sv,
     .message = "Invalid Huffman code"},
    {.name = "dynamic_block_incomplete_literal_length_code",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x05\xe0\x01\x90$I\x92$I\x02\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x01\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x10 C\xbe\xb7\xe8\x01\x00\x00\x00"sv,
     .message = "Incomplete Huffman code"},
    {.name = "dynamic_block_incomplete_distance_code",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\r\xe1\x01\x90$I\x92$"
         "I\x02\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x11\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x10\x11"
         "1\x01"
         "E\xe5\x98\xad\x04\x00\x00\x00"sv,
     .message = "Incomplete Huffman code"},
    {.name = "dynamic_block_incomplete_code_length_code",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x05\xc0\x01\b\x00\x00\x00\x00 "
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x04\x00\x00\x00\x00\x00\x00\x00\x00\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x11"
         "C\xbe\xb7\xe8\x01\x00\x00\x00"sv,
     .message = "Incomplete Huffman code"},

    // The codespace is left incomplete here with nothing in RFC 1951 section
    // 3.2.7 to excuse it, as the two codes described there hold a single
    // codeword of one bit or none at all, while this code length code holds a
    // single codeword of two bits. Four lengths are named, of which only the
    // first is set
    {.name =
         "dynamic_block_incomplete_code_length_code_of_one_two_bit_codeword",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x05\x00\x04\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"sv,
     .message = "Incomplete Huffman code"},
    {.name = "dynamic_block_over_subscribed_literal_length_code",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x05\xe0\x01\x90$I\x92$"
         "I\x02\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\"\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00 \x00\x00\x00"
         "C\xbe\xb7\xe8\x01\x00\x00\x00"sv,
     .message = "Over-subscribed Huffman code"},
    {.name = "dynamic_block_over_subscribed_distance_code",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\r\xe2\x01\x90$I\x92$"
         "I\x02\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x11\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
         "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x10!\"\x00\x00"
         "C\xbe\xb7\xe8\x01\x00\x00\x00"sv,
     .message = "Over-subscribed Huffman code"},
    {.name = "dynamic_block_over_subscribed_code_length_code",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x05\x00\x92\x04\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"sv,
     .message = "Over-subscribed Huffman code"},
    {.name = "dynamic_block_repeat_previous_without_previous",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x05\x00\x02\xe4\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"sv,
     .message = "Repeat-previous code length with no previous"},
    {.name = "dynamic_block_repeat_zero_beyond_code_length_count",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x05\x00\x80\xe4\xff\x1f\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"sv,
     .message = "Code length count overflow"},
    {.name = "dynamic_block_repeat_previous_beyond_code_length_count",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x05\x00\x82\xe0?\x1b\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"sv,
     .message = "Code length count overflow"},
    {.name = "dynamic_block_code_length_overshoot",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\x03\x05\x00\x80\xe4\xff\x1f\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"sv,
     .message = "Code length count overflow"},
    {.name = "dynamic_block_code_length_cap_overflow",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\x03\xed\x1f\x80\xe4\xff\xff\x1f\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"sv,
     .message = "Code length count overflow"},
    {.name = "dynamic_block_repeat_previous_cap_overflow",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\x03\xed\x1f\x84(\x7f\xff\xff\xff\xffy\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"sv,
     .message = "Code length count overflow"},
    {.name = "dynamic_block_repeat_zero_cap_overflow",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\x03\xed\x1f \xe5\xff\xff\xde{\xef\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"sv,
     .message = "Code length count overflow"},
    {.name = "dynamic_block_without_end_of_block_code",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x05\xe0\x01\x90$I\x92$I\x02\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\"\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00Ue\xb4\x89@\x00\x00\x00"sv,
     .message = "Unexpected end of source stream"},
    {.name = "second_member_crc32_mismatch",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x04\xff\x01\x05\x00\xfa\xffhello\x86"
         "\xa6\x10"
         "6\x05\x00\x00\x00\x1f\x8b\b\x00\x00\x00\x00\x00\x04\xff\x01\x05\x00\xfa\xffworldB\x11w:\x05\x00\x00\x00"sv,
     .message = "Gzip member CRC32 mismatch"},
    {.name = "second_member_truncated",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello world\x85\x11J\r\v\x00\x00\x00\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello"sv,
     .message = "Unexpected end of source stream"},
    {.name = "second_member_reserved_block_type",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello world\x85\x11J\r\v\x00\x00\x00\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\ahello world\x85\x11J\r\v\x00\x00\x00"sv,
     .message = "Reserved deflate block type"},
    {.name = "member_without_trailer_followed_by_member",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x01\x05\x00\xfa\xffhello\x1f\x8b\b\x00\x00\x00\x00\x00\x04\xff\x01\x05\x00\xfa\xffworldC\x11w:\x05\x00\x00\x00"sv,
     .message = "Gzip member CRC32 mismatch"},
    {.name = "valid_member_after_corrupt_member",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x04\xff\x01\x05\x00\xfa\xffhello\x86"
         "\xa6\x10"
         "6\x05\x00\x00\x7f\x1f\x8b\b\x00\x00\x00\x00\x00\x04\xff\x01\x05\x00\xfa\xffworldC\x11w:\x05\x00\x00\x00"sv,
     .message = "Gzip member ISIZE mismatch"},
    {.name = "trailing_header_without_blocks",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello world\x85\x11J\r\v\x00\x00\x00\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff"sv,
     .message = "Unexpected end of source stream"},
    {.name = "trailing_identification_bytes_only",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello world\x85\x11J\r\v\x00\x00\x00\x1f\x8b"sv,
     .message = "Unexpected end of source stream"},
    {.name = "trailing_identification_bytes_with_invalid_compression_method",
     .value = "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello "
              "world\x85\x11J\r\v\x00\x00\x00\x1f\x8b"
              "corrupt"sv,
     .message = "Unsupported gzip compression method"},
    {.name = "trailing_identification_bytes_with_truncated_fname",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello "
         "world\x85\x11J\r\v\x00\x00\x00\x1f\x8b\b\b\x00\x00\x00\x00\x00\x03"
         "abc"sv,
     .message = "Unexpected end of source stream"},
    {.name = "second_member_reserved_flag_bit",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello world\x85\x11J\r\v\x00\x00\x00\x1f\x8b\b \x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello world\x85\x11J\r\v\x00\x00\x00"sv,
     .message = "Reserved gzip FLG bits must be zero"},
    {.name = "second_member_unsupported_compression_method",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello world\x85\x11J\r\v\x00\x00\x00\x1f\x8b\t\x00\x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello world\x85\x11J\r\v\x00\x00\x00"sv,
     .message = "Unsupported gzip compression method"},
    {.name = "second_member_fhcrc_mismatch", .value = "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x01\v\x00\xf4\xffhello world\x85\x11J\r\v\x00\x00\x00\x1f\x8b\b\x02\x00\x00\x00\x00\x00\xff\x91\xc9\x01\v\x00\xf4\xffhello world\x85\x11J\r\v\x00\x00\x00"sv, .message = "FHCRC mismatch"},

    // The extra field length is itself two bytes, and here only one of them
    // arrives, so the member ends before the field it was about to describe
    {.name = "truncated_fextra_length",
     .value = "\x1f\x8b\b\x04\x00\x00\x00\x00\x00\xff"
              "d"sv,
     .message = "Unexpected end of source stream"},
    {.name = "missing_fextra_length",
     .value = "\x1f\x8b\b\x04\x00\x00\x00\x00\x00\xff"sv,
     .message = "Unexpected end of source stream"},

    // A stored block declares its length twice over in four bytes, and here
    // only two of them arrive, so the block ends before its own length is known
    {.name = "truncated_stored_block_length",
     .value = "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x01\v\x00"sv,
     .message = "Unexpected end of source stream"},
    {.name = "missing_stored_block_length",
     .value = "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x01"sv,
     .message = "Unexpected end of source stream"},

    // RFC 1951 section 3.2.7 sanctions an incomplete code that holds a single
    // one-bit codeword, which leaves the other half of the table standing for
    // no symbol at all, so a code-length read landing there names nothing
    {.name = "dynamic_block_code_length_outside_an_incomplete_table",
     .value =
         "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x05\x00\x02 \x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"sv,
     .message = "Invalid Huffman code"},

    // The same code read off the padding that stands in for input that never
    // arrived says only that the source ended, since the bits it turned on were
    // never the author's to begin with
    {.name = "dynamic_block_code_length_read_past_the_end",
     .value = "\x1f\x8b\b\x00\x00\x00\x00\x00\x00\xff\x05\x00\x02 "sv,
     .message = "Unexpected end of source stream"}) {
  const std::vector<std::uint8_t> input{test_case.value.cbegin(),
                                        test_case.value.cend()};
  EXPECT_GZIP_DECOMPRESS_ERROR(input, test_case.message);
}

TEST(truncated_fixed_block_at_stream_source_buffer_boundary) {
  std::vector<std::uint8_t> input{0x1f, 0x8b, 0x08, 0x00, 0x00, 0x00,
                                  0x00, 0x00, 0x00, 0xff, 0x63};
  for (std::size_t index = 0; index < 65525; ++index) {
    input.push_back(0x60);
  }

  EXPECT_GZIP_DECOMPRESS_ERROR(input, "Unexpected end of source stream");
}

TEST(truncated_stored_block_payload) {
  std::vector<std::uint8_t> input{0x1f, 0x8b, 0x08, 0x00, 0x00,
                                  0x00, 0x00, 0x00, 0x00, 0xff,
                                  0x01, 0xe8, 0x03, 0x17, 0xfc};
  for (std::size_t index = 0; index < 497; ++index) {
    input.push_back(0x61);
  }

  EXPECT_GZIP_DECOMPRESS_ERROR(input, "Unexpected end of source stream");
}

TEST(fixed_block_maximum_distance_one_beyond_output) {
  std::vector<std::uint8_t> input{0x1f, 0x8b, 0x08, 0x00, 0x00,
                                  0x00, 0x00, 0x00, 0x00, 0xff,
                                  0x00, 0xff, 0x7f, 0x00, 0x80};
  for (std::size_t index = 0; index < 32767; ++index) {
    input.push_back(static_cast<std::uint8_t>((index ^ (index >> 8)) & 0xff));
  }

  input.insert(input.end(), {0x03, 0xde, 0xff, 0x0f, 0x00, 0x12, 0x5c, 0x3a,
                             0x51, 0xff, 0x7f, 0x00, 0x00});
  EXPECT_GZIP_DECOMPRESS_ERROR(input,
                               "Backref distance exceeds bytes available");
}

TEST(fixed_block_distance_code_30) {
  std::vector<std::uint8_t> input{0x1f, 0x8b, 0x08, 0x00, 0x00,
                                  0x00, 0x00, 0x00, 0x00, 0xff,
                                  0x00, 0x00, 0x80, 0xff, 0x7f};
  for (std::size_t index = 0; index < 32768; ++index) {
    const auto byte{static_cast<std::uint8_t>((index ^ (index >> 8)) & 0xff)};
    input.push_back(byte);
  }
  input.insert(input.end(), {0x03, 0x3e, 0x00, 0x00, 0x00, 0x65, 0xd8, 0xb7,
                             0x34, 0x03, 0x80, 0x00, 0x00});
  EXPECT_GZIP_DECOMPRESS_ERROR(input, "Invalid distance code");
}

TEST(fixed_block_distance_code_30_leaves_room_for_the_fast_loop) {
  // The fast decode loop is only entered with at least 32 bytes of input margin
  // and 290 of output margin, so a stream that ends soon after its bad bits is
  // read by the careful loop instead. The filler is never looked at, because
  // the rejection happens first. The trailing four bytes stand in for the
  // uncompressed size the one-shot output capacity is derived from, and are one
  // past the margin rather than equal to it, since a capacity of exactly the
  // margin leaves the loop's output limit at its own start
  std::vector<std::uint8_t> input{0x1f, 0x8b, 0x08, 0x00, 0x00,
                                  0x00, 0x00, 0x00, 0x00, 0xff,
                                  0x00, 0x00, 0x80, 0xff, 0x7f};
  for (std::size_t index = 0; index < 32768; ++index) {
    const auto byte{static_cast<std::uint8_t>((index ^ (index >> 8)) & 0xff)};
    input.push_back(byte);
  }
  input.insert(input.end(), {0x03, 0x3e, 0x00, 0x00, 0x00, 0x65, 0xd8, 0xb7,
                             0x34, 0x03, 0x80, 0x00, 0x00});
  input.insert(input.end(), 32, 0x00);
  input.insert(input.end(), {0x23, 0x01, 0x00, 0x00});
  EXPECT_GZIP_DECOMPRESS_ERROR(input, "Invalid distance code");
}

TEST(fixed_block_distance_code_31) {
  std::vector<std::uint8_t> input{0x1f, 0x8b, 0x08, 0x00, 0x00,
                                  0x00, 0x00, 0x00, 0x00, 0xff,
                                  0x00, 0x00, 0x80, 0xff, 0x7f};
  for (std::size_t index = 0; index < 32768; ++index) {
    const auto byte{static_cast<std::uint8_t>((index ^ (index >> 8)) & 0xff)};
    input.push_back(byte);
  }

  input.insert(input.end(), {0x03, 0x7e, 0x00, 0x00, 0x00, 0x65, 0xd8, 0xb7,
                             0x34, 0x03, 0x80, 0x00, 0x00});
  EXPECT_GZIP_DECOMPRESS_ERROR(input, "Invalid distance code");
}

TEST(dynamic_block_distance_code_30) {
  std::vector<std::uint8_t> input{0x1f, 0x8b, 0x08, 0x00, 0x00,
                                  0x00, 0x00, 0x00, 0x00, 0xff,
                                  0x00, 0x00, 0x80, 0xff, 0x7f};
  for (std::size_t index = 0; index < 32768; ++index) {
    const auto byte{static_cast<std::uint8_t>((index ^ (index >> 8)) & 0xff)};
    input.push_back(byte);
  }

  input.insert(
      input.end(),
      {0x0d, 0xfe, 0x01, 0x90, 0x24, 0x49, 0x92, 0x24, 0x49, 0x02, 0x00, 0x00,
       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
       0x00, 0x00, 0x00, 0x00, 0x00, 0x20, 0x22, 0x00, 0x00, 0x00, 0x00, 0x00,
       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe0, 0x00, 0x00,
       0x65, 0xd8, 0xb7, 0x34, 0x03, 0x80, 0x00, 0x00});
  EXPECT_GZIP_DECOMPRESS_ERROR(input, "Invalid distance code");
}
