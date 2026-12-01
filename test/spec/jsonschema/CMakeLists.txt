sourcemeta_test(NAMESPACE sourcemeta PROJECT core NAME jsonschema
  SOURCES
    jsonschema_reidentify_test.cc
    jsonschema_vocabulary_test.cc
    jsonschema_walker_2020_12_test.cc
    jsonschema_walker_2019_09_test.cc
    jsonschema_walker_draft7_test.cc
    jsonschema_walker_draft6_test.cc
    jsonschema_walker_draft4_test.cc
    jsonschema_walker_draft3_test.cc
    jsonschema_walker_draft2_test.cc
    jsonschema_walker_draft1_test.cc
    jsonschema_walker_draft0_test.cc
    jsonschema_walker_openapi_test.cc
    jsonschema_error_test.cc
    jsonschema_format_test.cc
    jsonschema_resolver_test.cc
    jsonschema_frame_test.cc
    jsonschema_frame_error_test.cc
    jsonschema_frame_limit_test.cc
    jsonschema_identifier_keyword_test.cc
    jsonschema_defines_keyword_test.cc
    jsonschema_bundle_limit_test.cc
    jsonschema_bundle_depth_test.cc
    jsonschema_dependencies_depth_test.cc
    jsonschema_dependencies_accounted_test.cc
    jsonschema_dependencies_limit_test.cc
    jsonschema_bundle_caller_errors_test.cc
    jsonschema_bundle_test.cc
    jsonschema_dependencies_caller_errors_test.cc
    jsonschema_dependencies_order_test.cc
    jsonschema_dependencies_walker_test.cc)

target_link_libraries(sourcemeta_core_jsonschema_unit
  PRIVATE sourcemeta::core::json)
target_link_libraries(sourcemeta_core_jsonschema_unit
  PRIVATE sourcemeta::core::jsonpointer)
target_link_libraries(sourcemeta_core_jsonschema_unit
  PRIVATE sourcemeta::core::jsonschema)
target_link_libraries(sourcemeta_core_jsonschema_unit
  PRIVATE sourcemeta::core::uri)

if(MSVC)
  target_compile_options(sourcemeta_core_jsonschema_unit PRIVATE /bigobj)
endif()

# JSON Schema Referencing Suite
# See https://github.com/python-jsonschema/referencing-suite
sourcemeta_test(NAMESPACE sourcemeta PROJECT core NAME jsonschema_referencing_suite
  SOURCES referencingsuite.cc)
target_compile_definitions(sourcemeta_core_jsonschema_referencing_suite_unit
  PRIVATE REFERENCING_SUITE_PATH="${PROJECT_SOURCE_DIR}/vendor/referencing-suite/tests")
target_link_libraries(sourcemeta_core_jsonschema_referencing_suite_unit PRIVATE sourcemeta::core::uri)
target_link_libraries(sourcemeta_core_jsonschema_referencing_suite_unit PRIVATE sourcemeta::core::json)
target_link_libraries(sourcemeta_core_jsonschema_referencing_suite_unit PRIVATE sourcemeta::core::jsonschema)
target_link_libraries(sourcemeta_core_jsonschema_referencing_suite_unit PRIVATE sourcemeta::core::jsonpointer)

# Complete frame tests, expressed as JSON fixtures
sourcemeta_test(NAMESPACE sourcemeta PROJECT core NAME jsonschema_frame_suite
  SOURCES framesuite.cc)
target_compile_definitions(sourcemeta_core_jsonschema_frame_suite_unit
  PRIVATE FRAME_SUITE_PATH="${PROJECT_SOURCE_DIR}/test/spec/jsonschema/frame")
target_link_libraries(sourcemeta_core_jsonschema_frame_suite_unit PRIVATE sourcemeta::core::json)
target_link_libraries(sourcemeta_core_jsonschema_frame_suite_unit PRIVATE sourcemeta::core::jsonpointer)
target_link_libraries(sourcemeta_core_jsonschema_frame_suite_unit PRIVATE sourcemeta::core::jsonschema)

# Complete bundling tests, expressed as JSON fixtures
sourcemeta_test(NAMESPACE sourcemeta PROJECT core NAME jsonschema_bundle_suite
  SOURCES bundlesuite.cc)
target_compile_definitions(sourcemeta_core_jsonschema_bundle_suite_unit
  PRIVATE BUNDLE_SUITE_PATH="${PROJECT_SOURCE_DIR}/test/spec/jsonschema/bundle")
target_link_libraries(sourcemeta_core_jsonschema_bundle_suite_unit PRIVATE sourcemeta::core::json)
target_link_libraries(sourcemeta_core_jsonschema_bundle_suite_unit PRIVATE sourcemeta::core::jsonpointer)
target_link_libraries(sourcemeta_core_jsonschema_bundle_suite_unit PRIVATE sourcemeta::core::jsonschema)

set_tests_properties(core.jsonschema_bundle_suite PROPERTIES TIMEOUT 60)

# Complete dependency analysis tests, expressed as JSON fixtures
sourcemeta_test(NAMESPACE sourcemeta PROJECT core NAME jsonschema_dependencies_suite
  SOURCES dependenciessuite.cc)
target_compile_definitions(sourcemeta_core_jsonschema_dependencies_suite_unit
  PRIVATE DEPENDENCIES_SUITE_PATH="${PROJECT_SOURCE_DIR}/test/spec/jsonschema/dependencies")
target_link_libraries(sourcemeta_core_jsonschema_dependencies_suite_unit PRIVATE sourcemeta::core::json)
target_link_libraries(sourcemeta_core_jsonschema_dependencies_suite_unit PRIVATE sourcemeta::core::jsonpointer)
target_link_libraries(sourcemeta_core_jsonschema_dependencies_suite_unit PRIVATE sourcemeta::core::jsonschema)

set_tests_properties(core.jsonschema_dependencies_suite PROPERTIES TIMEOUT 60)
