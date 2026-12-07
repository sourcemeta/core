sourcemeta_test(NAMESPACE sourcemeta PROJECT core NAME text
  SOURCES text_static_string_test.cc
          text_to_title_case_test.cc text_to_lowercase_test.cc
          text_is_lowercase_test.cc
          text_is_alpha_test.cc text_is_digit_test.cc text_is_alphanum_test.cc
          text_is_punctuation_test.cc
          text_truncate_test.cc text_remove_suffix_ignore_case_test.cc
          text_equals_ignore_case_test.cc
          text_starts_with_ignore_case_test.cc
          text_unquote_test.cc
          text_less_ignore_case_test.cc
          text_trim_test.cc
  text_join_test.cc
  text_replace_test.cc text_take_until_test.cc text_split_once_test.cc
          text_rsplit_once_test.cc
          text_split_test.cc text_join_to_test.cc
          text_hex_to_bytes_test.cc text_bytes_to_hex_test.cc
          text_is_hex_digit_test.cc text_hex_digit_value_test.cc
          text_is_percent_triplet_test.cc
          text_strip_left_test.cc text_strip_right_test.cc
          text_pad_left_test.cc text_squeeze_test.cc
          text_digits_test.cc)

target_link_libraries(sourcemeta_core_text_unit
  PRIVATE sourcemeta::core::text)

# The standard library marks the traits of the non-standard character type the
# lowercase test covers as deprecated, and reports it from within its own
# header, where neither the pragma at the instantiation nor a suppression
# comment reaches it. ClangTidy parses with the error flag this project sets,
# which turns that report into a failure
if(SOURCEMETA_COMPILER_LLVM)
  set_source_files_properties(text_to_lowercase_test.cc
    PROPERTIES COMPILE_OPTIONS -Wno-deprecated-declarations)
endif()
