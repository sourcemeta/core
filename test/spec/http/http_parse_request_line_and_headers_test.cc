#include <sourcemeta/core/http_request.h>
#include <sourcemeta/core/test.h>

#include <string>      // std::string
#include <string_view> // std::string_view

TEST(
    request_line_and_headers_complete_preserves_method_target_and_field_order) {
  constexpr std::string_view INPUT{
      "custom! /path?key=value HTTP/1.1\r\nHost: example.com\r\n"
      "X-Value:\t one \t\r\nx-value:two\r\nEmpty: \t\r\n\r\n"};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "custom!");
  EXPECT_EQ(result.target, "/path?key=value");
  EXPECT_EQ(result.headers.size(), 4);
  EXPECT_EQ(result.headers.at(0).first, "Host");
  EXPECT_EQ(result.headers.at(0).second, "example.com");
  EXPECT_EQ(result.headers.at(1).first, "X-Value");
  EXPECT_EQ(result.headers.at(1).second, "one");
  EXPECT_EQ(result.headers.at(2).first, "x-value");
  EXPECT_EQ(result.headers.at(2).second, "two");
  EXPECT_EQ(result.headers.at(3).first, "Empty");
  EXPECT_TRUE(result.headers.at(3).second.empty());
}

TEST(request_line_and_headers_stops_before_body) {
  constexpr std::string_view INPUT{
      "POST / HTTP/1.1\r\nHost: example.com\r\nContent-Length: 4\r\n\r\ndata"};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size() - 4);
  EXPECT_EQ(result.method, "POST");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 2);
  EXPECT_EQ(result.headers.at(0).first, "Host");
  EXPECT_EQ(result.headers.at(0).second, "example.com");
  EXPECT_EQ(result.headers.at(1).first, "Content-Length");
  EXPECT_EQ(result.headers.at(1).second, "4");
  EXPECT_EQ(INPUT.substr(result.consumed), "data");
}

TEST(request_line_and_headers_empty_input_is_incomplete) {
  const auto result{sourcemeta::core::http_parse_request_line_and_headers("")};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Incomplete);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_split_terminator_is_incomplete) {
  const auto result{sourcemeta::core::http_parse_request_line_and_headers(
      "GET / HTTP/1.1\r\nHost: example.com\r\n\r")};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Incomplete);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.headers.empty());
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
}

TEST(request_line_and_headers_rejects_other_versions) {
  const auto result{sourcemeta::core::http_parse_request_line_and_headers(
      "GET / HTTP/1.0\r\n\r\n")};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_rejects_missing_target) {
  const auto result{sourcemeta::core::http_parse_request_line_and_headers(
      "GET  HTTP/1.1\r\n\r\n")};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_rejects_bare_lf) {
  const auto result{sourcemeta::core::http_parse_request_line_and_headers(
      "GET / HTTP/1.1\n\n")};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_rejects_whitespace_before_colon) {
  const auto result{sourcemeta::core::http_parse_request_line_and_headers(
      "GET / HTTP/1.1\r\nHost : example.com\r\n\r\n")};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.headers.empty());
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
}

TEST(request_line_and_headers_rejects_field_value_control_byte) {
  const auto result{sourcemeta::core::http_parse_request_line_and_headers(
      "GET / HTTP/1.1\r\nHost: example.com\r\nX-Value: \x01\r\n\r\n")};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_TRUE(result.headers.empty());
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
}

