#include <sourcemeta/core/benchmark.h>
#include <sourcemeta/core/io.h>
#include <sourcemeta/core/json.h>
#include <sourcemeta/core/numeric.h>

#include <algorithm>   // std::ranges
#include <cassert>     // assert
#include <cstddef>     // std::size_t
#include <cstdint>     // std::uint64_t, std::int64_t
#include <filesystem>  // std::filesystem
#include <sstream>     // std::ostringstream
#include <string_view> // std::string_view
#include <utility>     // std::pair, std::move
#include <vector>      // std::vector

// Keeps the sizes below from reaching the measured code as compile-time
// constants, as a folded benchmark reports a fake result rather than failing
static auto opaque(std::size_t value) -> std::size_t {
  sourcemeta::core::benchmark_do_not_optimize(value);
  return value;
}

BENCHMARK(JSON_Array_Of_Objects_Unique) {
  // From Unreal Engine `uproject` files
  const auto document{sourcemeta::core::parse_json(R"JSON([
    { "Enabled": true, "Name": "DDTools" },
    { "Enabled": true, "Name": "VideoCore" },
    { "Enabled": true, "Name": "EditorScriptingUtilities" },
    { "Enabled": true, "Name": "PythonScriptPlugin" },
    { "Enabled": true, "Name": "SequencerScripting" },
    { "Enabled": true, "Name": "PlaybackCtrl" },
    { "Enabled": false, "Name": "NDIIOPlugin" },
    { "Enabled": true, "Name": "Takes" },
    { "Enabled": true, "Name": "MultiUserClient" },
    { "Enabled": true, "Name": "LiveLink" },
    { "Enabled": true, "Name": "VirtualCamera" },
    { "Enabled": true, "Name": "PixelStreaming" },
    { "SupportedTargetPlatforms": [ "Win64" ], "Enabled": true, "Name": "nDisplay" },
    { "Enabled": true, "Name": "RigLogic" },
    { "Enabled": true, "Name": "LiveLinkControlRig" },
    { "Enabled": true, "Name": "HairStrands" },
    { "SupportedTargetPlatforms": [ "IOS", "Win64", "Mac" ], "Enabled": true, "Name": "AppleARKitFaceSupport" },
    { "SupportedTargetPlatforms": [ "IOS", "Win64", "Mac" ], "Enabled": true, "Name": "AppleARKit" },
    { "SupportedTargetPlatforms": [ "Win64" ], "Enabled": true, "Name": "LiveLinkOverNDisplay" }
  ])JSON")};

  for (auto iteration : state) {
    auto result{document.unique()};
    assert(result);
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

// An array whose items all hash differently, so the all-pairs scan decides
// every pair on the hash alone and never falls back to a deep comparison
BENCHMARK(JSON_Array_Of_Integers_Unique_256) {
  auto document{sourcemeta::core::JSON::make_array()};
  for (std::size_t index = 0; index < opaque(256); index++) {
    document.push_back(sourcemeta::core::JSON{
        static_cast<sourcemeta::core::JSON::Integer>(index)});
  }

  for (auto iteration : state) {
    auto result{document.unique()};
    assert(result);
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

// Strings of one length all hash to the same value, so every pair reaches the
// deep comparison that the hash is meant to avoid. This is the worst case the
// all-pairs scan can be given, and it guards against making it slower
BENCHMARK(JSON_Array_Of_Strings_Unique_Colliding_256) {
  auto document{sourcemeta::core::JSON::make_array()};
  for (std::size_t index = 0; index < opaque(256); index++) {
    sourcemeta::core::JSON::String value(16, 'x');
    value[0] = static_cast<char>('A' + (index / 16));
    value[1] = static_cast<char>('A' + (index % 16));
    document.push_back(sourcemeta::core::JSON{std::move(value)});
  }

  for (auto iteration : state) {
    auto result{document.unique()};
    assert(result);
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_Parse_1) {
  const auto *const document{R"JSON({
    "metadata": {
        "description": "Comprehensive JSON grammar stress test",
        "version": 1.0,
        "generated": "2024-11-25"
    },
    "primitives": {
        "string": "Hello, 世界! Special chars: \n \t \\ \" / Unicode: ∑ π",
        "number_integer": 42,
        "number_float": 3.14159,
        "number_scientific": 6.022e23,
        "boolean_true": true,
        "boolean_false": false,
        "null_value": null
    },
    "nested_objects": {
        "level1": {
            "level2": {
                "level3": {
                    "deepest": "Nested object test"
                }
            }
        }
    },
    "arrays": {
        "mixed_types": [1, "string", true, null, 3.14, {"nested": "object"}],
        "nested_arrays": [[1, 2], [3, 4], [5, 6]],
        "large_array": [1, 2, 3, 4, 5, 6, 7, 8, 9, 10]
    },
    "unicode_test": {
        "languages": {
            "chinese": "你好世界",
            "japanese": "こんにちは世界",
            "arabic": "مرحبا بالعالم",
            "emoji": "🌍🚀👩‍💻"
        }
    },
    "edge_cases": {
        "empty_object": {},
        "empty_array": [],
        "zero": 0,
        "negative_number": -273.15,
        "scientific_notation": {
            "small": 1.23e-10,
            "large": 9.87e+15
        }
    }
  })JSON"};

  for (auto iteration : state) {
    auto result{sourcemeta::core::parse_json(document)};
    assert(result.is_object());
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_Parse_Real) {
  const auto *const document{R"JSON([
    1.0,
    2.0,
    3.5,
    4.25,
    5.125,
    6.0625,
    7.5,
    8.75,
    9.375,
    10.5,
    0.5,
    0.25,
    0.125,
    0.0625,
    0.03125,
    1024.0,
    2048.5,
    4096.25,
    8192.125,
    16384.0625,
    -1.0,
    -2.5,
    -3.25,
    -4.125,
    -5.0625,
    100.5,
    200.25,
    300.125,
    400.0625,
    500.03125,
    1.0,
    2.0,
    3.5,
    4.25,
    5.125,
    6.0625,
    7.5,
    8.75,
    9.375,
    10.5,
    0.5,
    0.25,
    0.125,
    0.0625,
    0.03125,
    1024.0,
    2048.5,
    4096.25,
    8192.125,
    16384.0625,
    -1.0,
    -2.5,
    -3.25,
    -4.125,
    -5.0625,
    100.5,
    200.25,
    300.125,
    400.0625,
    500.03125,
    1.0,
    2.0,
    3.5,
    4.25,
    5.125,
    6.0625,
    7.5,
    8.75,
    9.375,
    10.5,
    0.5,
    0.25,
    0.125,
    0.0625,
    0.03125,
    1024.0,
    2048.5,
    4096.25,
    8192.125,
    16384.0625,
    -1.0,
    -2.5,
    -3.25,
    -4.125,
    -5.0625,
    100.5,
    200.25,
    300.125,
    400.0625,
    500.03125,
    1.0,
    2.0,
    3.5,
    4.25,
    5.125,
    6.0625,
    7.5,
    8.75,
    9.375,
    10.5
  ])JSON"};

  assert(std::ranges::all_of(sourcemeta::core::parse_json(document).as_array(),
                             [](const auto &item) { return item.is_real(); }));

  for (auto iteration : state) {
    auto result{sourcemeta::core::parse_json(document)};
    assert(result.is_array());
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_Parse_Real_Inexact) {
  const auto *const document{R"JSON([
    3.14,
    2.4,
    34.12,
    2.13,
    0.2,
    1.1,
    9997.76,
    0.01,
    123.456,
    -273.15,
    192.168,
    37.76,
    -122.427,
    52.273577,
    10.213854,
    0.001,
    99.9,
    1.7,
    4.7,
    66.6,
    3.14,
    2.4,
    34.12,
    2.13,
    0.2,
    1.1,
    9997.76,
    0.01,
    123.456,
    -273.15,
    192.168,
    37.76,
    -122.427,
    52.273577,
    10.213854,
    0.001,
    99.9,
    1.7,
    4.7,
    66.6,
    3.14,
    2.4,
    34.12,
    2.13,
    0.2,
    1.1,
    9997.76,
    0.01,
    123.456,
    -273.15,
    192.168,
    37.76,
    -122.427,
    52.273577,
    10.213854,
    0.001,
    99.9,
    1.7,
    4.7,
    66.6
  ])JSON"};

  assert(
      std::ranges::all_of(sourcemeta::core::parse_json(document).as_array(),
                          [](const auto &item) { return item.is_decimal(); }));

  for (auto iteration : state) {
    auto result{sourcemeta::core::parse_json(document)};
    assert(result.is_array());
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_Parse_Decimal) {
  const auto *const document{R"JSON([
    123456789012345678901234567890,
    987654321098765432109876543210,
    111111111111111111111111111111,
    999999999999999999999999999999,
    555555555555555555555555555555,
    1e309,
    1e310,
    1e320,
    1e350,
    1e400,
    9.99e308,
    9.99e309,
    9.99e310,
    9.99e320,
    9.99e350,
    123456789012345678901234567890,
    987654321098765432109876543210,
    111111111111111111111111111111,
    999999999999999999999999999999,
    555555555555555555555555555555,
    1e309,
    1e310,
    1e320,
    1e350,
    1e400,
    9.99e308,
    9.99e309,
    9.99e310,
    9.99e320,
    9.99e350,
    123456789012345678901234567890,
    987654321098765432109876543210,
    111111111111111111111111111111,
    999999999999999999999999999999,
    555555555555555555555555555555,
    1e309,
    1e310,
    1e320,
    1e350,
    1e400,
    9.99e308,
    9.99e309,
    9.99e310,
    9.99e320,
    9.99e350,
    123456789012345678901234567890,
    987654321098765432109876543210,
    111111111111111111111111111111,
    999999999999999999999999999999,
    555555555555555555555555555555,
    1e309,
    1e310,
    1e320,
    1e350,
    1e400,
    9.99e308,
    9.99e309,
    9.99e310,
    9.99e320,
    9.99e350,
    123456789012345678901234567890,
    987654321098765432109876543210,
    111111111111111111111111111111,
    999999999999999999999999999999,
    555555555555555555555555555555,
    1e309,
    1e310,
    1e320,
    1e350,
    1e400,
    9.99e308,
    9.99e309,
    9.99e310,
    9.99e320,
    9.99e350,
    123456789012345678901234567890,
    987654321098765432109876543210,
    111111111111111111111111111111,
    999999999999999999999999999999,
    555555555555555555555555555555,
    1e309,
    1e310,
    1e320,
    1e350,
    1e400,
    9.99e308,
    9.99e309,
    9.99e310,
    9.99e320,
    9.99e350,
    123456789012345678901234567890,
    987654321098765432109876543210,
    111111111111111111111111111111,
    999999999999999999999999999999,
    555555555555555555555555555555,
    1e309,
    1e310,
    1e320,
    1e350,
    1e400
  ])JSON"};

  assert(
      std::ranges::all_of(sourcemeta::core::parse_json(document).as_array(),
                          [](const auto &item) { return item.is_decimal(); }));

  for (auto iteration : state) {
    auto result{sourcemeta::core::parse_json(document)};
    assert(result.is_array());
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_Parse_Schema_ISO_Language) {
  const auto schema{sourcemeta::core::read_file_to_string(
      std::filesystem::path{CURRENT_DIRECTORY} / "files" /
      "2020_12_iso_language_2023_set_3.json")};
  for (auto iteration : state) {
    auto result{sourcemeta::core::parse_json(schema)};
    assert(result.is_object());
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_Parse_KrakenD) {
  const auto document{sourcemeta::core::read_file_to_string(
      std::filesystem::path{CURRENT_DIRECTORY} / "files" /
      "2019_09_krakend.json")};
  for (auto iteration : state) {
    auto result{sourcemeta::core::parse_json(document)};
    assert(result.is_object());
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_Stringify_ISO_Language) {
  const auto document{sourcemeta::core::read_json(
      std::filesystem::path{CURRENT_DIRECTORY} / "files" /
      "2020_12_iso_language_2023_set_3.json")};
  for (auto iteration : state) {
    std::ostringstream stream;
    sourcemeta::core::stringify(document, stream);
    const auto output{stream.str()};
    assert(!output.empty());
    sourcemeta::core::benchmark_do_not_optimize(output);
  }
}

BENCHMARK(JSON_Prettify_KrakenD) {
  const auto document{
      sourcemeta::core::read_json(std::filesystem::path{CURRENT_DIRECTORY} /
                                  "files" / "2019_09_krakend.json")};
  for (auto iteration : state) {
    std::ostringstream stream;
    sourcemeta::core::prettify(document, stream);
    const auto output{stream.str()};
    assert(!output.empty());
    sourcemeta::core::benchmark_do_not_optimize(output);
  }
}

BENCHMARK(JSON_Parse_Integer) {
  const auto document{sourcemeta::core::read_file_to_string(
      std::filesystem::path{CURRENT_DIRECTORY} / "files" /
      "integer_array.json")};
  for (auto iteration : state) {
    auto result{sourcemeta::core::parse_json(document)};
    assert(result.is_array());
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_Parse_String_NonSSO_Plain) {
  const auto document{sourcemeta::core::read_file_to_string(
      std::filesystem::path{CURRENT_DIRECTORY} / "files" /
      "string_array_plain.json")};
  for (auto iteration : state) {
    auto result{sourcemeta::core::parse_json(document)};
    assert(result.is_array());
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_Parse_String_SSO_Plain) {
  const auto document{sourcemeta::core::read_file_to_string(
      std::filesystem::path{CURRENT_DIRECTORY} / "files" /
      "string_array_short.json")};
  for (auto iteration : state) {
    auto result{sourcemeta::core::parse_json(document)};
    assert(result.is_array());
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_Parse_String_Escape_Heavy) {
  const auto document{sourcemeta::core::read_file_to_string(
      std::filesystem::path{CURRENT_DIRECTORY} / "files" /
      "string_array_escaped.json")};
  for (auto iteration : state) {
    auto result{sourcemeta::core::parse_json(document)};
    assert(result.is_array());
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_Parse_Object_Short_Keys) {
  const auto document{sourcemeta::core::read_file_to_string(
      std::filesystem::path{CURRENT_DIRECTORY} / "files" /
      "object_short_keys.json")};
  for (auto iteration : state) {
    auto result{sourcemeta::core::parse_json(document)};
    assert(result.is_object());
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_Parse_Object_Scalar_Properties) {
  const auto document{sourcemeta::core::read_file_to_string(
      std::filesystem::path{CURRENT_DIRECTORY} / "files" /
      "object_scalar_properties.json")};
  for (auto iteration : state) {
    auto result{sourcemeta::core::parse_json(document)};
    assert(result.is_object());
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_Parse_Object_Array_Properties) {
  const auto document{sourcemeta::core::read_file_to_string(
      std::filesystem::path{CURRENT_DIRECTORY} / "files" /
      "object_array_properties.json")};
  for (auto iteration : state) {
    auto result{sourcemeta::core::parse_json(document)};
    assert(result.is_object());
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_Parse_Object_Object_Properties) {
  const auto document{sourcemeta::core::read_file_to_string(
      std::filesystem::path{CURRENT_DIRECTORY} / "files" /
      "object_object_properties.json")};
  for (auto iteration : state) {
    auto result{sourcemeta::core::parse_json(document)};
    assert(result.is_object());
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_Parse_Nested_Containers) {
  const auto document{sourcemeta::core::read_file_to_string(
      std::filesystem::path{CURRENT_DIRECTORY} / "files" /
      "nested_containers.json")};
  for (auto iteration : state) {
    auto result{sourcemeta::core::parse_json(document)};
    assert(result.is_array());
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_Fast_Hash_Helm_Chart_Lock) {
  // From `helm-chart-lock`
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "digest": "sha256:157d6244f0fac36b70be1aecfed8811037504d4e3a1060f50688e93531174040",
    "generated": "2021-12-23T14:00:42.29198548Z",
    "dependencies": [
      {
        "name": "memcached",
        "repository": "https://charts.bitnami.com/bitnami",
        "version": "5.9.0"
      },
      {
        "name": "mysql",
        "repository": "https://charts.bitnami.com/bitnami",
        "version": "6.14.10"
      },
      {
        "name": "postgresql",
        "repository": "https://charts.bitnami.com/bitnami",
        "version": "10.3.17"
      },
      {
        "name": "mariadb",
        "repository": "https://charts.bitnami.com/bitnami",
        "version": "9.3.6"
      }
    ]
  })JSON")};

  for (auto iteration : state) {
    auto result{document.fast_hash()};
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_Equality_Helm_Chart_Lock) {
  // From `helm-chart-lock`

  const auto document_1{sourcemeta::core::parse_json(R"JSON({
    "digest": "sha256:157d6244f0fac36b70be1aecfed8811037504d4e3a1060f50688e93531174040",
    "generated": "2021-12-23T14:00:42.29198548Z",
    "dependencies": [
      {
        "name": "memcached",
        "repository": "https://charts.bitnami.com/bitnami",
        "version": "5.9.0"
      },
      {
        "name": "mysql",
        "repository": "https://charts.bitnami.com/bitnami",
        "version": "6.14.10"
      },
      {
        "name": "postgresql",
        "repository": "https://charts.bitnami.com/bitnami",
        "version": "10.3.17"
      },
      {
        "name": "mariadb",
        "repository": "https://charts.bitnami.com/bitnami",
        "version": "9.3.6"
      }
    ]
  })JSON")};

  const auto document_2{sourcemeta::core::parse_json(R"JSON({
    "digest": "sha256:157d6244f0fac36b70be1aecfed8811037504d4e3a1060f50688e93531174040",
    "generated": "2021-12-23T14:00:42.29198548Z",
    "dependencies": [
      {
        "name": "memcached",
        "repository": "https://charts.bitnami.com/bitnami",
        "version": "5.9.0"
      },
      {
        "name": "mysql",
        "repository": "https://charts.bitnami.com/bitnami",
        "version": "6.14.10"
      },
      {
        "name": "postgresql",
        "repository": "https://charts.bitnami.com/bitnami",
        "version": "10.3.17"
      },
      {
        "name": "mariadb",
        "repository": "https://charts.bitnami.com/bitnami",
        "version": "9.3.6"
      }
    ]
  })JSON")};

  for (auto iteration : state) {
    auto result{document_1 == document_2};
    assert(result);
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_String_Equal_10) {
  const auto length{opaque(10)};
  sourcemeta::core::JSON::String string_left(length, 'x');
  sourcemeta::core::JSON::String string_right(length, 'x');
  const sourcemeta::core::JSON left{std::move(string_left)};
  const sourcemeta::core::JSON right{std::move(string_right)};
  for (auto iteration : state) {
    bool result = left == right;
    assert(result);
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_String_Equal_100) {
  const auto length{opaque(100)};
  sourcemeta::core::JSON::String string_left(length, 'x');
  sourcemeta::core::JSON::String string_right(length, 'x');
  const sourcemeta::core::JSON left{std::move(string_left)};
  const sourcemeta::core::JSON right{std::move(string_right)};
  for (auto iteration : state) {
    bool result = left == right;
    assert(result);
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_String_Equal_Small_By_Perfect_Hash_10) {
  const auto length{opaque(10)};
  sourcemeta::core::JSON::String left(length, 'x');
  sourcemeta::core::JSON::String right(length, 'x');
  const sourcemeta::core::PropertyHashJSON<sourcemeta::core::JSON::String>
      hasher;
  const auto hash_left{hasher(left)};
  const auto hash_right{hasher(right)};
  assert(hasher.is_perfect(hash_left));
  assert(hasher.is_perfect(hash_right));
  for (auto iteration : state) {
    bool result = hash_left == hash_right;
    assert(result);
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_String_Equal_Small_By_Runtime_Perfect_Hash_10) {
  const auto length{opaque(10)};
  sourcemeta::core::JSON::String left(length, 'x');
  sourcemeta::core::JSON::String right(length, 'x');
  const sourcemeta::core::PropertyHashJSON<sourcemeta::core::JSON::String>
      hasher;
  for (auto iteration : state) {
    const auto hash_left{hasher(left)};
    const auto hash_right{hasher(right)};
    assert(hasher.is_perfect(hash_left));
    assert(hasher.is_perfect(hash_right));
    bool result = hash_left == hash_right;
    assert(result);
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_String_Fast_Hash_10) {
  const auto length{opaque(10)};
  sourcemeta::core::JSON::String value(length, 'x');
  const sourcemeta::core::JSON document{std::move(value)};
  for (auto iteration : state) {
    sourcemeta::core::benchmark_do_not_optimize(document.fast_hash());
  }
}

BENCHMARK(JSON_String_Fast_Hash_100) {
  const auto length{opaque(100)};
  sourcemeta::core::JSON::String value(length, 'x');
  const sourcemeta::core::JSON document{std::move(value)};
  for (auto iteration : state) {
    sourcemeta::core::benchmark_do_not_optimize(document.fast_hash());
  }
}

BENCHMARK(JSON_String_Key_Hash_10) {
  const auto length{opaque(10)};
  sourcemeta::core::JSON::String value(length, 'x');
  const sourcemeta::core::PropertyHashJSON<sourcemeta::core::JSON::String>
      hasher;
  for (auto iteration : state) {
    sourcemeta::core::benchmark_do_not_optimize(hasher(value));
  }
}

BENCHMARK(JSON_String_Key_Hash_100) {
  const auto length{opaque(100)};
  sourcemeta::core::JSON::String value(length, 'x');
  const sourcemeta::core::PropertyHashJSON<sourcemeta::core::JSON::String>
      hasher;
  for (auto iteration : state) {
    sourcemeta::core::benchmark_do_not_optimize(hasher(value));
  }
}

BENCHMARK(JSON_Object_Defines_Miss_Same_Length) {
  auto document{sourcemeta::core::JSON::make_object()};
  document.assign("abcdefg", sourcemeta::core::JSON{1});
  document.assign("abcdefgh", sourcemeta::core::JSON{2});
  document.assign("abcdefghi", sourcemeta::core::JSON{3});
  const sourcemeta::core::PropertyHashJSON<sourcemeta::core::JSON::String>
      hasher;
  const auto &object{document.as_object()};
  const sourcemeta::core::JSON::String key{"foobarbaz"};
  const auto key_hash{hasher(key)};
  for (auto iteration : state) {
    auto result = object.defines(key, key_hash);
    assert(!result);
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_Object_Defines_Miss_Same_Length_32) {
  // Every key of the object is the size of the one being looked for, so the
  // size alone cannot settle the miss and the scan has to reach the last entry
  const auto property_count{opaque(32)};
  auto document{sourcemeta::core::JSON::make_object()};
  for (std::size_t index = 0; index < property_count; index++) {
    document.assign("key" + std::to_string(index + 1000),
                    sourcemeta::core::JSON{1});
  }

  const sourcemeta::core::PropertyHashJSON<sourcemeta::core::JSON::String>
      hasher;
  const auto &object{document.as_object()};
  const sourcemeta::core::JSON::String key{"missing"};
  const auto key_hash{hasher(key)};
  for (auto iteration : state) {
    auto result = object.defines(key, key_hash);
    assert(!result);
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_Object_Defines_Miss_Same_Length_128) {
  const auto property_count{opaque(128)};
  auto document{sourcemeta::core::JSON::make_object()};
  for (std::size_t index = 0; index < property_count; index++) {
    document.assign("key" + std::to_string(index + 1000),
                    sourcemeta::core::JSON{1});
  }

  const sourcemeta::core::PropertyHashJSON<sourcemeta::core::JSON::String>
      hasher;
  const auto &object{document.as_object()};
  const sourcemeta::core::JSON::String key{"missing"};
  const auto key_hash{hasher(key)};
  for (auto iteration : state) {
    auto result = object.defines(key, key_hash);
    assert(!result);
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_Object_Defines_Miss_Too_Small) {
  auto document{sourcemeta::core::JSON::make_object()};
  document.assign("abcdefg", sourcemeta::core::JSON{1});
  document.assign("abcdefgh", sourcemeta::core::JSON{2});
  document.assign("abcdefghi", sourcemeta::core::JSON{3});
  const sourcemeta::core::PropertyHashJSON<sourcemeta::core::JSON::String>
      hasher;
  const auto &object{document.as_object()};
  const sourcemeta::core::JSON::String key{"foo"};
  const auto key_hash{hasher(key)};
  for (auto iteration : state) {
    auto result = object.defines(key, key_hash);
    assert(!result);
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_Object_Defines_Miss_Too_Large) {
  auto document{sourcemeta::core::JSON::make_object()};
  document.assign("abcdefg", sourcemeta::core::JSON{1});
  document.assign("abcdefgh", sourcemeta::core::JSON{2});
  document.assign("abcdefghi", sourcemeta::core::JSON{3});
  const sourcemeta::core::PropertyHashJSON<sourcemeta::core::JSON::String>
      hasher;
  const auto &object{document.as_object()};
  const sourcemeta::core::JSON::String key{"toolargestring"};
  const auto key_hash{hasher(key)};
  for (auto iteration : state) {
    auto result = object.defines(key, key_hash);
    assert(!result);
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_From_String_Copy) {
  const sourcemeta::core::JSON::String value(48, 'x');
  for (auto iteration : state) {
    sourcemeta::core::JSON document{value};
    sourcemeta::core::benchmark_do_not_optimize(document);
  }
}

BENCHMARK(JSON_From_String_Temporary) {
  for (auto iteration : state) {
    sourcemeta::core::JSON document{sourcemeta::core::JSON::String(48, 'x')};
    sourcemeta::core::benchmark_do_not_optimize(document);
  }
}

BENCHMARK(JSON_Number_To_Double) {
  const std::string_view input{"-273.150123"};
  for (auto iteration : state) {
    auto result{sourcemeta::core::to_double(input)};
    assert(result.has_value());
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_Object_At_Last_Key_8) {
  const auto property_count{opaque(8)};
  auto document{sourcemeta::core::JSON::make_object()};
  sourcemeta::core::JSON::String last_key;
  for (std::size_t index = 0; index < property_count; index++) {
    last_key = "key" + std::to_string(index + 1000);
    document.assign(last_key, sourcemeta::core::JSON{1});
  }

  const sourcemeta::core::PropertyHashJSON<sourcemeta::core::JSON::String>
      hasher;
  const auto key_hash{hasher(last_key)};
  for (auto iteration : state) {
    auto &value{document.at(last_key, key_hash)};
    sourcemeta::core::benchmark_do_not_optimize(value);
  }
}

BENCHMARK(JSON_Object_At_Last_Key_32) {
  const auto property_count{opaque(32)};
  auto document{sourcemeta::core::JSON::make_object()};
  sourcemeta::core::JSON::String last_key;
  for (std::size_t index = 0; index < property_count; index++) {
    last_key = "key" + std::to_string(index + 1000);
    document.assign(last_key, sourcemeta::core::JSON{1});
  }

  const sourcemeta::core::PropertyHashJSON<sourcemeta::core::JSON::String>
      hasher;
  const auto key_hash{hasher(last_key)};
  for (auto iteration : state) {
    auto &value{document.at(last_key, key_hash)};
    sourcemeta::core::benchmark_do_not_optimize(value);
  }
}

BENCHMARK(JSON_Object_At_Last_Key_128) {
  const auto property_count{opaque(128)};
  auto document{sourcemeta::core::JSON::make_object()};
  sourcemeta::core::JSON::String last_key;
  for (std::size_t index = 0; index < property_count; index++) {
    last_key = "key" + std::to_string(index + 1000);
    document.assign(last_key, sourcemeta::core::JSON{1});
  }

  const sourcemeta::core::PropertyHashJSON<sourcemeta::core::JSON::String>
      hasher;
  const auto key_hash{hasher(last_key)};
  for (auto iteration : state) {
    auto &value{document.at(last_key, key_hash)};
    sourcemeta::core::benchmark_do_not_optimize(value);
  }
}

BENCHMARK(JSON_Object_At_Last_Key_512) {
  const auto property_count{opaque(512)};
  auto document{sourcemeta::core::JSON::make_object()};
  sourcemeta::core::JSON::String last_key;
  for (std::size_t index = 0; index < property_count; index++) {
    last_key = "key" + std::to_string(index + 1000);
    document.assign(last_key, sourcemeta::core::JSON{1});
  }

  const sourcemeta::core::PropertyHashJSON<sourcemeta::core::JSON::String>
      hasher;
  const auto key_hash{hasher(last_key)};
  for (auto iteration : state) {
    auto &value{document.at(last_key, key_hash)};
    sourcemeta::core::benchmark_do_not_optimize(value);
  }
}

BENCHMARK(JSON_Object_At_Only_Key_1) {
  // Real instance objects have a median width of one to three properties,
  // which the width-eight and wider benchmarks above do not cover
  auto document{sourcemeta::core::JSON::make_object()};
  document.assign("key1000", sourcemeta::core::JSON{1});

  const sourcemeta::core::PropertyHashJSON<sourcemeta::core::JSON::String>
      hasher;
  const sourcemeta::core::JSON::String key{"key1000"};
  const auto key_hash{hasher(key)};
  for (auto iteration : state) {
    auto &value{document.at(key, key_hash)};
    sourcemeta::core::benchmark_do_not_optimize(value);
  }
}

BENCHMARK(JSON_Object_At_Key_3) {
  auto document{sourcemeta::core::JSON::make_object()};
  document.assign("key1000", sourcemeta::core::JSON{1});
  document.assign("key1001", sourcemeta::core::JSON{2});
  document.assign("key1002", sourcemeta::core::JSON{3});

  const sourcemeta::core::PropertyHashJSON<sourcemeta::core::JSON::String>
      hasher;
  const sourcemeta::core::JSON::String key{"key1002"};
  const auto key_hash{hasher(key)};
  for (auto iteration : state) {
    auto &value{document.at(key, key_hash)};
    sourcemeta::core::benchmark_do_not_optimize(value);
  }
}

BENCHMARK(JSON_Object_At_First_Key_8) {
  // The counterpart of the last-key benchmarks above, i.e. a lookup the scan
  // settles on its first probe, so that a change trading the early exit for an
  // eagerly built index cannot pass unnoticed
  const auto property_count{opaque(8)};
  auto document{sourcemeta::core::JSON::make_object()};
  for (std::size_t index = 0; index < property_count; index++) {
    document.assign("key" + std::to_string(index + 1000),
                    sourcemeta::core::JSON{1});
  }

  const sourcemeta::core::PropertyHashJSON<sourcemeta::core::JSON::String>
      hasher;
  const sourcemeta::core::JSON::String first_key{"key1000"};
  const auto key_hash{hasher(first_key)};
  for (auto iteration : state) {
    auto &value{document.at(first_key, key_hash)};
    sourcemeta::core::benchmark_do_not_optimize(value);
  }
}

BENCHMARK(JSON_Object_At_First_Key_32) {
  const auto property_count{opaque(32)};
  auto document{sourcemeta::core::JSON::make_object()};
  for (std::size_t index = 0; index < property_count; index++) {
    document.assign("key" + std::to_string(index + 1000),
                    sourcemeta::core::JSON{1});
  }

  const sourcemeta::core::PropertyHashJSON<sourcemeta::core::JSON::String>
      hasher;
  const sourcemeta::core::JSON::String first_key{"key1000"};
  const auto key_hash{hasher(first_key)};
  for (auto iteration : state) {
    auto &value{document.at(first_key, key_hash)};
    sourcemeta::core::benchmark_do_not_optimize(value);
  }
}

BENCHMARK(JSON_Object_At_First_Key_128) {
  const auto property_count{opaque(128)};
  auto document{sourcemeta::core::JSON::make_object()};
  for (std::size_t index = 0; index < property_count; index++) {
    document.assign("key" + std::to_string(index + 1000),
                    sourcemeta::core::JSON{1});
  }

  const sourcemeta::core::PropertyHashJSON<sourcemeta::core::JSON::String>
      hasher;
  const sourcemeta::core::JSON::String first_key{"key1000"};
  const auto key_hash{hasher(first_key)};
  for (auto iteration : state) {
    auto &value{document.at(first_key, key_hash)};
    sourcemeta::core::benchmark_do_not_optimize(value);
  }
}

BENCHMARK(JSON_Object_At_First_Key_512) {
  const auto property_count{opaque(512)};
  auto document{sourcemeta::core::JSON::make_object()};
  for (std::size_t index = 0; index < property_count; index++) {
    document.assign("key" + std::to_string(index + 1000),
                    sourcemeta::core::JSON{1});
  }

  const sourcemeta::core::PropertyHashJSON<sourcemeta::core::JSON::String>
      hasher;
  const sourcemeta::core::JSON::String first_key{"key1000"};
  const auto key_hash{hasher(first_key)};
  for (auto iteration : state) {
    auto &value{document.at(first_key, key_hash)};
    sourcemeta::core::benchmark_do_not_optimize(value);
  }
}

BENCHMARK(JSON_Object_Iterate_32) {
  // The memory traffic a lookup cannot avoid, i.e. reading the key size and
  // the hash of every entry without comparing either against anything, which
  // is the floor the last-key benchmarks above are measured against
  const auto property_count{opaque(32)};
  auto document{sourcemeta::core::JSON::make_object()};
  for (std::size_t index = 0; index < property_count; index++) {
    document.assign("key" + std::to_string(index + 1000),
                    sourcemeta::core::JSON{1});
  }

  const auto &object{document.as_object()};
  for (auto iteration : state) {
    auto total{static_cast<std::uint64_t>(0)};
    for (const auto &entry : object) {
      total += entry.first.size() + static_cast<std::uint64_t>(entry.hash.a);
    }

    sourcemeta::core::benchmark_do_not_optimize(total);
  }
}

BENCHMARK(JSON_Object_Iterate_128) {
  const auto property_count{opaque(128)};
  auto document{sourcemeta::core::JSON::make_object()};
  for (std::size_t index = 0; index < property_count; index++) {
    document.assign("key" + std::to_string(index + 1000),
                    sourcemeta::core::JSON{1});
  }

  const auto &object{document.as_object()};
  for (auto iteration : state) {
    auto total{static_cast<std::uint64_t>(0)};
    for (const auto &entry : object) {
      total += entry.first.size() + static_cast<std::uint64_t>(entry.hash.a);
    }

    sourcemeta::core::benchmark_do_not_optimize(total);
  }
}

BENCHMARK(JSON_Object_Defines_All_Present_K2_W8) {
  // The shape of a required-properties check, i.e. one scan of the object for
  // every key being looked for. The keys are spread evenly across the object
  // so that the average scan reaches halfway into it
  const auto property_count{opaque(8)};
  const auto key_count{opaque(2)};
  auto document{sourcemeta::core::JSON::make_object()};
  for (std::size_t index = 0; index < property_count; index++) {
    document.assign("key" + std::to_string(index + 1000),
                    sourcemeta::core::JSON{1});
  }

  const sourcemeta::core::PropertyHashJSON<sourcemeta::core::JSON::String>
      hasher;
  std::vector<std::pair<sourcemeta::core::JSON::String,
                        sourcemeta::core::JSON::Object::hash_type>>
      keys;
  keys.reserve(key_count);
  for (std::size_t index = 0; index < key_count; index++) {
    auto key{"key" +
             std::to_string(1000 + ((index * property_count) / key_count))};
    const auto key_hash{hasher(key)};
    keys.emplace_back(std::move(key), key_hash);
  }

  const auto &object{document.as_object()};
  for (auto iteration : state) {
    auto matches{static_cast<std::size_t>(0)};
    for (const auto &entry : keys) {
      if (object.defines(entry.first, entry.second)) {
        matches += 1;
      }
    }

    assert(matches == key_count);
    sourcemeta::core::benchmark_do_not_optimize(matches);
  }
}

BENCHMARK(JSON_Object_Defines_All_Present_K8_W32) {
  const auto property_count{opaque(32)};
  const auto key_count{opaque(8)};
  auto document{sourcemeta::core::JSON::make_object()};
  for (std::size_t index = 0; index < property_count; index++) {
    document.assign("key" + std::to_string(index + 1000),
                    sourcemeta::core::JSON{1});
  }

  const sourcemeta::core::PropertyHashJSON<sourcemeta::core::JSON::String>
      hasher;
  std::vector<std::pair<sourcemeta::core::JSON::String,
                        sourcemeta::core::JSON::Object::hash_type>>
      keys;
  keys.reserve(key_count);
  for (std::size_t index = 0; index < key_count; index++) {
    auto key{"key" +
             std::to_string(1000 + ((index * property_count) / key_count))};
    const auto key_hash{hasher(key)};
    keys.emplace_back(std::move(key), key_hash);
  }

  const auto &object{document.as_object()};
  for (auto iteration : state) {
    auto matches{static_cast<std::size_t>(0)};
    for (const auto &entry : keys) {
      if (object.defines(entry.first, entry.second)) {
        matches += 1;
      }
    }

    assert(matches == key_count);
    sourcemeta::core::benchmark_do_not_optimize(matches);
  }
}

BENCHMARK(JSON_Object_Defines_All_Present_K8_W128) {
  const auto property_count{opaque(128)};
  const auto key_count{opaque(8)};
  auto document{sourcemeta::core::JSON::make_object()};
  for (std::size_t index = 0; index < property_count; index++) {
    document.assign("key" + std::to_string(index + 1000),
                    sourcemeta::core::JSON{1});
  }

  const sourcemeta::core::PropertyHashJSON<sourcemeta::core::JSON::String>
      hasher;
  std::vector<std::pair<sourcemeta::core::JSON::String,
                        sourcemeta::core::JSON::Object::hash_type>>
      keys;
  keys.reserve(key_count);
  for (std::size_t index = 0; index < key_count; index++) {
    auto key{"key" +
             std::to_string(1000 + ((index * property_count) / key_count))};
    const auto key_hash{hasher(key)};
    keys.emplace_back(std::move(key), key_hash);
  }

  const auto &object{document.as_object()};
  for (auto iteration : state) {
    auto matches{static_cast<std::size_t>(0)};
    for (const auto &entry : keys) {
      if (object.defines(entry.first, entry.second)) {
        matches += 1;
      }
    }

    assert(matches == key_count);
    sourcemeta::core::benchmark_do_not_optimize(matches);
  }
}

BENCHMARK(JSON_Object_Defines_All_Present_K32_W128) {
  const auto property_count{opaque(128)};
  const auto key_count{opaque(32)};
  auto document{sourcemeta::core::JSON::make_object()};
  for (std::size_t index = 0; index < property_count; index++) {
    document.assign("key" + std::to_string(index + 1000),
                    sourcemeta::core::JSON{1});
  }

  const sourcemeta::core::PropertyHashJSON<sourcemeta::core::JSON::String>
      hasher;
  std::vector<std::pair<sourcemeta::core::JSON::String,
                        sourcemeta::core::JSON::Object::hash_type>>
      keys;
  keys.reserve(key_count);
  for (std::size_t index = 0; index < key_count; index++) {
    auto key{"key" +
             std::to_string(1000 + ((index * property_count) / key_count))};
    const auto key_hash{hasher(key)};
    keys.emplace_back(std::move(key), key_hash);
  }

  const auto &object{document.as_object()};
  for (auto iteration : state) {
    auto matches{static_cast<std::size_t>(0)};
    for (const auto &entry : keys) {
      if (object.defines(entry.first, entry.second)) {
        matches += 1;
      }
    }

    assert(matches == key_count);
    sourcemeta::core::benchmark_do_not_optimize(matches);
  }
}

BENCHMARK(JSON_Object_Try_At_Sequential_NoHint_32) {
  // Looking up every key of the object in insertion order, restarting the scan
  // from the first entry every time, which is quadratic in the width
  const auto property_count{opaque(32)};
  auto document{sourcemeta::core::JSON::make_object()};
  for (std::size_t index = 0; index < property_count; index++) {
    document.assign("key" + std::to_string(index + 1000),
                    sourcemeta::core::JSON{1});
  }

  const sourcemeta::core::PropertyHashJSON<sourcemeta::core::JSON::String>
      hasher;
  std::vector<std::pair<sourcemeta::core::JSON::String,
                        sourcemeta::core::JSON::Object::hash_type>>
      keys;
  keys.reserve(property_count);
  for (std::size_t index = 0; index < property_count; index++) {
    auto key{"key" + std::to_string(index + 1000)};
    const auto key_hash{hasher(key)};
    keys.emplace_back(std::move(key), key_hash);
  }

  const auto &object{document.as_object()};
  for (auto iteration : state) {
    auto matches{static_cast<std::size_t>(0)};
    for (const auto &entry : keys) {
      if (object.try_at(entry.first, entry.second) != nullptr) {
        matches += 1;
      }
    }

    assert(matches == property_count);
    sourcemeta::core::benchmark_do_not_optimize(matches);
  }
}

BENCHMARK(JSON_Object_Try_At_Sequential_Hint_32) {
  // The same lookups as the benchmark above, carrying the scan offset across
  // them, so that every lookup hits on its first probe
  const auto property_count{opaque(32)};
  auto document{sourcemeta::core::JSON::make_object()};
  for (std::size_t index = 0; index < property_count; index++) {
    document.assign("key" + std::to_string(index + 1000),
                    sourcemeta::core::JSON{1});
  }

  const sourcemeta::core::PropertyHashJSON<sourcemeta::core::JSON::String>
      hasher;
  std::vector<std::pair<sourcemeta::core::JSON::String,
                        sourcemeta::core::JSON::Object::hash_type>>
      keys;
  keys.reserve(property_count);
  for (std::size_t index = 0; index < property_count; index++) {
    auto key{"key" + std::to_string(index + 1000)};
    const auto key_hash{hasher(key)};
    keys.emplace_back(std::move(key), key_hash);
  }

  const auto &object{document.as_object()};
  for (auto iteration : state) {
    sourcemeta::core::JSON::Object::size_type start{0};
    auto matches{static_cast<std::size_t>(0)};
    for (const auto &entry : keys) {
      if (object.try_at(entry.first, entry.second, start) != nullptr) {
        matches += 1;
      }
    }

    assert(matches == property_count);
    sourcemeta::core::benchmark_do_not_optimize(matches);
  }
}

BENCHMARK(JSON_Object_At_Key_Sorted_Order_32) {
  // The object lists its keys in reverse sorted order, as a consumer that
  // walks keys in sorted order has no say in the order the instance was
  // written in, so every lookup settles at the far end of the object
  const auto property_count{opaque(32)};
  auto document{sourcemeta::core::JSON::make_object()};
  for (std::size_t index = 0; index < property_count; index++) {
    document.assign("key" + std::to_string(1000 + property_count - index - 1),
                    sourcemeta::core::JSON{1});
  }

  const sourcemeta::core::PropertyHashJSON<sourcemeta::core::JSON::String>
      hasher;
  std::vector<std::pair<sourcemeta::core::JSON::String,
                        sourcemeta::core::JSON::Object::hash_type>>
      keys;
  keys.reserve(property_count);
  for (std::size_t index = 0; index < property_count; index++) {
    auto key{"key" + std::to_string(index + 1000)};
    const auto key_hash{hasher(key)};
    keys.emplace_back(std::move(key), key_hash);
  }

  const auto &object{document.as_object()};
  for (auto iteration : state) {
    for (const auto &entry : keys) {
      const auto &value{object.at(entry.first, entry.second)};
      sourcemeta::core::benchmark_do_not_optimize(value);
    }
  }
}

BENCHMARK(JSON_Object_Try_At_Sorted_Order_Hint_32) {
  // The same lookups as the benchmark above, carrying the scan offset across
  // them. The offset lands one past the previous hit, which on this object is
  // one past the entry the next lookup needs, so every lookup wraps the whole
  // object instead of stopping where the unhinted scan would
  const auto property_count{opaque(32)};
  auto document{sourcemeta::core::JSON::make_object()};
  for (std::size_t index = 0; index < property_count; index++) {
    document.assign("key" + std::to_string(1000 + property_count - index - 1),
                    sourcemeta::core::JSON{1});
  }

  const sourcemeta::core::PropertyHashJSON<sourcemeta::core::JSON::String>
      hasher;
  std::vector<std::pair<sourcemeta::core::JSON::String,
                        sourcemeta::core::JSON::Object::hash_type>>
      keys;
  keys.reserve(property_count);
  for (std::size_t index = 0; index < property_count; index++) {
    auto key{"key" + std::to_string(index + 1000)};
    const auto key_hash{hasher(key)};
    keys.emplace_back(std::move(key), key_hash);
  }

  const auto &object{document.as_object()};
  for (auto iteration : state) {
    sourcemeta::core::JSON::Object::size_type start{0};
    auto matches{static_cast<std::size_t>(0)};
    for (const auto &entry : keys) {
      if (object.try_at(entry.first, entry.second, start) != nullptr) {
        matches += 1;
      }
    }

    assert(matches == property_count);
    sourcemeta::core::benchmark_do_not_optimize(matches);
  }
}

BENCHMARK(JSON_Divisible_By_Decimal) {
  const auto value_1{
      sourcemeta::core::parse_json("123456789012345678901234567890")};
  const auto value_2{sourcemeta::core::parse_json("100.00")};
  const auto value_3{
      sourcemeta::core::parse_json("999999999999999999999999999999")};
  const auto value_4{sourcemeta::core::parse_json("1e309")};
  const auto divisor_1{sourcemeta::core::parse_json("10")};
  const auto divisor_2{sourcemeta::core::parse_json("0.01")};
  const auto divisor_3{sourcemeta::core::parse_json("3")};
  const auto divisor_4{sourcemeta::core::parse_json("1e100")};

  for (auto iteration : state) {
    sourcemeta::core::benchmark_do_not_optimize(
        value_1.divisible_by(divisor_1));
    sourcemeta::core::benchmark_do_not_optimize(
        value_2.divisible_by(divisor_2));
    sourcemeta::core::benchmark_do_not_optimize(
        value_3.divisible_by(divisor_3));
    sourcemeta::core::benchmark_do_not_optimize(
        value_4.divisible_by(divisor_4));
    sourcemeta::core::benchmark_do_not_optimize(
        value_1.divisible_by(divisor_3));
    sourcemeta::core::benchmark_do_not_optimize(
        value_2.divisible_by(divisor_1));
    sourcemeta::core::benchmark_do_not_optimize(
        value_3.divisible_by(divisor_2));
    sourcemeta::core::benchmark_do_not_optimize(
        value_4.divisible_by(divisor_1));
  }
}

BENCHMARK(JSON_PropertySet_Contains) {
  // A set large enough for the cost of walking it to show up, as the lookups
  // scan every entry that the hash does not rule out. The extension names at
  // the end are longer than a hash can capture, so the lookup over them has to
  // compare the names themselves rather than settling it on the hash alone
  sourcemeta::core::JSONPropertySet properties;
  properties.insert("x-amazon-apigateway-integration-request-templates");
  properties.insert("x-amazon-apigateway-integration-response-parameters");
  properties.insert("x-amazon-apigateway-integration-passthrough-behavior");
  properties.insert("$id");
  properties.insert("$ref");
  properties.insert("$schema");
  properties.insert("$comment");
  properties.insert("$defs");
  properties.insert("additionalProperties");
  properties.insert("allOf");
  properties.insert("anyOf");
  properties.insert("const");
  properties.insert("contains");
  properties.insert("default");
  properties.insert("dependentRequired");
  properties.insert("dependentSchemas");
  properties.insert("description");
  properties.insert("enum");
  properties.insert("examples");
  properties.insert("exclusiveMaximum");
  properties.insert("exclusiveMinimum");
  properties.insert("format");
  properties.insert("if");
  properties.insert("items");
  properties.insert("maxItems");
  properties.insert("maxLength");
  properties.insert("maximum");
  properties.insert("minItems");
  properties.insert("minLength");
  properties.insert("minimum");
  properties.insert("multipleOf");
  properties.insert("not");
  properties.insert("oneOf");
  properties.insert("pattern");
  properties.insert("properties");

  const sourcemeta::core::JSON::String hit{"format"};
  const sourcemeta::core::JSON::String miss{"createdAt"};
  const sourcemeta::core::JSON::String long_hit{
      "x-amazon-apigateway-integration-passthrough-behavior"};
  const auto hit_hash{sourcemeta::core::JSON::Object::hash(hit)};
  const auto miss_hash{sourcemeta::core::JSON::Object::hash(miss)};
  const auto long_hit_hash{sourcemeta::core::JSON::Object::hash(long_hit)};

  for (auto iteration : state) {
    sourcemeta::core::benchmark_do_not_optimize(
        properties.contains(hit, hit_hash));
    sourcemeta::core::benchmark_do_not_optimize(
        properties.contains(miss, miss_hash));
    sourcemeta::core::benchmark_do_not_optimize(
        properties.contains(long_hit, long_hit_hash));
  }
}

BENCHMARK(JSON_PropertySet_Filter_Object_Properties) {
  // The shape a schema evaluator takes: walk the properties of an instance and
  // check every one of them against a set, reusing the hash the object already
  // computed for its own entries
  sourcemeta::core::JSONPropertySet properties;
  properties.insert("id");
  properties.insert("name");
  properties.insert("email");
  properties.insert("createdAt");
  properties.insert("updatedAt");
  properties.insert("role");
  properties.insert("active");
  properties.insert("lastLoginAt");

  const auto document{sourcemeta::core::parse_json(R"JSON({
    "id": 42,
    "name": "John Doe",
    "email": "john@example.com",
    "createdAt": "2024-01-01T00:00:00Z",
    "updatedAt": "2024-06-01T00:00:00Z",
    "role": "admin",
    "active": true,
    "nickname": "johnny",
    "timezone": "Europe/Madrid",
    "preferences": { "theme": "dark" }
  })JSON")};
  const auto &object{document.as_object()};

  for (auto iteration : state) {
    auto matches{static_cast<std::size_t>(0)};
    for (const auto &entry : object) {
      if (properties.contains(entry.first, entry.hash)) {
        matches += 1;
      }
    }

    assert(matches == 7);
    sourcemeta::core::benchmark_do_not_optimize(matches);
  }
}

BENCHMARK(JSON_PropertySet_Insert) {
  for (auto iteration : state) {
    sourcemeta::core::JSONPropertySet properties;
    properties.insert("$id");
    properties.insert("$ref");
    properties.insert("$schema");
    properties.insert("$comment");
    properties.insert("$defs");
    properties.insert("additionalProperties");
    properties.insert("allOf");
    properties.insert("anyOf");
    properties.insert("const");
    properties.insert("contains");
    properties.insert("default");
    properties.insert("dependentRequired");
    properties.insert("dependentSchemas");
    properties.insert("description");
    properties.insert("enum");
    properties.insert("examples");
    assert(properties.size() == 16);
    sourcemeta::core::benchmark_do_not_optimize(properties);
  }
}

BENCHMARK(JSON_Stringify_Schema_Web_Of_Things) {
  const auto document{
      sourcemeta::core::parse_json(sourcemeta::core::read_file_to_string(
          std::filesystem::path{CURRENT_DIRECTORY} / "files" /
          "draft7_w3c_wot_td_v1_1.json"))};
  assert(document.is_object());
  std::ostringstream stream;
  for (auto iteration : state) {
    stream.str("");
    sourcemeta::core::stringify(document, stream);
    sourcemeta::core::benchmark_do_not_optimize(stream);
  }
}

BENCHMARK(JSON_Prettify_Schema_Web_Of_Things) {
  const auto document{
      sourcemeta::core::parse_json(sourcemeta::core::read_file_to_string(
          std::filesystem::path{CURRENT_DIRECTORY} / "files" /
          "draft7_w3c_wot_td_v1_1.json"))};
  assert(document.is_object());
  std::ostringstream stream;
  for (auto iteration : state) {
    stream.str("");
    sourcemeta::core::prettify(document, stream);
    sourcemeta::core::benchmark_do_not_optimize(stream);
  }
}

// Property lookup on an object whose keys are short enough to be hashed
// perfectly, which is the shape nearly every description is made of, so the
// lookup decides on the hash alone and never compares a key
BENCHMARK(JSON_Object_At_Perfect_Hash) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "type": "object",
    "title": "Example",
    "description": "An example",
    "additionalProperties": false,
    "required": [ "foo" ]
  })JSON")};
  assert(document.is_object());
  const sourcemeta::core::JSON::String key{"required"};

  for (auto iteration : state) {
    const auto &result{document.at(key)};
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_Object_Defines_Perfect_Hash) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "type": "object",
    "title": "Example",
    "description": "An example",
    "additionalProperties": false,
    "required": [ "foo" ]
  })JSON")};
  assert(document.is_object());
  const sourcemeta::core::JSON::String key{"additionalProperties"};

  for (auto iteration : state) {
    const auto result{document.defines(key)};
    assert(result);
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

BENCHMARK(JSON_Object_Defines_Missing_Perfect_Hash) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "type": "object",
    "title": "Example",
    "description": "An example",
    "additionalProperties": false,
    "required": [ "foo" ]
  })JSON")};
  assert(document.is_object());
  const sourcemeta::core::JSON::String key{"nowhere"};

  for (auto iteration : state) {
    const auto result{document.defines(key)};
    assert(!result);
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}

// A key past the length a perfect hash covers, so the lookup has to compare
// the key itself on every entry whose hash matches. This is the path that a
// change to the scan has to be judged against rather than the one above
BENCHMARK(JSON_Object_At_Long_Keys) {
  auto value{sourcemeta::core::JSON::make_object()};
  // The hash of a key this long is taken from its length, its first byte, its
  // last byte and the 31 bytes it opens with, so a byte past those and before
  // the last is what leaves the entries hashing alike
  for (std::size_t index = 0; index < opaque(8); index++) {
    sourcemeta::core::JSON::String key(40, 'x');
    key[32] = static_cast<char>('A' + index);
    value.assign(key, sourcemeta::core::JSON{static_cast<std::int64_t>(index)});
  }

  sourcemeta::core::JSON::String key(40, 'x');
  key[32] = 'H';
  const auto document{value};

  for (auto iteration : state) {
    const auto &result{document.at(key)};
    sourcemeta::core::benchmark_do_not_optimize(result);
  }
}
