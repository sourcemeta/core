# A comparison implemented outside the program under test, so that a runner
# broken enough to report success is still caught here
if(WIN32)
  set(SOURCEMETA_CORE_TEST_RUNNER powershell -ExecutionPolicy Bypass -File
    "${CMAKE_CURRENT_SOURCE_DIR}/runner.ps1")
else()
  set(SOURCEMETA_CORE_TEST_RUNNER "${CMAKE_CURRENT_SOURCE_DIR}/runner.sh")
endif()

# The script runner has no public headers, so it is exercised the same way the
# framework itself is: through its command line, against a golden diagnostic.
# Each case runs from the fixture directory so that the path a diagnostic names
# is the bare script name rather than wherever the checkout happens to live
sourcemeta_executable(NAMESPACE sourcemeta PROJECT core NAME clitest
  VARIANT stub SOURCES stub.cc)
target_link_libraries(sourcemeta_core_clitest_stub
  PRIVATE sourcemeta::core::options)
target_link_libraries(sourcemeta_core_clitest_stub
  PRIVATE sourcemeta::core::gzip)
target_link_libraries(sourcemeta_core_clitest_stub
  PRIVATE sourcemeta::core::io)
target_link_libraries(sourcemeta_core_clitest_stub
  PRIVATE sourcemeta::core::numeric)

