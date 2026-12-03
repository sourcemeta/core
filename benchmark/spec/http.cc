#include <sourcemeta/core/benchmark.h>
#include <sourcemeta/core/http_request.h>

#include <cstddef>     // std::size_t
#include <cstdlib>     // std::abort
#include <string>      // std::string
#include <string_view> // std::string_view
#include <vector>      // std::vector

// One state iteration parses one complete request once.
BENCHMARK(HTTP_Request_Parser_Complete_Short) {
  constexpr std::string_view INPUT{"GET /index.html HTTP/1.1\r\n"
                                   "Host: example.com\r\n"
                                   "\r\n"};
  if (const auto preflight{
          sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
      preflight.status !=
          sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete ||
      preflight.consumed != INPUT.size() || preflight.method != "GET" ||
      preflight.target != "/index.html" || preflight.headers.size() != 1 ||
      preflight.headers[0].first != "Host" ||
      preflight.headers[0].second != "example.com") {
    std::abort();
  }

  for (auto iteration : state) {
    auto result{sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(HTTP_Request_Parser_Complete_Headers_16) {
  constexpr std::string_view INPUT{"GET /api/v1/items HTTP/1.1\r\n"
                                   "Host: example.com\r\n"
                                   "X-Header-1: value-1\r\n"
                                   "X-Header-2: value-2\r\n"
                                   "X-Header-3: value-3\r\n"
                                   "X-Header-4: value-4\r\n"
                                   "X-Header-5: value-5\r\n"
                                   "X-Header-6: value-6\r\n"
                                   "X-Header-7: value-7\r\n"
                                   "X-Header-8: value-8\r\n"
                                   "X-Header-9: value-9\r\n"
                                   "X-Header-10: value-10\r\n"
                                   "X-Header-11: value-11\r\n"
                                   "X-Header-12: value-12\r\n"
                                   "X-Header-13: value-13\r\n"
                                   "X-Header-14: value-14\r\n"
                                   "X-Header-15: value-15\r\n"
                                   "\r\n"};
  if (const auto preflight{
          sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
      preflight.status !=
          sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete ||
      preflight.consumed != INPUT.size() || preflight.method != "GET" ||
      preflight.target != "/api/v1/items" || preflight.headers.size() != 16 ||
      preflight.headers.front().first != "Host" ||
      preflight.headers.back().first != "X-Header-15") {
    std::abort();
  }

  for (auto iteration : state) {
    auto result{sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(HTTP_Request_Parser_Complete_Headers_128) {
  constexpr std::string_view INPUT{"GET /api/v1/items HTTP/1.1\r\n"
                                   "Host: example.com\r\n"
                                   "X-Header-1: value-1\r\n"
                                   "X-Header-2: value-2\r\n"
                                   "X-Header-3: value-3\r\n"
                                   "X-Header-4: value-4\r\n"
                                   "X-Header-5: value-5\r\n"
                                   "X-Header-6: value-6\r\n"
                                   "X-Header-7: value-7\r\n"
                                   "X-Header-8: value-8\r\n"
                                   "X-Header-9: value-9\r\n"
                                   "X-Header-10: value-10\r\n"
                                   "X-Header-11: value-11\r\n"
                                   "X-Header-12: value-12\r\n"
                                   "X-Header-13: value-13\r\n"
                                   "X-Header-14: value-14\r\n"
                                   "X-Header-15: value-15\r\n"
                                   "X-Header-16: value-16\r\n"
                                   "X-Header-17: value-17\r\n"
                                   "X-Header-18: value-18\r\n"
                                   "X-Header-19: value-19\r\n"
                                   "X-Header-20: value-20\r\n"
                                   "X-Header-21: value-21\r\n"
                                   "X-Header-22: value-22\r\n"
                                   "X-Header-23: value-23\r\n"
                                   "X-Header-24: value-24\r\n"
                                   "X-Header-25: value-25\r\n"
                                   "X-Header-26: value-26\r\n"
                                   "X-Header-27: value-27\r\n"
                                   "X-Header-28: value-28\r\n"
                                   "X-Header-29: value-29\r\n"
                                   "X-Header-30: value-30\r\n"
                                   "X-Header-31: value-31\r\n"
                                   "X-Header-32: value-32\r\n"
                                   "X-Header-33: value-33\r\n"
                                   "X-Header-34: value-34\r\n"
                                   "X-Header-35: value-35\r\n"
                                   "X-Header-36: value-36\r\n"
                                   "X-Header-37: value-37\r\n"
                                   "X-Header-38: value-38\r\n"
                                   "X-Header-39: value-39\r\n"
                                   "X-Header-40: value-40\r\n"
                                   "X-Header-41: value-41\r\n"
                                   "X-Header-42: value-42\r\n"
                                   "X-Header-43: value-43\r\n"
                                   "X-Header-44: value-44\r\n"
                                   "X-Header-45: value-45\r\n"
                                   "X-Header-46: value-46\r\n"
                                   "X-Header-47: value-47\r\n"
                                   "X-Header-48: value-48\r\n"
                                   "X-Header-49: value-49\r\n"
                                   "X-Header-50: value-50\r\n"
                                   "X-Header-51: value-51\r\n"
                                   "X-Header-52: value-52\r\n"
                                   "X-Header-53: value-53\r\n"
                                   "X-Header-54: value-54\r\n"
                                   "X-Header-55: value-55\r\n"
                                   "X-Header-56: value-56\r\n"
                                   "X-Header-57: value-57\r\n"
                                   "X-Header-58: value-58\r\n"
                                   "X-Header-59: value-59\r\n"
                                   "X-Header-60: value-60\r\n"
                                   "X-Header-61: value-61\r\n"
                                   "X-Header-62: value-62\r\n"
                                   "X-Header-63: value-63\r\n"
                                   "X-Header-64: value-64\r\n"
                                   "X-Header-65: value-65\r\n"
                                   "X-Header-66: value-66\r\n"
                                   "X-Header-67: value-67\r\n"
                                   "X-Header-68: value-68\r\n"
                                   "X-Header-69: value-69\r\n"
                                   "X-Header-70: value-70\r\n"
                                   "X-Header-71: value-71\r\n"
                                   "X-Header-72: value-72\r\n"
                                   "X-Header-73: value-73\r\n"
                                   "X-Header-74: value-74\r\n"
                                   "X-Header-75: value-75\r\n"
                                   "X-Header-76: value-76\r\n"
                                   "X-Header-77: value-77\r\n"
                                   "X-Header-78: value-78\r\n"
                                   "X-Header-79: value-79\r\n"
                                   "X-Header-80: value-80\r\n"
                                   "X-Header-81: value-81\r\n"
                                   "X-Header-82: value-82\r\n"
                                   "X-Header-83: value-83\r\n"
                                   "X-Header-84: value-84\r\n"
                                   "X-Header-85: value-85\r\n"
                                   "X-Header-86: value-86\r\n"
                                   "X-Header-87: value-87\r\n"
                                   "X-Header-88: value-88\r\n"
                                   "X-Header-89: value-89\r\n"
                                   "X-Header-90: value-90\r\n"
                                   "X-Header-91: value-91\r\n"
                                   "X-Header-92: value-92\r\n"
                                   "X-Header-93: value-93\r\n"
                                   "X-Header-94: value-94\r\n"
                                   "X-Header-95: value-95\r\n"
                                   "X-Header-96: value-96\r\n"
                                   "X-Header-97: value-97\r\n"
                                   "X-Header-98: value-98\r\n"
                                   "X-Header-99: value-99\r\n"
                                   "X-Header-100: value-100\r\n"
                                   "X-Header-101: value-101\r\n"
                                   "X-Header-102: value-102\r\n"
                                   "X-Header-103: value-103\r\n"
                                   "X-Header-104: value-104\r\n"
                                   "X-Header-105: value-105\r\n"
                                   "X-Header-106: value-106\r\n"
                                   "X-Header-107: value-107\r\n"
                                   "X-Header-108: value-108\r\n"
                                   "X-Header-109: value-109\r\n"
                                   "X-Header-110: value-110\r\n"
                                   "X-Header-111: value-111\r\n"
                                   "X-Header-112: value-112\r\n"
                                   "X-Header-113: value-113\r\n"
                                   "X-Header-114: value-114\r\n"
                                   "X-Header-115: value-115\r\n"
                                   "X-Header-116: value-116\r\n"
                                   "X-Header-117: value-117\r\n"
                                   "X-Header-118: value-118\r\n"
                                   "X-Header-119: value-119\r\n"
                                   "X-Header-120: value-120\r\n"
                                   "X-Header-121: value-121\r\n"
                                   "X-Header-122: value-122\r\n"
                                   "X-Header-123: value-123\r\n"
                                   "X-Header-124: value-124\r\n"
                                   "X-Header-125: value-125\r\n"
                                   "X-Header-126: value-126\r\n"
                                   "X-Header-127: value-127\r\n"
                                   "\r\n"};
  if (const auto preflight{
          sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
      preflight.status !=
          sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete ||
      preflight.consumed != INPUT.size() || preflight.method != "GET" ||
      preflight.target != "/api/v1/items" || preflight.headers.size() != 128 ||
      preflight.headers.front().first != "Host" ||
      preflight.headers.back().first != "X-Header-127") {
    std::abort();
  }

  for (auto iteration : state) {
    auto result{sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(HTTP_Request_Parser_Complete_Value_128) {
  constexpr std::string_view INPUT{
      "GET /items HTTP/1.1\r\n"
      "Host: example.com\r\n"
      "X-Payload: "
      "abcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyzabcdefghijkl"
      "mnopqrstuvwxyzabcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwx\r\n"
      "\r\n"};
  if (const auto preflight{
          sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
      preflight.status !=
          sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete ||
      preflight.consumed != INPUT.size() || preflight.method != "GET" ||
      preflight.target != "/items" || preflight.headers.size() != 2 ||
      preflight.headers[1].first != "X-Payload" ||
      preflight.headers[1].second.size() != 128) {
    std::abort();
  }

  for (auto iteration : state) {
    auto result{sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(HTTP_Request_Parser_Complete_Value_8192) {
  std::string input{"GET /items HTTP/1.1\r\n"
                    "Host: example.com\r\n"
                    "X-Payload: "};
  input.append(8192, 'a');
  input += "\r\n\r\n";

  if (const auto preflight{
          sourcemeta::core::http_parse_request_line_and_headers(input)};
      preflight.status !=
          sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete ||
      preflight.consumed != input.size() || preflight.method != "GET" ||
      preflight.target != "/items" || preflight.headers.size() != 2 ||
      preflight.headers[1].first != "X-Payload" ||
      preflight.headers[1].second.size() != 8192) {
    std::abort();
  }

  for (auto iteration : state) {
    auto result{sourcemeta::core::http_parse_request_line_and_headers(input)};
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(HTTP_Request_Parser_Incomplete_Headers) {
  constexpr std::string_view INPUT{"GET /api/v1/resource HTTP/1.1\r\n"
                                   "Host: example.com\r\n"
                                   "Accept: application/json\r\n"
                                   "User-Agent: sourcemeta-bench/1.0\r\n"};
  if (sourcemeta::core::http_parse_request_line_and_headers(INPUT).status !=
      sourcemeta::core::HTTPRequestLineAndHeadersStatus::Incomplete) {
    std::abort();
  }

  for (auto iteration : state) {
    auto result{sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(HTTP_Request_Parser_Malformed_Late_Header) {
  constexpr std::string_view INPUT{"GET /api/v1/resource HTTP/1.1\r\n"
                                   "Host: example.com\r\n"
                                   "X-Valid-1: ok-1\r\n"
                                   "X-Valid-2: ok-2\r\n"
                                   "X-Valid-3: ok-3\r\n"
                                   "X-Valid-4: ok-4\r\n"
                                   "X-Valid-5: ok-5\r\n"
                                   "X-Valid-6: ok-6\r\n"
                                   "X-Valid-7: ok-7\r\n"
                                   "X-Valid-8: ok-8\r\n"
                                   "X-Valid-9: ok-9\r\n"
                                   "X-Valid-10: ok-10\r\n"
                                   "X-Valid-11: ok-11\r\n"
                                   "X-Valid-12: ok-12\r\n"
                                   "X-Valid-13: ok-13\r\n"
                                   "X-Valid-14: ok-14\r\n"
                                   "X-Valid-15: ok-15\r\n"
                                   "X-Invalid : bad\r\n"
                                   "\r\n"};
  if (sourcemeta::core::http_parse_request_line_and_headers(INPUT).status !=
      sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed) {
    std::abort();
  }

  for (auto iteration : state) {
    auto result{sourcemeta::core::http_parse_request_line_and_headers(INPUT)};
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

// Simulated delivery through accumulated prefixes (excluding socket I/O and
// receive-buffer assembly). Unlike the single-parse benchmarks above, one
// state iteration here executes the ENTIRE sequence of stateless parser calls
// for one logical request; do not compare the two measurements as if they
// shared the same unit.
BENCHMARK(HTTP_Request_Parser_Growing_Prefixes_Byte_1) {
  constexpr std::string_view INPUT{
      "GET /api/v1/resources/42?expand=metadata HTTP/1.1\r\n"
      "Host: api.example.com\r\n"
      "Accept: application/json\r\n"
      "Accept-Encoding: gzip, deflate, br\r\n"
      "Accept-Language: en-US,en;q=0.9\r\n"
      "Authorization: Bearer example-token-0123456789abcdef\r\n"
      "Cache-Control: no-cache\r\n"
      "Connection: keep-alive\r\n"
      "Content-Type: application/json\r\n"
      "User-Agent: sourcemeta-bench/1.0\r\n"
      "X-Request-Id: req-0001-0002-0003-0004\r\n"
      "X-Trace-Id: trace-0001-0002-0003-0004\r\n"
      "X-Forwarded-For: 203.0.113.195\r\n"
      "X-Forwarded-Proto: https\r\n"
      "X-Client-Version: 2.4.1\r\n"
      "X-Feature-Flags: alpha,beta,gamma\r\n"
      "X-Custom-Field-1: deterministic-header-value-1\r\n"
      "X-Custom-Field-2: deterministic-header-value-2\r\n"
      "X-Custom-Field-3: deterministic-header-value-3\r\n"
      "X-Custom-Field-4: deterministic-header-value-4\r\n"
      "X-Custom-Field-5: deterministic-header-value-5\r\n"
      "X-Custom-Field-6: deterministic-header-value-6\r\n"
      "X-Custom-Field-7: deterministic-header-value-7\r\n"
      "X-Custom-Field-8: deterministic-header-value-8\r\n"
      "X-Custom-Field-9: deterministic-header-value-9\r\n"
      "X-Custom-Field-10: deterministic-header-value-10\r\n"
      "X-Custom-Field-11: deterministic-header-value-11\r\n"
      "X-Custom-Field-12: deterministic-header-value-12\r\n"
      "X-Custom-Field-13: deterministic-header-value-13\r\n"
      "X-Custom-Field-14: deterministic-header-value-14\r\n"
      "X-Custom-Field-15: deterministic-header-value-15\r\n"
      "X-Custom-Field-16: deterministic-header-value-16\r\n"
      "X-Custom-Field-17: deterministic-header-value-17\r\n"
      "X-Custom-Field-18: deterministic-header-value-18\r\n"
      "X-Custom-Field-19: deterministic-header-value-19\r\n"
      "X-Custom-Field-20: deterministic-header-value-20\r\n"
      "\r\n"};

  std::vector<std::string_view> prefixes;
  for (std::size_t size{1}; size < INPUT.size(); size += 1) {
    prefixes.push_back(INPUT.substr(0, size));
  }
  prefixes.push_back(INPUT);

  for (std::size_t index{0}; index + 1 < prefixes.size(); ++index) {
    if (const auto preflight{
            sourcemeta::core::http_parse_request_line_and_headers(
                prefixes[index])};
        preflight.status !=
            sourcemeta::core::HTTPRequestLineAndHeadersStatus::Incomplete ||
        preflight.consumed != 0) {
      std::abort();
    }
  }
  if (const auto preflight{
          sourcemeta::core::http_parse_request_line_and_headers(
              prefixes.back())};
      preflight.status !=
          sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete ||
      preflight.consumed != INPUT.size() || preflight.method != "GET" ||
      preflight.target != "/api/v1/resources/42?expand=metadata" ||
      preflight.headers.size() != 35) {
    std::abort();
  }

  for (auto iteration : state) {
    for (const auto prefix : prefixes) {
      auto result{
          sourcemeta::core::http_parse_request_line_and_headers(prefix)};
      sourcemeta::core::benchmark_do_not_optimize(result);
    }
  }
}

BENCHMARK(HTTP_Request_Parser_Growing_Prefixes_Byte_64) {
  constexpr std::string_view INPUT{
      "GET /api/v1/resources/42?expand=metadata HTTP/1.1\r\n"
      "Host: api.example.com\r\n"
      "Accept: application/json\r\n"
      "Accept-Encoding: gzip, deflate, br\r\n"
      "Accept-Language: en-US,en;q=0.9\r\n"
      "Authorization: Bearer example-token-0123456789abcdef\r\n"
      "Cache-Control: no-cache\r\n"
      "Connection: keep-alive\r\n"
      "Content-Type: application/json\r\n"
      "User-Agent: sourcemeta-bench/1.0\r\n"
      "X-Request-Id: req-0001-0002-0003-0004\r\n"
      "X-Trace-Id: trace-0001-0002-0003-0004\r\n"
      "X-Forwarded-For: 203.0.113.195\r\n"
      "X-Forwarded-Proto: https\r\n"
      "X-Client-Version: 2.4.1\r\n"
      "X-Feature-Flags: alpha,beta,gamma\r\n"
      "X-Custom-Field-1: deterministic-header-value-1\r\n"
      "X-Custom-Field-2: deterministic-header-value-2\r\n"
      "X-Custom-Field-3: deterministic-header-value-3\r\n"
      "X-Custom-Field-4: deterministic-header-value-4\r\n"
      "X-Custom-Field-5: deterministic-header-value-5\r\n"
      "X-Custom-Field-6: deterministic-header-value-6\r\n"
      "X-Custom-Field-7: deterministic-header-value-7\r\n"
      "X-Custom-Field-8: deterministic-header-value-8\r\n"
      "X-Custom-Field-9: deterministic-header-value-9\r\n"
      "X-Custom-Field-10: deterministic-header-value-10\r\n"
      "X-Custom-Field-11: deterministic-header-value-11\r\n"
      "X-Custom-Field-12: deterministic-header-value-12\r\n"
      "X-Custom-Field-13: deterministic-header-value-13\r\n"
      "X-Custom-Field-14: deterministic-header-value-14\r\n"
      "X-Custom-Field-15: deterministic-header-value-15\r\n"
      "X-Custom-Field-16: deterministic-header-value-16\r\n"
      "X-Custom-Field-17: deterministic-header-value-17\r\n"
      "X-Custom-Field-18: deterministic-header-value-18\r\n"
      "X-Custom-Field-19: deterministic-header-value-19\r\n"
      "X-Custom-Field-20: deterministic-header-value-20\r\n"
      "\r\n"};

  std::vector<std::string_view> prefixes;
  for (std::size_t size{64}; size < INPUT.size(); size += 64) {
    prefixes.push_back(INPUT.substr(0, size));
  }
  prefixes.push_back(INPUT);

  for (std::size_t index{0}; index + 1 < prefixes.size(); ++index) {
    if (const auto preflight{
            sourcemeta::core::http_parse_request_line_and_headers(
                prefixes[index])};
        preflight.status !=
            sourcemeta::core::HTTPRequestLineAndHeadersStatus::Incomplete ||
        preflight.consumed != 0) {
      std::abort();
    }
  }
  if (const auto preflight{
          sourcemeta::core::http_parse_request_line_and_headers(
              prefixes.back())};
      preflight.status !=
          sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete ||
      preflight.consumed != INPUT.size() || preflight.method != "GET" ||
      preflight.target != "/api/v1/resources/42?expand=metadata" ||
      preflight.headers.size() != 35) {
    std::abort();
  }

  for (auto iteration : state) {
    for (const auto prefix : prefixes) {
      auto result{
          sourcemeta::core::http_parse_request_line_and_headers(prefix)};
      sourcemeta::core::benchmark_do_not_optimize(result);
    }
  }
}

BENCHMARK(HTTP_Request_Parser_Growing_Prefixes_Byte_1024) {
  constexpr std::string_view INPUT{
      "GET /api/v1/resources/42?expand=metadata HTTP/1.1\r\n"
      "Host: api.example.com\r\n"
      "Accept: application/json\r\n"
      "Accept-Encoding: gzip, deflate, br\r\n"
      "Accept-Language: en-US,en;q=0.9\r\n"
      "Authorization: Bearer example-token-0123456789abcdef\r\n"
      "Cache-Control: no-cache\r\n"
      "Connection: keep-alive\r\n"
      "Content-Type: application/json\r\n"
      "User-Agent: sourcemeta-bench/1.0\r\n"
      "X-Request-Id: req-0001-0002-0003-0004\r\n"
      "X-Trace-Id: trace-0001-0002-0003-0004\r\n"
      "X-Forwarded-For: 203.0.113.195\r\n"
      "X-Forwarded-Proto: https\r\n"
      "X-Client-Version: 2.4.1\r\n"
      "X-Feature-Flags: alpha,beta,gamma\r\n"
      "X-Custom-Field-1: deterministic-header-value-1\r\n"
      "X-Custom-Field-2: deterministic-header-value-2\r\n"
      "X-Custom-Field-3: deterministic-header-value-3\r\n"
      "X-Custom-Field-4: deterministic-header-value-4\r\n"
      "X-Custom-Field-5: deterministic-header-value-5\r\n"
      "X-Custom-Field-6: deterministic-header-value-6\r\n"
      "X-Custom-Field-7: deterministic-header-value-7\r\n"
      "X-Custom-Field-8: deterministic-header-value-8\r\n"
      "X-Custom-Field-9: deterministic-header-value-9\r\n"
      "X-Custom-Field-10: deterministic-header-value-10\r\n"
      "X-Custom-Field-11: deterministic-header-value-11\r\n"
      "X-Custom-Field-12: deterministic-header-value-12\r\n"
      "X-Custom-Field-13: deterministic-header-value-13\r\n"
      "X-Custom-Field-14: deterministic-header-value-14\r\n"
      "X-Custom-Field-15: deterministic-header-value-15\r\n"
      "X-Custom-Field-16: deterministic-header-value-16\r\n"
      "X-Custom-Field-17: deterministic-header-value-17\r\n"
      "X-Custom-Field-18: deterministic-header-value-18\r\n"
      "X-Custom-Field-19: deterministic-header-value-19\r\n"
      "X-Custom-Field-20: deterministic-header-value-20\r\n"
      "\r\n"};

  std::vector<std::string_view> prefixes;
  for (std::size_t size{1024}; size < INPUT.size(); size += 1024) {
    prefixes.push_back(INPUT.substr(0, size));
  }
  prefixes.push_back(INPUT);

  for (std::size_t index{0}; index + 1 < prefixes.size(); ++index) {
    if (const auto preflight{
            sourcemeta::core::http_parse_request_line_and_headers(
                prefixes[index])};
        preflight.status !=
            sourcemeta::core::HTTPRequestLineAndHeadersStatus::Incomplete ||
        preflight.consumed != 0) {
      std::abort();
    }
  }
  if (const auto preflight{
          sourcemeta::core::http_parse_request_line_and_headers(
              prefixes.back())};
      preflight.status !=
          sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete ||
      preflight.consumed != INPUT.size() || preflight.method != "GET" ||
      preflight.target != "/api/v1/resources/42?expand=metadata" ||
      preflight.headers.size() != 35) {
    std::abort();
  }

  for (auto iteration : state) {
    for (const auto prefix : prefixes) {
      auto result{
          sourcemeta::core::http_parse_request_line_and_headers(prefix)};
      sourcemeta::core::benchmark_do_not_optimize(result);
    }
  }
}
