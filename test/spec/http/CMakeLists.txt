sourcemeta_test(NAMESPACE sourcemeta PROJECT core NAME http
  SOURCES http_status_test.cc http_make_problem_details_test.cc
          http_match_accept_test.cc http_match_accept_language_test.cc
          http_negotiate_encoding_test.cc http_from_date_test.cc
          http_format_link_test.cc http_field_list_contains_any_test.cc
          http_format_vary_test.cc http_expire_cookie_test.cc
          http_serialize_challenge_test.cc http_parse_challenges_test.cc
          http_serialize_cache_control_test.cc
          http_accept_includes_all_test.cc http_content_type_matches_test.cc
          http_method_test.cc http_status_from_code_test.cc
          http_is_status_code_test.cc
          http_is_status_line_test.cc http_accumulate_header_line_test.cc
          http_parse_headers_test.cc http_parse_request_line_and_headers_test.cc
          http_serialize_headers_test.cc
          http_header_find_test.cc http_error_test.cc
          http_is_traceparent_test.cc http_parse_traceparent_test.cc
          http_is_tracestate_test.cc http_parse_tracestate_test.cc
          http_traceparent_sampled_test.cc http_make_traceparent_test.cc
          http_continue_traceparent_test.cc
          http_is_baggage_value_test.cc http_is_baggage_test.cc
          http_parse_baggage_test.cc
          http_parse_baggage_properties_test.cc
          http_parse_bearer_test.cc http_cache_control_max_age_test.cc
          http_serialize_cookie_test.cc http_parse_cookies_test.cc
          http_cookie_values_test.cc
          http_cookie_valid_test.cc http_aws_sigv4_test.cc
          http_syntax_test.cc http_parse_media_type_test.cc
          http_match_media_range_test.cc
          http_system_request_test.cc)

target_link_libraries(sourcemeta_core_http_unit
  PRIVATE sourcemeta::core::http)
target_link_libraries(sourcemeta_core_http_unit
  PRIVATE sourcemeta::core::crypto)
target_link_libraries(sourcemeta_core_http_unit
  PRIVATE sourcemeta::core::time)

# Official AWS Signature Version 4 Test Suite
# See https://docs.aws.amazon.com/general/latest/gr/signature-v4-test-suite.html
sourcemeta_test(NAMESPACE sourcemeta PROJECT core NAME aws_sigv4_suite
  SOURCES aws_sigv4_suite_test.cc)
target_compile_definitions(sourcemeta_core_aws_sigv4_suite_unit
  PRIVATE AWS_SIGV4_TEST_SUITE_PATH="${PROJECT_SOURCE_DIR}/vendor/aws-sig-v4-test-suite/raw/aws-sig-v4-test-suite")
target_link_libraries(sourcemeta_core_aws_sigv4_suite_unit
  PRIVATE sourcemeta::core::http)
target_link_libraries(sourcemeta_core_aws_sigv4_suite_unit
  PRIVATE sourcemeta::core::crypto)
target_link_libraries(sourcemeta_core_aws_sigv4_suite_unit
  PRIVATE sourcemeta::core::io)
target_link_libraries(sourcemeta_core_aws_sigv4_suite_unit
  PRIVATE sourcemeta::core::text)

sourcemeta_test(NAMESPACE sourcemeta PROJECT core NAME http_request_suite
  SOURCES requestsuite.cc)
target_compile_definitions(sourcemeta_core_http_request_suite_unit
  PRIVATE REQUEST_SUITE_PATH="${PROJECT_SOURCE_DIR}/test/spec/http/request")
target_link_libraries(sourcemeta_core_http_request_suite_unit
  PRIVATE sourcemeta::core::http)
target_link_libraries(sourcemeta_core_http_request_suite_unit
  PRIVATE sourcemeta::core::json)
