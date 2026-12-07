#include <sourcemeta/core/json.h>
#include <sourcemeta/core/openapi.h>
#include <sourcemeta/core/test.h>

#include <optional> // std::optional

namespace {

auto version_of(const sourcemeta::core::JSON::String &version)
    -> std::optional<sourcemeta::core::OpenAPIVersion> {
  auto document{sourcemeta::core::JSON::make_object()};
  document.assign("openapi", sourcemeta::core::JSON{version});
  return sourcemeta::core::openapi_version(document);
}

} // namespace

TEST(patch_zero) {
  EXPECT_EQ(version_of("3.1.0").value(),
            sourcemeta::core::OpenAPIVersion::OPENAPI_3_1);
}

TEST(patch_one) {
  EXPECT_EQ(version_of("3.1.1").value(),
            sourcemeta::core::OpenAPIVersion::OPENAPI_3_1);
}

TEST(patch_two) {
  EXPECT_EQ(version_of("3.1.2").value(),
            sourcemeta::core::OpenAPIVersion::OPENAPI_3_1);
}

TEST(patch_multiple_digits) {
  EXPECT_EQ(version_of("3.1.10").value(),
            sourcemeta::core::OpenAPIVersion::OPENAPI_3_1);
}

TEST(patch_leading_zero) {
  EXPECT_EQ(version_of("3.1.01").value(),
            sourcemeta::core::OpenAPIVersion::OPENAPI_3_1);
}

TEST(pre_release_suffix) {
  EXPECT_EQ(version_of("3.1.0-rc0").value(),
            sourcemeta::core::OpenAPIVersion::OPENAPI_3_1);
}

TEST(pre_release_suffix_with_dots) {
  EXPECT_EQ(version_of("3.1.0-beta.1").value(),
            sourcemeta::core::OpenAPIVersion::OPENAPI_3_1);
}

TEST(no_patch_component) {
  EXPECT_FALSE(version_of("3.1").has_value());
}

TEST(empty_patch_component) {
  EXPECT_FALSE(version_of("3.1.").has_value());
}

TEST(empty_pre_release_suffix) {
  EXPECT_FALSE(version_of("3.1.0-").has_value());
}

TEST(pre_release_suffix_with_line_feed) {
  EXPECT_FALSE(version_of("3.1.0-rc\x0A"
                          "0")
                   .has_value());
}

TEST(pre_release_suffix_ending_in_line_feed) {
  EXPECT_FALSE(version_of("3.1.0-\x0A").has_value());
}

TEST(pre_release_suffix_with_carriage_return) {
  EXPECT_FALSE(version_of("3.1.0-rc\x0D"
                          "0")
                   .has_value());
}

TEST(pre_release_suffix_with_line_separator) {
  EXPECT_FALSE(version_of("3.1.0-rc\xE2\x80\xA8"
                          "0")
                   .has_value());
}

TEST(pre_release_suffix_with_paragraph_separator) {
  EXPECT_FALSE(version_of("3.1.0-rc\xE2\x80\xA9"
                          "0")
                   .has_value());
}

TEST(pre_release_suffix_with_horizontal_tab) {
  EXPECT_EQ(version_of("3.1.0-rc\x09"
                       "0")
                .value(),
            sourcemeta::core::OpenAPIVersion::OPENAPI_3_1);
}

TEST(pre_release_suffix_with_form_feed) {
  EXPECT_EQ(version_of("3.1.0-rc\x0C"
                       "0")
                .value(),
            sourcemeta::core::OpenAPIVersion::OPENAPI_3_1);
}

TEST(pre_release_suffix_with_next_line) {
  EXPECT_EQ(version_of("3.1.0-rc\xC2\x85"
                       "0")
                .value(),
            sourcemeta::core::OpenAPIVersion::OPENAPI_3_1);
}

TEST(non_numeric_patch_component) {
  EXPECT_FALSE(version_of("3.1.x").has_value());
}

TEST(fourth_version_component) {
  EXPECT_FALSE(version_of("3.1.0.0").has_value());
}