TEST(request_line_and_headers_rejects_obsolete_line_folding) {
  const auto result{sourcemeta::core::http_parse_request_line_and_headers(
      "GET / HTTP/1.1\r\nHost: example.com\r\n continued\r\n\r\n")};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_partial_request_line_is_incomplete) {
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers("GET / HTTP/1.")};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Incomplete);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_partial_field_is_incomplete) {
  const auto result{sourcemeta::core::http_parse_request_line_and_headers(
      "GET / HTTP/1.1\r\nHost: example.com")};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Incomplete);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_rejects_carriage_return_without_line_feed) {
  const auto result{sourcemeta::core::http_parse_request_line_and_headers(
      "GET / HTTP/1.1\rHost: example.com\r\n\r\n")};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

// Adapted from llhttp's "Simple request" fixture (MIT):
// https://github.com/nodejs/llhttp/blob/85c5d42cd563d5426a478d32248a45ee81f4b635/test/request/sample.md#simple-request
TEST(llhttp_simple_request) {
  constexpr std::string_view INPUT{
      "OPTIONS /url HTTP/1.1\r\nHeader1: Value1\r\nHeader2:\t Value2\r\n\r\n"};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "OPTIONS");
  EXPECT_EQ(result.target, "/url");
  EXPECT_EQ(result.headers.size(), 2);
  EXPECT_EQ(result.headers.at(0).first, "Header1");
  EXPECT_EQ(result.headers.at(0).second, "Value1");
  EXPECT_EQ(result.headers.at(1).first, "Header2");
  EXPECT_EQ(result.headers.at(1).second, "Value2");
}

// Adapted from llhttp's "No headers and no body" fixture (MIT):
// https://github.com/nodejs/llhttp/blob/85c5d42cd563d5426a478d32248a45ee81f4b635/test/request/sample.md#no-headers-and-no-body
TEST(llhttp_no_headers_and_no_body) {
  constexpr std::string_view INPUT{
      "GET /get_no_headers_no_body/world HTTP/1.1\r\n\r\n"};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/get_no_headers_no_body/world");
  EXPECT_TRUE(result.headers.empty());
}

// Adapted from llhttp (MIT), pinned fixture:
// https://github.com/nodejs/llhttp/blob/85c5d42cd563d5426a478d32248a45ee81f4b635/test/request/sample.md#dumbpack
// Line endings normalized to CRLF.
TEST(llhttp_dumbpack) {
  constexpr std::string_view INPUT{
      "GET /dumbpack HTTP/1.1\r\naaaaaaaaaaaaa:++++++++++\r\n\r\n", 52};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/dumbpack");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "aaaaaaaaaaaaa");
  EXPECT_EQ(result.headers.at(0).second, "++++++++++");
}

// Adapted from llhttp (MIT), pinned fixture:
// https://github.com/nodejs/llhttp/blob/85c5d42cd563d5426a478d32248a45ee81f4b635/test/request/sample.md#extended-characters
TEST(llhttp_extended_characters) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nTest: D\303\274sseldorf\r\n\r\n", 37};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "Test");
  EXPECT_EQ(result.headers.at(0).second, "D\303\274sseldorf");
}

// Adapted from llhttp (MIT), pinned fixture:
// https://github.com/nodejs/llhttp/blob/85c5d42cd563d5426a478d32248a45ee81f4b635/test/request/sample.md#255-ascii-in-header-value
TEST(llhttp_header_value_ff_octet) {
  constexpr std::string_view INPUT{
      "OPTIONS /url HTTP/1.1\r\nHeader1: Value1\r\nHeader2: \377Value2\r\n\r\n",
      60};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "OPTIONS");
  EXPECT_EQ(result.target, "/url");
  EXPECT_EQ(result.headers.size(), 2);
  EXPECT_EQ(result.headers.at(0).first, "Header1");
  EXPECT_EQ(result.headers.at(0).second, "Value1");
  EXPECT_EQ(result.headers.at(1).first, "Header2");
  EXPECT_EQ(result.headers.at(1).second, "\377Value2");
}

// Adapted from llhttp (MIT), pinned fixture:
// https://github.com/nodejs/llhttp/blob/85c5d42cd563d5426a478d32248a45ee81f4b635/test/request/invalid.md#headers-separated-by-cr
TEST(llhttp_headers_separated_by_cr) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nFoo: 1\rBar: 2\r\n\r\n",
                                   33};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

// Adapted from llhttp (MIT), pinned fixture:
// https://github.com/nodejs/llhttp/blob/85c5d42cd563d5426a478d32248a45ee81f4b635/test/request/invalid.md#headers-separated-by-dummy-characters
TEST(llhttp_headers_separated_by_dummy_characters) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nConnection: close\r\nHost: a\r\n\rZGET /evil: "
      "HTTP/1.1\r\nHost: a\r\n\r\n",
      78};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

