#include <sourcemeta/core/test.h>
#include <sourcemeta/core/uri.h>

struct Rebase {
  std::string_view name;
  std::string_view uri;
  std::string_view base;
  std::string_view new_base;
  std::string_view expected;
};

TEST_TABLE(
    Rebase,
    {.name = "absolute_to_relative_match",
     .uri = "https://example.com/foo/bar/baz",
     .base = "https://example.com/foo",
     .new_base = "/qux",
     .expected = "/qux/bar/baz"},
    {.name = "absolute_to_relative_mismatch",
     .uri = "https://example.com/foo/bar/baz",
     .base = "https://another.com/test",
     .new_base = "/qux",
     .expected = "https://example.com/foo/bar/baz"},
    {.name = "absolute_to_relative_equal",
     .uri = "https://example.com/foo/bar/baz",
     .base = "https://example.com/foo/bar/baz",
     .new_base = "/qux",
     .expected = "/qux"},
    {.name = "new_base_with_a_scheme_and_an_authority",
     .uri = "https://example.com/foo/bar/baz",
     .base = "https://example.com/foo",
     .new_base = "https://other.example.com/qux",
     .expected = "https://other.example.com/qux/bar/baz"},
    {.name = "sibling_of_base_is_left_intact",
     .uri = "https://example.com/foo/other",
     .base = "https://example.com/foo/bar",
     .new_base = "/qux",
     .expected = "https://example.com/foo/other"},
    {.name = "unrelated_directory_is_left_intact",
     .uri = "https://example.com/qux/x",
     .base = "https://example.com/foo/bar",
     .new_base = "/new",
     .expected = "https://example.com/qux/x"},
    {.name = "partial_segment_match_is_left_intact",
     .uri = "https://example.com/foobar/baz",
     .base = "https://example.com/foo",
     .new_base = "/qux",
     .expected = "https://example.com/foobar/baz"},
    {.name = "base_without_path_moves_whole_path",
     .uri = "https://example.com/foo/bar",
     .base = "https://example.com",
     .new_base = "/qux",
     .expected = "/qux/foo/bar"},
    {.name = "different_host_is_left_intact",
     .uri = "https://other.com/foo/bar",
     .base = "https://example.com/foo",
     .new_base = "/qux",
     .expected = "https://other.com/foo/bar"},
    {.name = "identical_uri_keeps_its_query",
     .uri = "https://example.com/foo?q=1",
     .base = "https://example.com/foo?q=1",
     .new_base = "/qux",
     .expected = "/qux?q=1"},
    {.name = "identical_uri_keeps_its_fragment",
     .uri = "https://example.com/foo#frag",
     .base = "https://example.com/foo#frag",
     .new_base = "/qux",
     .expected = "/qux#frag"},
    {.name = "relative_uri_is_left_intact",
     .uri = "foo/bar",
     .base = "foo",
     .new_base = "/qux",
     .expected = "foo/bar"},
    {.name = "ipv6_new_base_keeps_its_brackets",
     .uri = "https://example.com/foo/bar",
     .base = "https://example.com/foo",
     .new_base = "https://[::1]/qux",
     .expected = "https://[::1]/qux/bar"},
    {.name = "a_port_on_the_new_base_is_carried_over",
     .uri = "https://example.com/foo/bar",
     .base = "https://example.com/foo",
     .new_base = "https://other.com:8080/base",
     .expected = "https://other.com:8080/base/bar"},
    {.name = "rebasing_onto_the_same_base_is_a_no_op",
     .uri = "https://a.com/base/x",
     .base = "https://a.com/base",
     .new_base = "https://a.com/base",
     .expected = "https://a.com/base/x"},
    {.name = "dot_segments_in_the_uri_are_resolved",
     .uri = "https://a.com/base/./x",
     .base = "https://a.com/base",
     .new_base = "/new",
     .expected = "/new/x"},
    {.name = "a_uri_escaping_the_base_is_left_intact",
     .uri = "https://a.com/base/../etc",
     .base = "https://a.com/base",
     .new_base = "/new",
     .expected = "https://a.com/base/../etc"},
    {.name = "dot_segments_in_the_base_are_resolved",
     .uri = "https://a.com/base/x",
     .base = "https://a.com/base/.",
     .new_base = "/new",
     .expected = "/new/x"},
    {.name = "a_query_on_the_new_base_is_not_carried_over",
     .uri = "https://a.com/base/x",
     .base = "https://a.com/base",
     .new_base = "/new?q=1",
     .expected = "/new/x"},
    {.name = "an_empty_new_base_yields_the_suffix_alone",
     .uri = "https://a.com/base/x",
     .base = "https://a.com/base",
     .new_base = "",
     .expected = "x"},
    {.name = "a_new_base_with_a_trailing_slash_does_not_double_it",
     .uri = "https://a.com/base/x",
     .base = "https://a.com/base",
     .new_base = "/new/",
     .expected = "/new/x"},
    {.name = "a_uri_equal_to_the_base_keeps_the_new_base_trailing_slash",
     .uri = "https://a.com/base",
     .base = "https://a.com/base",
     .new_base = "/new/",
     .expected = "/new/"},
    {.name = "a_base_with_a_trailing_slash_matches_the_same_suffix",
     .uri = "https://a.com/base/x",
     .base = "https://a.com/base/",
     .new_base = "/new",
     .expected = "/new/x"},
    {.name = "an_empty_segment_below_the_base_is_preserved",
     .uri = "https://example.com/foo//bar",
     .base = "https://example.com/foo",
     .new_base = "/qux",
     .expected = "/qux//bar"},
    {.name = "an_ip_literal_base_does_not_match_a_registered_name",
     .uri = "https://v1.x/foo/bar",
     .base = "https://[v1.x]/foo",
     .new_base = "/qux",
     .expected = "https://v1.x/foo/bar"},
    // RFC 3986 Section 3.3 has a path either empty or rooted wherever there is
    // an authority, so a new base that states no path still needs the
    // separator, or what lies below the old base reads as part of the host
    {.name = "new_base_naming_an_authority_without_a_path",
     .uri = "https://example.com/foo/bar",
     .base = "https://example.com/foo",
     .new_base = "https://other.example.com",
     .expected = "https://other.example.com/bar"},
    // The suffix keeps the empty segment it opens with, whether or not the new
    // base states a path of its own, as that slash is the suffix's and not the
    // separator the authority needs
    {.name = "new_base_without_a_path_keeps_an_empty_segment",
     .uri = "https://a/foo//bar",
     .base = "https://a/foo",
     .new_base = "https://b",
     .expected = "https://b//bar"},
    {.name = "new_base_with_a_path_keeps_an_empty_segment",
     .uri = "https://a/foo//bar",
     .base = "https://a/foo",
     .new_base = "https://b/base",
     .expected = "https://b/base//bar"},
    {.name = "a_base_of_another_scheme_leaves_the_uri_alone",
     .uri = "https://example.com/foo/bar",
     .base = "http://example.com/foo",
     .new_base = "https://other.com/",
     .expected = "https://example.com/foo/bar"}) {
  // Both overloads are given the same inputs and held to the same expectation,
  // as each writes the new components over the old ones on its own
  const sourcemeta::core::URI base{test_case.base};

  sourcemeta::core::URI borrowing{test_case.uri};
  const sourcemeta::core::URI new_base{test_case.new_base};
  borrowing.rebase(base, new_base);
  EXPECT_EQ(borrowing.recompose(), test_case.expected);
  EXPECT_FALSE(borrowing.is_internationalized());

  sourcemeta::core::URI owning{test_case.uri};
  owning.rebase(base, sourcemeta::core::URI{test_case.new_base});
  EXPECT_EQ(owning.recompose(), test_case.expected);
  EXPECT_FALSE(owning.is_internationalized());
}

