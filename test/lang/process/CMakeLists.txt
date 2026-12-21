if(WIN32)
  add_test(NAME core.process.spawn.e2e
    COMMAND powershell -ExecutionPolicy Bypass -File
      "${CMAKE_CURRENT_SOURCE_DIR}/process_spawn_test.ps1"
      "$<TARGET_FILE:sourcemeta_core_process_unit_spawn_main>")
  sourcemeta_test(NAMESPACE sourcemeta PROJECT core NAME process
    SOURCES process_error_test.cc process_spawn_test_windows.cc
      process_spawn_and_capture_test.cc process_spawn_input_test.cc
      process_usage_test.cc process_descriptors_test.cc
      process_start_time_test.cc)
else()
  add_test(NAME core.process.spawn.e2e
    COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/process_spawn_test.sh"
      "$<TARGET_FILE:sourcemeta_core_process_unit_spawn_main>")
  sourcemeta_test(NAMESPACE sourcemeta PROJECT core NAME process
    SOURCES process_error_test.cc process_spawn_test_unix.cc
      process_spawn_and_capture_test.cc process_spawn_input_test.cc
      process_usage_test.cc process_descriptors_test.cc
      process_start_time_test.cc)

  # Changing descriptor limits or closing standard streams must not affect the
  # test runner, including its coverage runtime and diagnostic streams.
  sourcemeta_executable(NAMESPACE sourcemeta PROJECT core NAME process
    VARIANT unit_resources_main SOURCES process_resources_main.cc)
  target_link_libraries(sourcemeta_core_process_unit_resources_main
    PRIVATE sourcemeta::core::process)
  add_test(NAME core.process.resources COMMAND
    "$<TARGET_FILE:sourcemeta_core_clitest>"
    "${CMAKE_CURRENT_SOURCE_DIR}/process_resources.clitest"
    --binary "$<TARGET_FILE:sourcemeta_core_process_unit_resources_main>"
    --environment "HELPER=$<TARGET_FILE:sourcemeta_core_process_unit_capture_main>")
  set_tests_properties(core.process.resources PROPERTIES TIMEOUT 180)
endif()

target_link_libraries(sourcemeta_core_process_unit PRIVATE sourcemeta::core::process)

sourcemeta_executable(NAMESPACE sourcemeta PROJECT core NAME process
  VARIANT unit_spawn_main SOURCES process_spawn_main.cc)
target_link_libraries(sourcemeta_core_process_unit_spawn_main
  PRIVATE sourcemeta::core::process)

sourcemeta_executable(NAMESPACE sourcemeta PROJECT core NAME process
  VARIANT unit_capture_main SOURCES process_spawn_and_capture_main.cc)
target_link_libraries(sourcemeta_core_process_unit_capture_main
  PRIVATE sourcemeta::core::text)

add_dependencies(sourcemeta_core_process_unit
  sourcemeta_core_process_unit_capture_main)
target_compile_definitions(sourcemeta_core_process_unit
  PRIVATE HELPER_BINARY="$<TARGET_FILE:sourcemeta_core_process_unit_capture_main>")

# Only references from static objects pass through the linker's wrappers.
# Apply them to Process in a relocatable link, rather than to the executable:
# the test runner and the static sanitizer runtime must keep calling libc.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT BUILD_SHARED_LIBS
    AND CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang)$")
  sourcemeta_test(NAMESPACE sourcemeta PROJECT core NAME process_faults
    SOURCES process_faults_test.cc)
  set(process_faults_object "${CMAKE_CURRENT_BINARY_DIR}/process_faults.o")
  set(process_faults_wrap_options)
  foreach(symbol IN ITEMS read write poll waitpid fcntl pthread_sigmask sigpending
      posix_spawn_file_actions_adddup2 posix_spawn_file_actions_addchdir_np
      sysconf getrlimit readdir)
    list(APPEND process_faults_wrap_options "--wrap=${symbol}")
  endforeach()
  add_custom_command(OUTPUT "${process_faults_object}"
    COMMAND "${CMAKE_LINKER}" -r ${process_faults_wrap_options}
      --whole-archive "$<TARGET_FILE:sourcemeta_core_process>" --no-whole-archive
      -o "${process_faults_object}"
    DEPENDS sourcemeta_core_process
    VERBATIM)
  set_source_files_properties("${process_faults_object}"
    PROPERTIES GENERATED TRUE EXTERNAL_OBJECT TRUE)
  # Link the rewritten object first; the ordinary target provides the public
  # headers and transitive dependencies without extracting its original objects.
  target_sources(sourcemeta_core_process_faults_unit PRIVATE "${process_faults_object}")
  target_link_libraries(sourcemeta_core_process_faults_unit
    PRIVATE sourcemeta::core::process)
  set_tests_properties(core.process_faults PROPERTIES TIMEOUT 60)
endif()