// Adapted from llhttp (MIT), pinned fixture:
// https://github.com/nodejs/llhttp/blob/85c5d42cd563d5426a478d32248a45ee81f4b635/test/request/invalid.md#invalid-header-token-1
TEST(llhttp_invalid_header_token) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nFo@: Failure\r\n\r\n",
                                   32};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

// Adapted from llhttp (MIT), pinned fixture:
// https://github.com/nodejs/llhttp/blob/85c5d42cd563d5426a478d32248a45ee81f4b635/test/request/invalid.md#invalid-method
// Core accepts extension method tokens; llhttp uses a fixed inventory.
TEST(llhttp_extension_method_token) {
  constexpr std::string_view INPUT{"MKCOLA / HTTP/1.1\r\n\r\n", 21};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "MKCOLA");
  EXPECT_EQ(result.target, "/");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_late_failure_space_in_name) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nHost: example.com\r\nBad Header: value\r\n\r\n", 56};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_late_failure_missing_colon) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nHost: example.com\r\nMissing-Colon\r\n\r\n", 52};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_late_failure_empty_name) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nHost: example.com\r\n: value\r\n\r\n", 46};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_late_failure_folded_line) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nHost: example.com\r\n\tcontinued\r\n\r\n", 49};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_late_failure_bare_lf) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nHost: example.com\r\nX: value\n\r\n", 46};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_late_failure_bare_cr) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nHost: example.com\r\nX: value\rX\r\n\r\n", 49};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_rejects_method_only) {
  constexpr std::string_view INPUT{"GET\r\n\r\n", 7};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_rejects_missing_version) {
  constexpr std::string_view INPUT{"GET /target\r\n\r\n", 15};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_rejects_empty_method) {
  constexpr std::string_view INPUT{" / HTTP/1.1\r\n\r\n", 15};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_rejects_leading_blank_line) {
  constexpr std::string_view INPUT{"\r\nGET / HTTP/1.1\r\n\r\n", 20};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_rejects_tab_after_method) {
  constexpr std::string_view INPUT{"GET\t/ HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_rejects_tab_after_target) {
  constexpr std::string_view INPUT{"GET /\tHTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_rejects_double_space_before_version) {
  constexpr std::string_view INPUT{"GET /  HTTP/1.1\r\n\r\n", 19};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_rejects_trailing_space) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1 \r\n\r\n", 19};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_rejects_extra_version_token) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1 extra\r\n\r\n", 24};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_rejects_http2_version) {
  constexpr std::string_view INPUT{"GET / HTTP/2.0\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_rejects_lowercase_version) {
  constexpr std::string_view INPUT{"GET / http/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_fragment_empty) {
  constexpr std::string_view INPUT{"", 0};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Incomplete);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_fragment_method) {
  constexpr std::string_view INPUT{"PA", 2};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Incomplete);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_fragment_method_space) {
  constexpr std::string_view INPUT{"PATCH ", 6};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Incomplete);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_fragment_target) {
  constexpr std::string_view INPUT{"PATCH /ite", 10};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Incomplete);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_fragment_version) {
  constexpr std::string_view INPUT{"PATCH /items?q=1 HTTP", 21};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Incomplete);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_fragment_request_cr) {
  constexpr std::string_view INPUT{"PATCH /items?q=1 HTTP/1.", 24};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Incomplete);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_fragment_request_lf) {
  constexpr std::string_view INPUT{"PATCH /items?q=1 HTTP/1.1", 25};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Incomplete);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_fragment_name) {
  constexpr std::string_view INPUT{"PATCH /items?q=1 HTTP/1.1\r\n", 27};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Incomplete);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_fragment_colon) {
  constexpr std::string_view INPUT{"PATCH /items?q=1 HTTP/1.1\r\nHos", 30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Incomplete);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_fragment_value) {
  constexpr std::string_view INPUT{"PATCH /items?q=1 HTTP/1.1\r\nHost: ex", 35};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Incomplete);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_fragment_header_cr) {
  constexpr std::string_view INPUT{
      "PATCH /items?q=1 HTTP/1.1\r\nHost: example.co", 43};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Incomplete);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_fragment_header_lf) {
  constexpr std::string_view INPUT{
      "PATCH /items?q=1 HTTP/1.1\r\nHost: example.com", 44};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Incomplete);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_fragment_repeated_name) {
  constexpr std::string_view INPUT{
      "PATCH /items?q=1 HTTP/1.1\r\nHost: example.com\r\nX-Id: one\r", 56};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Incomplete);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_fragment_repeated_value) {
  constexpr std::string_view INPUT{
      "PATCH /items?q=1 HTTP/1.1\r\nHost: example.com\r\nX-Id: one\r\nx-id:\t",
      63};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Incomplete);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_fragment_empty_value) {
  constexpr std::string_view INPUT{
      "PATCH /items?q=1 HTTP/1.1\r\nHost: example.com\r\nX-Id: "
      "one\r\nx-id:\ttwo \t\r\nEmpty:\t ",
      78};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Incomplete);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_fragment_final_cr) {
  constexpr std::string_view INPUT{
      "PATCH /items?q=1 HTTP/1.1\r\nHost: example.com\r\nX-Id: "
      "one\r\nx-id:\ttwo \t\r\nEmpty:\t \r\n\r",
      81};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Incomplete);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_reassembled_request) {
  std::string INPUT{"PATCH /items?q=1 HTTP/1.1\r\nHost: example.com\r"};
  INPUT.append("\nX-Id: one\r\nx-id:\ttwo \t\r\nEmpty:\t \r\n\r\n");
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "PATCH");
  EXPECT_EQ(result.target, "/items?q=1");
  EXPECT_EQ(result.headers.size(), 4);
  EXPECT_EQ(result.headers.at(0).first, "Host");
  EXPECT_EQ(result.headers.at(0).second, "example.com");
  EXPECT_EQ(result.headers.at(1).first, "X-Id");
  EXPECT_EQ(result.headers.at(1).second, "one");
  EXPECT_EQ(result.headers.at(2).first, "x-id");
  EXPECT_EQ(result.headers.at(2).second, "two");
  EXPECT_EQ(result.headers.at(3).first, "Empty");
  EXPECT_EQ(result.headers.at(3).second, "");
}

