sourcemeta_test(NAMESPACE sourcemeta PROJECT core NAME openapi
  SOURCES openapi_frame_test.cc openapi_version_test.cc
          openapi_format_3_0_test.cc
          openapi_format_3_1_test.cc
          openapi_format_3_2_test.cc
          openapi_bundle_limit_test.cc
          openapi_dependencies_test.cc
          openapi_dependencies_limit_test.cc)

target_link_libraries(sourcemeta_core_openapi_unit
  PRIVATE sourcemeta::core::openapi)
target_link_libraries(sourcemeta_core_openapi_unit
  PRIVATE sourcemeta::core::json)
target_link_libraries(sourcemeta_core_openapi_unit
  PRIVATE sourcemeta::core::jsonpointer)
target_link_libraries(sourcemeta_core_openapi_unit
  PRIVATE sourcemeta::core::jsonschema)

# Complete frame tests, expressed as JSON fixtures
sourcemeta_test(NAMESPACE sourcemeta PROJECT core NAME openapi_frame_suite
  SOURCES framesuite.cc)
target_compile_definitions(sourcemeta_core_openapi_frame_suite_unit
  PRIVATE FRAME_SUITE_PATH="${PROJECT_SOURCE_DIR}/test/spec/openapi/frame")
target_link_libraries(sourcemeta_core_openapi_frame_suite_unit
  PRIVATE sourcemeta::core::openapi)
target_link_libraries(sourcemeta_core_openapi_frame_suite_unit
  PRIVATE sourcemeta::core::json)

# Complete dependency tests, expressed as JSON fixtures
sourcemeta_test(NAMESPACE sourcemeta PROJECT core NAME openapi_dependencies_suite
  SOURCES dependenciessuite.cc)
target_compile_definitions(sourcemeta_core_openapi_dependencies_suite_unit
  PRIVATE DEPENDENCIES_SUITE_PATH="${PROJECT_SOURCE_DIR}/test/spec/openapi/dependencies")
target_link_libraries(sourcemeta_core_openapi_dependencies_suite_unit
  PRIVATE sourcemeta::core::openapi)
target_link_libraries(sourcemeta_core_openapi_dependencies_suite_unit
  PRIVATE sourcemeta::core::json)
target_link_libraries(sourcemeta_core_openapi_dependencies_suite_unit
  PRIVATE sourcemeta::core::jsonpointer)
target_link_libraries(sourcemeta_core_openapi_dependencies_suite_unit
  PRIVATE sourcemeta::core::jsonschema)

# Complete bundle tests, expressed as JSON fixtures
sourcemeta_test(NAMESPACE sourcemeta PROJECT core NAME openapi_bundle_suite
  SOURCES bundlesuite.cc)
target_compile_definitions(sourcemeta_core_openapi_bundle_suite_unit
  PRIVATE BUNDLE_SUITE_PATH="${PROJECT_SOURCE_DIR}/test/spec/openapi/bundle")
target_link_libraries(sourcemeta_core_openapi_bundle_suite_unit
  PRIVATE sourcemeta::core::openapi)
target_link_libraries(sourcemeta_core_openapi_bundle_suite_unit
  PRIVATE sourcemeta::core::json)

# The OpenAPI Initiative's own meta-schema fixtures, one corpus per revision
# See https://github.com/OAI/OpenAPI-Specification/tree/v3.1-dev/tests/schema
# and https://github.com/OAI/OpenAPI-Specification/tree/v3.2-dev/tests/schema
sourcemeta_test(NAMESPACE sourcemeta PROJECT core NAME openapi_suite
  SOURCES oaisuite.cc)
target_compile_definitions(sourcemeta_core_openapi_suite_unit
  PRIVATE OPENAPI_SUITE_PATH_3_1="${PROJECT_SOURCE_DIR}/vendor/openapi-test-suite-3-1/tests/schema")
target_compile_definitions(sourcemeta_core_openapi_suite_unit
  PRIVATE OPENAPI_SUITE_PATH_3_2="${PROJECT_SOURCE_DIR}/vendor/openapi-test-suite-3-2/tests/schema")
target_link_libraries(sourcemeta_core_openapi_suite_unit
  PRIVATE sourcemeta::core::openapi)
target_link_libraries(sourcemeta_core_openapi_suite_unit
  PRIVATE sourcemeta::core::json)
target_link_libraries(sourcemeta_core_openapi_suite_unit
  PRIVATE sourcemeta::core::yaml)