macro(add_clitest_test name code)
  add_test(NAME core.clitest.${name} COMMAND ${SOURCEMETA_CORE_TEST_RUNNER}
    "$<TARGET_FILE:sourcemeta_core_clitest>" ${code}
    "${CMAKE_CURRENT_SOURCE_DIR}/${name}.txt"
    "${name}.clitest" --check)
  set_tests_properties(core.clitest.${name} PROPERTIES
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
endmacro()

# A case that runs its script rather than only checking it, against a program
# this project builds for the purpose so that no real tool has to be present
macro(add_clitest_run_test name code)
  add_test(NAME core.clitest.${name} COMMAND ${SOURCEMETA_CORE_TEST_RUNNER}
    "$<TARGET_FILE:sourcemeta_core_clitest>" ${code}
    "${CMAKE_CURRENT_SOURCE_DIR}/${name}.txt"
    "${name}.clitest" --binary "$<TARGET_FILE:sourcemeta_core_clitest_stub>")
  set_tests_properties(core.clitest.${name} PROPERTIES
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
endmacro()

add_clitest_test(argument_aliasing_is_not_an_assertion 1)
add_clitest_test(accepts_a_class_holding_an_escape 0)
add_clitest_test(accepts_a_binding_spelled_through_another 0)
add_clitest_test(accepts_a_literal_dollar_either_way 0)
add_clitest_test(accepts_a_destination_only_known_at_run_time 0)
add_clitest_test(accepts_a_traversal_past_an_escaped_dollar 0)
add_clitest_test(accepts_a_name_followed_by_punctuation 0)
add_clitest_test(accepts_a_name_holding_a_digit 0)
add_clitest_test(accepts_a_replacement_whose_marker_is_not_matching 0)
add_clitest_test(accepts_chains 0)
add_clitest_test(accepts_comments_and_blanks 0)
add_clitest_test(accepts_comparison 0)
add_clitest_test(accepts_parent_segments 0)
add_clitest_test(accepts_paths 0)
add_clitest_test(accepts_patterns 0)
add_clitest_test(accepts_quoting 0)
add_clitest_test(accepts_runtime_paths 0)
add_clitest_test(accepts_separator_runs_and_escapes 0)
add_clitest_test(accepts_the_sandbox_named_as_the_directory 0)
add_clitest_test(accepts_unusual_path_forms 0)
add_clitest_test(accepts_variables 0)
add_clitest_test(accepts_checksum_used_in_env_rebinding 0)
add_clitest_test(error_quote_left_open_after_an_escape 1)
add_clitest_test(body_is_not_an_expansion 1)
add_clitest_test(checksum_use_before_rebinding 1)
add_clitest_test(class_pattern_is_not_an_expansion 1)
add_clitest_test(drop_pattern_holds_a_variable 1)
add_clitest_test(error_trailing_quoted_escape 1)
add_clitest_test(error_write_missing_terminator 1)
add_clitest_test(filter_is_not_a_read 1)
add_clitest_test(pattern_holds_a_variable 1)
add_clitest_test(pattern_is_not_an_expansion 1)
add_clitest_test(problems_in_line_order 1)
add_clitest_test(rebound_checksum 1)
add_clitest_test(repeated_observation 1)
add_clitest_test(trailing_backslash 1)
add_clitest_test(unasserted_observation 1)
add_clitest_test(unbalanced_quote 1)
add_clitest_test(unexpanded_checksum 1)
add_clitest_test(unexpanded_checksum_after_env_unset 1)
add_clitest_test(unexpanded_checksum_after_env_set 1)
add_clitest_test(unread_compress 1)
add_clitest_test(unread_copy 1)
add_clitest_test(unread_after_a_checksum_rebinds 1)
add_clitest_test(unread_beside_a_runtime_traversal 1)
add_clitest_test(unread_beside_a_traversal 1)
add_clitest_test(unread_copy_cycle 1)
add_clitest_test(unread_copy_self_cycle 1)
add_clitest_test(unread_escaped_dollar 1)
add_clitest_test(unread_extract 1)
add_clitest_test(unread_runtime_copy_cycle 1)
add_clitest_test(unread_runtime_destination 1)
add_clitest_test(unread_stat 1)
add_clitest_test(unread_through_a_binding_chain 1)
add_clitest_test(unread_through_a_stat 1)
add_clitest_test(unread_tree 1)
add_clitest_test(unterminated_body 1)
add_clitest_test(write_without_until 1)


add_clitest_run_test(accepts_negated_character_class 0)
add_clitest_run_test(accepts_runtime_artifacts 0)
add_clitest_run_test(error_bad_pattern 1)
add_clitest_run_test(error_drop_bad_pattern 1)
add_clitest_run_test(error_drop_exhausted 1)
add_clitest_run_test(error_replace_exhausted 1)
add_clitest_run_test(error_run_directory_keyword 1)
add_clitest_run_test(error_run_exit_keyword 1)
add_clitest_run_test(error_run_input_keyword 1)
add_clitest_run_test(error_silent_exit 1)
add_clitest_run_test(error_checksum_algorithm_is_not_sha256 1)
add_clitest_run_test(error_checksum_binding_preposition 1)
add_clitest_run_test(error_checksum_usage 1)
add_clitest_run_test(error_compare_missing_file 1)
add_clitest_run_test(error_compare_too_few_operands 1)
add_clitest_run_test(error_compare_usage 1)
add_clitest_run_test(error_compress_destination_preposition 1)
add_clitest_run_test(error_compress_format_is_not_gzip 1)
add_clitest_run_test(error_compress_usage 1)
add_clitest_run_test(error_copy_destination_preposition 1)
add_clitest_run_test(error_copy_usage 1)
add_clitest_run_test(error_drop_subject_is_not_lines 1)
add_clitest_run_test(error_drop_target_preposition 1)
add_clitest_run_test(error_drop_too_few_operands 1)
add_clitest_run_test(error_drop_usage 1)
add_clitest_run_test(error_env_usage 1)
add_clitest_run_test(error_env_unset_usage 1)
add_clitest_run_test(error_env_old_syntax 1)
add_clitest_run_test(error_env_unset_reserved 1)
add_clitest_run_test(error_env_unset_expansion 1)
add_clitest_run_test(error_extract_destination_preposition 1)
add_clitest_run_test(error_extract_source_preposition 1)
add_clitest_run_test(error_extract_stream_is_not_stdout 1)
add_clitest_run_test(error_extract_usage 1)
add_clitest_run_test(error_make_directory_usage 1)
add_clitest_run_test(error_make_too_many_operands 1)
add_clitest_run_test(error_not_an_exit_code 1)
add_clitest_run_test(error_remove_usage 1)
add_clitest_run_test(error_replace_matching_replacement_preposition 1)
add_clitest_run_test(error_replace_matching_target_preposition 1)
add_clitest_run_test(error_replace_six_operands_without_matching 1)
add_clitest_run_test(error_replace_target_preposition 1)
add_clitest_run_test(error_replace_usage 1)
add_clitest_run_test(error_reserved_checksum_name 1)
add_clitest_run_test(error_reserved_environment_name 1)
add_clitest_run_test(error_reserved_sandbox_uri_name 1)
add_clitest_run_test(error_run_bad_trailer 1)
add_clitest_run_test(error_run_too_few_operands 1)
add_clitest_run_test(error_sort_usage 1)
add_clitest_run_test(error_stat_destination_preposition 1)
add_clitest_run_test(error_stat_field_is_not_mtime 1)
add_clitest_run_test(error_stat_usage 1)
add_clitest_run_test(error_tree_destination_preposition 1)
add_clitest_run_test(error_tree_usage 1)
add_clitest_run_test(error_replace_in_a_directory 1)
add_clitest_run_test(error_multiple_undefined_variables 1)
add_clitest_run_test(error_undefined_variable 1)
add_clitest_run_test(error_unknown_command 1)
add_clitest_run_test(run_arguments_are_expanded 0)
add_clitest_run_test(run_braces_are_literal 0)
add_clitest_run_test(run_carriage_return_script 0)
add_clitest_run_test(run_carriage_returns_are_normalised 0)
add_clitest_run_test(run_checksum 0)
add_clitest_run_test(run_compare_failure_shows_a_diff 1)
add_clitest_run_test(run_compress_and_remove 0)
add_clitest_run_test(run_compress_roundtrip 0)
add_clitest_run_test(run_copy_and_tree 0)
add_clitest_run_test(run_copy_chain_into_extraction 0)
add_clitest_run_test(run_copy_cycle_with_comparison 0)
add_clitest_run_test(run_copy_from_runtime_path 0)
add_clitest_run_test(run_copy_overwrites 0)
add_clitest_run_test(run_copy_through_trailing_escaped_dollar 0)
add_clitest_run_test(run_cores 0)
add_clitest_run_test(run_drop_all_lines 0)
add_clitest_run_test(run_drop_lines_containing 0)
add_clitest_run_test(run_empty_stream_is_absent 0)
add_clitest_run_test(run_escapes_inside_quotes 0)
add_clitest_run_test(run_exit_code_mismatch 1)
add_clitest_run_test(run_expecting_a_variable 0)
add_clitest_run_test(run_exports_variables 0)
add_clitest_run_test(run_env_set_path 0)
add_clitest_run_test(run_env_unset_path 0)
add_clitest_run_test(run_env_unset_binding 0)
add_clitest_run_test(run_env_unset_missing 0)
add_clitest_run_test(run_env_set_after_unset 0)
add_clitest_run_test(run_env_empty_value 0)
if(WIN32)
  add_clitest_run_test(run_env_unset_path_windows_case 0)
endif()
add_clitest_run_test(run_extract_and_sort 0)
add_clitest_run_test(run_invalid_utf8_is_replaced 0)
add_clitest_run_test(run_observation_format 0)
add_clitest_run_test(run_one_trailing_terminator_is_dropped 0)
add_clitest_run_test(run_output_without_a_terminator 0)
add_clitest_run_test(run_remove_a_directory 0)
add_clitest_run_test(run_replace_and_drop 0)
add_clitest_run_test(run_sandbox_variables 0)
add_clitest_run_test(run_sort_empty_file 0)
add_clitest_run_test(run_sort_keeps_an_open_file_open 0)
add_clitest_run_test(run_standard_input 0)
add_clitest_run_test(run_stat_mtime 0)
add_clitest_run_test(run_stream_of_one_terminator_is_one_empty_line 0)
add_clitest_run_test(run_surrogate_utf8_is_replaced 0)
add_clitest_run_test(run_truncated_utf8_is_one_replacement 0)
add_clitest_run_test(run_well_formed_utf8_survives 0)
add_clitest_run_test(run_working_directory 0)
add_clitest_run_test(run_write_creates_parents 0)

# The reason the operating system gives for a failure is part of what gets
# reported, and Windows words it differently
if(NOT WIN32)
  add_clitest_run_test(error_copy_missing_file 1)
  add_clitest_run_test(error_remove_path_too_long 1)
  add_clitest_run_test(error_tree_missing_directory 1)
  add_clitest_run_test(error_stat_mtime_missing_file 1)
  add_clitest_run_test(error_signal_termination 1)
endif()

# CTest's libuv restores PATH on Windows. Run clitest itself through the DSL
# so the second runner starts without inheriting PATH.
add_test(NAME core.clitest.run_without_inherited_path COMMAND ${SOURCEMETA_CORE_TEST_RUNNER}
  "$<TARGET_FILE:sourcemeta_core_clitest>" 0
  "${CMAKE_CURRENT_SOURCE_DIR}/run_without_inherited_path.txt"
  "run_without_inherited_path.clitest"
  --binary "$<TARGET_FILE:sourcemeta_core_clitest>"
  --environment "STUB=$<TARGET_FILE:sourcemeta_core_clitest_stub>")
set_tests_properties(core.clitest.run_without_inherited_path PROPERTIES
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

# Bindings injected on the command line are ordinary ones, and reach the
# program that a script starts like any other
add_test(NAME core.clitest.injected_environment COMMAND ${SOURCEMETA_CORE_TEST_RUNNER}
  "$<TARGET_FILE:sourcemeta_core_clitest>" 0
  "${CMAKE_CURRENT_SOURCE_DIR}/injected_environment.txt"
  "injected_environment.clitest"
  --binary "$<TARGET_FILE:sourcemeta_core_clitest_stub>"
  --environment INJECTED=from-cmake)
set_tests_properties(core.clitest.injected_environment PROPERTIES
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

# A binding given no value binds an empty one, which is still a binding the
# script may read
add_test(NAME core.clitest.injected_environment_without_a_value COMMAND ${SOURCEMETA_CORE_TEST_RUNNER}
  "$<TARGET_FILE:sourcemeta_core_clitest>" 0
  "${CMAKE_CURRENT_SOURCE_DIR}/injected_environment_without_a_value.txt"
  "injected_environment_without_a_value.clitest"
  --binary "$<TARGET_FILE:sourcemeta_core_clitest_stub>"
  --environment INJECTED)
set_tests_properties(core.clitest.injected_environment_without_a_value PROPERTIES
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

# A value given no name binds nothing, and the runner stops rather than
# guessing which name was meant
add_test(NAME core.clitest.injected_environment_without_a_name COMMAND ${SOURCEMETA_CORE_TEST_RUNNER}
  "$<TARGET_FILE:sourcemeta_core_clitest>" 1
  "${CMAKE_CURRENT_SOURCE_DIR}/injected_environment_without_a_name.txt"
  "injected_environment_without_a_name.clitest"
  --binary "$<TARGET_FILE:sourcemeta_core_clitest_stub>"
  --environment "=orphan")
set_tests_properties(core.clitest.injected_environment_without_a_name PROPERTIES
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

# The runner reports a script it cannot read against the file rather than
# against a line, since there is no line to blame yet
add_test(NAME core.clitest.missing_script COMMAND ${SOURCEMETA_CORE_TEST_RUNNER}
  "$<TARGET_FILE:sourcemeta_core_clitest>" 1
  "${CMAKE_CURRENT_SOURCE_DIR}/missing_script.txt"
  "nonexistent.clitest" --check)
set_tests_properties(core.clitest.missing_script PROPERTIES
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

# A directory named where a script belongs is reported the same way, against
# the path rather than against a line
add_test(NAME core.clitest.directory_script COMMAND ${SOURCEMETA_CORE_TEST_RUNNER}
  "$<TARGET_FILE:sourcemeta_core_clitest>" 1
  "${CMAKE_CURRENT_SOURCE_DIR}/directory_script.txt"
  "." --check)
set_tests_properties(core.clitest.directory_script PROPERTIES
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

# A program that is nowhere on the path is reported where the script asks to
# run it, rather than as a failure of the run itself
add_test(NAME core.clitest.missing_program COMMAND ${SOURCEMETA_CORE_TEST_RUNNER}
  "$<TARGET_FILE:sourcemeta_core_clitest>" 1
  "${CMAKE_CURRENT_SOURCE_DIR}/missing_program.txt"
  "missing_program.clitest" --binary nonexistent-program)
set_tests_properties(core.clitest.missing_program PROPERTIES
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

# Running a script needs something to run, and saying so is more use than
# failing later on a program that was never named
add_test(NAME core.clitest.missing_binary COMMAND ${SOURCEMETA_CORE_TEST_RUNNER}
  "$<TARGET_FILE:sourcemeta_core_clitest>" 1
  "${CMAKE_CURRENT_SOURCE_DIR}/missing_binary.txt"
  "accepts_comparison.clitest")
set_tests_properties(core.clitest.missing_binary PROPERTIES
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

add_test(NAME core.clitest.no_script COMMAND ${SOURCEMETA_CORE_TEST_RUNNER}
  "$<TARGET_FILE:sourcemeta_core_clitest>" 1
  "${CMAKE_CURRENT_SOURCE_DIR}/no_script.txt")

# Several scripts at once are each judged and each reported, so that one failing
# early does not hide what the rest of them would have said
add_test(NAME core.clitest.many_scripts COMMAND ${SOURCEMETA_CORE_TEST_RUNNER}
  "$<TARGET_FILE:sourcemeta_core_clitest>" 1
  "${CMAKE_CURRENT_SOURCE_DIR}/many_scripts.txt"
  "accepts_comparison.clitest" "unread_tree.clitest" "accepts_paths.clitest"
  --check)
set_tests_properties(core.clitest.many_scripts PROPERTIES
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

add_test(NAME core.clitest.many_scripts_all_valid COMMAND ${SOURCEMETA_CORE_TEST_RUNNER}
  "$<TARGET_FILE:sourcemeta_core_clitest>" 0
  "${CMAKE_CURRENT_SOURCE_DIR}/many_scripts_all_valid.txt"
  "accepts_comparison.clitest" "accepts_paths.clitest" --check)
set_tests_properties(core.clitest.many_scripts_all_valid PROPERTIES
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

# Unsetting an injected variable in one script must not affect the next
add_test(NAME core.clitest.run_env_unset_path_isolation COMMAND ${SOURCEMETA_CORE_TEST_RUNNER}
  "$<TARGET_FILE:sourcemeta_core_clitest>" 0
  "${CMAKE_CURRENT_SOURCE_DIR}/run_env_unset_path_isolation.txt"
  "run_env_unset_path.clitest" "run_env_injected_path.clitest"
  --binary "$<TARGET_FILE:sourcemeta_core_clitest_stub>"
  --environment PATH=from-cmake)
set_tests_properties(core.clitest.run_env_unset_path_isolation PROPERTIES
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

# A binding given on the command line is known to the check, so a destination
# spelled through one is not left until the script runs
add_test(NAME core.clitest.injected_binding_is_known COMMAND ${SOURCEMETA_CORE_TEST_RUNNER}
  "$<TARGET_FILE:sourcemeta_core_clitest>" 1
  "${CMAKE_CURRENT_SOURCE_DIR}/injected_binding_is_known.txt"
  "injected_binding_is_known.clitest" --check --environment OUT=result.txt)
set_tests_properties(core.clitest.injected_binding_is_known PROPERTIES
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

# The language has no home outside this program, so asking for help prints it
add_test(NAME core.clitest.help COMMAND ${SOURCEMETA_CORE_TEST_RUNNER}
  "$<TARGET_FILE:sourcemeta_core_clitest>" 0
  "${CMAKE_CURRENT_SOURCE_DIR}/help.txt" --help)
set_tests_properties(core.clitest.help PROPERTIES
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

# These scripts use clitest itself as the program under test, asserting the
# complete TAP output of a nested invocation.
add_test(NAME core.clitest.error_filesystem_directory COMMAND ${SOURCEMETA_CORE_TEST_RUNNER}
  "$<TARGET_FILE:sourcemeta_core_clitest>" 0
  "${CMAKE_CURRENT_SOURCE_DIR}/error_filesystem_directory.txt"
  "error_filesystem_directory.clitest" --binary "$<TARGET_FILE:sourcemeta_core_clitest>"
  --environment "STUB=$<TARGET_FILE:sourcemeta_core_clitest_stub>")
set_tests_properties(core.clitest.error_filesystem_directory PROPERTIES
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

# The preparation scripts create fixtures that cannot be represented in the DSL.
if(WIN32)
  set(SOURCEMETA_CORE_TEST_BEFORE -Before)
  set(SOURCEMETA_CORE_TEST_BEFORE_EXTENSION ps1)
else()
  set(SOURCEMETA_CORE_TEST_BEFORE --before)
  set(SOURCEMETA_CORE_TEST_BEFORE_EXTENSION sh)

  add_test(NAME core.clitest.error_filesystem_status COMMAND ${SOURCEMETA_CORE_TEST_RUNNER}
    --before "${CMAKE_CURRENT_SOURCE_DIR}/error_filesystem_status_before.sh"
    "$<TARGET_FILE:sourcemeta_core_clitest>" 0
    "${CMAKE_CURRENT_SOURCE_DIR}/error_filesystem_status.txt"
    "error_filesystem_status.clitest" --binary "$<TARGET_FILE:sourcemeta_core_clitest>")
  set_tests_properties(core.clitest.error_filesystem_status PROPERTIES
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
endif()

add_test(NAME core.clitest.error_unreadable_script COMMAND ${SOURCEMETA_CORE_TEST_RUNNER}
  ${SOURCEMETA_CORE_TEST_BEFORE} "${CMAKE_CURRENT_SOURCE_DIR}/error_unreadable_script_before.${SOURCEMETA_CORE_TEST_BEFORE_EXTENSION}"
  "$<TARGET_FILE:sourcemeta_core_clitest>" 0
  "${CMAKE_CURRENT_SOURCE_DIR}/error_unreadable_script.txt"
  "error_unreadable_script.clitest" --binary "$<TARGET_FILE:sourcemeta_core_clitest>")
set_tests_properties(core.clitest.error_unreadable_script PROPERTIES
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

add_test(NAME core.clitest.error_unreadable_operand COMMAND ${SOURCEMETA_CORE_TEST_RUNNER}
  ${SOURCEMETA_CORE_TEST_BEFORE} "${CMAKE_CURRENT_SOURCE_DIR}/error_unreadable_operand_before.${SOURCEMETA_CORE_TEST_BEFORE_EXTENSION}"
  "$<TARGET_FILE:sourcemeta_core_clitest>" 0
  "${CMAKE_CURRENT_SOURCE_DIR}/error_unreadable_operand.txt"
  "error_unreadable_operand.clitest" --binary "$<TARGET_FILE:sourcemeta_core_clitest>"
  --environment "STUB=$<TARGET_FILE:sourcemeta_core_clitest_stub>")
set_tests_properties(core.clitest.error_unreadable_operand PROPERTIES
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
