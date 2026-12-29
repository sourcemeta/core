#include <sourcemeta/core/io.h>
#include <sourcemeta/core/numeric.h>
#include <sourcemeta/core/test.h>

#include <array>        // std::array
#include <cstddef>      // std::byte, std::size_t
#include <cstdint>      // std::uint*_t, std::int*_t
#include <filesystem>   // std::filesystem
#include <fstream>      // std::ifstream, std::ofstream
#include <ios>          // std::ios::binary
#include <istream>      // std::istream
#include <limits>       // std::numeric_limits
#include <ostream>      // std::ostream
#include <sstream>      // std::istringstream, std::ostringstream
#include <streambuf>    // std::streambuf
#include <string>       // std::string
#include <system_error> // std::error_code
#include <utility>      // std::move

namespace {

#pragma pack(push, 1)

struct ExampleHeader {
  std::uint32_t magic;
  std::uint16_t version;
  std::uint8_t flags;
  std::uint64_t payload_size;
};

#pragma pack(pop)

// A buffer that cannot report where it is, and that only hands over its bytes
// once asked to refill, so it never announces how many are waiting
class UnseekableInputBuffer : public std::streambuf {
public:
  explicit UnseekableInputBuffer(std::string data) : data_{std::move(data)} {
  }

protected:
  auto underflow() -> int_type override {
    if (this->served_ || this->data_.empty()) {
      return traits_type::eof();
    }

    this->served_ = true;
    this->setg(this->data_.data(), this->data_.data(),
               this->data_.data() + this->data_.size());
    return traits_type::to_int_type(this->data_.front());
  }

private:
  std::string data_;
  bool served_{false};
};

class UnseekableOutputBuffer : public std::streambuf {
public:
  [[nodiscard]] auto data() const -> const std::string & {
    return this->data_;
  }

protected:
  auto overflow(const int_type character) -> int_type override {
    if (!traits_type::eq_int_type(character, traits_type::eof())) {
      this->data_.push_back(traits_type::to_char_type(character));
    }

    return traits_type::not_eof(character);
  }

private:
  std::string data_;
};

} // namespace

class IOBinaryTest {
public:
  IOBinaryTest(const IOBinaryTest &) = delete;
  IOBinaryTest(IOBinaryTest &&) = delete;
  auto operator=(const IOBinaryTest &) -> IOBinaryTest & = delete;
  auto operator=(IOBinaryTest &&) -> IOBinaryTest & = delete;

protected:
  IOBinaryTest() {
    std::filesystem::create_directories(this->workspace_);
  }

  ~IOBinaryTest() {
    std::error_code error;
    std::filesystem::remove_all(this->workspace_, error);
  }

  // The tests are always sequential, so using the same path is safe
  std::filesystem::path workspace_{std::filesystem::path{BUILD_DIRECTORY} /
                                   "sourcemeta_core_io_binary_test"};
};

TEST(put_byte_emits_one_byte) {
  std::ostringstream stream;
  sourcemeta::core::BinaryWriter writer{stream};
  writer.put_byte(0x42);
  const auto bytes{stream.str()};
  EXPECT_EQ(bytes.size(), 1);
  EXPECT_EQ(static_cast<std::uint8_t>(bytes[0]), 0x42);
}

TEST(put_word_emits_two_bytes_little_endian) {
  std::ostringstream stream;
  sourcemeta::core::BinaryWriter writer{stream};
  writer.put_word(0xCAFE);
  const auto bytes{stream.str()};
  EXPECT_EQ(bytes.size(), 2);
  EXPECT_EQ(static_cast<std::uint8_t>(bytes[0]), 0xFE);
  EXPECT_EQ(static_cast<std::uint8_t>(bytes[1]), 0xCA);
}

TEST(put_dword_emits_four_bytes_little_endian) {
  std::ostringstream stream;
  sourcemeta::core::BinaryWriter writer{stream};
  writer.put_dword(0xDEADBEEF);
  const auto bytes{stream.str()};
  EXPECT_EQ(bytes.size(), 4);
  EXPECT_EQ(static_cast<std::uint8_t>(bytes[0]), 0xEF);
  EXPECT_EQ(static_cast<std::uint8_t>(bytes[1]), 0xBE);
  EXPECT_EQ(static_cast<std::uint8_t>(bytes[2]), 0xAD);
  EXPECT_EQ(static_cast<std::uint8_t>(bytes[3]), 0xDE);
}

