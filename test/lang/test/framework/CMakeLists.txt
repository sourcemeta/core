sourcemeta_executable(NAMESPACE sourcemeta PROJECT core NAME test
  VARIANT success SOURCES test_success.cc)
target_link_libraries(sourcemeta_core_test_success
  PRIVATE sourcemeta::core::test sourcemeta::core::test_main)

sourcemeta_executable(NAMESPACE sourcemeta PROJECT core NAME test
  VARIANT failure SOURCES test_failure.cc)
target_link_libraries(sourcemeta_core_test_failure
  PRIVATE sourcemeta::core::test sourcemeta::core::test_main)

sourcemeta_executable(NAMESPACE sourcemeta PROJECT core NAME test
  VARIANT diff SOURCES test_diff.cc)
target_link_libraries(sourcemeta_core_test_diff
  PRIVATE sourcemeta::core::test sourcemeta::core::test_main)

sourcemeta_executable(NAMESPACE sourcemeta PROJECT core NAME test
  VARIANT throw SOURCES test_throw.cc)
target_link_libraries(sourcemeta_core_test_throw
  PRIVATE sourcemeta::core::test sourcemeta::core::test_main)

sourcemeta_executable(NAMESPACE sourcemeta PROJECT core NAME test
  VARIANT filter SOURCES test_filter.cc)
target_link_libraries(sourcemeta_core_test_filter
  PRIVATE sourcemeta::core::test sourcemeta::core::test_main)

sourcemeta_executable(NAMESPACE sourcemeta PROJECT core NAME test
  VARIANT fixture SOURCES test_fixture.cc)
target_link_libraries(sourcemeta_core_test_fixture
  PRIVATE sourcemeta::core::test sourcemeta::core::test_main)

sourcemeta_executable(NAMESPACE sourcemeta PROJECT core NAME test
  VARIANT dynamic SOURCES test_dynamic.cc)
target_link_libraries(sourcemeta_core_test_dynamic
  PRIVATE sourcemeta::core::test sourcemeta::core::test_main)

sourcemeta_executable(NAMESPACE sourcemeta PROJECT core NAME test
  VARIANT empty SOURCES test_empty.cc)
target_link_libraries(sourcemeta_core_test_empty
  PRIVATE sourcemeta::core::test sourcemeta::core::test_main)

sourcemeta_executable(NAMESPACE sourcemeta PROJECT core NAME test
  VARIANT assertions SOURCES test_assertions.cc)
target_link_libraries(sourcemeta_core_test_assertions
  PRIVATE sourcemeta::core::test sourcemeta::core::test_main)

sourcemeta_executable(NAMESPACE sourcemeta PROJECT core NAME test
  VARIANT unknown SOURCES test_unknown.cc)
target_link_libraries(sourcemeta_core_test_unknown
  PRIVATE sourcemeta::core::test sourcemeta::core::test_main)

sourcemeta_executable(NAMESPACE sourcemeta PROJECT core NAME test
  VARIANT exceptions SOURCES test_exceptions.cc)
target_link_libraries(sourcemeta_core_test_exceptions
  PRIVATE sourcemeta::core::test sourcemeta::core::test_main)

sourcemeta_executable(NAMESPACE sourcemeta PROJECT core NAME test
  VARIANT unchecked SOURCES test_unchecked.cc)
target_link_libraries(sourcemeta_core_test_unchecked
  PRIVATE sourcemeta::core::test sourcemeta::core::test_main)

sourcemeta_executable(NAMESPACE sourcemeta PROJECT core NAME test
  VARIANT table SOURCES test_table.cc)
target_link_libraries(sourcemeta_core_test_table
  PRIVATE sourcemeta::core::test sourcemeta::core::test_main)

sourcemeta_executable(NAMESPACE sourcemeta PROJECT core NAME test
  VARIANT duplicate SOURCES test_duplicate.cc)
target_link_libraries(sourcemeta_core_test_duplicate
  PRIVATE sourcemeta::core::test sourcemeta::core::test_main)

# The framework's own command line is exercised through the script runner that
# this module ships, so the language is proven against the framework hosting it
macro(add_framework_test name binary)
  add_test(NAME core.test.${name} COMMAND
    "$<TARGET_FILE:sourcemeta_core_clitest>"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_${name}.clitest"
    --binary "$<TARGET_FILE:${binary}>")
endmacro()

add_framework_test(success sourcemeta_core_test_success)
add_framework_test(failure sourcemeta_core_test_failure)
add_framework_test(diff sourcemeta_core_test_diff)
add_framework_test(throw sourcemeta_core_test_throw)
add_framework_test(help sourcemeta_core_test_success)
add_framework_test(filter_prefix sourcemeta_core_test_filter)
add_framework_test(filter_short sourcemeta_core_test_filter)
add_framework_test(filter_none sourcemeta_core_test_filter)
add_framework_test(fixture sourcemeta_core_test_fixture)
add_framework_test(dynamic sourcemeta_core_test_dynamic)
add_framework_test(empty sourcemeta_core_test_empty)
add_framework_test(assertions sourcemeta_core_test_assertions)
add_framework_test(unknown sourcemeta_core_test_unknown)
add_framework_test(exceptions sourcemeta_core_test_exceptions)
add_framework_test(unchecked sourcemeta_core_test_unchecked)
add_framework_test(table sourcemeta_core_test_table)
add_framework_test(duplicate sourcemeta_core_test_duplicate)
add_framework_test(option sourcemeta_core_test_success)