// RFC 3986 Section 3.2 makes userinfo part of an authority on its own, so a new
// base carrying one still needs the separator even with no host to show
struct NewBaseUserinfo {
  std::string_view name;
  std::string_view uri;
  std::string_view base;
  std::string_view new_base;
  std::string_view userinfo;
  std::string_view expected;
};

TEST_TABLE(NewBaseUserinfo,
           {.name = "without_a_host_or_a_path",
            .uri = "https://a/foo/bar",
            .base = "https://a/foo",
            .new_base = "",
            .userinfo = "user",
            .expected = "//user@/bar"},
           {.name = "without_a_host",
            .uri = "https://a/foo/bar",
            .base = "https://a/foo",
            .new_base = "/base",
            .userinfo = "user",
            .expected = "//user@/base/bar"}) {
  const sourcemeta::core::URI base{test_case.base};

  sourcemeta::core::URI new_base{test_case.new_base};
  new_base.userinfo(test_case.userinfo);
  sourcemeta::core::URI borrowing{test_case.uri};
  borrowing.rebase(base, new_base);
  EXPECT_EQ(borrowing.recompose(), test_case.expected);

  sourcemeta::core::URI owned_new_base{test_case.new_base};
  owned_new_base.userinfo(test_case.userinfo);
  sourcemeta::core::URI owning{test_case.uri};
  owning.rebase(base, std::move(owned_new_base));
  EXPECT_EQ(owning.recompose(), test_case.expected);
}

