#include <sourcemeta/core/crypto.h>
#include <sourcemeta/core/gzip.h>
#include <sourcemeta/core/test.h>

#include <array>    // std::array
#include <cstddef>  // std::size_t
#include <cstdint>  // std::uint8_t, std::uint32_t
#include <cstring>  // std::memcmp
#include <istream>  // std::istream
#include <iterator> // std::istreambuf_iterator
#include <sstream>  // std::istringstream
#include <string>   // std::string, std::char_traits, std::getline

// RFC 1951 section 3.1.1 packs everything but a Huffman code starting at the
// least significant bit, and a Huffman code starting at the most significant
// bit of the code, which is the only way to write a block whose table is
// chosen rather than derived from the data
class DeflateBitWriter {
public:
  auto value(const std::uint32_t input, const unsigned int count) -> void {
    for (unsigned int index = 0; index < count; ++index) {
      this->push((input >> index) & 1U);
    }
  }

  auto code(const std::uint32_t input, const unsigned int count) -> void {
    for (unsigned int index = count; index > 0; --index) {
      this->push((input >> (index - 1)) & 1U);
    }
  }

  auto align() -> void {
    while (this->count_ != 0) {
      this->push(0);
    }
  }

  std::string data;

private:
  auto push(const std::uint32_t bit) -> void {
    if (this->count_ == 0) {
      this->data += '\0';
    }

    if (bit != 0) {
      this->data.back() = static_cast<char>(
          static_cast<std::uint8_t>(this->data.back()) | (1U << this->count_));
    }

    this->count_ = (this->count_ + 1) % 8;
  }

  unsigned int count_{0};
};

// The member trailer (RFC 1952 section 2.3.1) is the payload's checksum and
// length, each least significant byte first, worked out through the public
// checksum rather than copied out of what the compressor writes
static auto gzip_trailer(const std::string &payload) -> std::string {
  const auto checksum{sourcemeta::core::crc32(payload)};
  const auto size{static_cast<std::uint32_t>(payload.size())};
  std::string trailer;
  for (std::size_t index = 0; index < 4; ++index) {
    trailer.push_back(static_cast<char>((checksum >> (index * 8)) & 0xff));
  }

  for (std::size_t index = 0; index < 4; ++index) {
    trailer.push_back(static_cast<char>((size >> (index * 8)) & 0xff));
  }

  return trailer;
}

// The refill entry point is protected, as only a stream buffer's own machinery
// reaches for it, so asserting what it does with a get area that still holds
// characters takes a derived type to expose it
class ExposedGZIPStreamBuffer : public sourcemeta::core::GZIPStreamBuffer {
public:
  using GZIPStreamBuffer::GZIPStreamBuffer;
  using GZIPStreamBuffer::underflow;
};

TEST(read_char_by_char) {
  const std::string input{"hello world"};
  const auto compressed{sourcemeta::core::gzip(
      reinterpret_cast<const std::uint8_t *>(input.data()), input.size())};
  std::istringstream stream{compressed};
  sourcemeta::core::GZIPStreamBuffer buffer{stream};
  std::istream decompressed{&buffer};

  std::string result;
  char character{};
  while (decompressed.get(character)) {
    result += character;
  }

  EXPECT_EQ(result, input);
}

// The buffer hands the inflater one block of the stream at a time, so a
// payload wider than a block leaves it short of input with more still to come,
// which is a different thing from reaching the end of the stream
TEST(payload_wider_than_one_input_block) {
  std::string input;
  input.reserve(300000);
  std::uint32_t state{1};
  for (std::size_t index = 0; index < 300000; ++index) {
    state = (state * 1103515245U) + 12345U;
    input += static_cast<char>((state >> 16U) & 0xFFU);
  }

  const auto compressed{sourcemeta::core::gzip(
      reinterpret_cast<const std::uint8_t *>(input.data()), input.size())};
  // Incompressible bytes keep the payload past the block the buffer reads
  EXPECT_TRUE(compressed.size() > 65536);

  std::istringstream stream{compressed};
  sourcemeta::core::GZIPStreamBuffer buffer{stream};
  std::istream decompressed{&buffer};
  std::string result;
  result.assign(std::istreambuf_iterator<char>(decompressed),
                std::istreambuf_iterator<char>());
  EXPECT_EQ(result, input);
}

