set(BENCHMARK_SOURCES)

if(SOURCEMETA_CORE_HTTP)
  list(APPEND BENCHMARK_SOURCES spec/http.cc)
endif()

if(SOURCEMETA_CORE_MCP)
  list(APPEND BENCHMARK_SOURCES spec/mcp.cc)
endif()

if(SOURCEMETA_CORE_REGEX)
  list(APPEND BENCHMARK_SOURCES spec/regex.cc)
endif()

if(SOURCEMETA_CORE_JSON)
  list(APPEND BENCHMARK_SOURCES spec/json.cc)
endif()

if(SOURCEMETA_CORE_JSONPOINTER)
  list(APPEND BENCHMARK_SOURCES spec/jsonpointer.cc)
endif()

if(SOURCEMETA_CORE_JSONSCHEMA)
  list(APPEND BENCHMARK_SOURCES spec/jsonschema.cc)
endif()

if(SOURCEMETA_CORE_OPENAPI)
  list(APPEND BENCHMARK_SOURCES spec/openapi.cc)
endif()

if(SOURCEMETA_CORE_JSONPATH)
  list(APPEND BENCHMARK_SOURCES spec/jsonpath.cc)
endif()

if(SOURCEMETA_CORE_URITEMPLATE)
  list(APPEND BENCHMARK_SOURCES spec/uritemplate.cc)
endif()

if(SOURCEMETA_CORE_JSONL)
  list(APPEND BENCHMARK_SOURCES spec/jsonl.cc)
endif()

if(SOURCEMETA_CORE_JSONLD)
  list(APPEND BENCHMARK_SOURCES spec/jsonld.cc)
endif()

if(SOURCEMETA_CORE_HTML)
  list(APPEND BENCHMARK_SOURCES spec/html.cc)
endif()

if(SOURCEMETA_CORE_MARKDOWN)
  list(APPEND BENCHMARK_SOURCES spec/markdown.cc)
endif()

if(SOURCEMETA_CORE_MUSTACHE)
  list(APPEND BENCHMARK_SOURCES spec/mustache.cc)
endif()

if(SOURCEMETA_CORE_YAML)
  list(APPEND BENCHMARK_SOURCES spec/yaml.cc)
endif()

if(SOURCEMETA_CORE_GZIP)
  list(APPEND BENCHMARK_SOURCES spec/gzip.cc)
endif()

if(SOURCEMETA_CORE_JOSE)
  list(APPEND BENCHMARK_SOURCES spec/jose.cc)
endif()

if(SOURCEMETA_CORE_CRYPTO)
  list(APPEND BENCHMARK_SOURCES spec/crypto.cc)
endif()

if(SOURCEMETA_CORE_EXTRA_METAPACK)
  list(APPEND BENCHMARK_SOURCES extra/metapack.cc)
endif()