// The components the result takes on come from the new base, so the
// internationalized flag of either the rebased reference or the new base
// carries into the result, while the flag of the base being replaced does not
TEST(an_internationalized_new_base_makes_the_result_an_iri) {
  const sourcemeta::core::URI base{"https://example.com/foo"};

  sourcemeta::core::URI borrowing{"https://example.com/foo/bar"};
  const auto new_base{
      sourcemeta::core::URI::from_iri("https://example.com/caf\xC3\xA9")};
  borrowing.rebase(base, new_base);
  EXPECT_EQ(borrowing.recompose(), "https://example.com/caf\xC3\xA9/bar");
  EXPECT_TRUE(borrowing.is_internationalized());

  sourcemeta::core::URI owning{"https://example.com/foo/bar"};
  owning.rebase(
      base, sourcemeta::core::URI::from_iri("https://example.com/caf\xC3\xA9"));
  EXPECT_EQ(owning.recompose(), "https://example.com/caf\xC3\xA9/bar");
  EXPECT_TRUE(owning.is_internationalized());
}

TEST(an_internationalized_reference_stays_an_iri) {
  const sourcemeta::core::URI base{"https://example.com/foo"};
  const sourcemeta::core::URI new_base{"https://other.com/base"};

  auto borrowing{
      sourcemeta::core::URI::from_iri("https://example.com/foo/bar")};
  borrowing.rebase(base, new_base);
  EXPECT_EQ(borrowing.recompose(), "https://other.com/base/bar");
  EXPECT_TRUE(borrowing.is_internationalized());

  auto owning{sourcemeta::core::URI::from_iri("https://example.com/foo/bar")};
  owning.rebase(base, sourcemeta::core::URI{"https://other.com/base"});
  EXPECT_EQ(owning.recompose(), "https://other.com/base/bar");
  EXPECT_TRUE(owning.is_internationalized());
}

TEST(an_internationalized_base_alone_does_not_reach_the_result) {
  const auto base{sourcemeta::core::URI::from_iri("https://example.com/foo")};
  const sourcemeta::core::URI new_base{"https://other.com/base"};

  sourcemeta::core::URI borrowing{"https://example.com/foo/bar"};
  borrowing.rebase(base, new_base);
  EXPECT_EQ(borrowing.recompose(), "https://other.com/base/bar");
  EXPECT_FALSE(borrowing.is_internationalized());

  sourcemeta::core::URI owning{"https://example.com/foo/bar"};
  owning.rebase(base, sourcemeta::core::URI{"https://other.com/base"});
  EXPECT_EQ(owning.recompose(), "https://other.com/base/bar");
  EXPECT_FALSE(owning.is_internationalized());
}

// The owning overload is reached by a named value that is handed over, as well
// as by the temporaries the tables build
TEST(rvalue_new_base) {
  sourcemeta::core::URI uri{"https://example.com/foo/bar/baz"};
  const sourcemeta::core::URI base{"https://example.com/foo"};
  sourcemeta::core::URI new_base{"/qux"};
  uri.rebase(base, std::move(new_base));
  EXPECT_EQ(uri.recompose(), "/qux/bar/baz");
}

TEST(rebasing_back_to_the_original_base_restores_the_uri) {
  sourcemeta::core::URI uri{"https://a.com/base/x/y"};
  uri.rebase(sourcemeta::core::URI{"https://a.com/base"},
             sourcemeta::core::URI{"https://b.com/new"});
  EXPECT_EQ(uri.recompose(), "https://b.com/new/x/y");
  uri.rebase(sourcemeta::core::URI{"https://b.com/new"},
             sourcemeta::core::URI{"https://a.com/base"});
  EXPECT_EQ(uri.recompose(), "https://a.com/base/x/y");
}
