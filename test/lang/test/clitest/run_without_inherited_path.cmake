execute_process(
  COMMAND "${CMAKE_COMMAND}" -E env --unset=PATH "${DRIVER}"
    run_without_inherited_path.clitest --binary "${STUB}"
  RESULT_VARIABLE status OUTPUT_VARIABLE actual ERROR_VARIABLE errors)

file(READ "${CMAKE_CURRENT_LIST_DIR}/run_without_inherited_path.txt" expected)
string(REPLACE "\r\n" "\n" actual "${actual}")
string(REPLACE "\r\n" "\n" expected "${expected}")

if(NOT "${status}" STREQUAL "0" OR NOT "${errors}" STREQUAL "" OR
   NOT "${actual}" STREQUAL "${expected}")
  message(FATAL_ERROR "Exit: ${status}\nExpected:\n${expected}Actual:\n${actual}Errors:\n${errors}")
endif()