TEST(put_qword_emits_eight_bytes_little_endian) {
  std::ostringstream stream;
  sourcemeta::core::BinaryWriter writer{stream};
  writer.put_qword(0x0123456789ABCDEFULL);
  const auto bytes{stream.str()};
  EXPECT_EQ(bytes.size(), 8);
  EXPECT_EQ(static_cast<std::uint8_t>(bytes[0]), 0xEF);
  EXPECT_EQ(static_cast<std::uint8_t>(bytes[1]), 0xCD);
  EXPECT_EQ(static_cast<std::uint8_t>(bytes[2]), 0xAB);
  EXPECT_EQ(static_cast<std::uint8_t>(bytes[3]), 0x89);
  EXPECT_EQ(static_cast<std::uint8_t>(bytes[4]), 0x67);
  EXPECT_EQ(static_cast<std::uint8_t>(bytes[5]), 0x45);
  EXPECT_EQ(static_cast<std::uint8_t>(bytes[6]), 0x23);
  EXPECT_EQ(static_cast<std::uint8_t>(bytes[7]), 0x01);
}

TEST(put_bytes_emits_raw_buffer) {
  std::ostringstream stream;
  sourcemeta::core::BinaryWriter writer{stream};
  constexpr std::array<std::byte, 3> PAYLOAD{
      {std::byte{0xDE}, std::byte{0xAD}, std::byte{0xBE}}};
  writer.put_bytes(PAYLOAD.data(), PAYLOAD.size());
  const auto bytes{stream.str()};
  EXPECT_EQ(bytes.size(), 3);
  EXPECT_EQ(static_cast<std::uint8_t>(bytes[0]), 0xDE);
  EXPECT_EQ(static_cast<std::uint8_t>(bytes[1]), 0xAD);
  EXPECT_EQ(static_cast<std::uint8_t>(bytes[2]), 0xBE);
}

TEST(put_bytes_zero_length_is_noop) {
  std::ostringstream stream;
  sourcemeta::core::BinaryWriter writer{stream};
  writer.put_bytes(nullptr, 0);
  EXPECT_EQ(stream.str().size(), 0);
}

TEST(put_pod_via_put_bytes) {
  const ExampleHeader expected{
      .magic = 0xDEADBEEF, .version = 7, .flags = 0x42, .payload_size = 1024};
  std::ostringstream stream;
  sourcemeta::core::BinaryWriter writer{stream};
  writer.put_bytes(reinterpret_cast<const std::byte *>(&expected),
                   sizeof(expected));
  EXPECT_EQ(stream.str().size(), sizeof(ExampleHeader));
}

TEST(position_advances_after_writes) {
  std::ostringstream stream;
  sourcemeta::core::BinaryWriter writer{stream};
  EXPECT_EQ(writer.position(), 0);
  writer.put_byte(0xAB);
  EXPECT_EQ(writer.position(), 1);
  writer.put_word(0xCAFE);
  EXPECT_EQ(writer.position(), 3);
  writer.put_dword(0xDEADBEEF);
  EXPECT_EQ(writer.position(), 7);
}

TEST(put_varint_fits_in_one_byte) {
  std::ostringstream stream;
  sourcemeta::core::BinaryWriter writer{stream};
  writer.put_varint(127);
  const auto bytes{stream.str()};
  EXPECT_EQ(bytes.size(), 1);
  EXPECT_EQ(static_cast<std::uint8_t>(bytes[0]), 0x7F);
  EXPECT_EQ(writer.position(), 1);
}

TEST(put_varint_spans_multiple_bytes) {
  std::ostringstream stream;
  sourcemeta::core::BinaryWriter writer{stream};
  writer.put_varint(300);
  const auto bytes{stream.str()};
  EXPECT_EQ(bytes.size(), 2);
  EXPECT_EQ(static_cast<std::uint8_t>(bytes[0]), 0xAC);
  EXPECT_EQ(static_cast<std::uint8_t>(bytes[1]), 0x02);
  EXPECT_EQ(writer.position(), 2);
}

TEST(put_varint_maximum_value) {
  std::ostringstream stream;
  sourcemeta::core::BinaryWriter writer{stream};
  writer.put_varint(std::numeric_limits<std::uint64_t>::max());
  EXPECT_EQ(stream.str().size(), sourcemeta::core::VARINT_MAXIMUM_BYTES);
  EXPECT_EQ(writer.position(), sourcemeta::core::VARINT_MAXIMUM_BYTES);
}

TEST(put_varint_zigzag_emits_the_sign_in_the_lowest_bit) {
  std::ostringstream stream;
  sourcemeta::core::BinaryWriter writer{stream};
  writer.put_varint_zigzag(-1);
  const auto bytes{stream.str()};
  EXPECT_EQ(bytes.size(), 1);
  EXPECT_EQ(static_cast<std::uint8_t>(bytes[0]), 0x01);
}