TEST(request_line_and_headers_method_octet_00) {
  constexpr std::string_view INPUT{"X\000Y / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_00) {
  constexpr std::string_view INPUT{"GET /\000path HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_00) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX\000Y: value\r\n\r\n",
                                   30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_value_octet_00) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left\000right\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_method_octet_01) {
  constexpr std::string_view INPUT{"X\001Y / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_01) {
  constexpr std::string_view INPUT{"GET /\001path HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_01) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX\001Y: value\r\n\r\n",
                                   30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_value_octet_01) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left\001right\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_method_octet_08) {
  constexpr std::string_view INPUT{"X\010Y / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_08) {
  constexpr std::string_view INPUT{"GET /\010path HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_08) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX\010Y: value\r\n\r\n",
                                   30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_value_octet_08) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left\010right\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_method_octet_09) {
  constexpr std::string_view INPUT{"X\tY / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_09) {
  constexpr std::string_view INPUT{"GET /\tpath HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_09) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX\tY: value\r\n\r\n", 30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_value_octet_09) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left\tright\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X-Value");
  EXPECT_EQ(result.headers.at(0).second, "left\tright");
}

TEST(request_line_and_headers_method_octet_0a) {
  constexpr std::string_view INPUT{"X\nY / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_0a) {
  constexpr std::string_view INPUT{"GET /\npath HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_0a) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX\nY: value\r\n\r\n", 30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_value_octet_0a) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left\nright\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_method_octet_0b) {
  constexpr std::string_view INPUT{"X\013Y / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_0b) {
  constexpr std::string_view INPUT{"GET /\013path HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_0b) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX\013Y: value\r\n\r\n",
                                   30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_value_octet_0b) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left\013right\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_method_octet_0c) {
  constexpr std::string_view INPUT{"X\014Y / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_0c) {
  constexpr std::string_view INPUT{"GET /\014path HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_0c) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX\014Y: value\r\n\r\n",
                                   30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_value_octet_0c) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left\014right\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_method_octet_0d) {
  constexpr std::string_view INPUT{"X\rY / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_0d) {
  constexpr std::string_view INPUT{"GET /\rpath HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_0d) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX\rY: value\r\n\r\n", 30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_value_octet_0d) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left\rright\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_method_octet_1f) {
  constexpr std::string_view INPUT{"X\037Y / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_1f) {
  constexpr std::string_view INPUT{"GET /\037path HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_1f) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX\037Y: value\r\n\r\n",
                                   30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_value_octet_1f) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left\037right\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_method_octet_20) {
  constexpr std::string_view INPUT{"X Y / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_20) {
  constexpr std::string_view INPUT{"GET / path HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_20) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX Y: value\r\n\r\n", 30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_value_octet_20) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left right\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X-Value");
  EXPECT_EQ(result.headers.at(0).second, "left right");
}

TEST(request_line_and_headers_method_octet_21) {
  constexpr std::string_view INPUT{"X!Y / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "X!Y");
  EXPECT_EQ(result.target, "/");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_21) {
  constexpr std::string_view INPUT{"GET /!path HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/!path");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_21) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX!Y: value\r\n\r\n", 30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X!Y");
  EXPECT_EQ(result.headers.at(0).second, "value");
}

TEST(request_line_and_headers_header_value_octet_21) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left!right\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X-Value");
  EXPECT_EQ(result.headers.at(0).second, "left!right");
}

TEST(request_line_and_headers_method_octet_22) {
  constexpr std::string_view INPUT{"X\"Y / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_22) {
  constexpr std::string_view INPUT{"GET /\"path HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/\"path");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_22) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX\"Y: value\r\n\r\n", 30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_value_octet_22) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left\"right\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X-Value");
  EXPECT_EQ(result.headers.at(0).second, "left\"right");
}

TEST(request_line_and_headers_method_octet_27) {
  constexpr std::string_view INPUT{"X'Y / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "X'Y");
  EXPECT_EQ(result.target, "/");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_27) {
  constexpr std::string_view INPUT{"GET /'path HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/'path");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_27) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX'Y: value\r\n\r\n", 30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X'Y");
  EXPECT_EQ(result.headers.at(0).second, "value");
}

TEST(request_line_and_headers_header_value_octet_27) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left'right\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X-Value");
  EXPECT_EQ(result.headers.at(0).second, "left'right");
}

TEST(request_line_and_headers_method_octet_28) {
  constexpr std::string_view INPUT{"X(Y / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_28) {
  constexpr std::string_view INPUT{"GET /(path HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/(path");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_28) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX(Y: value\r\n\r\n", 30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_value_octet_28) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left(right\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X-Value");
  EXPECT_EQ(result.headers.at(0).second, "left(right");
}

TEST(request_line_and_headers_method_octet_2f) {
  constexpr std::string_view INPUT{"X/Y / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_2f) {
  constexpr std::string_view INPUT{"GET //path HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "//path");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_2f) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX/Y: value\r\n\r\n", 30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_value_octet_2f) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left/right\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X-Value");
  EXPECT_EQ(result.headers.at(0).second, "left/right");
}

TEST(request_line_and_headers_method_octet_30) {
  constexpr std::string_view INPUT{"X0Y / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "X0Y");
  EXPECT_EQ(result.target, "/");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_30) {
  constexpr std::string_view INPUT{"GET /0path HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/0path");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_30) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX0Y: value\r\n\r\n", 30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X0Y");
  EXPECT_EQ(result.headers.at(0).second, "value");
}

TEST(request_line_and_headers_header_value_octet_30) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left0right\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X-Value");
  EXPECT_EQ(result.headers.at(0).second, "left0right");
}

TEST(request_line_and_headers_method_octet_39) {
  constexpr std::string_view INPUT{"X9Y / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "X9Y");
  EXPECT_EQ(result.target, "/");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_39) {
  constexpr std::string_view INPUT{"GET /9path HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/9path");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_39) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX9Y: value\r\n\r\n", 30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X9Y");
  EXPECT_EQ(result.headers.at(0).second, "value");
}

TEST(request_line_and_headers_header_value_octet_39) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left9right\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X-Value");
  EXPECT_EQ(result.headers.at(0).second, "left9right");
}

TEST(request_line_and_headers_method_octet_3a) {
  constexpr std::string_view INPUT{"X:Y / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_3a) {
  constexpr std::string_view INPUT{"GET /:path HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/:path");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_3a) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX:Y: value\r\n\r\n", 30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X");
  EXPECT_EQ(result.headers.at(0).second, "Y: value");
}

TEST(request_line_and_headers_header_value_octet_3a) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left:right\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X-Value");
  EXPECT_EQ(result.headers.at(0).second, "left:right");
}

TEST(request_line_and_headers_method_octet_40) {
  constexpr std::string_view INPUT{"X@Y / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_40) {
  constexpr std::string_view INPUT{"GET /@path HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/@path");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_40) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX@Y: value\r\n\r\n", 30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_value_octet_40) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left@right\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X-Value");
  EXPECT_EQ(result.headers.at(0).second, "left@right");
}