TEST(multiple_small_reads) {
  const std::string pattern{"abcdefghij"};
  std::string input;
  for (int index = 0; index < 500; ++index) {
    input += pattern;
  }

  const auto compressed{sourcemeta::core::gzip(
      reinterpret_cast<const std::uint8_t *>(input.data()), input.size())};
  std::istringstream stream{compressed};
  sourcemeta::core::GZIPStreamBuffer buffer{stream};
  std::istream decompressed{&buffer};

  std::string result;
  std::array<char, 7> chunk{};
  while (decompressed.read(chunk.data(),
                           static_cast<std::streamsize>(chunk.size()))) {
    result.append(chunk.data(),
                  static_cast<std::size_t>(decompressed.gcount()));
  }

  result.append(chunk.data(), static_cast<std::size_t>(decompressed.gcount()));
  EXPECT_EQ(result, input);
}

TEST(read_after_end_returns_eof) {
  const std::string input{"hello"};
  const auto compressed{sourcemeta::core::gzip(
      reinterpret_cast<const std::uint8_t *>(input.data()), input.size())};
  std::istringstream stream{compressed};
  sourcemeta::core::GZIPStreamBuffer buffer{stream};
  std::istream decompressed{&buffer};

  std::string result;
  result.assign(std::istreambuf_iterator<char>(decompressed),
                std::istreambuf_iterator<char>());
  EXPECT_EQ(result, input);
  EXPECT_EQ(decompressed.get(), std::char_traits<char>::eof());
  EXPECT_EQ(decompressed.get(), std::char_traits<char>::eof());
}

// A member that compresses to exactly the width of one input block leaves the
// buffer holding none of the stream on the read that reaches the end, so that
// read decodes without producing anything. The characters already handed out
// have to stay available to a putback across it
TEST(putback_survives_a_zero_output_decode_at_the_input_buffer_boundary) {
  std::string input(65513, 'z');
  input.back() = '\xff';
  const auto compressed{sourcemeta::core::gzip(
      reinterpret_cast<const std::uint8_t *>(input.data()), input.size(), 0)};
  EXPECT_EQ(compressed.size(), 65536);
  std::istringstream stream{compressed};
  sourcemeta::core::GZIPStreamBuffer buffer{stream};
  std::istream decompressed{&buffer};

  std::string result;
  result.assign(std::istreambuf_iterator<char>(decompressed),
                std::istreambuf_iterator<char>());
  EXPECT_EQ(result, input);
  EXPECT_EQ(decompressed.get(), std::char_traits<char>::eof());
  EXPECT_EQ(buffer.sungetc(), std::char_traits<char>::to_int_type('\xff'));
  EXPECT_EQ(buffer.sbumpc(), std::char_traits<char>::to_int_type('\xff'));
  EXPECT_EQ(buffer.sbumpc(), std::char_traits<char>::eof());
}

TEST(peek_returns_first_byte) {
  const std::string input{"hello"};
  const auto compressed{sourcemeta::core::gzip(
      reinterpret_cast<const std::uint8_t *>(input.data()), input.size())};
  std::istringstream stream{compressed};
  sourcemeta::core::GZIPStreamBuffer buffer{stream};
  std::istream decompressed{&buffer};

  EXPECT_EQ(decompressed.peek(), 'h');
  EXPECT_EQ(decompressed.peek(), 'h');
  EXPECT_EQ(decompressed.get(), 'h');
  EXPECT_EQ(decompressed.peek(), 'e');
}

TEST(mixed_peek_and_get) {
  const std::string input{"abcdef"};
  const auto compressed{sourcemeta::core::gzip(
      reinterpret_cast<const std::uint8_t *>(input.data()), input.size())};
  std::istringstream stream{compressed};
  sourcemeta::core::GZIPStreamBuffer buffer{stream};
  std::istream decompressed{&buffer};

  EXPECT_EQ(decompressed.peek(), 'a');
  EXPECT_EQ(decompressed.get(), 'a');
  EXPECT_EQ(decompressed.peek(), 'b');
  EXPECT_EQ(decompressed.get(), 'b');
  EXPECT_EQ(decompressed.get(), 'c');
  EXPECT_EQ(decompressed.peek(), 'd');
  EXPECT_EQ(decompressed.get(), 'd');
  EXPECT_EQ(decompressed.get(), 'e');
  EXPECT_EQ(decompressed.get(), 'f');
  EXPECT_EQ(decompressed.peek(), std::char_traits<char>::eof());
}