TEST(put_string_emits_its_characters) {
  std::ostringstream stream;
  sourcemeta::core::BinaryWriter writer{stream};
  writer.put_string("foo");
  EXPECT_EQ(stream.str(), "foo");
  EXPECT_EQ(writer.position(), 3);
}

TEST(put_string_empty_emits_nothing) {
  std::ostringstream stream;
  sourcemeta::core::BinaryWriter writer{stream};
  writer.put_string("");
  EXPECT_TRUE(stream.str().empty());
  EXPECT_EQ(writer.position(), 0);
}

TEST(get_byte_from_stringstream) {
  std::istringstream input{"X"};
  sourcemeta::core::BinaryReader reader{input};
  EXPECT_EQ(reader.get_byte(), 'X');
}

TEST(get_word_roundtrip_via_stringstream) {
  std::ostringstream output;
  sourcemeta::core::BinaryWriter writer{output};
  writer.put_word(0xCAFE);

  std::istringstream input{output.str()};
  sourcemeta::core::BinaryReader reader{input};
  EXPECT_EQ(reader.get_word(), 0xCAFE);
}

TEST(get_dword_roundtrip_via_stringstream) {
  std::ostringstream output;
  sourcemeta::core::BinaryWriter writer{output};
  writer.put_dword(0x12345678);

  std::istringstream input{output.str()};
  sourcemeta::core::BinaryReader reader{input};
  EXPECT_EQ(reader.get_dword(), 0x12345678);
  EXPECT_EQ(reader.position(), sizeof(std::uint32_t));
}

TEST(get_qword_roundtrip_via_stringstream) {
  std::ostringstream output;
  sourcemeta::core::BinaryWriter writer{output};
  writer.put_qword(0x0123456789ABCDEFULL);

  std::istringstream input{output.str()};
  sourcemeta::core::BinaryReader reader{input};
  EXPECT_EQ(reader.get_qword(), 0x0123456789ABCDEFULL);
  EXPECT_EQ(reader.position(), sizeof(std::uint64_t));
}

TEST(get_pod_roundtrip_via_stringstream) {
  const ExampleHeader expected{
      .magic = 0xDEADBEEF, .version = 7, .flags = 0x42, .payload_size = 1024};
  std::ostringstream output;
  sourcemeta::core::BinaryWriter writer{output};
  writer.put_bytes(reinterpret_cast<const std::byte *>(&expected),
                   sizeof(expected));

  std::istringstream input{output.str()};
  sourcemeta::core::BinaryReader reader{input};
  ExampleHeader actual{};
  reader.get_bytes(reinterpret_cast<std::byte *>(&actual), sizeof(actual));
  EXPECT_EQ(actual.magic, expected.magic);
  EXPECT_EQ(actual.version, expected.version);
  EXPECT_EQ(actual.flags, expected.flags);
  EXPECT_EQ(actual.payload_size, expected.payload_size);
}

TEST(sequential_gets_from_stringstream) {
  std::ostringstream output;
  sourcemeta::core::BinaryWriter writer{output};
  writer.put_dword(10);
  writer.put_dword(20);
  writer.put_dword(30);

  std::istringstream input{output.str()};
  sourcemeta::core::BinaryReader reader{input};
  EXPECT_EQ(reader.get_dword(), 10);
  EXPECT_EQ(reader.position(), 4);
  EXPECT_EQ(reader.get_dword(), 20);
  EXPECT_EQ(reader.position(), 8);
  EXPECT_EQ(reader.get_dword(), 30);
  EXPECT_EQ(reader.position(), 12);
}

TEST(seek_on_stringstream) {
  std::ostringstream output;
  sourcemeta::core::BinaryWriter writer{output};
  writer.put_dword(0xAAAAAAAA);
  writer.put_dword(0xBBBBBBBB);
  writer.put_dword(0xCCCCCCCC);

  std::istringstream input{output.str()};
  sourcemeta::core::BinaryReader reader{input};
  reader.seek(8);
  EXPECT_EQ(reader.position(), 8);
  EXPECT_EQ(reader.get_dword(), 0xCCCCCCCC);
}

TEST(read_past_end_of_stringstream_throws) {
  std::istringstream input{"AB"};
  sourcemeta::core::BinaryReader reader{input};
  try {
    [[maybe_unused]] const auto value{reader.get_dword()};
    FAIL();
  } catch (const sourcemeta::core::IOReadOutOfBoundsError &error) {
    EXPECT_STREQ(error.what(), "Read past the end of the underlying data");
  }
}