TEST(request_line_and_headers_method_octet_41) {
  constexpr std::string_view INPUT{"XAY / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "XAY");
  EXPECT_EQ(result.target, "/");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_41) {
  constexpr std::string_view INPUT{"GET /Apath HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/Apath");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_41) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nXAY: value\r\n\r\n", 30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "XAY");
  EXPECT_EQ(result.headers.at(0).second, "value");
}

TEST(request_line_and_headers_header_value_octet_41) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: leftAright\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X-Value");
  EXPECT_EQ(result.headers.at(0).second, "leftAright");
}

TEST(request_line_and_headers_method_octet_5a) {
  constexpr std::string_view INPUT{"XZY / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "XZY");
  EXPECT_EQ(result.target, "/");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_5a) {
  constexpr std::string_view INPUT{"GET /Zpath HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/Zpath");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_5a) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nXZY: value\r\n\r\n", 30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "XZY");
  EXPECT_EQ(result.headers.at(0).second, "value");
}

TEST(request_line_and_headers_header_value_octet_5a) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: leftZright\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X-Value");
  EXPECT_EQ(result.headers.at(0).second, "leftZright");
}

TEST(request_line_and_headers_method_octet_5b) {
  constexpr std::string_view INPUT{"X[Y / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_5b) {
  constexpr std::string_view INPUT{"GET /[path HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/[path");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_5b) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX[Y: value\r\n\r\n", 30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_value_octet_5b) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left[right\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X-Value");
  EXPECT_EQ(result.headers.at(0).second, "left[right");
}

