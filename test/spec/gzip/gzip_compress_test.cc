#include <sourcemeta/core/gzip.h>
#include <sourcemeta/core/test.h>

#include <cstddef>       // std::size_t
#include <cstdint>       // std::uint8_t, std::uint32_t
#include <cstring>       // std::memcpy
#include <istream>       // std::istream
#include <iterator>      // std::istreambuf_iterator
#include <random>        // std::mt19937, std::uniform_int_distribution
#include <sstream>       // std::istringstream
#include <string>        // std::string
#include <unordered_set> // std::unordered_set
#include <utility>       // std::move, std::swap
#include <vector>        // std::vector

namespace {

auto compress(const std::string &input, const int level)
    -> std::vector<std::uint8_t> {
  const auto output{sourcemeta::core::gzip(
      reinterpret_cast<const std::uint8_t *>(input.data()), input.size(),
      level)};
  return {output.cbegin(), output.cend()};
}

auto decompress_stream(const std::vector<std::uint8_t> &input) -> std::string {
  std::istringstream stream{std::string{input.cbegin(), input.cend()}};
  sourcemeta::core::GZIPStreamBuffer buffer{stream};
  std::istream decompressed{&buffer};
  std::string result;
  result.assign(std::istreambuf_iterator<char>(decompressed),
                std::istreambuf_iterator<char>());
  return result;
}

// Which numbers a shuffle draws out of a generator is left unsaid, so the
// ordering one produces differs between implementations, while what the
// constructions below are good for turns on the ordering they get. The
// generator is specified down to the sequence it emits, so the draw is spelled
// out here instead
auto shuffle_deterministically(std::string &input, const std::uint32_t seed)
    -> void {
  // NOLINTNEXTLINE(cert-msc32-c,cert-msc51-cpp,bugprone-random-generator-seed)
  std::mt19937 generator{seed};
  for (auto remaining = input.size(); remaining > 1; --remaining) {
    std::swap(input[remaining - 1],
              input[static_cast<std::size_t>(generator()) % remaining]);
  }
}

// RFC 1951 section 3.2.7 caps a codeword at fifteen bits, which the encoder
// reaches for by building a plain Huffman code first and falling back to a
// length limited one when that code comes out deeper than the cap. Ten symbols
// with Fibonacci counts are each lighter than any other symbol, and lighter
// added together than any one of them, so the whole ladder merges into a chain
// nine levels deep before the rest of the alphabet is touched. The root of that
// chain is then still the lightest node of the forest the remaining symbols
// form, so it sinks to the bottom of it for eight levels more, and seventeen is
// past the cap
auto length_limited_code_input() -> std::string {
  std::string input;
  std::size_t previous{1};
  std::size_t current{1};
  for (std::size_t symbol = 0; symbol < 10; ++symbol) {
    input.append(current, static_cast<char>(symbol));
    const auto next{previous + current};
    previous = current;
    current = next;
  }

  for (std::size_t symbol = 10; symbol < 256; ++symbol) {
    input.append(200, static_cast<char>(symbol));
  }

  shuffle_deterministically(input, 3);
  return input;
}

// The same ladder, with one symbol of the flat remainder weighted above the
// pair beneath it. Every package the limiting can make is then lighter than
// that symbol, so it merges all of them while the symbol is still waiting,
// which is the one way the packages of a level run out before its symbols do
auto dominant_length_limited_code_input() -> std::string {
  std::string input;
  std::size_t previous{1};
  std::size_t current{1};
  for (std::size_t symbol = 0; symbol < 10; ++symbol) {
    input.append(current, static_cast<char>(symbol));
    const auto next{previous + current};
    previous = current;
    current = next;
  }

  for (std::size_t symbol = 10; symbol < 255; ++symbol) {
    input.append(200, static_cast<char>(symbol));
  }

  input.append(1000, static_cast<char>(255));

  shuffle_deterministically(input, 5);
  return input;
}

} // namespace

// Both decompression mechanisms must produce the same output for every input
#define EXPECT_GZIP_DECOMPRESS(input, expected)                                \
  EXPECT_EQ(sourcemeta::core::gunzip((input).data(), (input).size()),          \
            expected);                                                         \
  EXPECT_EQ(decompress_stream(input), expected)

