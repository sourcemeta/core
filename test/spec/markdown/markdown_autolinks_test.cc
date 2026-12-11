#include <sourcemeta/core/markdown.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

struct Autolink {
  std::string_view name;
  std::string_view source;
  std::string_view expected;
};

TEST_TABLE(
    Autolink,
    {.name = "autolink_url",
     .source = "Visit https://example.com today",
     .expected =
         "<p>Visit <a href=\"https://example.com\">https://example.com</a>"
         " today</p>\n"},
    {.name = "autolink_http",
     .source = "http://example.com",
     .expected =
         "<p><a href=\"http://example.com\">http://example.com</a></p>\n"},
    {.name = "autolink_www",
     .source = "www.example.com",
     .expected =
         "<p><a href=\"http://www.example.com\">www.example.com</a></p>\n"},
    {.name = "autolink_email",
     .source = "Contact user@example.com",
     .expected = "<p>Contact <a href=\"mailto:user@example.com\">"
                 "user@example.com</a></p>\n"},
    {.name = "angle_bracket_autolink",
     .source = "<https://example.com>",
     .expected =
         "<p><a href=\"https://example.com\">https://example.com</a></p>\n"},
    {.name = "autolink_inside_list",
     .source = "- visit https://example.com\n- done",
     .expected = "<ul>\n<li>visit <a href=\"https://example.com\">"
                 "https://example.com</a></li>\n<li>done</li>\n</ul>\n"},
    {.name = "multiple_autolinks_in_paragraph",
     .source = "See https://one.com and https://two.com",
     .expected = "<p>See <a href=\"https://one.com\">https://one.com</a> and "
                 "<a href=\"https://two.com\">https://two.com</a></p>\n"},
    {.name = "autolink_with_trailing_punctuation",
     .source = "See https://example.com.",
     .expected = "<p>See <a "
                 "href=\"https://example.com\">https://example.com</a>.</p>\n"},
    {.name = "autolink_in_parentheses",
     .source = "(see https://example.com)",
     .expected = "<p>(see <a "
                 "href=\"https://example.com\">https://example.com</a>)</p>\n"},
    {.name = "autolink_takes_precedence_over_code_span",
     .source = "<https://sourcemeta.com/`x>`",
     .expected = "<p><a "
                 "href=\"https://sourcemeta.com/%60x\">https://"
                 "sourcemeta.com/`x</a>`</p>\n"},
    {.name = "autolink_uri_schemes",
     .source = "<irc://chat.example>\n\n<x-custom+scheme.1:thing>\n\n<ab:c>",
     .expected =
         "<p><a href=\"irc://chat.example\">irc://chat.example</a></p>\n"
         "<p><a "
         "href=\"x-custom+scheme.1:thing\">x-custom+scheme.1:thing</a></p>\n"
         "<p><a href=\"ab:c\">ab:c</a></p>\n"},
    {.name = "autolink_uri_scheme_too_short_is_not_autolink",
     .source = "<z:thing>",
     .expected = "<p>&lt;z:thing&gt;</p>\n"},
    {.name = "autolink_uri_with_space_is_not_autolink",
     .source = "<https://sourcemeta.com/a b>",
     .expected = "<p>&lt;https://sourcemeta.com/a b&gt;</p>\n"},
    {.name = "autolink_uri_backslash_is_literal",
     .source = "<https://sourcemeta.com/\\_>",
     .expected = "<p><a "
                 "href=\"https://sourcemeta.com/%5C_\">https://"
                 "sourcemeta.com/\\_</a></p>\n"},
    {.name = "autolink_email_in_angle_brackets",
     .source = "<team@sourcemeta.com>",
     .expected =
         "<p><a "
         "href=\"mailto:team@sourcemeta.com\">team@sourcemeta.com</a></p>\n"},
    {.name = "autolink_email_with_dots_plus_and_hyphen",
     .source = "<first.last+tag@sub-domain.sourcemeta.com>",
     .expected = "<p><a "
                 "href=\"mailto:first.last+tag@sub-domain.sourcemeta.com\">"
                 "first.last+tag@sub-domain.sourcemeta.com</a></p>\n"},
    {.name = "autolink_email_with_backslash_is_not_autolink",
     .source = "<team\\@sourcemeta.com>",
     .expected = "<p>&lt;team@sourcemeta.com&gt;</p>\n"},
    {.name = "autolink_blank_or_trailing_space_angle_brackets",
     .source = "< >\n\n<https://sourcemeta.com >",
     .expected = "<p>&lt; &gt;</p>\n"
                 "<p>&lt;https://sourcemeta.com &gt;</p>\n"},
    {.name = "autolink_without_scheme_is_not_autolink",
     .source = "<sourcemeta.com>",
     .expected = "<p>&lt;sourcemeta.com&gt;</p>\n"},
    {.name = "extended_autolink_www_with_path",
     .source = "see www.sourcemeta.com/docs/intro",
     .expected = "<p>see <a "
                 "href=\"http://www.sourcemeta.com/docs/"
                 "intro\">www.sourcemeta.com/docs/intro</a></p>\n"},
    {.name = "extended_autolink_trailing_punctuation_excluded",
     .source = "Go to www.sourcemeta.com/x.y!",
     .expected = "<p>Go to <a "
                 "href=\"http://www.sourcemeta.com/x.y\">www.sourcemeta.com/"
                 "x.y</a>!</p>\n"},
    {.name = "extended_autolink_balanced_parentheses",
     .source = "https://sourcemeta.com/wiki/Thing_(disambiguation)",
     .expected =
         "<p><a "
         "href=\"https://sourcemeta.com/wiki/Thing_(disambiguation)\">https://"
         "sourcemeta.com/wiki/Thing_(disambiguation)</a></p>\n"},
    {.name = "extended_autolink_unbalanced_closing_parentheses",
     .source = "https://sourcemeta.com/a_(b)))",
     .expected = "<p><a "
                 "href=\"https://sourcemeta.com/a_(b)\">https://"
                 "sourcemeta.com/a_(b)</a>))</p>\n"},
    {.name = "extended_autolink_inside_parentheses",
     .source = "(see https://sourcemeta.com/a_(b))",
     .expected = "<p>(see <a "
                 "href=\"https://sourcemeta.com/a_(b)\">https://"
                 "sourcemeta.com/a_(b)</a>)</p>\n"},
    {.name = "extended_autolink_entity_like_suffix_excluded",
     .source =
         "https://sourcemeta.com/?x=1&amp;\n\nhttps://sourcemeta.com/?x=1&y=2",
     .expected = "<p><a "
                 "href=\"https://sourcemeta.com/?x=1\">https://"
                 "sourcemeta.com/?x=1</a>&amp;</p>\n"
                 "<p><a "
                 "href=\"https://sourcemeta.com/?x=1&amp;y=2\">https://"
                 "sourcemeta.com/?x=1&amp;y=2</a></p>\n"},
    {.name = "extended_autolink_ends_at_less_than",
     .source = "https://sourcemeta.com/a<b",
     .expected = "<p><a "
                 "href=\"https://sourcemeta.com/a\">https://sourcemeta.com/"
                 "a</a>&lt;b</p>\n"},
    {.name = "extended_autolink_underscore_in_final_domain_segments",
     .source = "www.sourcemeta._com\n\nwww.source_meta.com",
     .expected = "<p>www.sourcemeta._com</p>\n"
                 "<p>www.source_meta.com</p>\n"},
    {.name = "extended_autolink_underscore_in_earlier_domain_segment",
     .source = "www.docs_site.sourcemeta.com",
     .expected = "<p><a "
                 "href=\"http://"
                 "www.docs_site.sourcemeta.com\">www.docs_site.sourcemeta.com</"
                 "a></p>\n"},
    {.name = "extended_autolink_http_with_query_and_fragment",
     .source = "https://sourcemeta.com/search?q=json+schema#results",
     .expected =
         "<p><a "
         "href=\"https://sourcemeta.com/search?q=json+schema#results\">https://"
         "sourcemeta.com/search?q=json+schema#results</a></p>\n"},
    {.name = "extended_autolink_email_local_and_domain_symbols",
     .source =
         "team@sourcemeta.com\n\nteam@source+meta.com\n\nteam+tag@sourcemeta."
         "com",
     .expected =
         "<p><a "
         "href=\"mailto:team@sourcemeta.com\">team@sourcemeta.com</a></p>\n"
         "<p>team@source+meta.com</p>\n"
         "<p><a "
         "href=\"mailto:team+tag@sourcemeta.com\">team+tag@sourcemeta.com</a></"
         "p>\n"},
    {.name = "extended_autolink_email_trailing_symbols",
     .source = "first.last@sourcemeta.com.\n\nfirst.last@sourcemeta.com-"
               "\n\nfirst.last@"
               "sourcemeta.com_",
     .expected = "<p><a "
                 "href=\"mailto:first.last@sourcemeta.com\">first.last@"
                 "sourcemeta.com</a>.</p>\n"
                 "<p>first.last@sourcemeta.com-</p>\n"
                 "<p>first.last@sourcemeta.com_</p>\n"},
    {.name = "extended_autolink_mailto_and_xmpp",
     .source =
         "mailto:team@sourcemeta.com\n\nxmpp:team@sourcemeta.com/resource",
     .expected =
         "<p><a "
         "href=\"mailto:team@sourcemeta.com\">mailto:team@sourcemeta.com</a></"
         "p>\n"
         "<p><a "
         "href=\"xmpp:team@sourcemeta.com/resource\">xmpp:team@sourcemeta.com/"
         "resource</a></p>\n"},
    {.name = "extended_autolink_not_after_word_character",
     .source = "xwww.sourcemeta.com",
     .expected = "<p>xwww.sourcemeta.com</p>\n"},
    {.name = "extended_autolink_inside_emphasis",
     .source = "*https://sourcemeta.com*",
     .expected = "<p><em><a "
                 "href=\"https://sourcemeta.com\">https://sourcemeta.com</a></"
                 "em></p>\n"},
    {.name = "extended_autolink_ftp_scheme_is_not_autolink",
     .source = "ftp://files.sourcemeta.com/archive",
     .expected = "<p>ftp://files.sourcemeta.com/archive</p>\n"},
    {.name = "extended_autolink_inside_link_text",
     .source = "[https://sourcemeta.com](/x)",
     .expected = "<p><a href=\"/x\">https://sourcemeta.com</a></p>\n"},
    {.name = "extended_autolink_inside_code_span",
     .source = "`https://sourcemeta.com`",
     .expected = "<p><code>https://sourcemeta.com</code></p>\n"},
    {.name = "extended_autolink_email_after_invalid_candidate",
     .source = "a@b.c_@d\n\nmailto:a@b_@c.d",
     .expected = "<p>a@b.c_@d</p>\n"
                 "<p>mailto:a@b_@c.d</p>\n"},
    {.name = "extended_autolink_after_underscore_emphasis_delimiter",
     .source = "_https://sourcemeta.com_",
     .expected = "<p><em>https://sourcemeta.com</em></p>\n"},
    {.name = "extended_autolink_trailing_periods",
     .source = "Visit www.commonmark.org.\n\nVisit www.commonmark.org/a.b.",
     .expected = "<p>Visit <a "
                 "href=\"http://www.commonmark.org\">www.commonmark.org</"
                 "a>.</p>\n"
                 "<p>Visit <a "
                 "href=\"http://www.commonmark.org/a.b\">www.commonmark.org/"
                 "a.b</a>.</p>\n"},
    {.name = "extended_autolink_trailing_parentheses",
     .source = "www.google.com/search?q=Markup+(business)\n\n"
               "www.google.com/search?q=Markup+(business)))\n\n"
               "(www.google.com/search?q=Markup+(business))\n\n"
               "(www.google.com/search?q=Markup+(business)",
     .expected =
         "<p><a href=\"http://www.google.com/search?q=Markup+(business)\">"
         "www.google.com/search?q=Markup+(business)</a></p>\n"
         "<p><a href=\"http://www.google.com/search?q=Markup+(business)\">"
         "www.google.com/search?q=Markup+(business)</a>))</p>\n"
         "<p>(<a href=\"http://www.google.com/search?q=Markup+(business)\">"
         "www.google.com/search?q=Markup+(business)</a>)</p>\n"
         "<p>(<a href=\"http://www.google.com/search?q=Markup+(business)\">"
         "www.google.com/search?q=Markup+(business)</a></p>\n"},
    {.name = "extended_autolink_interior_parentheses",
     .source = "www.google.com/search?q=(business))+ok",
     .expected = "<p><a href=\"http://www.google.com/search?q=(business))+ok\">"
                 "www.google.com/search?q=(business))+ok</a></p>\n"},
    {.name = "extended_autolink_entity_reference_lookalike",
     .source = "www.google.com/search?q=commonmark&hl=en\n\n"
               "www.google.com/search?q=commonmark&hl;",
     .expected =
         "<p><a href=\"http://www.google.com/search?q=commonmark&amp;hl=en\">"
         "www.google.com/search?q=commonmark&amp;hl=en</a></p>\n"
         "<p><a href=\"http://www.google.com/search?q=commonmark\">"
         "www.google.com/search?q=commonmark</a>&amp;hl;</p>\n"},
    {.name = "extended_autolink_entity_reference_lookalike_with_digits",
     .source = "www.sourcemeta.com/a&b2;",
     .expected = "<p><a href=\"http://www.sourcemeta.com/a\">"
                 "www.sourcemeta.com/a</a>&amp;b2;</p>\n"},
    {.name = "extended_autolink_trailing_semicolon_is_kept",
     .source = "www.sourcemeta.com/a;",
     .expected = "<p><a href=\"http://www.sourcemeta.com/a;\">"
                 "www.sourcemeta.com/a;</a></p>\n"},
    {.name = "extended_autolink_trailing_quote_is_kept",
     .source = "www.sourcemeta.com/a'",
     .expected = "<p><a href=\"http://www.sourcemeta.com/a&#39;\">"
                 "www.sourcemeta.com/a&#39;</a></p>\n"},
    {.name = "extended_autolink_less_than_ends_link",
     .source = "www.commonmark.org/he<lp",
     .expected = "<p><a href=\"http://www.commonmark.org/he\">"
                 "www.commonmark.org/he</a>&lt;lp</p>\n"},
    {.name = "extended_url_autolinks",
     .source =
         "http://commonmark.org\n\n"
         "(Visit https://encrypted.google.com/search?q=Markup+(business))",
     .expected =
         "<p><a href=\"http://commonmark.org\">http://commonmark.org</a>"
         "</p>\n"
         "<p>(Visit <a "
         "href=\"https://encrypted.google.com/search?q=Markup+(business)\">"
         "https://encrypted.google.com/search?q=Markup+(business)</a>)</p>\n"},
    {.name = "extended_url_autolink_without_period_is_not_autolink",
     .source = "http://localhost:8080/x",
     .expected = "<p>http://localhost:8080/x</p>\n"},
    {.name = "extended_url_autolink_after_other_character_is_not_autolink",
     .source = "x.https://sourcemeta.com",
     .expected = "<p>x.https://sourcemeta.com</p>\n"},
    {.name = "extended_autolink_underscore_in_final_segments_of_long_domain",
     .source = "www.a.b.c.d.e.f.g.h.i.j.k.l_m",
     .expected = "<p>www.a.b.c.d.e.f.g.h.i.j.k.l_m</p>\n"},
    {.name = "extended_autolink_email_with_plus_before_at_sign_only",
     .source =
         "hello@mail+xyz.example isn't valid, but hello+xyz@mail.example is.",
     .expected = "<p>hello@mail+xyz.example isn&#39;t valid, but <a "
                 "href=\"mailto:hello+xyz@mail.example\">"
                 "hello+xyz@mail.example</a> is.</p>\n"},
    {.name = "extended_autolink_email_ending_characters",
     .source = "a.b-c_d@a.b\n\na.b-c_d@a.b.\n\na.b-c_d@a.b-\n\na.b-c_d@a.b_",
     .expected = "<p><a href=\"mailto:a.b-c_d@a.b\">a.b-c_d@a.b</a></p>\n"
                 "<p><a href=\"mailto:a.b-c_d@a.b\">a.b-c_d@a.b</a>.</p>\n"
                 "<p>a.b-c_d@a.b-</p>\n"
                 "<p>a.b-c_d@a.b_</p>\n"},
    {.name = "extended_autolink_email_ending_in_digit",
     .source = "a@b.c1",
     .expected = "<p><a href=\"mailto:a@b.c1\">a@b.c1</a></p>\n"},
    {.name = "extended_autolink_email_followed_by_at_sign",
     .source = "a@b.c@d.e",
     .expected = "<p><a href=\"mailto:a@b.c\">a@b.c</a>@d.e</p>\n"},
    {.name = "extended_autolink_email_after_other_character_is_not_autolink",
     .source = "x:team@sourcemeta.com\n\n`x`team@sourcemeta.com",
     .expected = "<p>x:team@sourcemeta.com</p>\n"
                 "<p><code>x</code>team@sourcemeta.com</p>\n"},
    {.name = "extended_autolink_email_after_parenthesis_and_emphasis",
     .source = "(team@sourcemeta.com) *x*team@sourcemeta.com",
     .expected = "<p>(<a href=\"mailto:team@sourcemeta.com\">"
                 "team@sourcemeta.com</a>) <em>x</em><a "
                 "href=\"mailto:team@sourcemeta.com\">"
                 "team@sourcemeta.com</a></p>\n"},
    {.name = "extended_autolink_protocols",
     .source =
         "mailto:foo@bar.baz\n\nmailto:a.b-c_d@a.b\n\nmailto:a.b-c_d@a.b.\n\n"
         "mailto:a.b-c_d@a.b/\n\nmailto:a.b-c_d@a.b-\n\nmailto:a.b-c_d@a.b_\n\n"
         "xmpp:foo@bar.baz\n\nxmpp:foo@bar.baz.",
     .expected =
         "<p><a href=\"mailto:foo@bar.baz\">mailto:foo@bar.baz</a></p>\n"
         "<p><a href=\"mailto:a.b-c_d@a.b\">mailto:a.b-c_d@a.b</a></p>\n"
         "<p><a href=\"mailto:a.b-c_d@a.b\">mailto:a.b-c_d@a.b</a>.</p>\n"
         "<p><a href=\"mailto:a.b-c_d@a.b\">mailto:a.b-c_d@a.b</a>/</p>\n"
         "<p>mailto:a.b-c_d@a.b-</p>\n"
         "<p>mailto:a.b-c_d@a.b_</p>\n"
         "<p><a href=\"xmpp:foo@bar.baz\">xmpp:foo@bar.baz</a></p>\n"
         "<p><a href=\"xmpp:foo@bar.baz\">xmpp:foo@bar.baz</a>.</p>\n"},
    {.name = "extended_autolink_xmpp_resources",
     .source = "xmpp:foo@bar.baz/txt\n\nxmpp:foo@bar.baz/txt@bin\n\n"
               "xmpp:foo@bar.baz/txt@bin.com",
     .expected =
         "<p><a href=\"xmpp:foo@bar.baz/txt\">xmpp:foo@bar.baz/txt</a></p>\n"
         "<p><a href=\"xmpp:foo@bar.baz/txt@bin\">xmpp:foo@bar.baz/txt@bin"
         "</a></p>\n"
         "<p><a href=\"xmpp:foo@bar.baz/txt@bin.com\">"
         "xmpp:foo@bar.baz/txt@bin.com</a></p>\n"},
    {.name = "extended_autolink_xmpp_resource_ends_at_slash",
     .source = "xmpp:foo@bar.baz/txt/bin",
     .expected =
         "<p><a href=\"xmpp:foo@bar.baz/txt\">xmpp:foo@bar.baz/txt</a>/bin"
         "</p>\n"},
    {.name = "extended_autolink_www_without_domain_is_not_autolink",
     .source = "Visit www. or www..com",
     .expected = "<p>Visit www. or www..com</p>\n"},
    {.name = "extended_autolinks_after_form_feed_and_line_tabulation",
     .source = "a\fwww.commonmark.org a\vfoo@bar.baz",
     .expected =
         "<p>a\f<a href=\"http://www.commonmark.org\">www.commonmark.org</a> "
         "a\v<a href=\"mailto:foo@bar.baz\">foo@bar.baz</a></p>\n"},
    {.name = "extended_url_autolink_domain_starting_with_underscore",
     .source = "http://_a.b",
     .expected = "<p>http://_a.b</p>\n"},
    {.name = "extended_autolink_inside_brackets_that_are_not_a_link",
     .source = "[see www.sourcemeta.com]",
     .expected = "<p>[see www.sourcemeta.com]</p>\n"},
    // GFM section 6.9 trims a trailing question mark from an extended autolink,
    // which is the one character of the eight the suite never reaches
    {.name = "autolink_trailing_question_mark_is_trimmed",
     .source = "See www.example.com? ok",
     .expected = "<p>See <a href=\"http://www.example.com\">"
                 "www.example.com</a>? ok</p>\n"},
    // CommonMark section 6.2 requires an entity inside an absolute URI autolink
    // to be recognised rather than left as written
    {.name = "autolink_resolves_an_entity_inside_the_destination",
     .source = "<http://example.com/&amp;>",
     .expected = "<p><a href=\"http://example.com/&amp;\">"
                 "http://example.com/&amp;</a></p>\n"},
    // GFM section 6.9 trims trailing punctuation from an extended autolink, and
    // the resource part of an xmpp address is where a trailing dot has never
    // been seen
    {.name = "extended_autolink_xmpp_resource_trailing_dot_is_trimmed",
     .source = "xmpp:team@sourcemeta.com/resource.",
     .expected = "<p><a href=\"xmpp:team@sourcemeta.com/resource\">"
                 "xmpp:team@sourcemeta.com/resource</a>.</p>\n"},
    // GFM section 6.9: "Trailing punctuation (specifically, ?, !, ., ,, :, *,
    // _, and ~) will not be considered part of the autolink"
    {.name = "autolink_trailing_a_comma_is_trimmed",
     .source = "See www.example.com, ok",
     .expected = "<p>See <a href=\"http://www.example.com\">"
                 "www.example.com</a>, ok</p>\n"},
    // GFM section 6.9: "Trailing punctuation (specifically, ?, !, ., ,, :, *,
    // _, and ~) will not be considered part of the autolink"
    {.name = "autolink_trailing_a_colon_is_trimmed",
     .source = "See www.example.com: ok",
     .expected = "<p>See <a href=\"http://www.example.com\">"
                 "www.example.com</a>: ok</p>\n"},
    // GFM section 6.9: "Trailing punctuation (specifically, ?, !, ., ,, :, *,
    // _, and ~) will not be considered part of the autolink" The same section
    // also admits "no underscores may be present in the last two segments of
    // the domain", and that reading comes first, so the candidate is no
    // autolink rather than one with its tail trimmed
    {.name = "autolink_with_a_trailing_underscore_is_no_autolink",
     .source = "See www.example.com_ ok",
     .expected = "<p>See www.example.com_ ok</p>\n"},
    // GFM section 6.9: "Trailing punctuation (specifically, ?, !, ., ,, :, *,
    // _, and ~) will not be considered part of the autolink"
    {.name = "autolink_trailing_a_tilde_is_trimmed",
     .source = "See www.example.com~ ok",
     .expected = "<p>See <a href=\"http://www.example.com\">"
                 "www.example.com</a>~ ok</p>\n"},
    // A semicolon is not among the trailing punctuation that section lists. It
    // is excluded only where it closes an entity reference lookalike, so one
    // standing on its own stays part of the link
    {.name = "autolink_trailing_semicolon_without_an_entity_is_kept",
     .source = "See www.a.b; ok",
     .expected = "<p>See <a href=\"http://www.a.b;\">www.a.b;</a> ok</p>\n"},
    // GFM section 6.9 admits an extended autolink at the beginning of a line or
    // after whitespace or one of *, _, ~ and (. An address that starts a text
    // node has no character of its own to the left, so the boundary is whatever
    // node precedes it. Strong emphasis ends on one of those characters, so an
    // address behind it is an autolink
    {.name = "extended_autolink_email_after_strong_emphasis",
     .source = "**bold**user@example.com",
     .expected = "<p><strong>bold</strong>"
                 "<a href=\"mailto:user@example.com\">user@example.com</a>"
                 "</p>\n"},
    {.name = "extended_autolink_email_after_strikethrough",
     .source = "~~gone~~user@example.com",
     .expected = "<p><del>gone</del>"
                 "<a href=\"mailto:user@example.com\">user@example.com</a>"
                 "</p>\n"},
    {.name = "extended_autolink_email_after_a_soft_break",
     .source = "See\nuser@example.com",
     .expected = "<p>See\n"
                 "<a href=\"mailto:user@example.com\">user@example.com</a>"
                 "</p>\n"},
    {.name = "extended_autolink_email_after_a_hard_break",
     .source = "See  \nuser@example.com",
     .expected = "<p>See<br />\n"
                 "<a href=\"mailto:user@example.com\">user@example.com</a>"
                 "</p>\n"},
    // A node that ends on none of those characters leaves the address without
    // the boundary the section asks for, so it stays plain text
    {.name = "extended_autolink_email_after_raw_html_is_not_autolink",
     .source = "<span>user@example.com",
     .expected = "<p><!-- raw HTML omitted -->user@example.com</p>\n"},
    {.name = "extended_autolink_email_after_a_link_is_not_autolink",
     .source = "[one](/a)user@example.com",
     .expected = "<p><a href=\"/a\">one</a>user@example.com</p>\n"},
    {.name = "extended_autolink_email_after_an_image_is_not_autolink",
     .source = "![one](/a)user@example.com",
     .expected = "<p><img src=\"/a\" alt=\"one\" />user@example.com</p>\n"},
    {.name = "extended_autolink_email_after_a_code_span_is_not_autolink",
     .source = "`one`user@example.com",
     .expected = "<p><code>one</code>user@example.com</p>\n"},
    {.name =
         "extended_autolink_email_after_a_footnote_reference_is_not_autolink",
     .source = "Note[^1]user@example.com\n\n[^1]: Text",
     .expected =
         "<p>Note<sup class=\"footnote-ref\"><a href=\"#fn-1\" "
         "id=\"fnref-1\" data-footnote-ref>1</a></sup>user@example.com</p>\n"
         "<section class=\"footnotes\" data-footnotes>\n<ol>\n"
         "<li id=\"fn-1\">\n<p>Text <a href=\"#fnref-1\" "
         "class=\"footnote-backref\" data-footnote-backref "
         "data-footnote-backref-idx=\"1\" aria-label=\"Back to reference 1\">"
         "\xe2\x86\xa9</a></p>\n</li>\n</ol>\n</section>\n"},
    // A backslash escape becomes a text node of its own, so the node before the
    // address is text rather than a delimiter node, and the last character it
    // carries decides. An escaped asterisk is one of the characters GFM section
    // 6.9 admits
    {.name = "extended_autolink_email_after_an_escaped_asterisk",
     .source = "\\*user@example.com",
     .expected = "<p>*<a href=\"mailto:user@example.com\">"
                 "user@example.com</a></p>\n"},
    {.name =
         "extended_autolink_email_after_an_escaped_exclamation_is_not_autolink",
     .source = "\\!user@example.com",
     .expected = "<p>!user@example.com</p>\n"},
    // GFM section 6.5 keeps an angle bracket out of the URI of an autolink, so
    // the one inside closes nothing and the whole run stays text
    {.name = "angle_bracket_autolink_with_an_angle_bracket_in_the_uri",
     .source = "<http://example.com/a<b>",
     .expected = "<p>&lt;http://example.com/a<!-- raw HTML omitted --></p>\n"},
    // An angle bracket cannot be part of an extended autolink, so it ends the
    // one that runs into it
    {.name = "extended_autolink_ends_at_an_angle_bracket",
     .source = "See www.example.com<1 ok",
     .expected = "<p>See <a href=\"http://www.example.com\">"
                 "www.example.com</a>&lt;1 ok</p>\n"},
    // GFM section 6.9 lists the underscore among the trailing punctuation,
    // which a protocol autolink reaches since the rule about the last two
    // domain segments only governs the ones written without a protocol
    {.name = "extended_autolink_protocol_with_a_trailing_underscore_is_trimmed",
     .source = "See http://example.com/a_ ok",
     .expected = "<p>See <a href=\"http://example.com/a\">"
                 "http://example.com/a</a>_ ok</p>\n"},
    // The semicolon only leaves an autolink together with an entity reference
    // lookalike, which needs at least one alphanumeric character after its
    // ampersand, so an ampersand right before the semicolon keeps both
    {.name = "autolink_trailing_semicolon_after_a_bare_ampersand_is_kept",
     .source = "See www.a.b/&; ok",
     .expected = "<p>See <a href=\"http://www.a.b/&amp;;\">"
                 "www.a.b/&amp;;</a> ok</p>\n"},
    // GFM section 6.9 writes a scheme as "any sequence of 2-32 characters
    // beginning with an ASCII letter", so a longer one names no scheme and the
    // angle brackets stand for themselves
    {.name = "autolink_scheme_of_thirty_three_characters_is_not_an_autolink",
     .source = "<aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa:x>",
     .expected = "<p>&lt;aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa:x&gt;</p>\n"},
    {.name = "autolink_scheme_of_thirty_one_characters_is_an_autolink",
     .source = "<aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa:x>",
     .expected = "<p><a href=\"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa:x\">"
                 "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa:x</a></p>\n"},
    // GFM section 6.9 has an extended url autolink need a valid domain after
    // the scheme, so a scheme standing on its own names nothing to link to
    {.name = "extended_autolink_scheme_with_nothing_after_it",
     .source = "see http:// here",
     .expected = "<p>see http:// here</p>\n"},
    {.name = "extended_autolink_scheme_followed_by_no_domain_character",
     .source = "see http://! here",
     .expected = "<p>see http://! here</p>\n"},
    {.name = "extended_autolink_scheme_with_a_single_slash",
     .source = "see http:/x here",
     .expected = "<p>see http:/x here</p>\n"},
    {.name = "extended_autolink_bare_scheme_is_not_an_autolink",
     .source = "http://",
     .expected = "<p>http://</p>\n"},
    // That section has a valid domain carry "at least one period", so a single
    // segment is no domain
    {.name = "extended_autolink_domain_without_a_period",
     .source = "http://a",
     .expected = "<p>http://a</p>\n"},
    // GFM section 6.9 lets an extended autolink follow any of the characters
    // that also delimit emphasis, which an unpaired delimiter run is left as
    {.name = "extended_autolink_after_an_unpaired_emphasis_delimiter",
     .source = "*www.example.com",
     .expected = "<p>*<a href=\"http://www.example.com\">"
                 "www.example.com</a></p>\n"},
    {.name = "extended_autolink_after_an_unpaired_strong_delimiter",
     .source = "**www.example.com",
     .expected = "<p>**<a href=\"http://www.example.com\">"
                 "www.example.com</a></p>\n"},
    {.name = "two_extended_autolinks_in_one_paragraph",
     .source = "www.a.com www.b.com",
     .expected = "<p><a href=\"http://www.a.com\">www.a.com</a> "
                 "<a href=\"http://www.b.com\">www.b.com</a></p>\n"},
    // That section has the resource of an xmpp autolink made of alphanumerics,
    // at signs and periods, and strips a trailing period the way it does from a
    // domain, so a resource of nothing but periods leaves the slash behind
    {.name = "extended_autolink_xmpp_resource_of_only_periods",
     .source = "xmpp:foo@bar.baz/...",
     .expected = "<p><a href=\"xmpp:foo@bar.baz\">xmpp:foo@bar.baz</a>"
                 "/...</p>\n"},
    {.name = "extended_autolink_xmpp_followed_by_text",
     .source = "xmpp:foo@bar.baz and more",
     .expected = "<p><a href=\"xmpp:foo@bar.baz\">xmpp:foo@bar.baz</a>"
                 " and more</p>\n"},
    // GFM section 6.9 lets an extended autolink come only "at the beginning of
    // a line, after whitespace, or any of the delimiting characters *, _, ~,
    // and (", so one that follows code spans is no autolink
    {.name = "extended_autolink_after_a_code_span",
     .source = "`x`www.example.com\n",
     .expected = "<p><code>x</code>www.example.com</p>\n"},
    // An entity reference resolves to text, and the character it leaves behind
    // is what the autolink is weighed against
    {.name = "extended_autolink_after_an_entity_reference",
     .source = "&amp;www.example.com\n",
     .expected = "<p>&amp;www.example.com</p>\n"},
    // GFM section 6.9 ends an extended autolink at a `<`, so what follows one
    // stands outside the link
    {.name = "extended_autolink_ends_at_a_less_than",
     .source = "www.example.com<x\n",
     .expected = "<p><a href=\"http://www.example.com\">www.example.com</a>"
                 "&lt;x</p>\n"},
    // GFM section 6.9 recognises an extended url autolink by one of the schemes
    // http:// and https://, so a path separator that no scheme precedes is text
    {.name = "extended_autolink_scheme_separator_without_a_scheme",
     .source = "a ://b\n",
     .expected = "<p>a ://b</p>\n"},
    // GFM section 6.8 closes an autolink with a greater than sign, so one that
    // the input ends before is text
    {.name = "uri_autolink_that_the_input_ends_before_closing",
     .source = "<http://example.com",
     .expected = "<p>&lt;http://example.com</p>\n"},
    // GFM section 6.9 separates the segments of the domain of an email autolink
    // with periods, and "there must be at least one period", which a period
    // that opens the domain does not give it
    {.name = "email_autolink_whose_domain_opens_with_a_period",
     .source = "a@.b.c\n",
     .expected = "<p>a@.b.c</p>\n"},
    // GFM section 6.9: "only . may occur at the end of the email address, in
    // which case it will not be considered part of the address"
    {.name = "email_autolink_whose_period_is_followed_by_more_text",
     .source = "foo@bar.com. baz\n",
     .expected =
         "<p><a href=\"mailto:foo@bar.com\">foo@bar.com</a>. baz</p>\n"},
    // GFM section 6.9 only recognises an autolink at the beginning of a line,
    // after whitespace, or after one of *, _, ~ and (, which the end of the
    // address before it is none of
    {.name = "email_autolink_right_after_another_address",
     .source = "x@y.z+a@b.c\n",
     .expected = "<p><a href=\"mailto:x@y.z\">x@y.z</a>+a@b.c</p>\n"},
    // GFM section 6.9 recognises an autolink after whitespace, which GFM
    // section 2.1 counts a carriage return as, and GFM section 6.2 reads one
    // written as a character reference
    {.name = "email_autolink_after_a_carriage_return_reference",
     .source = "&#13;a@b.com\n",
     .expected = "<p>\r<a href=\"mailto:a@b.com\">a@b.com</a></p>\n"}) {
  EXPECT_EQ(sourcemeta::core::markdown_to_html(test_case.source),
            test_case.expected);
}
