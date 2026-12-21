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
# Keep fault injection out of the ordinary process suite and its helpers.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT BUILD_SHARED_LIBS
    AND CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang)$")
  sourcemeta_test(NAMESPACE sourcemeta PROJECT core NAME process_faults
    SOURCES process_faults_test.cc)
  target_link_libraries(sourcemeta_core_process_faults_unit
    PRIVATE sourcemeta::core::process)
  # A statically linked ASan runtime also has its own libc calls wrapped,
  # entering instrumented test code before ASan has initialised its shadow.
  # Keep the runtime outside the wrap boundary, but Core itself static.
  if(SOURCEMETA_CORE_ADDRESS_SANITIZER AND CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    execute_process(COMMAND "${CMAKE_CXX_COMPILER}" -print-runtime-dir
      OUTPUT_VARIABLE asan_runtime_directory OUTPUT_STRIP_TRAILING_WHITESPACE
      COMMAND_ERROR_IS_FATAL ANY)
    # CMake can omit implicit compiler directories from BUILD_RPATH, but
    # the dynamic loader does not necessarily search the compiler runtime.
    target_link_options(sourcemeta_core_process_faults_unit PRIVATE
      -shared-libasan "LINKER:-rpath,${asan_runtime_directory}")
  endif()
  foreach(symbol IN ITEMS read write poll waitpid fcntl pthread_sigmask sigpending
      posix_spawn_file_actions_adddup2 posix_spawn_file_actions_addchdir_np
      sysconf getrlimit readdir)
    target_link_options(sourcemeta_core_process_faults_unit
      PRIVATE "LINKER:--wrap=${symbol}")
  endforeach()
  set_tests_properties(core.process_faults PROPERTIES TIMEOUT 60)
endif()