if(BENCHMARK_SOURCES)
  sourcemeta_benchmark(NAMESPACE sourcemeta PROJECT core
    SOURCES ${BENCHMARK_SOURCES})
  target_compile_definitions(sourcemeta_core_benchmarks
    PRIVATE CURRENT_DIRECTORY="${CMAKE_CURRENT_SOURCE_DIR}")

  if(SOURCEMETA_CORE_HTTP)
    target_link_libraries(sourcemeta_core_benchmarks
      PRIVATE sourcemeta::core::http)
  endif()

  if(SOURCEMETA_CORE_MCP)
    target_link_libraries(sourcemeta_core_benchmarks
      PRIVATE sourcemeta::core::mcp)
  endif()

  if(SOURCEMETA_CORE_REGEX)
    target_link_libraries(sourcemeta_core_benchmarks
      PRIVATE sourcemeta::core::regex)
  endif()

  if(SOURCEMETA_CORE_JSON)
    target_link_libraries(sourcemeta_core_benchmarks
      PRIVATE sourcemeta::core::json sourcemeta::core::io)
  endif()

  if(SOURCEMETA_CORE_JSONPOINTER)
    target_link_libraries(sourcemeta_core_benchmarks
      PRIVATE sourcemeta::core::jsonpointer)
  endif()

  if(SOURCEMETA_CORE_JSONSCHEMA)
    target_link_libraries(sourcemeta_core_benchmarks
      PRIVATE sourcemeta::core::jsonschema sourcemeta::core::json
              sourcemeta::core::jsonpointer)
  endif()

  if(SOURCEMETA_CORE_OPENAPI)
    target_link_libraries(sourcemeta_core_benchmarks
      PRIVATE sourcemeta::core::openapi sourcemeta::core::jsonschema
              sourcemeta::core::json sourcemeta::core::jsonpointer)
  endif()

  if(SOURCEMETA_CORE_JSONPATH)
    target_link_libraries(sourcemeta_core_benchmarks
      PRIVATE sourcemeta::core::jsonpath sourcemeta::core::json
              sourcemeta::core::jsonpointer)
  endif()

  if(SOURCEMETA_CORE_YAML)
    target_link_libraries(sourcemeta_core_benchmarks
      PRIVATE sourcemeta::core::yaml sourcemeta::core::json)
  endif()

  if(SOURCEMETA_CORE_URITEMPLATE)
    target_link_libraries(sourcemeta_core_benchmarks
      PRIVATE sourcemeta::core::uritemplate)
  endif()

  if(SOURCEMETA_CORE_JSONL)
    target_link_libraries(sourcemeta_core_benchmarks
      PRIVATE sourcemeta::core::jsonl)
  endif()

  if(SOURCEMETA_CORE_JSONLD)
    target_link_libraries(sourcemeta_core_benchmarks
      PRIVATE sourcemeta::core::jsonld sourcemeta::core::json
              sourcemeta::core::jsonpointer)
  endif()

  if(SOURCEMETA_CORE_HTML)
    target_link_libraries(sourcemeta_core_benchmarks
      PRIVATE sourcemeta::core::html)
  endif()

  if(SOURCEMETA_CORE_MARKDOWN)
    target_link_libraries(sourcemeta_core_benchmarks
      PRIVATE sourcemeta::core::markdown)
  endif()

  if(SOURCEMETA_CORE_MUSTACHE)
    target_link_libraries(sourcemeta_core_benchmarks
      PRIVATE sourcemeta::core::mustache sourcemeta::core::json)
  endif()

  if(SOURCEMETA_CORE_GZIP)
    target_link_libraries(sourcemeta_core_benchmarks
      PRIVATE sourcemeta::core::gzip sourcemeta::core::io)
  endif()

  if(SOURCEMETA_CORE_JOSE)
    target_link_libraries(sourcemeta_core_benchmarks
      PRIVATE sourcemeta::core::jose sourcemeta::core::crypto
              sourcemeta::core::json)
  endif()

  if(SOURCEMETA_CORE_CRYPTO)
    target_link_libraries(sourcemeta_core_benchmarks
      PRIVATE sourcemeta::core::crypto sourcemeta::core::io)
  endif()

  if(SOURCEMETA_CORE_EXTRA_METAPACK)
    target_link_libraries(sourcemeta_core_benchmarks
      PRIVATE sourcemeta::core::metapack sourcemeta::core::json
              sourcemeta::core::io)
  endif()

  # A single run prints the human readable report and writes the JSON file, so
  # that recording results for later comparison costs nothing extra
  add_custom_target(benchmark
    COMMAND sourcemeta_core_benchmarks
      --output "${PROJECT_BINARY_DIR}/benchmark.json"
    DEPENDS sourcemeta_core_benchmarks
    COMMENT "Running benchmark...")
else()
  add_custom_target(benchmark VERBATIM
    COMMAND "${CMAKE_COMMAND}" -E echo "Nothing to benchmark"
    COMMAND "${CMAKE_COMMAND}" -E false)
endif()
