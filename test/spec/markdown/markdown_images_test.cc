#include <sourcemeta/core/markdown.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

struct Image {
  std::string_view name;
  std::string_view source;
  std::string_view expected;
};

TEST_TABLE(
    Image,
    {.name = "image",
     .source = "![alt text](image.png)",
     .expected = "<p><img src=\"image.png\" alt=\"alt text\" /></p>\n"},
    {.name = "image_with_title",
     .source = "![alt](image.png \"My Image\")",
     .expected =
         "<p><img src=\"image.png\" alt=\"alt\" title=\"My Image\" /></p>\n"},
    {.name = "image_as_link",
     .source = "[![logo](logo.png)](https://example.com)",
     .expected = "<p><a href=\"https://example.com\">"
                 "<img src=\"logo.png\" alt=\"logo\" /></a></p>\n"},
    {.name = "image_with_empty_alt",
     .source = "![](image.png)",
     .expected = "<p><img src=\"image.png\" alt=\"\" /></p>\n"},
    {.name = "image_description_containing_link",
     .source = "![a [b](/inner)](/image.png)",
     .expected = "<p><img src=\"/image.png\" alt=\"a b\" /></p>\n"},
    {.name = "image_alt_text_is_plain_text",
     .source = "![_italic_ and `code`](/i.png)",
     .expected = "<p><img src=\"/i.png\" alt=\"italic and code\" /></p>\n"},
    {.name = "image_alt_text_from_nested_image",
     .source = "![outer ![inner](/in.png)](/out.png)",
     .expected = "<p><img src=\"/out.png\" alt=\"outer inner\" /></p>\n"},
    {.name = "image_alt_text_from_nested_link",
     .source = "![outer [inner](/in)](/out.png)",
     .expected = "<p><img src=\"/out.png\" alt=\"outer inner\" /></p>\n"},
    {.name = "image_collapsed_and_shortcut_references",
     .source = "![logo][]\n\n![LOGO]\n\n[logo]: /logo.png 'Logo'",
     .expected =
         "<p><img src=\"/logo.png\" alt=\"logo\" title=\"Logo\" /></p>\n"
         "<p><img src=\"/logo.png\" alt=\"LOGO\" title=\"Logo\" /></p>\n"},
    {.name = "image_escaped_bracket_is_literal",
     .source = "!\\[logo]\n\n[logo]: /logo.png",
     .expected = "<p>![logo]</p>\n"},
    {.name = "image_escaped_exclamation_is_link",
     .source = "\\![logo]\n\n[logo]: /logo.png",
     .expected = "<p>!<a href=\"/logo.png\">logo</a></p>\n"},
    {.name = "image_angle_bracket_destination_with_space",
     .source = "![logo](</a b.png>)",
     .expected = "<p><img src=\"/a%20b.png\" alt=\"logo\" /></p>\n"},
    {.name = "image_title_with_escaped_quote",
     .source = "![logo](/l.png 'it\\'s')",
     .expected =
         "<p><img src=\"/l.png\" alt=\"logo\" title=\"it&#39;s\" /></p>\n"},
    // The description becomes the alt attribute, which cannot hold a line
    // break, so the break is flattened into a single space
    {.name = "image_description_spanning_a_soft_break",
     .source = "![a\nb](/u)",
     .expected = "<p><img src=\"/u\" alt=\"a b\" /></p>\n"},
    // An exclamation mark opens an image only before a link label, and a label
    // that opens with a caret belongs to a footnote reference instead
    {.name = "image_bang_before_a_footnote_reference",
     .source = "Text![^1]\n\n[^1]: Note",
     .expected =
         "<p>Text!<sup class=\"footnote-ref\"><a href=\"#fn-1\" id=\"fnref-1\""
         " data-footnote-ref>1</a></sup></p>\n"
         "<section class=\"footnotes\" data-footnotes>\n<ol>\n"
         "<li id=\"fn-1\">\n<p>Note "
         "<a href=\"#fnref-1\" class=\"footnote-backref\""
         " data-footnote-backref data-footnote-backref-idx=\"1\""
         " aria-label=\"Back to reference 1\">\xe2\x86\xa9</a></p>\n"
         "</li>\n</ol>\n</section>\n"},
    // The alternative text of an image is the text of its descendants, which
    // GFM section 6.10 raw HTML carries as it is written
    {.name = "image_whose_description_holds_raw_html",
     .source = "![a<b>c](/url)",
     .expected = "<p><img src=\"/url\" alt=\"a&lt;b&gt;c\" /></p>\n"},
    // A hard line break of GFM section 6.12 stands for a space in the
    // alternative text of an image
    {.name = "image_whose_description_holds_a_hard_line_break",
     .source = "![a\\\nb](/url)",
     .expected = "<p><img src=\"/url\" alt=\"a b\" /></p>\n"}) {
  EXPECT_EQ(sourcemeta::core::markdown_to_html(test_case.source),
            test_case.expected);
}