TEST(compress_empty_input) {
  const std::string input;
  const auto compressed{compress(input, 1)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_hello_world) {
  const std::string input{"hello world"};
  const auto compressed{compress(input, 1)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_every_byte_value) {
  std::string input;
  for (std::size_t index = 0; index < 256; ++index) {
    input.push_back(static_cast<char>(index));
  }

  const auto compressed{compress(input, 1)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_level_0_round_trips) {
  std::string input;
  for (std::size_t index = 0; index < 2000; ++index) {
    input += "The quick brown fox jumps over the lazy dog. ";
  }

  const auto compressed{compress(input, 0)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_level_1_round_trips) {
  std::string input;
  for (std::size_t index = 0; index < 2000; ++index) {
    input += "The quick brown fox jumps over the lazy dog. ";
  }

  const auto compressed{compress(input, 1)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_level_2_round_trips) {
  std::string input;
  for (std::size_t index = 0; index < 2000; ++index) {
    input += "The quick brown fox jumps over the lazy dog. ";
  }

  const auto compressed{compress(input, 2)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_level_3_round_trips) {
  std::string input;
  for (std::size_t index = 0; index < 2000; ++index) {
    input += "The quick brown fox jumps over the lazy dog. ";
  }

  const auto compressed{compress(input, 3)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_level_4_round_trips) {
  std::string input;
  for (std::size_t index = 0; index < 2000; ++index) {
    input += "The quick brown fox jumps over the lazy dog. ";
  }

  const auto compressed{compress(input, 4)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_level_5_round_trips) {
  std::string input;
  for (std::size_t index = 0; index < 2000; ++index) {
    input += "The quick brown fox jumps over the lazy dog. ";
  }

  const auto compressed{compress(input, 5)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_level_6_round_trips) {
  std::string input;
  for (std::size_t index = 0; index < 2000; ++index) {
    input += "The quick brown fox jumps over the lazy dog. ";
  }

  const auto compressed{compress(input, 6)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_level_7_round_trips) {
  std::string input;
  for (std::size_t index = 0; index < 2000; ++index) {
    input += "The quick brown fox jumps over the lazy dog. ";
  }

  const auto compressed{compress(input, 7)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_level_8_round_trips) {
  std::string input;
  for (std::size_t index = 0; index < 2000; ++index) {
    input += "The quick brown fox jumps over the lazy dog. ";
  }

  const auto compressed{compress(input, 8)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_level_9_round_trips) {
  std::string input;
  for (std::size_t index = 0; index < 2000; ++index) {
    input += "The quick brown fox jumps over the lazy dog. ";
  }

  const auto compressed{compress(input, 9)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_level_10_round_trips) {
  std::string input;
  for (std::size_t index = 0; index < 2000; ++index) {
    input += "The quick brown fox jumps over the lazy dog. ";
  }

  const auto compressed{compress(input, 10)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_level_11_round_trips) {
  std::string input;
  for (std::size_t index = 0; index < 2000; ++index) {
    input += "The quick brown fox jumps over the lazy dog. ";
  }

  const auto compressed{compress(input, 11)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_level_12_round_trips) {
  std::string input;
  for (std::size_t index = 0; index < 2000; ++index) {
    input += "The quick brown fox jumps over the lazy dog. ";
  }

  const auto compressed{compress(input, 12)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_single_byte) {
  const std::string input{"X"};
  const auto compressed{compress(input, 1)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_two_bytes) {
  const std::string input{"AB"};
  const auto compressed{compress(input, 1)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_single_zero_byte) {
  const std::string input(1, '\0');
  const auto compressed{compress(input, 1)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_minimum_match_length_input) {
  const std::string input{"abcabc"};
  const auto compressed{compress(input, 12)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_run_of_maximum_match_length) {
  const std::string input(259, 'q');
  const auto compressed{compress(input, 6)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_run_one_past_maximum_match_length) {
  const std::string input(260, 'q');
  const auto compressed{compress(input, 6)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_counter_bytes_one_below_stream_buffer_size) {
  std::string input;
  for (std::size_t index = 0; index < 16383; ++index) {
    input.push_back(static_cast<char>(index & 0xff));
  }

  const auto compressed{compress(input, 1)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_counter_bytes_of_stream_buffer_size) {
  std::string input;
  for (std::size_t index = 0; index < 16384; ++index) {
    input.push_back(static_cast<char>(index & 0xff));
  }

  const auto compressed{compress(input, 1)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_counter_bytes_one_above_stream_buffer_size) {
  std::string input;
  for (std::size_t index = 0; index < 16385; ++index) {
    input.push_back(static_cast<char>(index & 0xff));
  }

  const auto compressed{compress(input, 1)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_counter_bytes_of_window_size) {
  std::string input;
  for (std::size_t index = 0; index < 32768; ++index) {
    input.push_back(static_cast<char>(index & 0xff));
  }

  const auto compressed{compress(input, 1)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_counter_bytes_of_one_megabyte) {
  std::string input;
  for (std::size_t index = 0; index < 1048576; ++index) {
    input.push_back(static_cast<char>(index & 0xff));
  }

  const auto compressed{compress(input, 1)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_random_input_one_below_window_size) {
  // NOLINTNEXTLINE(cert-msc32-c,cert-msc51-cpp,bugprone-random-generator-seed)
  std::mt19937 generator{1};
  std::uniform_int_distribution<int> distribution{0, 255};
  std::string input;
  for (std::size_t index = 0; index < 32767; ++index) {
    input.push_back(static_cast<char>(distribution(generator)));
  }

  const auto compressed{compress(input, 1)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_random_input_of_window_size) {
  // NOLINTNEXTLINE(cert-msc32-c,cert-msc51-cpp,bugprone-random-generator-seed)
  std::mt19937 generator{1};
  std::uniform_int_distribution<int> distribution{0, 255};
  std::string input;
  for (std::size_t index = 0; index < 32768; ++index) {
    input.push_back(static_cast<char>(distribution(generator)));
  }

  const auto compressed{compress(input, 1)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_random_input_one_above_window_size) {
  // NOLINTNEXTLINE(cert-msc32-c,cert-msc51-cpp,bugprone-random-generator-seed)
  std::mt19937 generator{1};
  std::uniform_int_distribution<int> distribution{0, 255};
  std::string input;
  for (std::size_t index = 0; index < 32769; ++index) {
    input.push_back(static_cast<char>(distribution(generator)));
  }

  const auto compressed{compress(input, 1)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_level_0_random_input_of_maximum_stored_block_length) {
  // NOLINTNEXTLINE(cert-msc32-c,cert-msc51-cpp,bugprone-random-generator-seed)
  std::mt19937 generator{2};
  std::uniform_int_distribution<int> distribution{0, 255};
  std::string input;
  for (std::size_t index = 0; index < 65535; ++index) {
    input.push_back(static_cast<char>(distribution(generator)));
  }

  const auto compressed{compress(input, 0)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_level_0_random_input_one_above_maximum_stored_block_length) {
  // NOLINTNEXTLINE(cert-msc32-c,cert-msc51-cpp,bugprone-random-generator-seed)
  std::mt19937 generator{2};
  std::uniform_int_distribution<int> distribution{0, 255};
  std::string input;
  for (std::size_t index = 0; index < 65536; ++index) {
    input.push_back(static_cast<char>(distribution(generator)));
  }

  const auto compressed{compress(input, 0)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_level_0_random_input_of_two_maximum_stored_blocks) {
  // NOLINTNEXTLINE(cert-msc32-c,cert-msc51-cpp,bugprone-random-generator-seed)
  std::mt19937 generator{2};
  std::uniform_int_distribution<int> distribution{0, 255};
  std::string input;
  for (std::size_t index = 0; index < 131070; ++index) {
    input.push_back(static_cast<char>(distribution(generator)));
  }

  const auto compressed{compress(input, 0)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_incompressible_random_input) {
  // NOLINTNEXTLINE(cert-msc32-c,cert-msc51-cpp,bugprone-random-generator-seed)
  std::mt19937 generator{42};
  std::uniform_int_distribution<int> distribution{0, 255};
  std::string input;
  for (std::size_t index = 0; index < 65536; ++index) {
    input.push_back(static_cast<char>(distribution(generator)));
  }

  const auto compressed{compress(input, 1)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_run_wrapping_the_window_many_times) {
  const std::string input(200000, 'a');
  const auto compressed{compress(input, 1)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_random_block_repeated_at_window_size_distance_at_level_6) {
  // NOLINTNEXTLINE(cert-msc32-c,cert-msc51-cpp,bugprone-random-generator-seed)
  std::mt19937 generator{4};
  std::uniform_int_distribution<int> distribution{0, 255};
  std::string block;
  for (std::size_t index = 0; index < 32768; ++index) {
    block.push_back(static_cast<char>(distribution(generator)));
  }

  const auto input{block + block + block + block};
  const auto compressed{compress(input, 6)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_random_block_repeated_at_window_size_distance_at_level_12) {
  // NOLINTNEXTLINE(cert-msc32-c,cert-msc51-cpp,bugprone-random-generator-seed)
  std::mt19937 generator{4};
  std::uniform_int_distribution<int> distribution{0, 255};
  std::string block;
  for (std::size_t index = 0; index < 32768; ++index) {
    block.push_back(static_cast<char>(distribution(generator)));
  }

  const auto input{block + block + block + block};
  const auto compressed{compress(input, 12)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_random_block_repeated_beyond_window_size_distance) {
  // NOLINTNEXTLINE(cert-msc32-c,cert-msc51-cpp,bugprone-random-generator-seed)
  std::mt19937 generator{5};
  std::uniform_int_distribution<int> distribution{0, 255};
  std::string block;
  for (std::size_t index = 0; index < 32769; ++index) {
    block.push_back(static_cast<char>(distribution(generator)));
  }

  const auto input{block + block + block + block};
  const auto compressed{compress(input, 12)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_runs_of_every_match_length) {
  std::string input;
  for (std::size_t length = 1; length <= 300; ++length) {
    input.append(length, static_cast<char>(length & 0xff));
    input.append(length, static_cast<char>(~length & 0xff));
  }

  const auto compressed{compress(input, 9)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_fibonacci_word_at_level_1) {
  std::string previous{"b"};
  std::string input{"a"};
  while (input.size() < 1048576) {
    auto next{input + previous};
    previous = std::move(input);
    input = std::move(next);
  }

  const auto compressed{compress(input, 1)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_fibonacci_word_at_level_12) {
  std::string previous{"b"};
  std::string input{"a"};
  while (input.size() < 1048576) {
    auto next{input + previous};
    previous = std::move(input);
    input = std::move(next);
  }

  const auto compressed{compress(input, 12)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_counter_sequence) {
  std::string input;
  for (std::uint32_t index = 0; index < 262144; ++index) {
    input.push_back(static_cast<char>(index & 0xff));
    input.push_back(static_cast<char>((index >> 8) & 0xff));
    input.push_back(static_cast<char>((index >> 16) & 0xff));
    input.push_back(static_cast<char>((index >> 24) & 0xff));
  }

  const auto compressed{compress(input, 6)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_already_compressed_input) {
  std::string text;
  for (std::size_t index = 0; index < 2000; ++index) {
    text += "The quick brown fox jumps over the lazy dog. ";
  }

  const auto inner{compress(text, 12)};
  const std::string input{inner.cbegin(), inner.cend()};
  const auto compressed{compress(input, 12)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

TEST(compress_members_of_different_levels_concatenate) {
  const std::string first(70000, 'f');
  const std::string second{"second"};
  auto compressed{compress(first, 0)};
  const auto second_compressed{compress(second, 12)};
  const auto empty_compressed{compress("", 6)};
  compressed.insert(compressed.end(), second_compressed.cbegin(),
                    second_compressed.cend());
  compressed.insert(compressed.end(), empty_compressed.cbegin(),
                    empty_compressed.cend());
  EXPECT_GZIP_DECOMPRESS(compressed, first + second);
}

TEST(compress_a_long_tail_of_rare_symbols_round_trips) {
  // A heavy head with a long tail of symbols appearing once gives those rare
  // symbols codewords longer than the primary decoding table covers, so reading
  // one back takes a second lookup in a subtable. A flat alphabet never
  // produces a codeword that long, and a repetitive input turns into matches
  // rather than the literals this is about
  std::string input;
  for (std::size_t symbol = 0; symbol < 256; ++symbol) {
    const std::size_t count{40000 / ((symbol + 1) * (symbol + 1))};
    input.append(count == 0 ? 1 : count, static_cast<char>(symbol));
  }

  shuffle_deterministically(input, 1);

  const auto compressed{compress(input, 9)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

// The counts above only reach the Huffman builder unchanged while nothing in
// the input is replaced by a match, and the shortest match this encoder emits
// covers four bytes, so no four byte window of the input may occur twice
TEST(compress_length_limited_codes_input_has_no_match) {
  const auto input{length_limited_code_input()};
  std::unordered_set<std::uint32_t> windows;
  windows.reserve(input.size());
  for (std::size_t index = 0; index + sizeof(std::uint32_t) <= input.size();
       ++index) {
    std::uint32_t window{0};
    std::memcpy(&window, input.data() + index, sizeof(window));
    windows.insert(window);
  }

  EXPECT_EQ(windows.size(), input.size() - sizeof(std::uint32_t) + 1);
}

TEST(compress_length_limited_codes_level_1_round_trips) {
  const auto input{length_limited_code_input()};
  const auto compressed{compress(input, 1)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
  // Smaller than the input means the encoder settled on a Huffman code rather
  // than giving up and storing the block verbatim
  EXPECT_LT(compressed.size(), input.size());
}

TEST(compress_length_limited_codes_level_9_round_trips) {
  const auto input{length_limited_code_input()};
  const auto compressed{compress(input, 9)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
  // Smaller than the input means the encoder settled on a Huffman code rather
  // than giving up and storing the block verbatim
  EXPECT_LT(compressed.size(), input.size());
}

TEST(compress_length_limited_codes_level_12_round_trips) {
  const auto input{length_limited_code_input()};
  const auto compressed{compress(input, 12)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
  // Smaller than the input means the encoder settled on a Huffman code rather
  // than giving up and storing the block verbatim
  EXPECT_LT(compressed.size(), input.size());
}

// A match is copied out in a fixed run of bytes first and then in smaller
// steps until it is finished, where the size of the step is what the distance
// back to the source allows without the two overlapping. Only a repeat longer
// than that first run reaches the stepping
TEST(compress_long_repeat_at_a_short_non_overlapping_distance_round_trips) {
  std::string input;
  input.reserve(65536);
  while (input.size() < 65536) {
    input.append("abcdefghijkl");
  }

  const auto compressed{compress(input, 9)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
  EXPECT_LT(compressed.size(), input.size());
}

// A match found one position before the end of the search window is held back
// in case the next position does better, and the window closes before that
// next position is reached, so the held match is what the block ends on
TEST(compress_match_deferred_as_the_search_window_closes_round_trips) {
  const std::string input{"MATCHfghijklmnopqrstuvwxyMATCHabc"};
  const auto compressed{compress(input, 9)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
}

// RFC 1951 section 3.2.4 allows a stored block of no bytes at all, which is
// what the level that never compresses emits for an empty input, and copying
// no bytes is a case the copy itself has to stand aside for
TEST(compress_empty_input_at_level_0) {
  const auto compressed{compress(std::string{}, 0)};
  EXPECT_GZIP_DECOMPRESS(compressed, std::string{});
}

// The counts above only reach the Huffman builder unchanged while nothing in
// the input is replaced by a match, and the shortest match this encoder emits
// covers four bytes, so no four byte window of the input may occur twice
TEST(compress_dominant_length_limited_codes_input_has_no_match) {
  const auto input{dominant_length_limited_code_input()};
  std::unordered_set<std::uint32_t> windows;
  windows.reserve(input.size());
  for (std::size_t index = 0; index + sizeof(std::uint32_t) <= input.size();
       ++index) {
    std::uint32_t window{0};
    std::memcpy(&window, input.data() + index, sizeof(window));
    windows.insert(window);
  }

  EXPECT_EQ(windows.size(), input.size() - sizeof(std::uint32_t) + 1);
}

TEST(compress_dominant_length_limited_codes_round_trips) {
  const auto input{dominant_length_limited_code_input()};
  const auto compressed{compress(input, 9)};
  EXPECT_GZIP_DECOMPRESS(compressed, input);
  // Smaller than the input means the encoder settled on a Huffman code rather
  // than giving up and storing the block verbatim
  EXPECT_LT(compressed.size(), input.size());
}
