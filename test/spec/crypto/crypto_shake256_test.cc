#include <sourcemeta/core/crypto.h>
#include <sourcemeta/core/test.h>
#include <sourcemeta/core/text.h>

#include <string>      // std::string
#include <string_view> // std::string_view

static constexpr std::string_view MESSAGE{"sourcemeta core SHAKE256 input"};

// SHAKE256 of the empty message at three lengths: one short of the 136-octet
// rate, exactly the rate, and past it, so the sponge has to be squeezed twice.
// The first of the three is the value FIPS 202 is published with
static constexpr std::string_view EMPTY_32{
    "46b9dd2b0ba88d13233b3feb743eeb243fcd52ea62b81b82b50c27646ed5762f"};

static constexpr std::string_view EMPTY_136{
    "46b9dd2b0ba88d13233b3feb743eeb243fcd52ea62b81b82b50c27646ed5762f"
    "d75dc4ddd8c0f200cb05019d67b592f6fc821c49479ab48640292eacb3b7c4be"
    "141e96616fb13957692cc7edd0b45ae3dc07223c8e92937bef84bc0eab862853"
    "349ec75546f58fb7c2775c38462c5010d846c185c15111e595522a6bcd16cf86"
    "f3d122109e3b1fdd"};

static constexpr std::string_view EMPTY_200{
    "46b9dd2b0ba88d13233b3feb743eeb243fcd52ea62b81b82b50c27646ed5762f"
    "d75dc4ddd8c0f200cb05019d67b592f6fc821c49479ab48640292eacb3b7c4be"
    "141e96616fb13957692cc7edd0b45ae3dc07223c8e92937bef84bc0eab862853"
    "349ec75546f58fb7c2775c38462c5010d846c185c15111e595522a6bcd16cf86"
    "f3d122109e3b1fdd943b6aec468a2d621a7c06c6a957c62b54dafc3be87567d6"
    "77231395f6147293b68ceab7a9e0c58d864e8efde4e1b9a46cbe854713672f5c"
    "aaae314ed9083dab"};

// The same three output lengths over a longer input, which varies the squeeze
// side alone, as this input never fills a block on the way in
static constexpr std::string_view MESSAGE_32{
    "46cc13227b68ea4d4b3c3cb3739e9e1b448fdc88b48f8105465fcadd3f0a20ae"};

static constexpr std::string_view MESSAGE_136{
    "46cc13227b68ea4d4b3c3cb3739e9e1b448fdc88b48f8105465fcadd3f0a20ae"
    "9c4a92510010431ec3058c79e54314e5110b2b8159c4bd73ea0f86b89704c4f1"
    "2d99d997419e7410176a9eca8e93337d1e28c77210bce59a014f80cf92192fa8"
    "8e728c25e2ed8523f69d8c4fe9a57d18b3cf57eaf9d654d346e452538370a136"
    "46c655329438fdc5"};

static constexpr std::string_view MESSAGE_200{
    "46cc13227b68ea4d4b3c3cb3739e9e1b448fdc88b48f8105465fcadd3f0a20ae"
    "9c4a92510010431ec3058c79e54314e5110b2b8159c4bd73ea0f86b89704c4f1"
    "2d99d997419e7410176a9eca8e93337d1e28c77210bce59a014f80cf92192fa8"
    "8e728c25e2ed8523f69d8c4fe9a57d18b3cf57eaf9d654d346e452538370a136"
    "46c655329438fdc52f083f8b6629b64faa6d0344ca6d16cbf67f1452e7f9d1ee"
    "ec6ff8ddcf400c2877e84c22d35648306682b6cc3746bcb8ec7b1b1f61ca1fc3"
    "7f0b6734dd5d7799"};

// The absorbing side permutes the state every time an input fills the
// 136-octet rate, so these four pin that boundary from either side: one octet
// short of a block, exactly a block, one octet past, and exactly two blocks
static constexpr std::string_view ABSORB_135{
    "55b991ece1e567b6e7c2c714444dd201cd51f4f3832d08e1d26bebc63e07a3d7"};
static constexpr std::string_view ABSORB_136{
    "8fcc5a08f0a1f6827c9cf64ee8d16e0443106359ca6c8efd230759256f44996a"};
static constexpr std::string_view ABSORB_137{
    "a44e1a438dad6273d540be65ee26386c59588efb09139dc086385d2db0c25782"};
static constexpr std::string_view ABSORB_272{
    "f0063200f64a4e66e186dcbd7e239bf2a72ca01077849d1dc89d02e7de5e2fa5"};

TEST(shake256_of_the_empty_message_at_thirty_two_octets) {
  EXPECT_EQ(sourcemeta::core::bytes_to_hex(sourcemeta::core::shake256("", 32)),
            EMPTY_32);
}

TEST(shake256_of_the_empty_message_at_the_rate) {
  EXPECT_EQ(sourcemeta::core::bytes_to_hex(sourcemeta::core::shake256("", 136)),
            EMPTY_136);
}

// FIPS 202 Section 4 squeezes the sponge again once the rate is exhausted, so
// an output past it is where the permutation runs a second time
TEST(shake256_of_the_empty_message_past_the_rate) {
  EXPECT_EQ(sourcemeta::core::bytes_to_hex(sourcemeta::core::shake256("", 200)),
            EMPTY_200);
}

TEST(shake256_at_thirty_two_octets) {
  EXPECT_EQ(
      sourcemeta::core::bytes_to_hex(sourcemeta::core::shake256(MESSAGE, 32)),
      MESSAGE_32);
}

TEST(shake256_at_the_rate) {
  EXPECT_EQ(
      sourcemeta::core::bytes_to_hex(sourcemeta::core::shake256(MESSAGE, 136)),
      MESSAGE_136);
}

TEST(shake256_past_the_rate) {
  EXPECT_EQ(
      sourcemeta::core::bytes_to_hex(sourcemeta::core::shake256(MESSAGE, 200)),
      MESSAGE_200);
}

// Any two lengths share the shorter one as a prefix, which is what makes the
// output extendable rather than a family of unrelated digests
TEST(shake256_lengths_share_a_prefix) {
  const auto shorter{sourcemeta::core::shake256(MESSAGE, 32)};
  const auto longer{sourcemeta::core::shake256(MESSAGE, 200)};
  EXPECT_EQ(longer.substr(0, shorter.size()), shorter);
}

TEST(shake256_of_a_zero_length_request) {
  EXPECT_TRUE(sourcemeta::core::shake256(MESSAGE, 0).empty());
}

// One octet short of the rate, so nothing is permuted until the padding
TEST(shake256_of_an_input_one_octet_short_of_the_rate) {
  EXPECT_EQ(sourcemeta::core::bytes_to_hex(
                sourcemeta::core::shake256(std::string(135, 'a'), 32)),
            ABSORB_135);
}

// Exactly the rate, which permutes once on the way in and again for the padding
TEST(shake256_of_an_input_of_exactly_the_rate) {
  EXPECT_EQ(sourcemeta::core::bytes_to_hex(
                sourcemeta::core::shake256(std::string(136, 'a'), 32)),
            ABSORB_136);
}

TEST(shake256_of_an_input_one_octet_past_the_rate) {
  EXPECT_EQ(sourcemeta::core::bytes_to_hex(
                sourcemeta::core::shake256(std::string(137, 'a'), 32)),
            ABSORB_137);
}

TEST(shake256_of_an_input_of_exactly_two_rates) {
  EXPECT_EQ(sourcemeta::core::bytes_to_hex(
                sourcemeta::core::shake256(std::string(272, 'a'), 32)),
            ABSORB_272);
}
