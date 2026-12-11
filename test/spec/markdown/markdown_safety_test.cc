#include <sourcemeta/core/markdown.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

struct Safety {
  std::string_view name;
  std::string_view source;
  std::string_view expected;
};

TEST_TABLE(
    Safety,
    {.name = "safe_mode_renders_plain_content",
     .source = "Hello **world**",
     .expected = "<p>Hello <strong>world</strong></p>\n"},
    {.name = "safe_mode_omits_raw_html",
     .source = "<div onclick=\"x\">hi</div>",
     .expected = "<!-- raw HTML omitted -->\n"},
    {.name = "default_omits_raw_html",
     .source = "<div onclick=\"x\">hi</div>",
     .expected = "<!-- raw HTML omitted -->\n"},
    {.name = "default_strips_dangerous_link",
     .source = "[click](javascript:alert(1))",
     .expected = "<p><a href=\"\">click</a></p>\n"},
    {.name = "inline_html_is_sanitized",
     .source = "Hello <em>world</em>",
     .expected = "<p>Hello <!-- raw HTML omitted -->world<!-- raw HTML omitted "
                 "--></p>\n"},
    {.name = "raw_html_block_is_sanitized",
     .source = "<div class=\"foo\">bar</div>",
     .expected = "<!-- raw HTML omitted -->\n"},
    {.name = "script_tag_is_sanitized",
     .source = "<script>alert('xss')</script>",
     .expected = "<!-- raw HTML omitted -->\n"},
    {.name = "iframe_is_sanitized",
     .source = "<iframe src=\"https://evil.com\"></iframe>",
     .expected = "<!-- raw HTML omitted -->\n"},
    {.name = "javascript_link_is_sanitized",
     .source = "[click](javascript:alert('xss'))",
     .expected = "<p><a href=\"\">click</a></p>\n"},
    {.name = "vbscript_link_is_sanitized",
     .source = "[click](vbscript:MsgBox)",
     .expected = "<p><a href=\"\">click</a></p>\n"},
    {.name = "data_uri_link_is_sanitized",
     .source = "[click](data:text/html,<h1>hi</h1>)",
     .expected = "<p><a href=\"\">click</a></p>\n"},
    {.name = "safe_mode_strips_mixed_case_javascript_scheme",
     .source = "[click](JaVaScRiPt:void(0))",
     .expected = "<p><a href=\"\">click</a></p>\n"},
    {.name = "safe_mode_strips_uppercase_file_scheme",
     .source = "[local](FILE://C:/secrets.txt)",
     .expected = "<p><a href=\"\">local</a></p>\n"},
    {.name = "safe_mode_strips_data_text_plain",
     .source = "[x](data:text/plain,hello)",
     .expected = "<p><a href=\"\">x</a></p>\n"},
    {.name = "safe_mode_keeps_data_image_gif",
     .source = "![pixel](data:image/gif;base64,R0lGODlhAQABAAAAACw=)",
     .expected = "<p><img src=\"data:image/gif;base64,R0lGODlhAQABAAAAACw=\" "
                 "alt=\"pixel\" /></p>\n"},
    {.name = "safe_mode_keeps_uppercase_data_image_jpeg_link",
     .source = "[x](DATA:IMAGE/JPEG;base64,/9j/)",
     .expected = "<p><a href=\"DATA:IMAGE/JPEG;base64,/9j/\">x</a></p>\n"},
    {.name = "safe_mode_strips_data_image_bmp",
     .source = "![x](data:image/bmp;base64,Qk0=)",
     .expected = "<p><img src=\"\" alt=\"x\" /></p>\n"},
    {.name = "safe_mode_strips_entity_encoded_javascript",
     .source = "[x](&#x6A;avascript:void(0))",
     .expected = "<p><a href=\"\">x</a></p>\n"},
    {.name = "safe_mode_keeps_percent_encoded_colon",
     .source = "[x](vbscript%3Amsgbox)",
     .expected = "<p><a href=\"vbscript%3Amsgbox\">x</a></p>\n"},
    {.name = "safe_mode_strips_dangerous_image_source",
     .source = "![x](vbscript:msgbox)",
     .expected = "<p><img src=\"\" alt=\"x\" /></p>\n"},
    {.name = "safe_mode_strips_dangerous_reference_link",
     .source = "[x][r]\n\n[r]: file:///tmp/a",
     .expected = "<p><a href=\"\">x</a></p>\n"},
    {.name = "safe_mode_strips_dangerous_autolink",
     .source = "<vbscript:msgbox>",
     .expected = "<p><a href=\"\">vbscript:msgbox</a></p>\n"},
    {.name = "safe_mode_keeps_telephone_relative_and_fragment_links",
     .source = "[a](tel:+123) [b](../up) [c](#anchor)",
     .expected = "<p><a href=\"tel:+123\">a</a> <a href=\"../up\">b</a> <a "
                 "href=\"#anchor\">c</a></p>\n"},
    {.name = "safe_mode_omits_inline_html_comment",
     .source = "before <!-- hidden --> after",
     .expected = "<p>before <!-- raw HTML omitted --> after</p>\n"},
    {.name = "safe_mode_omits_processing_instruction",
     .source = "before <?xml version=\"1.0\"?> after",
     .expected = "<p>before <!-- raw HTML omitted --> after</p>\n"},
    {.name = "safe_mode_omits_cdata_section",
     .source = "before <![CDATA[ data ]]> after",
     .expected = "<p>before <!-- raw HTML omitted --> after</p>\n"},
    {.name = "safe_mode_omits_declaration_block",
     .source = "<!ENTITY x \"y\">",
     .expected = "<!-- raw HTML omitted -->\n"},
    {.name =
         "safe_mode_omits_html_block_but_parses_markdown_between_blank_lines",
     .source = "<section>\n\n__strong__\n\n</section>",
     .expected = "<!-- raw HTML omitted -->\n"
                 "<p><strong>strong</strong></p>\n"
                 "<!-- raw HTML omitted -->\n"},
    {.name = "safe_mode_omits_html_block_with_blank_line_inside",
     .source = "<div>\n<p>\n__text__\n\n_more_\n</p>\n</div>",
     .expected = "<!-- raw HTML omitted -->\n"
                 "<p><em>more</em></p>\n"
                 "<!-- raw HTML omitted -->\n"},
    {.name = "safe_mode_omits_inline_tag_with_attributes",
     .source = "x <span style=\"color:red\"> y",
     .expected = "<p>x <!-- raw HTML omitted --> y</p>\n"},
    {.name = "safe_mode_escapes_markup_in_link_title",
     .source = "[x](/y '<b>&\"</b>')",
     .expected = "<p><a href=\"/y\" "
                 "title=\"&lt;b&gt;&amp;&quot;&lt;/b&gt;\">x</a></p>\n"},
    {.name = "safe_mode_escapes_quotes_in_image_title",
     .source = R"MD(![x](/y.png "say \"hi\""))MD",
     .expected = "<p><img src=\"/y.png\" alt=\"x\" title=\"say "
                 "&quot;hi&quot;\" /></p>\n"},
    {.name = "safe_mode_omits_raw_html_inside_emphasis",
     .source = "_<span title=\"_\">x</span>_",
     .expected = "<p><em><!-- raw HTML omitted -->x<!-- raw HTML omitted "
                 "--></em></p>\n"},
    {.name = "safe_mode_omits_raw_html_taking_precedence_over_link",
     .source = "[x <span data=\"](/y)\">",
     .expected = "<p>[x <!-- raw HTML omitted --></p>\n"},
    {.name = "safe_mode_strips_data_image_with_longer_subtype",
     .source = "![x](data:image/pngx;base64,AAAA)",
     .expected = "<p><img src=\"\" alt=\"x\" /></p>\n"},
    {.name = "safe_mode_keeps_data_image_png_without_parameters",
     .source = "![x](data:image/png,AAAA)",
     .expected = "<p><img src=\"data:image/png,AAAA\" alt=\"x\" /></p>\n"},
    // RFC 2397 Section 3 ends the media type of a data URL at a semicolon or a
    // comma, so one that stops at the subtype carries no data and is no image
    {.name = "a_data_url_that_is_nothing_but_an_image_media_type_is_dropped",
     .source = "[x](data:image/png)",
     .expected = "<p><a href=\"\">x</a></p>\n"}) {
  EXPECT_EQ(sourcemeta::core::markdown_to_html(test_case.source),
            test_case.expected);
}