TEST(request_line_and_headers_method_octet_60) {
  constexpr std::string_view INPUT{"X`Y / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "X`Y");
  EXPECT_EQ(result.target, "/");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_60) {
  constexpr std::string_view INPUT{"GET /`path HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/`path");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_60) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX`Y: value\r\n\r\n", 30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X`Y");
  EXPECT_EQ(result.headers.at(0).second, "value");
}

TEST(request_line_and_headers_header_value_octet_60) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left`right\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X-Value");
  EXPECT_EQ(result.headers.at(0).second, "left`right");
}

TEST(request_line_and_headers_method_octet_61) {
  constexpr std::string_view INPUT{"XaY / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "XaY");
  EXPECT_EQ(result.target, "/");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_61) {
  constexpr std::string_view INPUT{"GET /apath HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/apath");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_61) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nXaY: value\r\n\r\n", 30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "XaY");
  EXPECT_EQ(result.headers.at(0).second, "value");
}

TEST(request_line_and_headers_header_value_octet_61) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: leftaright\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X-Value");
  EXPECT_EQ(result.headers.at(0).second, "leftaright");
}

TEST(request_line_and_headers_method_octet_7a) {
  constexpr std::string_view INPUT{"XzY / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "XzY");
  EXPECT_EQ(result.target, "/");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_7a) {
  constexpr std::string_view INPUT{"GET /zpath HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/zpath");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_7a) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nXzY: value\r\n\r\n", 30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "XzY");
  EXPECT_EQ(result.headers.at(0).second, "value");
}