TEST(leading_whitespace) {
  EXPECT_FALSE(version_of(" 3.1.0").has_value());
}

TEST(trailing_whitespace) {
  EXPECT_FALSE(version_of("3.1.0 ").has_value());
}

TEST(unrelated_major_minor_prefix) {
  EXPECT_FALSE(version_of("13.1.0").has_value());
}

// Every release of 3.0 names the same fields and marks the same ones
// REQUIRED, so Section 4.1's "the `major`.`minor` portion of the version
// string [...] SHALL designate the OAS feature set" holds across all five
TEST(earliest_minor_every_patch_release) {
  for (const auto *const version :
       {"3.0.0", "3.0.1", "3.0.2", "3.0.3", "3.0.4"}) {
    EXPECT_EQ(version_of(version).value(),
              sourcemeta::core::OpenAPIVersion::OPENAPI_3_0);
  }
}

// A patch this module has never seen designates the same feature set, the
// patch component carrying no meaning of its own
TEST(earliest_minor_patch_beyond_the_released_ones) {
  EXPECT_EQ(version_of("3.0.9").value(),
            sourcemeta::core::OpenAPIVersion::OPENAPI_3_0);
  EXPECT_EQ(version_of("3.0.14").value(),
            sourcemeta::core::OpenAPIVersion::OPENAPI_3_0);
}

TEST(earliest_minor_with_a_pre_release_suffix) {
  EXPECT_EQ(version_of("3.0.0-rc1").value(),
            sourcemeta::core::OpenAPIVersion::OPENAPI_3_0);
}

// The minor is read as the digits between the dots, so a leading zero makes a
// different minor rather than the same one written another way
TEST(earliest_minor_written_with_a_leading_zero) {
  EXPECT_FALSE(version_of("3.00.0").has_value());
}

TEST(earliest_minor_with_no_patch_component) {
  EXPECT_FALSE(version_of("3.0").has_value());
}

TEST(name_of_the_earliest_minor) {
  EXPECT_EQ(sourcemeta::core::openapi_version_name(
                sourcemeta::core::OpenAPIVersion::OPENAPI_3_0),
            "3.0");
}

// The enumerators run in the order the revisions were published, which is what
// lets a guard say "from this revision onwards"
TEST(revisions_compare_in_the_order_they_were_published) {
  EXPECT_TRUE(sourcemeta::core::OpenAPIVersion::OPENAPI_3_0 <
              sourcemeta::core::OpenAPIVersion::OPENAPI_3_1);
  EXPECT_TRUE(sourcemeta::core::OpenAPIVersion::OPENAPI_3_1 <
              sourcemeta::core::OpenAPIVersion::OPENAPI_3_2);
}

TEST(before_the_earliest_minor) {
  EXPECT_FALSE(version_of("2.0.0").has_value());
}

TEST(later_minor) {
  EXPECT_EQ(version_of("3.2.0").value(),
            sourcemeta::core::OpenAPIVersion::OPENAPI_3_2);
}

TEST(later_minor_patch_two) {
  EXPECT_EQ(version_of("3.2.1").value(),
            sourcemeta::core::OpenAPIVersion::OPENAPI_3_2);
}

TEST(later_minor_prerelease) {
  EXPECT_EQ(version_of("3.2.0-rc0").value(),
            sourcemeta::core::OpenAPIVersion::OPENAPI_3_2);
}

TEST(later_minor_without_patch_component) {
  EXPECT_FALSE(version_of("3.2").has_value());
}

TEST(minor_after_the_ones_we_know) {
  EXPECT_FALSE(version_of("3.3.0").has_value());
}

TEST(later_major) {
  EXPECT_FALSE(version_of("4.0.0").has_value());
}

TEST(swagger) {
  EXPECT_FALSE(version_of("2.0").has_value());
}

TEST(empty_string) {
  EXPECT_FALSE(version_of("").has_value());
}

TEST(missing_field) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "info": { "title": "Example", "version": "1.0.0" }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::openapi_version(document).has_value());
}

TEST(field_is_not_a_string) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "openapi": 3.1
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::openapi_version(document).has_value());
}

