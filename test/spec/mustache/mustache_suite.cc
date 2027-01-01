#include <sourcemeta/core/json.h>
#include <sourcemeta/core/mustache.h>
#include <sourcemeta/core/test.h>

#include <cassert>     // assert
#include <cctype>      // std::isalnum
#include <filesystem>  // std::filesystem
#include <map>         // std::map
#include <string>      // std::string
#include <string_view> // std::string_view

namespace {

using Binding =
    sourcemeta::core::MustacheBinding<sourcemeta::core::MustacheJSONContext>;

auto run_mustache_test_case(const sourcemeta::core::JSON &test) -> void {
  const sourcemeta::core::Mustache mustache{test.at("template").to_string()};

  // Every partial is parsed and bound before any of them is resolved, so that
  // a partial including itself finds its own binding
  std::map<std::string, sourcemeta::core::Mustache, std::less<>> partials;
  if (test.defines("partials")) {
    for (const auto &entry : test.at("partials").as_object()) {
      partials.emplace(entry.first, entry.second.to_string());
    }
  }

  std::map<std::string, Binding, std::less<>> bindings;
  for (const auto &entry : partials) {
    bindings.emplace(entry.first, entry.second);
  }

  sourcemeta::core::MustacheOptions<sourcemeta::core::MustacheJSONContext>
      options;
  options.partials =
      [&bindings](const std::string_view name) -> const Binding * {
    const auto match{bindings.find(name)};
    return match == bindings.end() ? nullptr : &match->second;
  };

  const Binding binding{mustache};
  const auto result{binding.render(
      sourcemeta::core::MustacheJSONContext{test.at("data")}, options)};
  EXPECT_EQ(result, test.at("expected").to_string());
}

auto register_tests(const sourcemeta::core::JSON &document,
                    const std::string_view prefix) -> void {
  for (const auto &test : document.at("tests").as_array()) {
    assert(test.is_object());
    std::string test_name{prefix};
    test_name += '_';
    for (const auto character : test.at("name").to_string()) {
      test_name += std::isalnum(static_cast<unsigned char>(character)) != 0
                       ? character
                       : '_';
    }

    sourcemeta::core::test_register(
        test_name, [&test] -> void { run_mustache_test_case(test); });
  }
}

} // namespace

auto main(int argc, char **argv) -> int {
  const std::filesystem::path suite_path{MUSTACHE_SUITE_PATH};

  const auto interpolation{
      sourcemeta::core::read_json(suite_path / "specs" / "interpolation.json")};
  register_tests(interpolation, "interpolation");
  const auto sections{
      sourcemeta::core::read_json(suite_path / "specs" / "sections.json")};
  register_tests(sections, "sections");
  const auto inverted{
      sourcemeta::core::read_json(suite_path / "specs" / "inverted.json")};
  register_tests(inverted, "inverted");
  const auto comments{
      sourcemeta::core::read_json(suite_path / "specs" / "comments.json")};
  register_tests(comments, "comments");
  const auto delimiters{
      sourcemeta::core::read_json(suite_path / "specs" / "delimiters.json")};
  register_tests(delimiters, "delimiters");
  const auto partials{
      sourcemeta::core::read_json(suite_path / "specs" / "partials.json")};
  register_tests(partials, "partials");

  return sourcemeta::core::test_run(argc, argv);
}
