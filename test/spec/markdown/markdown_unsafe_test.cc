#include <sourcemeta/core/markdown.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

using namespace std::literals::string_view_literals;

struct Unsafe {
  std::string_view name;
  std::string_view source;
  std::string_view expected;
};

TEST_TABLE(
    Unsafe,
    {.name = "html_block_script_with_blank_lines",
     .source = "<script type=\"module\">\n\nconst x = 1;\n\n</script>\nafter",
     .expected = "&lt;script type=\"module\">\n"
                 "\n"
                 "const x = 1;\n"
                 "\n"
                 "&lt;/script>\n"
                 "<p>after</p>\n"},
    {.name = "html_block_pre_keeps_blank_lines",
     .source = "<pre>\nline one\n\n*not emphasis*\n</pre>\nafter",
     .expected = "<pre>\n"
                 "line one\n"
                 "\n"
                 "*not emphasis*\n"
                 "</pre>\n"
                 "<p>after</p>\n"},
    {.name = "html_block_style_with_blank_lines",
     .source = "<style>\n\n.x { color: red; }\n\n</style>\nafter",
     .expected = "&lt;style>\n"
                 "\n"
                 ".x { color: red; }\n"
                 "\n"
                 "&lt;/style>\n"
                 "<p>after</p>\n"},
    {.name = "html_block_comment_with_blank_lines",
     .source = "<!--\n\n*hidden*\n\n-->\nafter",
     .expected = "<!--\n"
                 "\n"
                 "*hidden*\n"
                 "\n"
                 "-->\n"
                 "<p>after</p>\n"},
    {.name = "html_block_processing_instruction",
     .source = "<?xml\n\nversion=\"1.0\"\n\n?>\nafter",
     .expected = "<?xml\n"
                 "\n"
                 "version=\"1.0\"\n"
                 "\n"
                 "?>\n"
                 "<p>after</p>\n"},
    {.name = "html_block_declaration",
     .source = "<!ENTITY example \"value\">",
     .expected = "<!ENTITY example \"value\">\n"},
    {.name = "html_block_cdata_section",
     .source = "<![CDATA[\nif (a < b) {\n\n  go();\n}\n]]>\nafter",
     .expected = "<![CDATA[\n"
                 "if (a < b) {\n"
                 "\n"
                 "  go();\n"
                 "}\n"
                 "]]>\n"
                 "<p>after</p>\n"},
    {.name = "html_block_ends_at_blank_line",
     .source = "<div>\n*one*\n\n*two*\n</div>",
     .expected = "<div>\n"
                 "*one*\n"
                 "<p><em>two</em></p>\n"
                 "</div>\n"},
    {.name = "html_block_partial_opening_tag",
     .source = "<section class=\"a\"\n  id=\"b\">\n</section>",
     .expected = "<section class=\"a\"\n"
                 "  id=\"b\">\n"
                 "</section>\n"},
    {.name = "html_block_starting_with_closing_tag",
     .source = "</section>\n_text_",
     .expected = "</section>\n"
                 "_text_\n"},
    {.name = "html_block_complete_inline_tag",
     .source = "<span class=\"x\">\n_text_\n</span>",
     .expected = "<span class=\"x\">\n"
                 "_text_\n"
                 "</span>\n"},
    {.name = "html_block_complete_tag_cannot_interrupt_paragraph",
     .source = "Text\n<span>\nmore",
     .expected = "<p>Text\n"
                 "<span>\n"
                 "more</p>\n"},
    {.name = "html_block_section_interrupts_paragraph",
     .source = "Text\n<section>\nmore\n</section>",
     .expected = "<p>Text</p>\n"
                 "<section>\n"
                 "more\n"
                 "</section>\n"},
    {.name = "html_block_indented_four_spaces_is_code",
     .source = "    <div>code</div>",
     .expected = "<pre><code>&lt;div&gt;code&lt;/div&gt;\n"
                 "</code></pre>\n"},
    {.name = "html_block_inside_list_item",
     .source = "* <section>\n* text",
     .expected = "<ul>\n"
                 "<li>\n"
                 "<section>\n"
                 "</li>\n"
                 "<li>text</li>\n"
                 "</ul>\n"},
    {.name = "inline_html_open_tags",
     .source = "<x><yy1><z-z>",
     .expected = "<p><x><yy1><z-z></p>\n"},
    {.name = "inline_html_empty_elements",
     .source = "<br/><hr />",
     .expected = "<p><br/><hr /></p>\n"},
    {.name = "inline_html_attributes_across_lines",
     .source = "<span\n  data-x='1'\n  data-y=2>",
     .expected = "<p><span\n"
                 "data-x='1'\n"
                 "data-y=2></p>\n"},
    {.name = "inline_html_invalid_tag_names",
     .source = "<1x> <-x>",
     .expected = "<p>&lt;1x&gt; &lt;-x&gt;</p>\n"},
    {.name = "inline_html_invalid_attribute_name",
     .source = "<span 1x=\"y\">",
     .expected = "<p>&lt;span 1x=&quot;y&quot;&gt;</p>\n"},
    {.name = "inline_html_invalid_attribute_values",
     .source = "<span a=\"b> <span a='b>",
     .expected = "<p>&lt;span a=&quot;b&gt; &lt;span a=&#39;b&gt;</p>\n"},
    {.name = "inline_html_invalid_whitespace",
     .source = "< span> <span/ > <span a=b\n c!d>",
     .expected = "<p>&lt; span&gt; &lt;span/ &gt; &lt;span a=b\n"
                 "c!d&gt;</p>\n"},
    {.name = "inline_html_closing_tags",
     .source = "</span></section >",
     .expected = "<p></span></section ></p>\n"},
    {.name = "inline_html_closing_tag_with_attributes_is_literal",
     .source = "</span class=\"x\">",
     .expected = "<p>&lt;/span class=&quot;x&quot;&gt;</p>\n"},
    {.name = "inline_html_comment_text_cannot_contain_two_hyphens",
     .source = "x <!-- a -- b -->",
     .expected = "<p>x &lt;!-- a -- b --&gt;</p>\n"},
    {.name = "inline_html_comment_text_cannot_start_with_greater_than",
     .source = "x <!--> y -->\n\nx <!---> y -->",
     .expected = "<p>x &lt;!--&gt; y --&gt;</p>\n"
                 "<p>x &lt;!---&gt; y --&gt;</p>\n"},
    {.name = "inline_html_comment_text_cannot_end_with_hyphen",
     .source = "foo <!-- foo--->",
     .expected = "<p>foo &lt;!-- foo---&gt;</p>\n"},
    {.name = "inline_html_comment_spanning_lines",
     .source = "foo <!-- this is a\ncomment - with hyphen -->",
     .expected = "<p>foo <!-- this is a\n"
                 "comment - with hyphen --></p>\n"},
    {.name = "inline_html_empty_comment",
     .source = "x <!----> y",
     .expected = "<p>x <!----> y</p>\n"},
    {.name = "inline_html_cdata_after_text_that_is_not_a_comment",
     .source = "x <!-- a -- b <![CDATA[c]]>",
     .expected = "<p>x &lt;!-- a -- b <![CDATA[c]]></p>\n"},
    {.name = "inline_html_processing_instruction",
     .source = "x <?go run ?>",
     .expected = "<p>x <?go run ?></p>\n"},
    {.name =
         "inline_html_processing_instruction_with_consecutive_question_marks",
     .source = "x <?go ?\?>",
     .expected = "<p>x <?go ?\?></p>\n"},
    {.name = "inline_html_declaration",
     .source = "x <!DOCTYPE svg>",
     .expected = "<p>x <!DOCTYPE svg></p>\n"},
    {.name = "inline_html_cdata_section",
     .source = "x <![CDATA[a < b & c]]>",
     .expected = "<p>x <![CDATA[a < b & c]]></p>\n"},
    {.name = "inline_html_entity_in_attribute_is_preserved",
     .source = "x <span title=\"&copy;\">",
     .expected = "<p>x <span title=\"&copy;\"></p>\n"},
    {.name = "inline_html_backslash_in_attribute_is_preserved",
     .source = R"MD(x <span title="\_">)MD",
     .expected = "<p>x <span title=\"\\_\"></p>\n"},
    {.name = "tagfilter_every_disallowed_tag",
     .source =
         "<plaintext> <script> <noframes> <noembed> <iframe> <xmp> <style> "
         "<textarea> <title>",
     .expected =
         "<p>&lt;plaintext> &lt;script> &lt;noframes> &lt;noembed> "
         "&lt;iframe> &lt;xmp> &lt;style> &lt;textarea> &lt;title></p>\n"},
    {.name = "tagfilter_mixed_allowed_and_disallowed_tags",
     .source = "<b> <iframe src=\"x\"> <i>",
     .expected = "<p><b> &lt;iframe src=\"x\"> <i></p>\n"},
    {.name = "tagfilter_closing_disallowed_tags",
     .source = "</textarea> </xmp>",
     .expected = "<p>&lt;/textarea> &lt;/xmp></p>\n"},
    {.name = "tagfilter_case_insensitive",
     .source = "<IfRaMe src=\"x\"></iFrAmE>",
     .expected = "&lt;IfRaMe src=\"x\">&lt;/iFrAmE>\n"},
    {.name = "tagfilter_inside_html_block",
     .source = "<div>\n<noembed>x</noembed> <TITLE>y</TITLE>\n</div>",
     .expected = "<div>\n"
                 "&lt;noembed>x&lt;/noembed> &lt;TITLE>y&lt;/TITLE>\n"
                 "</div>\n"},
    {.name = "unsafe_mode_keeps_uppercase_file_scheme",
     .source = "[x](FILE://C:/secrets.txt)",
     .expected = "<p><a href=\"FILE://C:/secrets.txt\">x</a></p>\n"},
    {.name = "unsafe_mode_keeps_dangerous_image_source",
     .source = "![x](vbscript:msgbox)",
     .expected = "<p><img src=\"vbscript:msgbox\" alt=\"x\" /></p>\n"},
    {.name = "unsafe_mode_keeps_raw_html_inside_emphasis",
     .source = "_<span title=\"_\">x</span>_",
     .expected = "<p><em><span title=\"_\">x</span></em></p>\n"},
    {.name = "unsafe_mode_raw_html_takes_precedence_over_link",
     .source = "[x <span data=\"](/y)\">",
     .expected = "<p>[x <span data=\"](/y)\"></p>\n"},
    {.name = "unsafe_mode_list_separated_by_html_comment",
     .source = "* one\n\n<!-- split -->\n\n* two",
     .expected = "<ul>\n"
                 "<li>one</li>\n"
                 "</ul>\n"
                 "<!-- split -->\n"
                 "<ul>\n"
                 "<li>two</li>\n"
                 "</ul>\n"},
    {.name = "unsafe_mode_passes_raw_html",
     .source = "<div onclick=\"x\">hi</div>",
     .expected = "<div onclick=\"x\">hi</div>\n"},
    {.name = "unsafe_mode_keeps_dangerous_link",
     .source = "[click](javascript:alert(1))",
     .expected = "<p><a href=\"javascript:alert(1)\">click</a></p>\n"},
    {.name = "unsafe_mode_invalid_utf8_inside_html_block",
     .source = "<div>\xFF</div>",
     .expected = "<div>\xef\xbf\xbd</div>\n"},
    {.name = "unsafe_mode_invalid_utf8_inside_inline_html_attribute",
     .source = "x <span title=\"\xC3\">",
     .expected = "<p>x <span title=\"\xef\xbf\xbd\"></p>\n"},
    {.name = "unsafe_mode_nul_character_inside_inline_html",
     .source = "x <span title=\"a\0z\">"sv,
     .expected = "<p>x <span title=\"a\xef\xbf\xbdz\"></p>\n"},
    {.name = "tagfilter_tag_name_ends_at_solidus_and_form_feed",
     .source = "<div>\n<script/x>a</script> <style\f>b</style>\n</div>",
     .expected = "<div>\n"
                 "&lt;script/x>a&lt;/script> &lt;style\f>b&lt;/style>\n"
                 "</div>\n"},
    {.name = "tagfilter_vertical_tab_does_not_end_tag_name",
     .source = "<div>\n<xmp\v>a\n</div>",
     .expected = "<div>\n"
                 "<xmp\v>a\n"
                 "</div>\n"},
    // The HTML tokenizer ends a tag name at a tab just as it does at a space,
    // so the tag is still one of the disallowed ones and its opening angle
    // bracket is escaped
    {.name = "tagfilter_tag_name_ended_by_a_tab",
     .source = "x <script\tsrc=y>",
     .expected = "<p>x &lt;script\tsrc=y></p>\n"},
    {.name = "inline_html_attribute_with_an_empty_value",
     .source = "<a href=>x</a>",
     .expected = "<p>&lt;a href=&gt;x</a></p>\n"},
    {.name = "inline_html_self_closing_tag",
     .source = "<br/>x",
     .expected = "<p><br/>x</p>\n"},
    {.name = "inline_html_declaration_that_is_not_a_comment",
     .source = "<!-x>",
     .expected = "<p>&lt;!-x&gt;</p>\n"},
    // CommonMark 0.29 section 4.6 condition 4 opens an HTML block on `<!`
    // followed by a letter, so this is a block rather than an inline
    // declaration
    {.name = "html_block_declaration_without_a_space",
     .source = "<!A>",
     .expected = "<!A>\n"},
    {.name = "inline_html_cdata_with_a_wrong_prefix",
     .source = "<![CDAT[x]]>",
     .expected = "<p>&lt;![CDAT[x]]&gt;</p>\n"},
    // Section 4.6 condition 5 ends the section at the first `]]>`, so an
    // interior pair of brackets is content rather than a terminator
    {.name = "html_block_cdata_with_an_interior_double_bracket",
     .source = "<![CDATA[a]]b]]>x",
     .expected = "<![CDATA[a]]b]]>x\n"},
    // CommonMark section 6.6 gives a closing tag a name, so a tag with none is
    // text rather than HTML
    {.name = "html_closing_tag_without_a_name_is_text",
     .source = "a </> b"sv,
     .expected = "<p>a &lt;/&gt; b</p>\n"},
    // GFM section 4.6 start condition 6 admits a tag closed with a slash
    // straight after its name, which no spec example carries
    {.name = "html_block_tag_closed_after_its_name",
     .source = "<div/>\ntext"sv,
     .expected = "<div/>\ntext\n"},
    // The scanner lowercases a tag name into a sixteen byte buffer to weigh it
    // against the names that open a block of their own. A seventeenth letter is
    // one more than the buffer holds, so the name is abandoned rather than the
    // buffer overrun, and CommonMark section 4.6 start condition 7 takes the
    // tag as an ordinary one
    {.name = "html_block_tag_name_longer_than_the_lowercase_buffer",
     .source = "<abcdefghijklmnopq>\n"sv,
     .expected = "<abcdefghijklmnopq>\n"},
    // CommonMark section 6.6 gives a declaration an ASCII letter and then
    // whitespace, so this one is neither a declaration nor HTML
    {.name = "html_inline_declaration_without_whitespace_is_text",
     .source = "a <!X> b"sv,
     .expected = "<p>a &lt;!X&gt; b</p>\n"},
    // A CDATA section ends at the first "]]>", so a "]]" that is not followed
    // by the closing angle bracket keeps the section open
    {.name = "html_inline_cdata_with_a_bracket_pair_inside",
     .source = "a <![CDATA[x]]y]]> b"sv,
     .expected = "<p>a <![CDATA[x]]y]]> b</p>\n"},
    // CommonMark section 6.6 gives an attribute name as
    // [A-Za-z_:][A-Za-z0-9_.:-]*, so this character belongs in one
    {.name = "html_inline_attribute_name_with_a_colon",
     .source = "a <span xml:lang=\"en\">b</span> c"sv,
     .expected = "<p>a <span xml:lang=\"en\">b</span> c</p>\n"},
    // CommonMark section 6.6 gives an attribute name as
    // [A-Za-z_:][A-Za-z0-9_.:-]*, so this character belongs in one
    {.name = "html_inline_attribute_name_with_a_dot",
     .source = "a <span a.b=\"1\">b</span> c"sv,
     .expected = "<p>a <span a.b=\"1\">b</span> c</p>\n"},
    // CommonMark section 6.6 gives an attribute name as
    // [A-Za-z_:][A-Za-z0-9_.:-]*, so this character belongs in one
    {.name = "html_inline_attribute_name_with_a_hyphen",
     .source = "a <span data-x=\"1\">b</span> c"sv,
     .expected = "<p>a <span data-x=\"1\">b</span> c</p>\n"},
    // Section 6.6 excludes this character from an unquoted attribute value, so
    // the tag is no tag and the text stands as written
    {.name = "html_inline_unquoted_attribute_value_with_a_single_quote",
     .source = "a <span x=a'b>c"sv,
     .expected = "<p>a &lt;span x=a&#39;b&gt;c</p>\n"},
    // Section 6.6 excludes this character from an unquoted attribute value, so
    // the tag is no tag and the text stands as written
    {.name = "html_inline_unquoted_attribute_value_with_an_equals_sign",
     .source = "a <span x=a=b>c"sv,
     .expected = "<p>a &lt;span x=a=b&gt;c</p>\n"},
    // Section 6.6 excludes this character from an unquoted attribute value, so
    // the tag is no tag and the text stands as written
    {.name = "html_inline_unquoted_attribute_value_with_a_less_than_sign",
     .source = "a <span x=a<b>c"sv,
     .expected = "<p>a &lt;span x=a<b>c</p>\n"},
    // Section 6.6 excludes this character from an unquoted attribute value, so
    // the tag is no tag and the text stands as written
    {.name = "html_inline_unquoted_attribute_value_with_a_backtick",
     .source = "a <span x=a`b>c"sv,
     .expected = "<p>a &lt;span x=a`b&gt;c</p>\n"},
    // GFM section 4.6 start condition 1 admits whitespace after the tag name,
    // and the whitespace raw HTML allows includes the vertical tab and the form
    // feed
    {.name = "html_block_pre_opened_with_a_line_tabulation",
     .source = "<pre\vx>a</pre>\nafter",
     .expected = "<pre\vx>a</pre>\n<p>after</p>\n"},
    {.name = "html_block_pre_opened_with_a_form_feed",
     .source = "<pre\fx>a</pre>\nafter",
     .expected = "<pre\fx>a</pre>\n<p>after</p>\n"},
    // The end condition of start condition 1 is a closing tag of one of its
    // four names, so a closing tag of another name leaves the block open, and
    // one of those names that is not closed by an angle bracket does too
    {.name = "html_block_pre_ignores_a_closing_tag_of_another_name",
     .source = "<pre>\n</div>\n</pre>\nafter",
     .expected = "<pre>\n</div>\n</pre>\n<p>after</p>\n"},
    {.name = "html_block_pre_ignores_a_closing_tag_without_an_angle_bracket",
     .source = "<pre>\n</pre x\n</pre>\nafter",
     .expected = "<pre>\n</pre x\n</pre>\n<p>after</p>\n"},
    // GFM section 6.11 reads a comment as raw HTML only when it closes, and the
    // text may neither open with an angle bracket nor be a single dash
    {.name = "inline_html_comment_without_a_closing_is_not_raw_html",
     .source = "a <!--b c",
     .expected = "<p>a &lt;!--b c</p>\n"},
    {.name = "inline_html_declaration_without_an_angle_bracket_is_not_raw_html",
     .source = "a <!DOCTYPE html",
     .expected = "<p>a &lt;!DOCTYPE html</p>\n"},
    // GFM section 6.11 reads an attribute name as "a letter, _, or :, followed
    // by zero or more ASCII letters, digits, _, ., :, or -"
    {.name = "html_inline_attribute_name_starting_with_a_colon",
     .source = "a <b :x=\"1\">c</b>",
     .expected = "<p>a <b :x=\"1\">c</b></p>\n"},
    {.name = "html_inline_attribute_name_carrying_an_underscore",
     .source = "a <b data_x=\"1\">c</b>",
     .expected = "<p>a <b data_x=\"1\">c</b></p>\n"},
    // The same section ends an unquoted attribute value at whitespace or at any
    // of
    // ", ', =, <, > and `
    {.name = "html_inline_unquoted_attribute_value_ends_at_a_single_quote",
     .source = "a <b x=y'z>c",
     .expected = "<p>a &lt;b x=y&#39;z&gt;c</p>\n"},
    {.name = "html_inline_unquoted_attribute_value_ends_at_an_equals_sign",
     .source = "a <b x=y=z>c",
     .expected = "<p>a &lt;b x=y=z&gt;c</p>\n"},
    {.name = "html_inline_unquoted_attribute_value_ends_at_a_line_tabulation",
     .source = "a <b x=y\vz>c",
     .expected = "<p>a <b x=y\vz>c</p>\n"},
    {.name = "html_inline_unquoted_attribute_value_ends_at_a_form_feed",
     .source = "a <b x=y\fz>c",
     .expected = "<p>a <b x=y\fz>c</p>\n"},
    // The other two names of GFM section 4.6 start condition 1
    {.name = "html_block_textarea",
     .source = "<textarea>\na\n</textarea>\nafter",
     .expected = "&lt;textarea>\na\n&lt;/textarea>\n<p>after</p>\n"},
    {.name = "html_block_style",
     .source = "<style>\na\n</style>\nafter",
     .expected = "&lt;style>\na\n&lt;/style>\n<p>after</p>\n"},
    {.name = "html_inline_unquoted_attribute_value_ends_at_a_space",
     .source = "a <b x=y z>c",
     .expected = "<p>a <b x=y z>c</p>\n"},
    {.name = "html_inline_unquoted_attribute_value_ends_at_a_tabulation",
     .source = "a <b x=y\tz>c",
     .expected = "<p>a <b x=y\tz>c</p>\n"},
    {.name = "html_inline_unquoted_attribute_value_ends_at_a_double_quote",
     .source = "a <b x=y\"z>c",
     .expected = "<p>a &lt;b x=y&quot;z&gt;c</p>\n"},
    // Start condition 1 needs whitespace or a right angle bracket after the tag
    // name, and condition 7 leaves the raw text elements out, so a self-closing
    // one of those opens no block at all
    {.name = "html_block_self_closing_script_opens_no_block",
     .source = "<script/>\ntext",
     .expected = "<p>&lt;script/>\ntext</p>\n"},
    {.name = "html_block_closing_script_tag_opens_the_complete_tag_condition",
     .source = "</script>\ntext",
     .expected = "&lt;/script>\ntext\n"},
    // Start condition 6 needs the same, and the slash it also admits has to be
    // the one that closes the tag
    {.name = "html_block_block_tag_followed_by_an_equals_sign_opens_nothing",
     .source = "<div=x>\ntext",
     .expected = "<p>&lt;div=x&gt;\ntext</p>\n"},
    {.name =
         "html_block_block_tag_with_a_slash_that_closes_nothing_opens_nothing",
     .source = "<div/x>\ntext",
     .expected = "<p>&lt;div/x&gt;\ntext</p>\n"},
    // Start condition 7 takes a complete tag followed by nothing but
    // whitespace, which GFM section 2.1 counts a tabulation among
    {.name = "html_block_complete_tag_followed_by_a_tabulation",
     .source = "<del>\t\ntext\n\nafter",
     .expected = "<del>\t\ntext\n<p>after</p>\n"},
    {.name = "html_block_complete_tag_followed_by_a_form_feed",
     .source = "<del>\f\ntext\n\nafter",
     .expected = "<del>\f\ntext\n<p>after</p>\n"},
    // GFM section 6.10 writes an open tag with an unquoted attribute value,
    // which the input has to carry whole for the tag to be one
    {.name = "open_tag_that_the_input_ends_within_its_attribute_value",
     .source = "<a href=foo",
     .expected = "<p>&lt;a href=foo</p>\n"},
    {.name = "open_tag_that_the_input_ends_within_its_attribute_name",
     .source = "<a href",
     .expected = "<p>&lt;a href</p>\n"},
    // GFM section 6.10 closes a processing instruction with ?>, where one that
    // opens a line is the HTML block of the third start condition instead
    {.name = "processing_instruction_that_the_input_ends_before_closing",
     .source = "one <?php",
     .expected = "<p>one &lt;?php</p>\n"},
    // GFM section 6.10 writes a declaration as <! + an ASCII letter run + text
    // +
    // >, so one that the input ends within is text
    {.name = "declaration_that_the_input_ends_before_closing",
     .source = "one <!DOCTYPE",
     .expected = "<p>one &lt;!DOCTYPE</p>\n"},
    // The letter run of a declaration is uppercase, so a lowercase letter ends
    // it where whitespace has to follow
    {.name = "declaration_whose_letter_run_holds_a_lowercase_letter",
     .source = "one <!Ab cd>",
     .expected = "<p>one &lt;!Ab cd&gt;</p>\n"},
    // GFM section 4.6 writes the start condition 7 of an HTML block as a
    // complete open tag of any name but pre, script, style and textarea, so a
    // tag of one of those that the first condition does not take opens no block
    // at all
    {.name = "html_block_start_condition_7_refuses_a_pre_tag",
     .source = "<pre/>",
     .expected = "<p><pre/></p>\n"},
    {.name = "html_block_start_condition_7_refuses_a_textarea_tag",
     .source = "<textarea/>",
     .expected = "<p>&lt;textarea/></p>\n"},
    {.name = "html_block_start_condition_7_refuses_a_style_tag",
     .source = "<style/>",
     .expected = "<p>&lt;style/></p>\n"},
    // A line of an HTML block that holds nothing but a less than sign carries
    // no tag for the filter of GFM section 6.11 to read
    {.name = "html_block_line_of_a_lone_less_than_sign",
     .source = "<div>\n<",
     .expected = "<div>\n<\n"}) {
  EXPECT_EQ(sourcemeta::core::markdown_to_html(test_case.source, false),
            test_case.expected);
}
