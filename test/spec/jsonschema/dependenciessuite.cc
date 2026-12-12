#include <sourcemeta/core/json.h>
#include <sourcemeta/core/jsonpointer.h>
#include <sourcemeta/core/jsonschema.h>
#include <sourcemeta/core/test.h>

#include <algorithm>   // std::ranges::find
#include <cstddef>     // std::size_t
#include <cstdint>     // std::uint64_t
#include <filesystem>  // std::filesystem
#include <iostream>    // std::cerr
#include <limits>      // std::numeric_limits
#include <optional>    // std::optional
#include <sstream>     // std::ostringstream
#include <string>      // std::string
#include <string_view> // std::string_view
#include <utility>     // std::move
#include <vector>      // std::vector

namespace {

// Every key a fixture may declare. Anything else is a mistake that would
// otherwise go unnoticed, as the runner would simply not read it
// NOLINTBEGIN(cert-err58-cpp,bugprone-throwing-static-initialization)
const std::vector<std::string> KNOWN_KEYS{
    "schema",       "resolver",    "defaultDialect",
    "defaultId",    "defaultBase", "paths",
    "maxLocations", "accounted",   "accountedReported",
    "dependencies", "locations",   "fetched",
    "events",       "error"};

// Every exception that analysis throws, named after the class itself so that
// a fixture states which one it means rather than leaving the runner to guess
// from the fields that happen to be there
const std::vector<std::string> KNOWN_ERROR_TYPES{
    "SchemaResolutionError", "SchemaRelativeMetaschemaResolutionError",
    "SchemaReferenceError",  "SchemaUnknownBaseDialectError",
    "SchemaKeywordError",    "SchemaFrameLimitError"};

const std::vector<std::string> KNOWN_ERROR_KEYS{
    "type",  "message", "identifier", "location",
    "limit", "keyword", "value",      "fragment"};

// Every key an entry of what analysis reported declares. The last of them says
// whether analysis resolved the document the entry names, which is the one
// case where the document itself is handed over
const std::vector<std::string> KNOWN_DEPENDENCY_KEYS{"origin", "pointer",
                                                     "destination", "resolved"};

// Every kind of event the walk lets a caller observe, and every key an entry
// of the log declares
const std::vector<std::string> KNOWN_EVENT_TYPES{"fetch", "report", "account",
                                                 "unresolved"};

const std::vector<std::string> KNOWN_EVENT_KEYS{"type", "uri"};

// Where a reference sits is said of one that nothing came to answer for and of
// nothing else: the edges that were reported say it already, and a fetch or an
// accounting names a document rather than a place in one. The entry of a
// reported edge spells this one the same way, while the error that ends
// analysis calls it the location it reached
const std::vector<std::string> KNOWN_UNRESOLVED_EVENT_KEYS{"type", "uri",
                                                           "pointer"};

// NOLINTEND(cert-err58-cpp,bugprone-throwing-static-initialization)

// The interface counts locations in an unsigned integer, so a fixture may name
// one past the signed maximum, which the parser keeps as an arbitrary
// precision decimal rather than as an integer. Asking whether such a decimal
// fits that count takes a whole number to begin with
auto is_count(const sourcemeta::core::JSON &value) -> bool {
  if (value.is_integer()) {
    return value.to_integer() >= 0;
  }

  if (!value.is_decimal()) {
    return false;
  }

  const auto &decimal{value.to_decimal()};
  return decimal.is_integral() && decimal.is_uint64();
}

auto to_count(const sourcemeta::core::JSON &value) -> std::uint64_t {
  if (value.is_integer()) {
    return static_cast<std::uint64_t>(value.to_integer());
  }

  return value.to_decimal().to_uint64();
}

using Asked = std::vector<sourcemeta::core::JSON::String>;

// What one run of a fixture let the caller observe. The documents the walk
// asked the resolver for come first, answered or not, in order and with
// repeats: one the walk already holds never arrives there, so that is what a
// caller paying per fetch is charged for rather than every question the walk
// asked itself, and a question nothing answers is charged for too. Official
// meta-schemas stay out of it, as framing reads those whatever the walk does
//
// Each of the three lists is ordered within itself, but nothing ties them to
// each other: a walk that fetched every sibling before reporting any, or that
// accounted for a document before reporting it, would satisfy all three at
// once. The log of events is what says how they interleave, and the only place
// a reference that nothing came to answer for can be read at all
struct Log {
  Asked asked;
  sourcemeta::core::JSON reported{sourcemeta::core::JSON::make_array()};
  sourcemeta::core::JSON accounted{sourcemeta::core::JSON::make_array()};
  sourcemeta::core::JSON events{sourcemeta::core::JSON::make_array()};
};

auto note_event(Log &log, const std::string_view type,
                const std::string_view uri,
                const sourcemeta::core::WeakPointer *pointer = nullptr)
    -> void {
  auto event{sourcemeta::core::JSON::make_object()};
  event.assign("type", sourcemeta::core::JSON{type});
  event.assign("uri", sourcemeta::core::JSON{uri});
  if (pointer != nullptr) {
    event.assign("pointer",
                 sourcemeta::core::JSON{sourcemeta::core::to_string(*pointer)});
  }

  log.events.push_back(std::move(event));
}

// A resolver hands an answer back either as a reference to a schema that
// outlives the call or as one it owns, and a fixture names documents that the
// registry holds for as long as the run does, so which of the two arms an
// answer takes is the runner's to say rather than the fixture's
auto make_resolver(const sourcemeta::core::JSON &test, Log *log,
                   const bool owned) -> sourcemeta::core::SchemaResolver {
  const auto registry{test.defines("resolver")
                          ? test.at("resolver")
                          : sourcemeta::core::JSON::make_object()};
  return [registry, log, owned](const std::string_view identifier)
             -> sourcemeta::core::SchemaResolverResult {
    if (log != nullptr && !sourcemeta::core::schema_is_official(identifier)) {
      log->asked.emplace_back(identifier);
      note_event(*log, "fetch", identifier);
    }

    const auto *match{
        registry.try_at(sourcemeta::core::JSON::String{identifier})};
    if (match != nullptr) {
      if (owned) {
        return sourcemeta::core::JSON{*match};
      }

      return *match;
    }

    return sourcemeta::core::schema_resolver(identifier);
  };
}

// Analysis keeps views into the default dialect, the default identifier and
// the default base for as long as it runs, and the paths it walks point into
// pointers that the caller owns, so the caller owns all of it
struct Inputs {
  sourcemeta::core::JSON::String default_dialect;
  sourcemeta::core::JSON::String default_id;
  sourcemeta::core::JSON::String default_base;
  std::vector<sourcemeta::core::Pointer> path_storage;
  sourcemeta::core::SchemaFrame::Paths paths;
  std::uint64_t max_locations{std::numeric_limits<std::uint64_t>::max()};
  std::vector<sourcemeta::core::JSON::String> accounted;
};

// A path spelled out as its tokens says which of them name a property and
// which name an index, which a path spelled as a pointer cannot: a token of
// digits alone parses as an index there
auto to_path(const sourcemeta::core::JSON &path) -> sourcemeta::core::Pointer {
  if (path.is_string()) {
    return sourcemeta::core::to_pointer(path.to_string());
  }

  sourcemeta::core::Pointer result;
  result.reserve(path.size());
  for (const auto &token : path.as_array()) {
    if (token.is_string()) {
      result.push_back(token.to_string());
    } else {
      result.push_back(static_cast<sourcemeta::core::Pointer::Token::Index>(
          to_count(token)));
    }
  }

  return result;
}

auto make_inputs(const sourcemeta::core::JSON &test) -> Inputs {
  Inputs inputs;
  const auto *raw_dialect{test.try_at("defaultDialect")};
  if (raw_dialect != nullptr) {
    inputs.default_dialect = raw_dialect->to_string();
  }

  const auto *raw_id{test.try_at("defaultId")};
  if (raw_id != nullptr) {
    inputs.default_id = raw_id->to_string();
  }

  const auto *raw_base{test.try_at("defaultBase")};
  if (raw_base != nullptr) {
    inputs.default_base = raw_base->to_string();
  }

  const auto *raw_limit{test.try_at("maxLocations")};
  if (raw_limit != nullptr) {
    inputs.max_locations = to_count(*raw_limit);
  }

  for (const auto &identifier : test.at("accounted").as_array()) {
    inputs.accounted.push_back(identifier.to_string());
  }

  const auto *raw_paths{test.try_at("paths")};
  if (raw_paths == nullptr) {
    inputs.paths.push_back(sourcemeta::core::EMPTY_WEAK_POINTER);
    return inputs;
  }

  // Every pointer has to be in its final place before anything points into it
  inputs.path_storage.reserve(raw_paths->size());
  for (const auto &path : raw_paths->as_array()) {
    inputs.path_storage.push_back(to_path(path));
  }

  inputs.paths.reserve(inputs.path_storage.size());
  for (const auto &path : inputs.path_storage) {
    inputs.paths.push_back(sourcemeta::core::to_weak_pointer(path));
  }

  return inputs;
}

// The views and paths that the options carry point into what the fixture owns,
// so the result never outlives the inputs it came from
auto make_options(const Inputs &inputs)
    -> sourcemeta::core::SchemaDependenciesOptions {
  sourcemeta::core::SchemaDependenciesOptions options;
  options.default_dialect = inputs.default_dialect;
  options.default_id = inputs.default_id;
  options.paths = inputs.paths;
  options.default_base = inputs.default_base;
  options.max_locations = inputs.max_locations;
  options.accounted = [&inputs](const std::string_view identifier,
                                const std::optional<std::string_view>) -> bool {
    return std::ranges::find(inputs.accounted, identifier) !=
           inputs.accounted.cend();
  };
  return options;
}

// The edges land in what the caller hands over, so the ones that analysis
// reported before it threw are still there to be read afterwards
auto collect(const sourcemeta::core::JSON &schema,
             const sourcemeta::core::SchemaResolver &resolver,
             const sourcemeta::core::SchemaResolver &unlogged,
             const Inputs &inputs, Log &log) -> std::uint64_t {
  auto options{make_options(inputs)};
  options.accounted_callback =
      [&log](const std::string_view identifier) -> void {
    log.accounted.push_back(sourcemeta::core::JSON{identifier});
    note_event(log, "account", identifier);
  };

  // Analysis lets go of a reference that nothing came to answer for as it
  // unwinds, and the error it ends with names one of them and nothing of the
  // rest, so the log is where a fixture gets to say there were others
  options.unresolved = [&log](const auto &dependency) -> void {
    note_event(log, "unresolved", dependency.destination, &dependency.pointer);
  };

  return sourcemeta::core::schema_dependencies(
      schema, sourcemeta::core::schema_walker, resolver,
      [&unlogged, &log](const auto &dependency) -> void {
        // What answers to the destination is handed over alongside it, so a
        // fixture never has to repeat the document it already registered
        if (dependency.document != nullptr) {
          const auto remote{unlogged(dependency.destination)};
          EXPECT_TRUE(remote.has_value());
          EXPECT_EQ(*dependency.document, remote.value());
        }

        auto entry{sourcemeta::core::JSON::make_object()};
        entry.assign("origin", sourcemeta::core::JSON{dependency.origin});
        entry.assign("pointer",
                     sourcemeta::core::JSON{
                         sourcemeta::core::to_string(dependency.pointer)});
        entry.assign("destination",
                     sourcemeta::core::JSON{dependency.destination});
        entry.assign("resolved",
                     sourcemeta::core::JSON{dependency.document != nullptr});

        log.reported.push_back(std::move(entry));
        note_event(log, "report", dependency.destination);
      },
      options);
}

// Every key a fixture declares has to be one the runner reads, a fixture has
// to say either what analysis reports or how it fails but never both, and an
// error has to carry the fields that the class it names actually has
auto check_shape(const sourcemeta::core::JSON &test) -> void {
  EXPECT_TRUE(test.is_object());
  for (const auto &entry : test.as_object()) {
    EXPECT_TRUE(std::ranges::find(KNOWN_KEYS, entry.first) !=
                KNOWN_KEYS.cend());
  }

  EXPECT_TRUE(test.defines("schema"));
  EXPECT_TRUE(test.defines("dependencies") || test.defines("error"));

  // Analysis that throws reports no count at all, so a fixture that expects
  // one states the edges it got to before that and nothing more. One that
  // returns has both required of it
  EXPECT_TRUE(test.defines("dependencies"));
  if (test.defines("error")) {
    EXPECT_FALSE(test.defines("locations"));
  } else {
    EXPECT_TRUE(test.defines("locations"));
  }
  if (test.defines("locations")) {
    EXPECT_TRUE(is_count(test.at("locations")));
  }

  // The allowance a fixture names is read into that same count, so one that is
  // no whole number within range is refused here rather than where it is read
  if (test.defines("maxLocations")) {
    EXPECT_TRUE(is_count(test.at("maxLocations")));
  }

  EXPECT_TRUE(test.defines("fetched"));
  EXPECT_TRUE(test.at("fetched").is_array());
  EXPECT_TRUE(test.defines("accounted"));
  EXPECT_TRUE(test.at("accounted").is_array());
  EXPECT_TRUE(test.defines("accountedReported"));
  EXPECT_TRUE(test.at("accountedReported").is_array());
  for (const auto &identifier : test.at("fetched").as_array()) {
    EXPECT_TRUE(identifier.is_string());
  }

  if (test.defines("dependencies")) {
    const auto &dependencies{test.at("dependencies")};
    EXPECT_TRUE(dependencies.is_array());
    for (const auto &dependency : dependencies.as_array()) {
      EXPECT_TRUE(dependency.is_object());
      EXPECT_EQ(dependency.size(), KNOWN_DEPENDENCY_KEYS.size());
      for (const auto &entry : dependency.as_object()) {
        EXPECT_TRUE(std::ranges::find(KNOWN_DEPENDENCY_KEYS, entry.first) !=
                    KNOWN_DEPENDENCY_KEYS.cend());
        EXPECT_TRUE(entry.first == "resolved" ? entry.second.is_boolean()
                                              : entry.second.is_string());
      }
    }
  }

  // What the walk let the caller observe, in the order it observed it, which
  // is what the three lists above cannot say between them
  EXPECT_TRUE(test.defines("events"));
  const auto &events{test.at("events")};
  EXPECT_TRUE(events.is_array());
  for (const auto &event : events.as_array()) {
    EXPECT_TRUE(event.is_object());
    EXPECT_TRUE(event.defines("type"));
    EXPECT_TRUE(event.at("type").is_string());
    const auto &type{event.at("type").to_string()};
    EXPECT_TRUE(std::ranges::find(KNOWN_EVENT_TYPES, type) !=
                KNOWN_EVENT_TYPES.cend());

    const auto &keys{type == "unresolved" ? KNOWN_UNRESOLVED_EVENT_KEYS
                                          : KNOWN_EVENT_KEYS};
    EXPECT_EQ(event.size(), keys.size());
    for (const auto &entry : event.as_object()) {
      EXPECT_TRUE(std::ranges::find(keys, entry.first) != keys.cend());
      EXPECT_TRUE(entry.second.is_string());
    }
  }

  if (!test.defines("error")) {
    return;
  }

  const auto &error{test.at("error")};
  EXPECT_TRUE(error.is_object());
  for (const auto &entry : error.as_object()) {
    EXPECT_TRUE(std::ranges::find(KNOWN_ERROR_KEYS, entry.first) !=
                KNOWN_ERROR_KEYS.cend());
  }

  // The class an error names is what says which of its fields the runner goes
  // on to read, so reading that name comes before reading any of them
  EXPECT_TRUE(error.defines("type"));
  EXPECT_TRUE(error.at("type").is_string());
  const auto &type{error.at("type").to_string()};
  EXPECT_TRUE(std::ranges::find(KNOWN_ERROR_TYPES, type) !=
              KNOWN_ERROR_TYPES.cend());
  EXPECT_TRUE(error.defines("message"));
  EXPECT_EQ(error.defines("identifier"),
            type == "SchemaResolutionError" ||
                type == "SchemaRelativeMetaschemaResolutionError" ||
                type == "SchemaReferenceError");
  EXPECT_EQ(error.defines("location"),
            type == "SchemaReferenceError" || type == "SchemaResolutionError");
  EXPECT_EQ(error.defines("fragment"), type == "SchemaResolutionError");
  EXPECT_EQ(error.defines("limit"), type == "SchemaFrameLimitError");
  EXPECT_EQ(error.defines("keyword"), type == "SchemaKeywordError");
  EXPECT_EQ(error.defines("value"), type == "SchemaKeywordError");

  if (error.defines("limit")) {
    EXPECT_TRUE(is_count(error.at("limit")));
  }
}

// Where a reference led to a refusal, the error names where that reference
// sits and the part of it the identifier does not spell. Nothing leads there
// where a document's dialect is what did not resolve, which a fixture says by
// naming the root and nothing after it
auto expect_resolution_reference(
    const sourcemeta::core::SchemaResolutionError &error,
    const sourcemeta::core::JSON &expected) -> void {
  EXPECT_EQ(sourcemeta::core::to_string(error.location()),
            expected.at("location").to_string());
  if (expected.at("fragment").is_null()) {
    EXPECT_FALSE(error.fragment().has_value());
  } else {
    EXPECT_TRUE(error.fragment().has_value());
    EXPECT_EQ(error.fragment().value(), expected.at("fragment").to_string());
  }
}

auto check_error(const sourcemeta::core::JSON &schema,
                 const sourcemeta::core::SchemaResolver &resolver,
                 const sourcemeta::core::SchemaResolver &unlogged,
                 const Inputs &inputs, const sourcemeta::core::JSON &expected,
                 Log &log) -> void {
  const auto &type{expected.at("type").to_string()};
  const auto &message{expected.at("message").to_string()};

  if (type == "SchemaRelativeMetaschemaResolutionError") {
    try {
      [[maybe_unused]] const auto locations{
          collect(schema, resolver, unlogged, inputs, log)};
      FAIL();
    } catch (const sourcemeta::core::SchemaRelativeMetaschemaResolutionError
                 &error) {
      EXPECT_STREQ(error.what(), message.c_str());
      EXPECT_EQ(error.identifier(), expected.at("identifier").to_string());
      EXPECT_TRUE(error.location().empty());
      EXPECT_FALSE(error.fragment().has_value());
    }
  } else if (type == "SchemaResolutionError") {
    try {
      [[maybe_unused]] const auto locations{
          collect(schema, resolver, unlogged, inputs, log)};
      FAIL();
    } catch (
        const sourcemeta::core::SchemaRelativeMetaschemaResolutionError &) {
      // Naming the wider class will not do for a throw that was the narrower
      FAIL();
    } catch (const sourcemeta::core::SchemaResolutionError &error) {
      EXPECT_STREQ(error.what(), message.c_str());
      EXPECT_EQ(error.identifier(), expected.at("identifier").to_string());
      expect_resolution_reference(error, expected);
    }
  } else if (type == "SchemaReferenceError") {
    try {
      [[maybe_unused]] const auto locations{
          collect(schema, resolver, unlogged, inputs, log)};
      FAIL();
    } catch (const sourcemeta::core::SchemaReferenceError &error) {
      EXPECT_STREQ(error.what(), message.c_str());
      EXPECT_EQ(error.identifier(), expected.at("identifier").to_string());
      EXPECT_EQ(sourcemeta::core::to_string(error.location()),
                expected.at("location").to_string());
    }
  } else if (type == "SchemaKeywordError") {
    try {
      [[maybe_unused]] const auto locations{
          collect(schema, resolver, unlogged, inputs, log)};
      FAIL();
    } catch (const sourcemeta::core::SchemaKeywordError &error) {
      EXPECT_STREQ(error.what(), message.c_str());
      EXPECT_EQ(error.keyword(), expected.at("keyword").to_string());
      EXPECT_EQ(error.value(), expected.at("value").to_string());
    }
  } else if (type == "SchemaUnknownBaseDialectError") {
    try {
      [[maybe_unused]] const auto locations{
          collect(schema, resolver, unlogged, inputs, log)};
      FAIL();
    } catch (const sourcemeta::core::SchemaUnknownBaseDialectError &error) {
      EXPECT_STREQ(error.what(), message.c_str());
    }
  } else {
    try {
      [[maybe_unused]] const auto locations{
          collect(schema, resolver, unlogged, inputs, log)};
      FAIL();
    } catch (const sourcemeta::core::SchemaFrameLimitError &error) {
      EXPECT_STREQ(error.what(), message.c_str());
      EXPECT_EQ(error.limit(), to_count(expected.at("limit")));
    }
  }
}

auto run_dependencies_case(const sourcemeta::core::JSON &test, const bool owned)
    -> void {
  Log log;
  const auto resolver{make_resolver(test, &log, owned)};
  const auto unlogged{make_resolver(test, nullptr, owned)};
  const auto inputs{make_inputs(test)};

  if (test.defines("error")) {
    check_error(test.at("schema"), resolver, unlogged, inputs, test.at("error"),
                log);
    EXPECT_EQ(log.reported, test.at("dependencies"));
  } else {
    const auto locations{
        collect(test.at("schema"), resolver, unlogged, inputs, log)};
    EXPECT_EQ(log.reported, test.at("dependencies"));
    EXPECT_EQ(locations, to_count(test.at("locations")));
  }

  // What the walk asked the resolver for is what a caller tracking files has
  // to be able to trust, so every fixture pins it, including the ones that
  // say how far the walk got before it threw
  auto actual{sourcemeta::core::JSON::make_array()};
  for (const auto &identifier : log.asked) {
    actual.push_back(sourcemeta::core::JSON{identifier});
  }

  EXPECT_EQ(actual, test.at("fetched"));

  // Whatever analysis came to account for is what a caller stitching several
  // documents into one span answers the predicate above from, so every
  // fixture pins it alongside what the walk asked for
  EXPECT_EQ(log.accounted, test.at("accountedReported"));

  // Which of the three each event belongs to, and the order within each of
  // them, is what the lists above say. The log says how they interleave, and
  // it is the only place a reference that nothing came to answer for is said
  // at all
  EXPECT_EQ(log.events, test.at("events"));
}

auto run_dependencies_test(const sourcemeta::core::JSON &test) -> void {
  check_shape(test);

  // The documents a fixture names are ones the registry holds for as long as
  // the run does, so a fixture left to itself only ever reaches the arm of an
  // answer that is a reference to a schema elsewhere. Running every one of
  // them a second time with the same answers handed over as schemas of the
  // resolver's own is what reaches the other arm, and what analysis made of
  // them cannot depend on which arm they arrived through
  run_dependencies_case(test, false);
  run_dependencies_case(test, true);
}

auto register_tests(const std::filesystem::path &directory) -> std::size_t {
  std::size_t count{0};
  for (const std::filesystem::directory_entry &entry :
       std::filesystem::recursive_directory_iterator{directory}) {
    if (!entry.is_regular_file() || entry.path().extension() != ".json") {
      continue;
    }

    const auto suite{entry.path().parent_path().filename().string()};
    std::ostringstream name;
    for (const auto character : entry.path().stem().string()) {
      name << (character == '-' ? '_' : character);
    }

    const auto test{sourcemeta::core::read_json(entry.path())};
    sourcemeta::core::test_register(
        "DependenciesSuite_" + suite, name.str(), __FILE__, __LINE__,
        [test] -> void { run_dependencies_test(test); });
    count += 1;
  }

  return count;
}

} // namespace

auto main(int argc, char **argv) -> int {
  const auto count{
      register_tests(std::filesystem::path{DEPENDENCIES_SUITE_PATH})};
  // A fixture in the wrong place, or with the wrong extension, would otherwise
  // never run and nobody would notice
  if (count == 0) {
    std::cerr << "No dependency fixtures found at " << DEPENDENCIES_SUITE_PATH
              << "\n";
    return 1;
  }

  return sourcemeta::core::test_run(argc, argv);
}