TEST(read_chunk_equal_to_internal_buffer) {
  std::string input;
  input.resize(50000);
  for (std::size_t index = 0; index < input.size(); ++index) {
    input[index] = static_cast<char>(index & 0xff);
  }
  const auto compressed{sourcemeta::core::gzip(
      reinterpret_cast<const std::uint8_t *>(input.data()), input.size())};
  std::istringstream stream{compressed};
  sourcemeta::core::GZIPStreamBuffer buffer{stream};
  std::istream decompressed{&buffer};

  std::string result;
  std::array<char, 16384> chunk{};
  while (decompressed.read(chunk.data(),
                           static_cast<std::streamsize>(chunk.size()))) {
    result.append(chunk.data(),
                  static_cast<std::size_t>(decompressed.gcount()));
  }
  result.append(chunk.data(), static_cast<std::size_t>(decompressed.gcount()));
  EXPECT_EQ(result.size(), input.size());
  EXPECT_EQ(std::memcmp(result.data(), input.data(), input.size()), 0);
}

TEST(read_chunk_larger_than_internal_buffer) {
  std::string input;
  input.resize(50000);
  for (std::size_t index = 0; index < input.size(); ++index) {
    input[index] = static_cast<char>(index & 0xff);
  }
  const auto compressed{sourcemeta::core::gzip(
      reinterpret_cast<const std::uint8_t *>(input.data()), input.size())};
  std::istringstream stream{compressed};
  sourcemeta::core::GZIPStreamBuffer buffer{stream};
  std::istream decompressed{&buffer};

  std::string result;
  std::array<char, 40000> chunk{};
  while (decompressed.read(chunk.data(),
                           static_cast<std::streamsize>(chunk.size()))) {
    result.append(chunk.data(),
                  static_cast<std::size_t>(decompressed.gcount()));
  }
  result.append(chunk.data(), static_cast<std::size_t>(decompressed.gcount()));
  EXPECT_EQ(result.size(), input.size());
  EXPECT_EQ(std::memcmp(result.data(), input.data(), input.size()), 0);
}

TEST(read_via_getline) {
  const std::string input{"line one\nline two\nline three"};
  const auto compressed{sourcemeta::core::gzip(
      reinterpret_cast<const std::uint8_t *>(input.data()), input.size())};
  std::istringstream stream{compressed};
  sourcemeta::core::GZIPStreamBuffer buffer{stream};
  std::istream decompressed{&buffer};

  std::string first_line;
  std::getline(decompressed, first_line);
  EXPECT_EQ(first_line, "line one");
  std::string second_line;
  std::getline(decompressed, second_line);
  EXPECT_EQ(second_line, "line two");
  std::string third_line;
  std::getline(decompressed, third_line);
  EXPECT_EQ(third_line, "line three");
}

TEST(ignore_skips_bytes) {
  const std::string input{"hello world"};
  const auto compressed{sourcemeta::core::gzip(
      reinterpret_cast<const std::uint8_t *>(input.data()), input.size())};
  std::istringstream stream{compressed};
  sourcemeta::core::GZIPStreamBuffer buffer{stream};
  std::istream decompressed{&buffer};

  decompressed.ignore(6);
  std::string remaining;
  remaining.assign(std::istreambuf_iterator<char>(decompressed),
                   std::istreambuf_iterator<char>());
  EXPECT_EQ(remaining, "world");
}

TEST(operator_in_extracts_tokens) {
  const std::string input{"hello world"};
  const auto compressed{sourcemeta::core::gzip(
      reinterpret_cast<const std::uint8_t *>(input.data()), input.size())};
  std::istringstream stream{compressed};
  sourcemeta::core::GZIPStreamBuffer buffer{stream};
  std::istream decompressed{&buffer};

  std::string first;
  std::string second;
  decompressed >> first >> second;
  EXPECT_EQ(first, "hello");
  EXPECT_EQ(second, "world");
}

