sourcemeta_test(NAMESPACE sourcemeta PROJECT core NAME email
  SOURCES email_test.cc idn_email_test.cc idn_email_uts46_test.cc
    mailto_iri_test.cc acct_iri_test.cc acct_uri_test.cc email_domain_test.cc
    html_email_test.cc)

target_link_libraries(sourcemeta_core_email_unit
  PRIVATE sourcemeta::core::email)
