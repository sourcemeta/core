#include <sourcemeta/core/benchmark.h>
#include <sourcemeta/core/json.h>
#include <sourcemeta/core/mustache.h>

#include <array>       // std::array
#include <cstddef>     // std::size_t
#include <cstdint>     // std::int64_t
#include <functional>  // std::less
#include <map>         // std::map
#include <string>      // std::string, std::to_string
#include <string_view> // std::string_view
#include <utility>     // std::move

static constexpr std::string_view MESSAGE{
    "The {{&subject}} was expected to be of type {{&expected}}"
    "{{#plural}} but it had {{&count}} values{{/plural}}"
    "{{^plural}} but it was of type {{&actual}}{{/plural}}"};

static constexpr std::array<std::string_view, 6> MESSAGE_NAMES{
    {"subject", "expected", "plural", "count", "actual", "keyword"}};
static constexpr std::array<std::string_view, 6> MESSAGE_VALUES{
    {"object property \"foo\"", "string", "", "3", "integer", "type"}};

// A list of records rendered as an HTML table, which exercises list
// iteration, dotted names, outward name resolution, and escaping at once
static constexpr std::string_view TABLE{
    "<table>\n"
    "  {{#rows}}\n"
    "  <tr class=\"{{#active}}active{{/active}}{{^active}}idle{{/active}}\">\n"
    "    <td>{{id}}</td>\n"
    "    <td>{{owner.name}} &lt;{{owner.email}}&gt;</td>\n"
    "    <td>{{title}}</td>\n"
    "    <td>{{#tags}}<span>{{.}}</span>{{/tags}}</td>\n"
    "    <td>{{currency}}{{price}}</td>\n"
    "  </tr>\n"
    "  {{/rows}}\n"
    "</table>\n"};

static auto make_table_document(const std::size_t rows)
    -> sourcemeta::core::JSON {
  auto document{sourcemeta::core::JSON::make_object()};
  document.assign("currency", sourcemeta::core::JSON{"$"});
  auto list{sourcemeta::core::JSON::make_array()};
  for (std::size_t index = 0; index < rows; index++) {
    auto row{sourcemeta::core::JSON::make_object()};
    row.assign("id", sourcemeta::core::JSON{static_cast<std::int64_t>(index)});
    row.assign("active", sourcemeta::core::JSON{index % 3 == 0});
    row.assign("title",
               sourcemeta::core::JSON{"Item <" + std::to_string(index) +
                                      "> & \"friends\""});
    row.assign("price",
               sourcemeta::core::JSON{static_cast<double>(index) + 0.25});
    auto owner{sourcemeta::core::JSON::make_object()};
    owner.assign("name",
                 sourcemeta::core::JSON{"Owner " + std::to_string(index % 17)});
    owner.assign("email", sourcemeta::core::JSON{"owner@example.com"});
    row.assign("owner", std::move(owner));
    auto tags{sourcemeta::core::JSON::make_array()};
    tags.push_back(sourcemeta::core::JSON{"alpha"});
    tags.push_back(sourcemeta::core::JSON{"beta"});
    tags.push_back(sourcemeta::core::JSON{"gamma"});
    row.assign("tags", std::move(tags));
    list.push_back(std::move(row));
  }

  document.assign("rows", std::move(list));
  return document;
}

// A template with many tags and many distinct names, which stresses the
// tokenizer, the standalone line rules, and the name table
static auto make_large_template(const std::size_t lines) -> std::string {
  std::string result;
  for (std::size_t index = 0; index < lines; index++) {
    const auto suffix{std::to_string(index % 256)};
    result += "  {{#section_";
    result += suffix;
    result += "}}\n  Line {{value_";
    result += suffix;
    result += "}} of {{&group.name_";
    result += suffix;
    result += "}} {{! a comment }}\n  {{/section_";
    result += suffix;
    result += "}}\n";
  }

  return result;
}