TEST(request_line_and_headers_header_value_octet_7a) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: leftzright\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X-Value");
  EXPECT_EQ(result.headers.at(0).second, "leftzright");
}

TEST(request_line_and_headers_method_octet_7b) {
  constexpr std::string_view INPUT{"X{Y / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_7b) {
  constexpr std::string_view INPUT{"GET /{path HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/{path");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_7b) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX{Y: value\r\n\r\n", 30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_value_octet_7b) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left{right\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X-Value");
  EXPECT_EQ(result.headers.at(0).second, "left{right");
}

TEST(request_line_and_headers_method_octet_7e) {
  constexpr std::string_view INPUT{"X~Y / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "X~Y");
  EXPECT_EQ(result.target, "/");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_7e) {
  constexpr std::string_view INPUT{"GET /~path HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/~path");
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_7e) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX~Y: value\r\n\r\n", 30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X~Y");
  EXPECT_EQ(result.headers.at(0).second, "value");
}

TEST(request_line_and_headers_header_value_octet_7e) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left~right\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X-Value");
  EXPECT_EQ(result.headers.at(0).second, "left~right");
}

TEST(request_line_and_headers_method_octet_7f) {
  constexpr std::string_view INPUT{"X\177Y / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_7f) {
  constexpr std::string_view INPUT{"GET /\177path HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_7f) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX\177Y: value\r\n\r\n",
                                   30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_value_octet_7f) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left\177right\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_method_octet_80) {
  constexpr std::string_view INPUT{"X\200Y / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_80) {
  constexpr std::string_view INPUT{"GET /\200path HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_80) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX\200Y: value\r\n\r\n",
                                   30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_value_octet_80) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left\200right\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X-Value");
  EXPECT_EQ(result.headers.at(0).second, "left\200right");
}

TEST(request_line_and_headers_method_octet_9f) {
  constexpr std::string_view INPUT{"X\237Y / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_9f) {
  constexpr std::string_view INPUT{"GET /\237path HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_9f) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX\237Y: value\r\n\r\n",
                                   30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_value_octet_9f) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left\237right\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X-Value");
  EXPECT_EQ(result.headers.at(0).second, "left\237right");
}

TEST(request_line_and_headers_method_octet_a0) {
  constexpr std::string_view INPUT{"X\240Y / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_a0) {
  constexpr std::string_view INPUT{"GET /\240path HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_a0) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX\240Y: value\r\n\r\n",
                                   30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_value_octet_a0) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left\240right\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X-Value");
  EXPECT_EQ(result.headers.at(0).second, "left\240right");
}

TEST(request_line_and_headers_method_octet_ff) {
  constexpr std::string_view INPUT{"X\377Y / HTTP/1.1\r\n\r\n", 18};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_target_octet_ff) {
  constexpr std::string_view INPUT{"GET /\377path HTTP/1.1\r\n\r\n", 23};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_name_octet_ff) {
  constexpr std::string_view INPUT{"GET / HTTP/1.1\r\nX\377Y: value\r\n\r\n",
                                   30};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}

TEST(request_line_and_headers_header_value_octet_ff) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Value: left\377right\r\n\r\n", 39};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X-Value");
  EXPECT_EQ(result.headers.at(0).second, "left\377right");
}

TEST(request_line_and_headers_pipelined_first_boundary) {
  constexpr std::string_view INPUT{
      "GET /first HTTP/1.1\r\nHost: one\r\n\r\nHEAD /second HTTP/1.1\r\nHost: "
      "two\r\nX-Id: 2\r\n\r\n",
      79};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, 34);
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/first");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "Host");
  EXPECT_EQ(result.headers.at(0).second, "one");
  EXPECT_EQ(INPUT.substr(result.consumed),
            "HEAD /second HTTP/1.1\r\nHost: two\r\nX-Id: 2\r\n\r\n");
}

TEST(request_line_and_headers_pipelined_second_request) {
  constexpr std::string_view INPUT{
      "HEAD /second HTTP/1.1\r\nHost: two\r\nX-Id: 2\r\n\r\n", 45};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "HEAD");
  EXPECT_EQ(result.target, "/second");
  EXPECT_EQ(result.headers.size(), 2);
  EXPECT_EQ(result.headers.at(0).first, "Host");
  EXPECT_EQ(result.headers.at(0).second, "two");
  EXPECT_EQ(result.headers.at(1).first, "X-Id");
  EXPECT_EQ(result.headers.at(1).second, "2");
}

