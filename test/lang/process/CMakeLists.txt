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
  add_test(NAME core.process.generated_signal COMMAND
    "$<TARGET_FILE:sourcemeta_core_clitest>"
    "${CMAKE_CURRENT_SOURCE_DIR}/process_generated_signal.clitest"
    --binary "$<TARGET_FILE:sourcemeta_core_process_unit_resources_main>"
    --environment "HELPER=$<TARGET_FILE:sourcemeta_core_process_unit_capture_main>")
  add_test(NAME core.process.interrupted_poll COMMAND
    "$<TARGET_FILE:sourcemeta_core_clitest>"
    "${CMAKE_CURRENT_SOURCE_DIR}/process_interrupted_poll.clitest"
    --binary "$<TARGET_FILE:sourcemeta_core_process_unit_resources_main>"
    --environment "HELPER=$<TARGET_FILE:sourcemeta_core_process_unit_capture_main>")
  add_test(NAME core.process.interrupted_wait COMMAND
    "$<TARGET_FILE:sourcemeta_core_clitest>"
    "${CMAKE_CURRENT_SOURCE_DIR}/process_interrupted_wait.clitest"
    --binary "$<TARGET_FILE:sourcemeta_core_process_unit_resources_main>"
    --environment "HELPER=$<TARGET_FILE:sourcemeta_core_process_unit_capture_main>")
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

# Wrap Process rather than libc calls made by the test runner or sanitizer.
if(SOURCEMETA_OS_LINUX AND NOT BUILD_SHARED_LIBS AND
    (SOURCEMETA_COMPILER_GCC OR SOURCEMETA_COMPILER_LLVM))
  sourcemeta_test(NAMESPACE sourcemeta PROJECT core NAME process_faults
    SOURCES process_faults_test.cc)
  set(process_faults_object "${CMAKE_CURRENT_BINARY_DIR}/process_faults.o")
  add_custom_command(OUTPUT "${process_faults_object}"
    COMMAND "${CMAKE_LINKER}" -r
      --wrap=read --wrap=write --wrap=poll --wrap=fcntl
      --wrap=pthread_sigmask --wrap=sigpending
      --wrap=posix_spawn_file_actions_adddup2
      --wrap=posix_spawn_file_actions_addchdir_np
      --wrap=sysconf --wrap=getrlimit --wrap=readdir
      --whole-archive "$<TARGET_FILE:sourcemeta_core_process>" --no-whole-archive
      -o "${process_faults_object}"
    DEPENDS sourcemeta_core_process
    VERBATIM)
  set_source_files_properties("${process_faults_object}"
    PROPERTIES GENERATED TRUE EXTERNAL_OBJECT TRUE)
  # Link the wrapped object before the original archive to avoid duplicate symbols.
  target_sources(sourcemeta_core_process_faults_unit PRIVATE "${process_faults_object}")
  target_link_libraries(sourcemeta_core_process_faults_unit
    PRIVATE sourcemeta::core::process)
endif()