BENCHMARK(Mustache_Parse_Large) {
  const auto source{make_large_template(4096)};
  for (auto iteration : state) {
    const sourcemeta::core::Mustache mustache{source};
    sourcemeta::core::benchmark_do_not_optimize(mustache);
  }
}

BENCHMARK(Mustache_Render_Message_Flat) {
  const sourcemeta::core::Mustache mustache{MESSAGE};
  const sourcemeta::core::MustacheBinding<sourcemeta::core::MustacheFlatContext>
      binding{mustache};
  const sourcemeta::core::MustacheFlatContext context{MESSAGE_NAMES,
                                                      MESSAGE_VALUES};
  std::string output;
  for (auto iteration : state) {
    output.clear();
    binding.render(context, output);
    sourcemeta::core::benchmark_do_not_optimize(output);
  }
}

BENCHMARK(Mustache_Render_Message_JSON) {
  const sourcemeta::core::Mustache mustache{MESSAGE};
  const sourcemeta::core::MustacheBinding<sourcemeta::core::MustacheJSONContext>
      binding{mustache};
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "subject": "object property \"foo\"",
    "expected": "string",
    "plural": false,
    "count": 3,
    "actual": "integer",
    "keyword": "type"
  })JSON")};
  const sourcemeta::core::MustacheJSONContext context{document};
  std::string output;
  for (auto iteration : state) {
    output.clear();
    binding.render(context, output);
    sourcemeta::core::benchmark_do_not_optimize(output);
  }
}

BENCHMARK(Mustache_Render_Table_JSON) {
  const sourcemeta::core::Mustache mustache{TABLE};
  const sourcemeta::core::MustacheBinding<sourcemeta::core::MustacheJSONContext>
      binding{mustache};
  const auto document{make_table_document(1000)};
  const sourcemeta::core::MustacheJSONContext context{document};
  std::string output;
  for (auto iteration : state) {
    output.clear();
    binding.render(context, output);
    sourcemeta::core::benchmark_do_not_optimize(output);
  }
}

BENCHMARK(Mustache_Render_Recursive_Partial) {
  const sourcemeta::core::Mustache root{"{{>node}}"};
  const sourcemeta::core::Mustache node{"<li>{{name}}\n"
                                        "  {{#children}}\n"
                                        "  <ul>\n"
                                        "    {{>node}}\n"
                                        "  </ul>\n"
                                        "  {{/children}}\n"
                                        "</li>\n"};
  using Binding =
      sourcemeta::core::MustacheBinding<sourcemeta::core::MustacheJSONContext>;
  const Binding root_binding{root};
  std::map<std::string, Binding, std::less<>> bindings;
  bindings.emplace("node", node);
  sourcemeta::core::MustacheOptions<sourcemeta::core::MustacheJSONContext>
      options;
  options.partials =
      [&bindings](const std::string_view name) -> const Binding * {
    const auto match{bindings.find(name)};
    return match == bindings.end() ? nullptr : &match->second;
  };

  // A complete binary tree eight levels deep
  auto leaf{sourcemeta::core::JSON::make_object()};
  leaf.assign("name", sourcemeta::core::JSON{"leaf"});
  leaf.assign("children", sourcemeta::core::JSON::make_array());
  auto tree{leaf};
  for (std::size_t depth = 0; depth < 8; depth++) {
    auto parent{sourcemeta::core::JSON::make_object()};
    parent.assign("name",
                  sourcemeta::core::JSON{"level " + std::to_string(depth)});
    auto children{sourcemeta::core::JSON::make_array()};
    children.push_back(tree);
    children.push_back(tree);
    parent.assign("children", std::move(children));
    tree = std::move(parent);
  }

  const sourcemeta::core::MustacheJSONContext context{tree};
  std::string output;
  for (auto iteration : state) {
    output.clear();
    root_binding.render(context, output, options);
    sourcemeta::core::benchmark_do_not_optimize(output);
  }
}
