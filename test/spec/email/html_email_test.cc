#include <sourcemeta/core/email.h>
#include <sourcemeta/core/test.h>

#include <cstddef>     // std::size_t
#include <string>      // std::string
#include <string_view> // std::string_view

struct HTMLEmail {
  std::string_view name;
  std::string_view value;
  bool expected;
};

TEST_TABLE(
    HTMLEmail,
    {.name = "valid_simple_address",
     .value = "user@example.com",
     .expected = true},
    {.name = "valid_single_characters", .value = "a@b", .expected = true},
    {.name = "valid_dotted_local_part_with_tag",
     .value = "first.last+tag@sub.example.com",
     .expected = true},
    {.name = "valid_every_atext_character_in_local_part",
     .value = "!#$%&'*+/=?^_`{|}~-@example.com",
     .expected = true},
    {.name = "valid_leading_trailing_and_consecutive_dots_in_local_part",
     .value = ".a..b.@example.com",
     .expected = true},
    {.name = "valid_hyphen_inside_label",
     .value = "a@my-host.example",
     .expected = true},
    {.name = "invalid_empty", .value = "", .expected = false},
    {.name = "invalid_without_at_sign",
     .value = "example.com",
     .expected = false},
    {.name = "invalid_empty_local_part",
     .value = "@example.com",
     .expected = false},
    {.name = "invalid_empty_domain", .value = "a@", .expected = false},
    {.name = "invalid_empty_first_label", .value = "a@.com", .expected = false},
    {.name = "invalid_trailing_dot_in_domain",
     .value = "a@example.",
     .expected = false},
    {.name = "invalid_label_starting_with_hyphen",
     .value = "a@-example.com",
     .expected = false},
    {.name = "invalid_label_ending_with_hyphen",
     .value = "a@example-.com",
     .expected = false},
    {.name = "invalid_underscore_in_label",
     .value = "a@exa_mple.com",
     .expected = false},
    {.name = "invalid_space_in_local_part",
     .value = "a b@example.com",
     .expected = false},
    {.name = "invalid_second_at_sign",
     .value = "a@b@example.com",
     .expected = false},
    {.name = "invalid_quoted_local_part",
     .value = "\"a\"@example.com",
     .expected = false},
    {.name = "invalid_address_literal",
     .value = "user@[127.0.0.1]",
     .expected = false},
    {.name = "invalid_non_ascii_local_part",
     .value = "caf\xC3\xA9@example.com",
     .expected = false},
    {.name = "valid_all_numeric_labels",
     .value = "a@123.456",
     .expected = true},
    {.name = "valid_consecutive_hyphens_inside_label",
     .value = "a@ab--cd.example",
     .expected = true},
    {.name = "valid_a_label_prefix_without_punycode_check",
     .value = "a@xn--abc.example",
     .expected = true},
    {.name = "valid_upper_case_address",
     .value = "USER@EXAMPLE.COM",
     .expected = true},
    {.name = "valid_local_part_of_a_single_dot",
     .value = ".@example.com",
     .expected = true},
    {.name = "valid_label_of_digits_around_a_hyphen",
     .value = "a@1-2",
     .expected = true},
    {.name = "valid_percent_sign_in_local_part",
     .value = "a%b@example.com",
     .expected = true},
    {.name = "invalid_empty_middle_label",
     .value = "a@b..example",
     .expected = false},
    {.name = "invalid_hyphen_only_label", .value = "a@-", .expected = false},
    {.name = "invalid_non_ascii_domain",
     .value = "a@caf\xC3\xA9.com",
     .expected = false},
    {.name = "invalid_parenthesis_in_local_part",
     .value = "a(b)@example.com",
     .expected = false},
    {.name = "invalid_comma_in_local_part",
     .value = "a,b@example.com",
     .expected = false},
    {.name = "invalid_semicolon_in_local_part",
     .value = "a;b@example.com",
     .expected = false},
    {.name = "invalid_colon_in_local_part",
     .value = "a:b@example.com",
     .expected = false},
    {.name = "invalid_angle_bracket_in_local_part",
     .value = "a<b@example.com",
     .expected = false},
    {.name = "invalid_square_bracket_in_local_part",
     .value = "a[b@example.com",
     .expected = false},
    {.name = "invalid_backslash_in_local_part",
     .value = "a\\b@example.com",
     .expected = false},
    {.name = "invalid_port_after_domain",
     .value = "a@example.com:25",
     .expected = false},
    {.name = "invalid_trailing_space_after_domain",
     .value = "a@example.com ",
     .expected = false},
    {.name = "invalid_trailing_newline_after_domain",
     .value = "a@example.com\n",
     .expected = false},
    {.name = "valid_domain_of_255_characters",
     .value =
         "a@bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb."
         "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb."
         "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb."
         "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb",
     .expected = true},
    {.name = "valid_domain_of_319_characters",
     .value =
         "a@bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb."
         "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb."
         "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb."
         "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb."
         "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb",
     .expected = true}) {
  EXPECT_EQ(sourcemeta::core::is_html_email(test_case.value),
            test_case.expected);
}

// The limit on a label counts octets rather than naming them, so these cases
// state the count and leave the recipe to build the label
struct HTMLEmailLabelLength {
  std::string_view name;
  std::size_t length;
  bool expected;
};

TEST_TABLE(HTMLEmailLabelLength,
           {.name = "valid_label_of_63_characters",
            .length = 63,
            .expected = true},
           {.name = "invalid_label_of_64_characters",
            .length = 64,
            .expected = false}) {
  EXPECT_EQ(sourcemeta::core::is_html_email(
                "a@" + std::string(test_case.length, 'b') + ".com"),
            test_case.expected);
}