TEST(document_is_not_an_object) {
  const auto document{sourcemeta::core::parse_json("\"3.1.1\"")};
  EXPECT_FALSE(sourcemeta::core::openapi_version(document).has_value());
}

TEST(version_string_of_a_revision_we_recognise) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "openapi": "3.1.1"
  })JSON")};
  EXPECT_EQ(sourcemeta::core::openapi_version_string(document).value(),
            "3.1.1");
}

TEST(version_string_keeps_the_patch_component) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "openapi": "3.2.12"
  })JSON")};
  EXPECT_EQ(sourcemeta::core::openapi_version_string(document).value(),
            "3.2.12");
}

TEST(version_string_keeps_the_pre_release_suffix) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "openapi": "3.1.0-rc.1"
  })JSON")};
  EXPECT_EQ(sourcemeta::core::openapi_version_string(document).value(),
            "3.1.0-rc.1");
}

TEST(version_string_of_a_revision_we_do_not_recognise) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "openapi": "3.3.0"
  })JSON")};
  EXPECT_EQ(sourcemeta::core::openapi_version_string(document).value(),
            "3.3.0");
  EXPECT_FALSE(sourcemeta::core::openapi_version(document).has_value());
}

TEST(version_string_of_a_version_with_no_patch_component) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "openapi": "3.1"
  })JSON")};
  EXPECT_EQ(sourcemeta::core::openapi_version_string(document).value(), "3.1");
  EXPECT_FALSE(sourcemeta::core::openapi_version(document).has_value());
}

TEST(version_string_of_the_empty_string) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "openapi": ""
  })JSON")};
  EXPECT_EQ(sourcemeta::core::openapi_version_string(document).value(), "");
  EXPECT_FALSE(sourcemeta::core::openapi_version(document).has_value());
}

TEST(version_string_without_the_field) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "info": { "title": "Example", "version": "1.0.0" }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::openapi_version_string(document).has_value());
}

TEST(version_string_of_a_field_that_is_a_number) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "openapi": 3
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::openapi_version_string(document).has_value());
}

TEST(version_string_of_a_field_that_is_null) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "openapi": null
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::openapi_version_string(document).has_value());
}

TEST(version_string_of_a_field_that_is_an_array) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "openapi": []
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::openapi_version_string(document).has_value());
}

TEST(version_string_of_a_value_that_is_not_an_object) {
  const auto document{sourcemeta::core::parse_json("\"3.1.1\"")};
  EXPECT_FALSE(sourcemeta::core::openapi_version_string(document).has_value());
}

TEST(is_document_of_a_revision_we_recognise) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "openapi": "3.1.1",
    "info": { "title": "Example", "version": "1.0.0" },
    "paths": {}
  })JSON")};
  EXPECT_TRUE(sourcemeta::core::openapi_is_document(document));
}

TEST(is_document_of_a_revision_we_do_not_recognise) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "openapi": "3.0.4",
    "info": { "title": "Example", "version": "1.0.0" },
    "paths": {}
  })JSON")};
  EXPECT_TRUE(sourcemeta::core::openapi_is_document(document));
}

TEST(is_document_of_the_empty_string) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "openapi": ""
  })JSON")};
  EXPECT_TRUE(sourcemeta::core::openapi_is_document(document));
}

TEST(is_document_without_the_field) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "type": "string"
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::openapi_is_document(document));
}

TEST(is_document_of_a_field_that_is_a_number) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "openapi": 3
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::openapi_is_document(document));
}

TEST(is_document_of_a_field_that_is_null) {
  const auto document{sourcemeta::core::parse_json(R"JSON({
    "openapi": null
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::openapi_is_document(document));
}

TEST(is_document_of_a_value_that_is_not_an_object) {
  const auto document{sourcemeta::core::parse_json("\"3.1.1\"")};
  EXPECT_FALSE(sourcemeta::core::openapi_is_document(document));
}

TEST(is_document_of_a_boolean_schema) {
  const auto document{sourcemeta::core::parse_json("true")};
  EXPECT_FALSE(sourcemeta::core::openapi_is_document(document));
}
