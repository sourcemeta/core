#include <sourcemeta/core/http_request.h>
#include <sourcemeta/core/json.h>
#include <sourcemeta/core/test.h>

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

struct ExpectedRequest {
  sourcemeta::core::HTTPRequestLineAndHeadersStatus status{
      sourcemeta::core::HTTPRequestLineAndHeadersStatus::Incomplete};
  std::size_t consumed{0};
  std::string method;
  std::string target;
  std::vector<std::pair<std::string, std::string>> headers;
};

auto read_binary_file(const std::filesystem::path &path) -> std::string {
  std::ifstream stream{path, std::ios::binary | std::ios::ate};
  if (!stream.is_open()) {
    throw std::runtime_error{"Failed to open fixture file: " + path.string()};
  }

  const auto size{stream.tellg()};
  if (size < 0) {
    throw std::runtime_error{"Failed to determine fixture size: " +
                             path.string()};
  }

  std::string content(static_cast<std::size_t>(size), '\0');
  stream.seekg(0, std::ios::beg);
  if (size > 0 && !stream.read(content.data(), size)) {
    throw std::runtime_error{"Failed to read fixture file: " + path.string()};
  }

  return content;
}

auto parse_status(const std::string_view status_text,
                  const std::filesystem::path &path)
    -> sourcemeta::core::HTTPRequestLineAndHeadersStatus {
  if (status_text == "complete") {
    return sourcemeta::core::HTTPRequestLineAndHeadersStatus::Complete;
  }
  if (status_text == "incomplete") {
    return sourcemeta::core::HTTPRequestLineAndHeadersStatus::Incomplete;
  }
  if (status_text == "malformed") {
    return sourcemeta::core::HTTPRequestLineAndHeadersStatus::Malformed;
  }
  throw std::runtime_error{"Unknown status '" + std::string{status_text} +
                           "' in " + path.string()};
}

auto parse_expectation(const std::filesystem::path &path) -> ExpectedRequest {
  const auto document{sourcemeta::core::read_json(path)};
  if (!document.is_object()) {
    throw std::runtime_error{"Expectation must be a JSON object: " +
                             path.string()};
  }

  const std::set<std::string> known_keys{"status", "consumed", "method",
                                         "target", "headers"};
  for (const auto &entry : document.as_object()) {
    if (!known_keys.contains(entry.first)) {
      throw std::runtime_error{"Unknown expectation field '" + entry.first +
                               "' in " + path.string()};
    }
  }
  for (const auto &required : known_keys) {
    if (!document.defines(required)) {
      throw std::runtime_error{"Missing expectation field '" + required +
                               "' in " + path.string()};
    }
  }

  const auto &status_json{document.at("status")};
  const auto &consumed_json{document.at("consumed")};
  const auto &method_json{document.at("method")};
  const auto &target_json{document.at("target")};
  const auto &headers_json{document.at("headers")};

  if (!status_json.is_string() || !consumed_json.is_integer() ||
      consumed_json.to_integer() < 0 || !method_json.is_string() ||
      !target_json.is_string() || !headers_json.is_array()) {
    throw std::runtime_error{"Invalid expectation field type in " +
                             path.string()};
  }

  ExpectedRequest expected;
  expected.status = parse_status(status_json.to_string(), path);
  expected.consumed = static_cast<std::size_t>(consumed_json.to_integer());
  expected.method = method_json.to_string();
  expected.target = target_json.to_string();

  for (const auto &entry : headers_json.as_array()) {
    if (!entry.is_array() || entry.array_size() != 2 ||
        !entry.at(0).is_string() || !entry.at(1).is_string()) {
      throw std::runtime_error{"Invalid header pair shape in " + path.string()};
    }
    expected.headers.emplace_back(entry.at(0).to_string(),
                                  entry.at(1).to_string());
  }

  return expected;
}

auto make_test_name(const std::filesystem::path &relative_without_ext)
    -> std::string {
  std::ostringstream out;
  for (const char character : relative_without_ext.generic_string()) {
    if (character == '/' || character == '-' || character == '.') {
      out << '_';
    } else {
      out << character;
    }
  }
  return out.str();
}

auto run_request_test(const std::string &input, const ExpectedRequest &expected)
    -> void {
  const auto result{
      sourcemeta::core::http_parse_request_line_and_headers(input)};
  EXPECT_EQ(result.status, expected.status);
  EXPECT_EQ(result.consumed, expected.consumed);
  EXPECT_EQ(result.method, expected.method);
  EXPECT_EQ(result.target, expected.target);
  EXPECT_EQ(result.headers.size(), expected.headers.size());

  const auto pair_count{
      std::min(result.headers.size(), expected.headers.size())};
  for (std::size_t index{0}; index < pair_count; ++index) {
    EXPECT_EQ(result.headers[index].first, expected.headers[index].first);
    EXPECT_EQ(result.headers[index].second, expected.headers[index].second);
  }
}

auto register_tests(const std::filesystem::path &directory) -> std::size_t {
  if (!std::filesystem::exists(directory) ||
      !std::filesystem::is_directory(directory)) {
    throw std::runtime_error{"Fixture directory does not exist: " +
                             directory.string()};
  }

  std::vector<std::filesystem::path> http_files;
  std::vector<std::filesystem::path> json_files;
  for (const std::filesystem::directory_entry &entry :
       std::filesystem::recursive_directory_iterator{directory}) {
    if (!entry.is_regular_file()) {
      continue;
    }
    if (entry.path().extension() == ".http") {
      http_files.push_back(entry.path());
    } else if (entry.path().extension() == ".json") {
      json_files.push_back(entry.path());
    }
  }

  std::ranges::sort(http_files);
  std::ranges::sort(json_files);

  for (const auto &http_path : http_files) {
    auto expected_json{http_path};
    expected_json.replace_extension(".json");
    if (!std::filesystem::exists(expected_json)) {
      throw std::runtime_error{"Missing .json expectation for fixture: " +
                               http_path.string()};
    }
  }
  for (const auto &json_path : json_files) {
    auto expected_http{json_path};
    expected_http.replace_extension(".http");
    if (!std::filesystem::exists(expected_http)) {
      throw std::runtime_error{"Missing .http request for expectation: " +
                               json_path.string()};
    }
  }

  std::set<std::string> seen_names;
  for (const auto &http_path : http_files) {
    auto json_path{http_path};
    json_path.replace_extension(".json");

    auto relative{std::filesystem::relative(http_path, directory)};
    relative.replace_extension();
    const auto test_name{make_test_name(relative)};
    if (!seen_names.insert(test_name).second) {
      throw std::runtime_error{"Duplicate generated test name: " + test_name};
    }

    auto input{read_binary_file(http_path)};
    auto expected{parse_expectation(json_path)};
    sourcemeta::core::test_register(
        "HTTPRequestSuite", test_name, __FILE__, __LINE__,
        [input = std::move(input), expected = std::move(expected)] -> void {
          run_request_test(input, expected);
        });
  }

  return http_files.size();
}

} // namespace

auto main(int argc, char **argv) -> int {
  try {
    const auto count{register_tests(std::filesystem::path{REQUEST_SUITE_PATH})};
    if (count == 0) {
      std::cerr << "No HTTP request fixtures found at " << REQUEST_SUITE_PATH
                << '\n';
      return 1;
    }
  } catch (const std::exception &error) {
    std::cerr << "HTTP request fixture discovery error: " << error.what()
              << '\n';
    return 1;
  }

  return sourcemeta::core::test_run(argc, argv);
}