TEST(has_more_data_on_stringstream) {
  std::istringstream input{"ABC"};
  sourcemeta::core::BinaryReader reader{input};
  EXPECT_TRUE(reader.has_more_data());
  EXPECT_EQ(reader.get_byte(), 'A');
  EXPECT_TRUE(reader.has_more_data());
  EXPECT_EQ(reader.get_byte(), 'B');
  EXPECT_TRUE(reader.has_more_data());
  EXPECT_EQ(reader.get_byte(), 'C');
  EXPECT_FALSE(reader.has_more_data());
}

TEST(has_more_data_on_empty_stringstream) {
  std::istringstream input{""};
  sourcemeta::core::BinaryReader reader{input};
  EXPECT_FALSE(reader.has_more_data());
}

TEST(has_more_data_treats_null_byte_as_data) {
  // A null byte at the cursor is a legitimate value, not end-of-stream.
  std::istringstream input{std::string(1, '\0')};
  sourcemeta::core::BinaryReader reader{input};
  EXPECT_TRUE(reader.has_more_data());
}

TEST(position_starts_at_zero_on_an_unseekable_output) {
  UnseekableOutputBuffer buffer;
  std::ostream stream{&buffer};
  sourcemeta::core::BinaryWriter writer{stream};
  EXPECT_EQ(writer.position(), 0);
  writer.put_word(0x0201);
  EXPECT_EQ(writer.position(), 2);
  EXPECT_EQ(buffer.data(), (std::string{"\x01\x02", 2}));
}

TEST(position_starts_at_zero_on_an_unseekable_input) {
  UnseekableInputBuffer buffer{"AB"};
  std::istream stream{&buffer};
  sourcemeta::core::BinaryReader reader{stream};
  EXPECT_EQ(reader.position(), 0);
  EXPECT_EQ(reader.get_byte(), 'A');
  EXPECT_EQ(reader.position(), 1);
}

TEST(has_more_data_on_a_buffer_that_announces_nothing) {
  UnseekableInputBuffer buffer{"A"};
  std::istream stream{&buffer};
  sourcemeta::core::BinaryReader reader{stream};
  EXPECT_TRUE(reader.has_more_data());
  EXPECT_EQ(reader.get_byte(), 'A');
  EXPECT_FALSE(reader.has_more_data());
}

TEST(get_varint_roundtrip_zero_via_stringstream) {
  std::ostringstream output;
  sourcemeta::core::BinaryWriter writer{output};
  writer.put_varint(0);

  std::istringstream input{output.str()};
  sourcemeta::core::BinaryReader reader{input};
  EXPECT_EQ(reader.get_varint(), 0);
  EXPECT_EQ(reader.position(), 1);
}

TEST(get_varint_roundtrip_via_stringstream) {
  std::ostringstream output;
  sourcemeta::core::BinaryWriter writer{output};
  writer.put_varint(300);

  std::istringstream input{output.str()};
  sourcemeta::core::BinaryReader reader{input};
  EXPECT_EQ(reader.get_varint(), 300);
  EXPECT_EQ(reader.position(), 2);
}

TEST(get_varint_roundtrip_maximum_via_stringstream) {
  std::ostringstream output;
  sourcemeta::core::BinaryWriter writer{output};
  writer.put_varint(std::numeric_limits<std::uint64_t>::max());

  std::istringstream input{output.str()};
  sourcemeta::core::BinaryReader reader{input};
  EXPECT_EQ(reader.get_varint(), std::numeric_limits<std::uint64_t>::max());
  EXPECT_EQ(reader.position(), sourcemeta::core::VARINT_MAXIMUM_BYTES);
}

TEST(get_varint_zigzag_roundtrip_via_stringstream) {
  std::ostringstream output;
  sourcemeta::core::BinaryWriter writer{output};
  writer.put_varint_zigzag(-4000);

  std::istringstream input{output.str()};
  sourcemeta::core::BinaryReader reader{input};
  EXPECT_EQ(reader.get_varint_zigzag(), -4000);
}

TEST(get_varint_zigzag_roundtrip_minimum_via_stringstream) {
  std::ostringstream output;
  sourcemeta::core::BinaryWriter writer{output};
  writer.put_varint_zigzag(std::numeric_limits<std::int64_t>::min());

  std::istringstream input{output.str()};
  sourcemeta::core::BinaryReader reader{input};
  EXPECT_EQ(reader.get_varint_zigzag(),
            std::numeric_limits<std::int64_t>::min());
}