// A stream buffer only refills once its get area is spent, so a refill asked
// for while characters remain hands back the one under the cursor rather than
// reading further input or moving past it
TEST(underflow_with_characters_left_returns_the_current_one) {
  const std::string input{"hello world"};
  const auto compressed{sourcemeta::core::gzip(
      reinterpret_cast<const std::uint8_t *>(input.data()), input.size())};
  std::istringstream stream{compressed};
  ExposedGZIPStreamBuffer buffer{stream};
  std::istream decompressed{&buffer};

  char character{};
  EXPECT_TRUE(static_cast<bool>(decompressed.get(character)));
  EXPECT_EQ(character, 'h');

  EXPECT_EQ(buffer.underflow(), std::char_traits<char>::to_int_type('e'));
  EXPECT_EQ(buffer.underflow(), std::char_traits<char>::to_int_type('e'));

  char next{};
  EXPECT_TRUE(static_cast<bool>(decompressed.get(next)));
  EXPECT_EQ(next, 'e');
}

// Incompressible bytes are emitted as stored blocks, which the decoder copies
// without touching its bit buffer. A payload drawn from a narrow alphabet is
// Huffman coded instead, so one wide enough to outrun the buffer leaves the
// decoder short of bits inside a block with more of the stream still to come
TEST(huffman_payload_wider_than_one_input_block) {
  std::string input;
  input.reserve(4000000);
  std::uint32_t state{1};
  for (std::size_t index = 0; index < 4000000; ++index) {
    state = (state * 1103515245U) + 12345U;
    input += static_cast<char>('a' + ((state >> 16U) % 12U));
  }

  const auto compressed{sourcemeta::core::gzip(
      reinterpret_cast<const std::uint8_t *>(input.data()), input.size())};
  EXPECT_TRUE(compressed.size() > 65536);
  EXPECT_TRUE(compressed.size() < input.size());

  std::istringstream stream{compressed};
  sourcemeta::core::GZIPStreamBuffer buffer{stream};
  std::istream decompressed{&buffer};
  std::string result;
  result.assign(std::istreambuf_iterator<char>(decompressed),
                std::istreambuf_iterator<char>());
  EXPECT_EQ(result, input);
}

// The decoder reads a codeword wider than its primary table through a second
// one, which RFC 1951 section 3.2.2 allows for any complete code rather than
// only the one the data would have chosen. A code whose only literal sits at
// twelve bits sends every symbol of the block that way, so the margin the fast
// loop keeps is reached while decoding one of them
TEST(every_literal_read_through_a_secondary_table) {
  // 11 symbols take the codeword lengths 1 through 11, which leaves exactly
  // two 12 bit codewords for the literal and for the end of the block
  DeflateBitWriter writer;
  writer.value(1, 1);
  writer.value(2, 2);
  writer.value(0, 5);
  writer.value(1, 5);
  writer.value(14, 4);

  // The lengths of the code length code, in the order of RFC 1951 section
  // 3.2.7, giving three bits to symbols 1, 12 and 18 and four to 2 through 11
  const std::array<std::uint8_t, 18> code_length_lengths{
      {0, 0, 3, 0, 4, 4, 4, 4, 4, 4, 4, 4, 3, 4, 0, 4, 0, 3}};
  for (const auto length : code_length_lengths) {
    writer.value(length, 3);
  }

  // The canonical codes those lengths give: 1, 12 and 18 take 0, 1 and 2 at
  // three bits, and 2 through 11 take 6 through 15 at four
  const std::array<std::uint32_t, 10> ladder{
      {6, 7, 8, 9, 10, 11, 12, 13, 14, 15}};
  writer.code(0, 3);
  for (const auto entry : ladder) {
    writer.code(entry, 4);
  }

  writer.code(2, 3);
  writer.value(43, 7);
  writer.code(1, 3);
  writer.code(2, 3);
  writer.value(127, 7);
  writer.code(2, 3);
  writer.value(41, 7);
  writer.code(1, 3);
  writer.code(0, 3);
  writer.code(0, 3);

  // Enough of them to outrun both the 65536 byte block the buffer reads and
  // the 262144 byte one it decodes into, so the loop is stopped once by each
  const std::string payload(300000, 'A');
  for (std::size_t index = 0; index < payload.size(); ++index) {
    writer.code(4094, 12);
  }

  writer.code(4095, 12);
  writer.align();

  std::string member{"\x1f\x8b\x08\x00\x00\x00\x00\x00\x00\xff", 10};
  member += writer.data;
  member += gzip_trailer(payload);

  std::istringstream stream{member};
  sourcemeta::core::GZIPStreamBuffer buffer{stream};
  std::istream decompressed{&buffer};
  std::string result;
  result.assign(std::istreambuf_iterator<char>(decompressed),
                std::istreambuf_iterator<char>());
  EXPECT_EQ(result, payload);
}
