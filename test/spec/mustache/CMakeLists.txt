sourcemeta_test(NAMESPACE sourcemeta PROJECT core NAME mustache
  SOURCES
    mustache_test.cc
    mustache_parse_test.cc
    mustache_parse_error_test.cc
    mustache_render_test.cc
    mustache_render_flat_test.cc
    mustache_features_test.cc)

target_link_libraries(sourcemeta_core_mustache_unit
  PRIVATE sourcemeta::core::mustache)
target_link_libraries(sourcemeta_core_mustache_unit
  PRIVATE sourcemeta::core::json)

# Mustache Specification
# See https://github.com/mustache/spec
sourcemeta_test(NAMESPACE sourcemeta PROJECT core NAME mustache_suite
  SOURCES mustache_suite.cc)
target_compile_definitions(sourcemeta_core_mustache_suite_unit
  PRIVATE MUSTACHE_SUITE_PATH="${PROJECT_SOURCE_DIR}/vendor/mustache-spec")
target_link_libraries(sourcemeta_core_mustache_suite_unit
  PRIVATE sourcemeta::core::mustache)
target_link_libraries(sourcemeta_core_mustache_suite_unit
  PRIVATE sourcemeta::core::json)