TEST(get_varint_without_a_terminating_byte_throws) {
  sourcemeta::core::InputByteStream input{0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                          0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
  sourcemeta::core::BinaryReader reader{input};
  try {
    [[maybe_unused]] const auto value{reader.get_varint()};
    FAIL();
  } catch (const sourcemeta::core::VarintParseError &error) {
    EXPECT_STREQ(error.what(), "Invalid variable-length integer");
  }
}

TEST(get_varint_cut_short_by_the_end_of_the_data_throws) {
  sourcemeta::core::InputByteStream input{0x80};
  sourcemeta::core::BinaryReader reader{input};
  try {
    [[maybe_unused]] const auto value{reader.get_varint()};
    FAIL();
  } catch (const sourcemeta::core::IOReadOutOfBoundsError &error) {
    EXPECT_STREQ(error.what(), "Read past the end of the underlying data");
  }
}

TEST(get_string_roundtrip_via_stringstream) {
  std::ostringstream output;
  sourcemeta::core::BinaryWriter writer{output};
  writer.put_string("foo bar");

  std::istringstream input{output.str()};
  sourcemeta::core::BinaryReader reader{input};
  EXPECT_EQ(reader.get_string(7), "foo bar");
  EXPECT_EQ(reader.position(), 7);
}

TEST(get_string_of_zero_length_reads_nothing) {
  std::istringstream input{"foo"};
  sourcemeta::core::BinaryReader reader{input};
  EXPECT_TRUE(reader.get_string(0).empty());
  EXPECT_EQ(reader.position(), 0);
}

TEST(get_string_past_the_end_throws) {
  std::istringstream input{"foo"};
  sourcemeta::core::BinaryReader reader{input};
  try {
    [[maybe_unused]] const auto value{reader.get_string(4)};
    FAIL();
  } catch (const sourcemeta::core::IOReadOutOfBoundsError &error) {
    EXPECT_STREQ(error.what(), "Read past the end of the underlying data");
  }
}

TEST(rewind_returns_the_position_it_moved_from) {
  std::istringstream input{"ABCDEF"};
  sourcemeta::core::BinaryReader reader{input};
  reader.seek(4);
  EXPECT_EQ(reader.rewind(3, reader.position()), 4);
  EXPECT_EQ(reader.position(), 1);
  EXPECT_EQ(reader.get_byte(), 'B');
}

TEST(rewind_is_relative_to_the_given_position) {
  std::istringstream input{"ABCDEF"};
  sourcemeta::core::BinaryReader reader{input};
  reader.seek(2);
  const auto base{reader.position()};
  EXPECT_EQ(reader.get_byte(), 'C');
  EXPECT_EQ(reader.rewind(2, base), 3);
  EXPECT_EQ(reader.position(), 0);
  EXPECT_EQ(reader.get_byte(), 'A');
}

TEST(rewind_to_the_beginning_is_allowed) {
  std::istringstream input{"ABCDEF"};
  sourcemeta::core::BinaryReader reader{input};
  reader.seek(4);
  EXPECT_EQ(reader.rewind(4, reader.position()), 4);
  EXPECT_EQ(reader.position(), 0);
  EXPECT_EQ(reader.get_byte(), 'A');
}

TEST(rewind_past_the_beginning_throws) {
  std::istringstream input{"ABCDEF"};
  sourcemeta::core::BinaryReader reader{input};
  reader.seek(2);
  try {
    [[maybe_unused]] const auto previous{reader.rewind(3, reader.position())};
    FAIL();
  } catch (const sourcemeta::core::IOReadOutOfBoundsError &error) {
    EXPECT_STREQ(error.what(), "Read past the end of the underlying data");
  }
}

TEST(the_position_of_a_stream_after_a_failed_read_counts_what_it_consumed) {
  std::istringstream input{"AB"};
  sourcemeta::core::BinaryReader reader{input};
  try {
    [[maybe_unused]] const auto value{reader.get_dword()};
    FAIL();
  } catch (const sourcemeta::core::IOReadOutOfBoundsError &error) {
    EXPECT_STREQ(error.what(), "Read past the end of the underlying data");
  }

  EXPECT_EQ(reader.position(), 2);
}

// Taking the position of a stream through the stream itself would run its
// sentry, which turns a stream that has nothing left into a failed one
TEST(a_reader_over_a_stream_at_its_end_can_seek_back) {
  std::istringstream input{"ABC"};
  input.seekg(3);
  [[maybe_unused]] const auto ignored{input.peek()};
  EXPECT_TRUE(input.eof());
  EXPECT_FALSE(input.fail());

  sourcemeta::core::BinaryReader reader{input};
  EXPECT_EQ(reader.position(), 3);
  reader.seek(0);
  EXPECT_EQ(reader.get_byte(), 'A');
}

TEST_F(IOBinaryTest, put_dword_to_file) {
  const auto path{this->workspace_ / "value.bin"};
  {
    std::ofstream raw{path, std::ios::binary};
    sourcemeta::core::BinaryWriter writer{raw};
    writer.put_dword(0x12345678);
  }
  EXPECT_EQ(std::filesystem::file_size(path), sizeof(std::uint32_t));
}

TEST_F(IOBinaryTest, put_bytes_to_file) {
  const auto path{this->workspace_ / "values.bin"};
  constexpr std::array<std::byte, 4> PAYLOAD{
      {std::byte{0x01}, std::byte{0x02}, std::byte{0x03}, std::byte{0x04}}};
  {
    std::ofstream raw{path, std::ios::binary};
    sourcemeta::core::BinaryWriter writer{raw};
    writer.put_bytes(PAYLOAD.data(), PAYLOAD.size());
  }
  EXPECT_EQ(std::filesystem::file_size(path), PAYLOAD.size());
}

TEST_F(IOBinaryTest, get_after_put_integer_roundtrip_via_file) {
  const auto path{this->workspace_ / "value.bin"};
  constexpr std::uint32_t EXPECTED{0x12345678};
  {
    std::ofstream raw{path, std::ios::binary};
    sourcemeta::core::BinaryWriter writer{raw};
    writer.put_dword(0x12345678);
  }

  const sourcemeta::core::FileView view{path};
  sourcemeta::core::BinaryReader reader{view};
  EXPECT_EQ(reader.get_dword(), EXPECTED);
  EXPECT_EQ(reader.position(), sizeof(std::uint32_t));
}

TEST_F(IOBinaryTest, get_after_put_struct_roundtrip_via_file) {
  const auto path{this->workspace_ / "header.bin"};
  const ExampleHeader expected{
      .magic = 0xDEADBEEF, .version = 7, .flags = 0x42, .payload_size = 1024};
  {
    std::ofstream raw{path, std::ios::binary};
    sourcemeta::core::BinaryWriter writer{raw};
    writer.put_bytes(reinterpret_cast<const std::byte *>(&expected),
                     sizeof(expected));
  }

  const sourcemeta::core::FileView view{path};
  sourcemeta::core::BinaryReader reader{view};
  ExampleHeader actual{};
  reader.get_bytes(reinterpret_cast<std::byte *>(&actual), sizeof(actual));
  EXPECT_EQ(actual.magic, expected.magic);
  EXPECT_EQ(actual.version, expected.version);
  EXPECT_EQ(actual.flags, expected.flags);
  EXPECT_EQ(actual.payload_size, expected.payload_size);
}

TEST_F(IOBinaryTest, sequential_gets_advance_cursor_via_file) {
  const auto path{this->workspace_ / "sequence.bin"};
  {
    std::ofstream raw{path, std::ios::binary};
    sourcemeta::core::BinaryWriter writer{raw};
    writer.put_dword(10);
    writer.put_dword(20);
    writer.put_dword(30);
  }

  const sourcemeta::core::FileView view{path};
  sourcemeta::core::BinaryReader reader{view};
  EXPECT_EQ(reader.get_dword(), 10);
  EXPECT_EQ(reader.position(), 4);
  EXPECT_EQ(reader.get_dword(), 20);
  EXPECT_EQ(reader.position(), 8);
  EXPECT_EQ(reader.get_dword(), 30);
  EXPECT_EQ(reader.position(), 12);
}

TEST_F(IOBinaryTest, seek_moves_cursor_via_file) {
  const auto path{this->workspace_ / "seek.bin"};
  {
    std::ofstream raw{path, std::ios::binary};
    sourcemeta::core::BinaryWriter writer{raw};
    writer.put_dword(0xAAAAAAAA);
    writer.put_dword(0xBBBBBBBB);
    writer.put_dword(0xCCCCCCCC);
  }

  const sourcemeta::core::FileView view{path};
  sourcemeta::core::BinaryReader reader{view};
  reader.seek(8);
  EXPECT_EQ(reader.position(), 8);
  EXPECT_EQ(reader.get_dword(), 0xCCCCCCCC);
}

TEST_F(IOBinaryTest, seek_to_end_is_allowed_via_file) {
  const auto path{this->workspace_ / "end.bin"};
  {
    std::ofstream raw{path, std::ios::binary};
    sourcemeta::core::BinaryWriter writer{raw};
    writer.put_dword(42);
  }

  const sourcemeta::core::FileView view{path};
  sourcemeta::core::BinaryReader reader{view};
  reader.seek(view.size());
  EXPECT_EQ(reader.position(), view.size());
}

TEST_F(IOBinaryTest, seek_past_end_throws_via_file) {
  const auto path{this->workspace_ / "tiny.bin"};
  {
    std::ofstream raw{path, std::ios::binary};
    sourcemeta::core::BinaryWriter writer{raw};
    writer.put_dword(1);
  }

  const sourcemeta::core::FileView view{path};
  sourcemeta::core::BinaryReader reader{view};
  try {
    reader.seek(view.size() + 1);
    FAIL();
  } catch (const sourcemeta::core::IOReadOutOfBoundsError &error) {
    EXPECT_STREQ(error.what(), "Read past the end of the underlying data");
  }
}

TEST_F(IOBinaryTest, get_past_end_throws_via_file) {
  const auto path{this->workspace_ / "tiny.bin"};
  {
    std::ofstream raw{path, std::ios::binary};
    sourcemeta::core::BinaryWriter writer{raw};
    writer.put_byte(1);
  }

  const sourcemeta::core::FileView view{path};
  sourcemeta::core::BinaryReader reader{view};
  try {
    [[maybe_unused]] const auto value{reader.get_dword()};
    FAIL();
  } catch (const sourcemeta::core::IOReadOutOfBoundsError &error) {
    EXPECT_STREQ(error.what(), "Read past the end of the underlying data");
  }
}

TEST_F(IOBinaryTest, get_byte_span_roundtrip_via_file) {
  const auto path{this->workspace_ / "bytes.bin"};
  constexpr std::array<std::byte, 4> PAYLOAD{
      {std::byte{0x01}, std::byte{0x02}, std::byte{0x03}, std::byte{0x04}}};
  {
    std::ofstream raw{path, std::ios::binary};
    sourcemeta::core::BinaryWriter writer{raw};
    writer.put_bytes(PAYLOAD.data(), PAYLOAD.size());
  }

  const sourcemeta::core::FileView view{path};
  sourcemeta::core::BinaryReader reader{view};
  std::array<std::byte, 4> destination{};
  reader.get_bytes(destination.data(), destination.size());
  EXPECT_EQ(destination, PAYLOAD);
  EXPECT_EQ(reader.position(), PAYLOAD.size());
}

TEST_F(IOBinaryTest, has_more_data_on_file_view) {
  const auto path{this->workspace_ / "value.bin"};
  {
    std::ofstream raw{path, std::ios::binary};
    sourcemeta::core::BinaryWriter writer{raw};
    writer.put_byte(0xAB);
    writer.put_byte(0xCD);
  }

  const sourcemeta::core::FileView view{path};
  sourcemeta::core::BinaryReader reader{view};
  EXPECT_TRUE(reader.has_more_data());
  [[maybe_unused]] const auto first_byte{reader.get_byte()};
  EXPECT_TRUE(reader.has_more_data());
  [[maybe_unused]] const auto second_byte{reader.get_byte()};
  EXPECT_FALSE(reader.has_more_data());
}

// A stream with no buffer behind it reports failure for every operation, which
// is the one way to reach the stream error arms without a filesystem that
// misbehaves
TEST(write_to_a_stream_with_no_buffer_throws) {
  std::ostream output{nullptr};
  sourcemeta::core::BinaryWriter writer{output};
  const std::array<std::byte, 2> data{{std::byte{0x01}, std::byte{0x02}}};
  try {
    writer.put_bytes(data.data(), data.size());
    FAIL();
  } catch (const sourcemeta::core::IOStreamWriteError &error) {
    EXPECT_STREQ(error.what(), "Failed to write to stream");
  }
}

TEST(the_position_of_a_stream_with_no_buffer_is_zero) {
  std::ostream output{nullptr};
  sourcemeta::core::BinaryWriter writer{output};
  EXPECT_EQ(writer.position(), 0);
}

TEST(the_read_position_of_a_stream_with_no_buffer_is_zero) {
  std::istream input{nullptr};
  sourcemeta::core::BinaryReader reader{input};
  EXPECT_EQ(reader.position(), 0);
}

TEST(has_more_data_on_a_stream_with_no_buffer_is_false) {
  std::istream input{nullptr};
  sourcemeta::core::BinaryReader reader{input};
  EXPECT_FALSE(reader.has_more_data());
}

TEST(seeking_a_stream_with_no_buffer_throws) {
  std::istream input{nullptr};
  sourcemeta::core::BinaryReader reader{input};
  try {
    reader.seek(0);
    FAIL();
  } catch (const sourcemeta::core::IOReadOutOfBoundsError &error) {
    EXPECT_STREQ(error.what(), "Read past the end of the underlying data");
  }
}

// A read of nothing moves neither the cursor nor any bytes
TEST_F(IOBinaryTest, get_zero_bytes_from_a_view_reads_nothing) {
  const auto path{this->workspace_ / "empty_read.bin"};
  {
    std::ofstream raw{path, std::ios::binary};
    sourcemeta::core::BinaryWriter writer{raw};
    writer.put_dword(0x12345678);
  }

  const sourcemeta::core::FileView view{path};
  sourcemeta::core::BinaryReader reader{view};
  std::array<std::byte, 1> destination{};
  reader.get_bytes(destination.data(), 0);
  EXPECT_EQ(reader.position(), 0);
  EXPECT_TRUE(reader.has_more_data());
}

// A view read to its end has nothing left, and a read of nothing leaves it
// where it stands
TEST_F(IOBinaryTest, get_zero_bytes_from_an_exhausted_view_reads_nothing) {
  const auto path{this->workspace_ / "empty_read_at_end.bin"};
  {
    std::ofstream raw{path, std::ios::binary};
    sourcemeta::core::BinaryWriter writer{raw};
    writer.put_dword(0x12345678);
  }

  const sourcemeta::core::FileView view{path};
  sourcemeta::core::BinaryReader reader{view};
  std::array<std::byte, 1> destination{};
  reader.seek(view.size());
  reader.get_bytes(destination.data(), 0);
  EXPECT_EQ(reader.position(), view.size());
  EXPECT_FALSE(reader.has_more_data());
}

// A file stream holds nothing in its buffer until something is read from it,
// so what is left to read is settled by peeking rather than by what the
// buffer already has
TEST(has_more_data_on_a_file_stream_before_any_read) {
  std::ifstream input{std::filesystem::path{STUBS_DIRECTORY} / "test.txt",
                      std::ios::binary};
  EXPECT_TRUE(input.good());
  sourcemeta::core::BinaryReader reader{input};
  EXPECT_TRUE(reader.has_more_data());
}

TEST_F(IOBinaryTest, get_varint_via_file) {
  const auto path{this->workspace_ / "varint.bin"};
  {
    std::ofstream raw{path, std::ios::binary};
    sourcemeta::core::BinaryWriter writer{raw};
    writer.put_varint(300);
    writer.put_varint(1);
  }

  const sourcemeta::core::FileView view{path};
  sourcemeta::core::BinaryReader reader{view};
  EXPECT_EQ(reader.get_varint(), 300);
  EXPECT_EQ(reader.position(), 2);
  EXPECT_EQ(reader.get_varint(), 1);
  EXPECT_EQ(reader.position(), 3);
  EXPECT_FALSE(reader.has_more_data());
}

TEST_F(IOBinaryTest, get_string_via_file) {
  const auto path{this->workspace_ / "string.bin"};
  {
    std::ofstream raw{path, std::ios::binary};
    sourcemeta::core::BinaryWriter writer{raw};
    writer.put_string("foo bar");
  }

  const sourcemeta::core::FileView view{path};
  sourcemeta::core::BinaryReader reader{view};
  reader.seek(4);
  EXPECT_EQ(reader.get_string(3), "bar");
  EXPECT_EQ(reader.position(), view.size());
  EXPECT_TRUE(reader.get_string(0).empty());
  EXPECT_EQ(reader.position(), view.size());
}

TEST_F(IOBinaryTest, get_string_one_past_mapped_end) {
  const auto path{this->workspace_ / "string.bin"};
  std::ofstream{path, std::ios::binary} << "ab";

  const sourcemeta::core::FileView view{path};
  sourcemeta::core::BinaryReader reader{view};
  reader.seek(1);
  try {
    [[maybe_unused]] const auto value{reader.get_string(2)};
    FAIL();
  } catch (const sourcemeta::core::IOReadOutOfBoundsError &) {
    EXPECT_EQ(reader.position(), 1);
  }

  EXPECT_EQ(reader.get_string(1), "b");
}

TEST_F(IOBinaryTest, get_string_oversized_mapped_length) {
  const auto path{this->workspace_ / "string.bin"};
  std::ofstream{path, std::ios::binary} << "ab";

  const sourcemeta::core::FileView view{path};
  sourcemeta::core::BinaryReader reader{view};
  reader.seek(1);
  try {
    [[maybe_unused]] const auto value{
        reader.get_string(std::numeric_limits<std::size_t>::max())};
    FAIL();
  } catch (const sourcemeta::core::IOReadOutOfBoundsError &) {
    EXPECT_EQ(reader.position(), 1);
  }

  EXPECT_EQ(reader.get_string(1), "b");
}

TEST_F(IOBinaryTest, rewind_via_file) {
  const auto path{this->workspace_ / "rewind.bin"};
  {
    std::ofstream raw{path, std::ios::binary};
    sourcemeta::core::BinaryWriter writer{raw};
    writer.put_string("ABCDEF");
  }

  const sourcemeta::core::FileView view{path};
  sourcemeta::core::BinaryReader reader{view};
  reader.seek(4);
  EXPECT_EQ(reader.rewind(3, reader.position()), 4);
  EXPECT_EQ(reader.position(), 1);
  EXPECT_EQ(reader.get_byte(), 'B');
}