TEST(request_line_and_headers_binary_body_boundary) {
  constexpr std::string_view INPUT{
      "POST /upload HTTP/1.1\r\nHost: example.com\r\nContent-Length: "
      "5\r\n\r\n\000\r\n\200\377HEAD /second HTTP/1.1\r\nHost: two\r\nX-Id: "
      "2\r\n\r\n",
      113};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, 63);
  EXPECT_EQ(result.method, "POST");
  EXPECT_EQ(result.target, "/upload");
  EXPECT_EQ(result.headers.size(), 2);
  EXPECT_EQ(result.headers.at(0).first, "Host");
  EXPECT_EQ(result.headers.at(0).second, "example.com");
  EXPECT_EQ(result.headers.at(1).first, "Content-Length");
  EXPECT_EQ(result.headers.at(1).second, "5");
  EXPECT_EQ(INPUT.substr(result.consumed),
            (std::string_view{"\000\r\n\200\377HEAD /second HTTP/1.1\r\nHost: "
                              "two\r\nX-Id: 2\r\n\r\n",
                              50}));
}

TEST(request_line_and_headers_repeated_empty_and_colon_values) {
  constexpr std::string_view INPUT{
      "GET / HTTP/1.1\r\nX-Id: first\r\nx-id:\r\nX-Id:\t third \t\r\nX-Value: "
      "\t left:\tmiddle right \t\r\n\r\n",
      87};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/");
  EXPECT_EQ(result.headers.size(), 4);
  EXPECT_EQ(result.headers.at(0).first, "X-Id");
  EXPECT_EQ(result.headers.at(0).second, "first");
  EXPECT_EQ(result.headers.at(1).first, "x-id");
  EXPECT_EQ(result.headers.at(1).second, "");
  EXPECT_EQ(result.headers.at(2).first, "X-Id");
  EXPECT_EQ(result.headers.at(2).second, "third");
  EXPECT_EQ(result.headers.at(3).first, "X-Value");
  EXPECT_EQ(result.headers.at(3).second, "left:\tmiddle right");
}

TEST(request_line_and_headers_views_borrow_non_terminated_input) {
  constexpr std::string_view REQUEST{
      "GET /view HTTP/1.1\r\nX-Id: value\r\n\r\n"};
  const auto storage{std::string{"prefix"} + std::string{REQUEST} + "suffix"};
  const auto INPUT{std::string_view{storage}.substr(6, REQUEST.size())};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete);
  EXPECT_EQ(result.consumed, INPUT.size());
  EXPECT_EQ(result.method, "GET");
  EXPECT_EQ(result.target, "/view");
  EXPECT_EQ(result.headers.size(), 1);
  EXPECT_EQ(result.headers.at(0).first, "X-Id");
  EXPECT_EQ(result.headers.at(0).second, "value");
  EXPECT_TRUE(result.method.data() == INPUT.data());
  EXPECT_TRUE(result.target.data() == INPUT.data() + 4);
  EXPECT_TRUE(result.headers.at(0).first.data() == INPUT.data() + 20);
  EXPECT_TRUE(result.headers.at(0).second.data() == INPUT.data() + 26);
}

TEST(request_line_and_headers_terminator_outside_input_view) {
  constexpr std::string_view REQUEST{
      "GET /view HTTP/1.1\r\nX-Id: value\r\n\r\n"};
  const auto storage{std::string{"prefix"} + std::string{REQUEST} + "suffix"};
  const auto INPUT{std::string_view{storage}.substr(6, REQUEST.size() - 1)};
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
  EXPECT_TRUE(result.status ==
              sourcemeta::core::HTTPRequestLineAndHeadersStatus::Incomplete);
  EXPECT_EQ(result.consumed, 0);
  EXPECT_TRUE(result.method.empty());
  EXPECT_TRUE(result.target.empty());
  EXPECT_TRUE(result.headers.empty());
}
