#include <sourcemeta/core/markdown.h>
#include <sourcemeta/core/test.h>

#include <string_view> // std::string_view

struct SpecInline {
  std::string_view name;
  std::string_view source;
  std::string_view expected;
};

TEST_TABLE(
    SpecInline,
    // The specification example renders the apostrophe as is, which is the same
    // HTML
    {.name = "example_308",
     .source = "\\!\\\"\\#\\$\\%\\&\\'\\(\\)\\*\\+\\,\\-\\.\\/"
               "\\:\\;\\<\\=\\>\\?\\@\\[\\\\\\]\\^\\_\\`\\{\\|\\}\\~\n",
     .expected =
         "<p>!&quot;#$%&amp;&#39;()*+,-./:;&lt;=&gt;?@[\\]^_`{|}~</p>\n"},
    {.name = "example_309",
     .source = "\\\t\\A\\a\\ \\3\\\xCF\x86\\\xC2\xAB\n",
     .expected = "<p>\\\t\\A\\a\\ \\3\\\xCF\x86\\\xC2\xAB</p>\n"},
    {.name = "example_310",
     .source = "\\*not emphasized*\n"
               "\\<br/> not a tag\n"
               "\\[not a link](/foo)\n"
               "\\`not code`\n"
               "1\\. not a list\n"
               "\\* not a list\n"
               "\\# not a heading\n"
               "\\[foo]: /url \"not a reference\"\n"
               "\\&ouml; not a character entity\n",
     .expected = "<p>*not emphasized*\n"
                 "&lt;br/&gt; not a tag\n"
                 "[not a link](/foo)\n"
                 "`not code`\n"
                 "1. not a list\n"
                 "* not a list\n"
                 "# not a heading\n"
                 "[foo]: /url &quot;not a reference&quot;\n"
                 "&amp;ouml; not a character entity</p>\n"},
    {.name = "example_311",
     .source = "\\\\*emphasis*\n",
     .expected = "<p>\\<em>emphasis</em></p>\n"},
    {.name = "example_312",
     .source = "foo\\\n"
               "bar\n",
     .expected = "<p>foo<br />\n"
                 "bar</p>\n"},
    {.name = "example_313",
     .source = "`` \\[\\` ``\n",
     .expected = "<p><code>\\[\\`</code></p>\n"},
    {.name = "example_314",
     .source = "    \\[\\]\n",
     .expected = "<pre><code>\\[\\]\n"
                 "</code></pre>\n"},
    {.name = "example_315",
     .source = "~~~\n"
               "\\[\\]\n"
               "~~~\n",
     .expected = "<pre><code>\\[\\]\n"
                 "</code></pre>\n"},
    {.name = "example_316",
     .source = "<http://example.com?find=\\*>\n",
     .expected = "<p><a "
                 "href=\"http://example.com?find=%5C*\">http://"
                 "example.com?find=\\*</a></p>\n"},
    {.name = "example_317",
     .source = "<a href=\"/bar\\/)\">\n",
     .expected = "<a href=\"/bar\\/)\">\n"},
    {.name = "example_318",
     .source = "[foo](/bar\\* \"ti\\*tle\")\n",
     .expected = "<p><a href=\"/bar*\" title=\"ti*tle\">foo</a></p>\n"},
    {.name = "example_319",
     .source = "[foo]\n"
               "\n"
               "[foo]: /bar\\* \"ti\\*tle\"\n",
     .expected = "<p><a href=\"/bar*\" title=\"ti*tle\">foo</a></p>\n"},
    {.name = "example_320",
     .source = "``` foo\\+bar\n"
               "foo\n"
               "```\n",
     .expected = "<pre><code class=\"language-foo+bar\">foo\n"
                 "</code></pre>\n"},
    // The specification example renders the no-break space as is, which is the
    // same HTML
    {.name = "example_321",
     .source = "&nbsp; &amp; &copy; &AElig; &Dcaron;\n"
               "&frac34; &HilbertSpace; &DifferentialD;\n"
               "&ClockwiseContourIntegral; &ngE;\n",
     .expected = "<p>&nbsp; &amp; \xC2\xA9 \xC3\x86 \xC4\x8E\n"
                 "\xC2\xBE \xE2\x84\x8B \xE2\x85\x86\n"
                 "\xE2\x88\xB2 \xE2\x89\xA7\xCC\xB8</p>\n"},
    {.name = "example_322",
     .source = "&#35; &#1234; &#992; &#0;\n",
     .expected = "<p># \xD3\x92 \xCF\xA0 \xEF\xBF\xBD</p>\n"},
    {.name = "example_323",
     .source = "&#X22; &#XD06; &#xcab;\n",
     .expected = "<p>&quot; \xE0\xB4\x86 \xE0\xB2\xAB</p>\n"},
    {.name = "example_324",
     .source = "&nbsp &x; &#; &#x;\n"
               "&#87654321;\n"
               "&#abcdef0;\n"
               "&ThisIsNotDefined; &hi?;\n",
     .expected = "<p>&amp;nbsp &amp;x; &amp;#; &amp;#x;\n"
                 "&amp;#87654321;\n"
                 "&amp;#abcdef0;\n"
                 "&amp;ThisIsNotDefined; &amp;hi?;</p>\n"},
    {.name = "example_325",
     .source = "&copy\n",
     .expected = "<p>&amp;copy</p>\n"},
    {.name = "example_326",
     .source = "&MadeUpEntity;\n",
     .expected = "<p>&amp;MadeUpEntity;</p>\n"},
    {.name = "example_327",
     .source = "<a href=\"&ouml;&ouml;.html\">\n",
     .expected = "<a href=\"&ouml;&ouml;.html\">\n"},
    {.name = "example_328",
     .source = "[foo](/f&ouml;&ouml; \"f&ouml;&ouml;\")\n",
     .expected = "<p><a href=\"/f%C3%B6%C3%B6\" "
                 "title=\"f\xC3\xB6\xC3\xB6\">foo</a></p>\n"},
    {.name = "example_329",
     .source = "[foo]\n"
               "\n"
               "[foo]: /f&ouml;&ouml; \"f&ouml;&ouml;\"\n",
     .expected = "<p><a href=\"/f%C3%B6%C3%B6\" "
                 "title=\"f\xC3\xB6\xC3\xB6\">foo</a></p>\n"},
    {.name = "example_330",
     .source = "``` f&ouml;&ouml;\n"
               "foo\n"
               "```\n",
     .expected = "<pre><code class=\"language-f\xC3\xB6\xC3\xB6\">foo\n"
                 "</code></pre>\n"},
    {.name = "example_331",
     .source = "`f&ouml;&ouml;`\n",
     .expected = "<p><code>f&amp;ouml;&amp;ouml;</code></p>\n"},
    {.name = "example_332",
     .source = "    f&ouml;f&ouml;\n",
     .expected = "<pre><code>f&amp;ouml;f&amp;ouml;\n"
                 "</code></pre>\n"},
    {.name = "example_333",
     .source = "&#42;foo&#42;\n"
               "*foo*\n",
     .expected = "<p>*foo*\n"
                 "<em>foo</em></p>\n"},
    {.name = "example_334",
     .source = "&#42; foo\n"
               "\n"
               "* foo\n",
     .expected = "<p>* foo</p>\n"
                 "<ul>\n"
                 "<li>foo</li>\n"
                 "</ul>\n"},
    {.name = "example_335",
     .source = "foo&#10;&#10;bar\n",
     .expected = "<p>foo\n"
                 "\n"
                 "bar</p>\n"},
    {.name = "example_336",
     .source = "&#9;foo\n",
     .expected = "<p>\tfoo</p>\n"},
    {.name = "example_337",
     .source = "[a](url &quot;tit&quot;)\n",
     .expected = "<p>[a](url &quot;tit&quot;)</p>\n"},
    {.name = "example_338",
     .source = "`foo`\n",
     .expected = "<p><code>foo</code></p>\n"},
    {.name = "example_339",
     .source = "`` foo ` bar ``\n",
     .expected = "<p><code>foo ` bar</code></p>\n"},
    {.name = "example_340",
     .source = "` `` `\n",
     .expected = "<p><code>``</code></p>\n"},
    {.name = "example_341",
     .source = "`  ``  `\n",
     .expected = "<p><code> `` </code></p>\n"},
    {.name = "example_342",
     .source = "` a`\n",
     .expected = "<p><code> a</code></p>\n"},
    // The specification example renders the no-break space as is, which is the
    // same HTML
    {.name = "example_343",
     .source = "`\xC2\xA0"
               "b\xC2\xA0`\n",
     .expected = "<p><code>&nbsp;b&nbsp;</code></p>\n"},
    // The specification example renders the no-break space as is, which is the
    // same HTML
    {.name = "example_344",
     .source = "`\xC2\xA0`\n"
               "`  `\n",
     .expected = "<p><code>&nbsp;</code>\n"
                 "<code>  </code></p>\n"},
    {.name = "example_345",
     .source = "``\n"
               "foo\n"
               "bar  \n"
               "baz\n"
               "``\n",
     .expected = "<p><code>foo bar   baz</code></p>\n"},
    {.name = "example_346",
     .source = "``\n"
               "foo \n"
               "``\n",
     .expected = "<p><code>foo </code></p>\n"},
    {.name = "example_347",
     .source = "`foo   bar \n"
               "baz`\n",
     .expected = "<p><code>foo   bar  baz</code></p>\n"},
    {.name = "example_348",
     .source = "`foo\\`bar`\n",
     .expected = "<p><code>foo\\</code>bar`</p>\n"},
    {.name = "example_349",
     .source = "``foo`bar``\n",
     .expected = "<p><code>foo`bar</code></p>\n"},
    {.name = "example_350",
     .source = "` foo `` bar `\n",
     .expected = "<p><code>foo `` bar</code></p>\n"},
    {.name = "example_351",
     .source = "*foo`*`\n",
     .expected = "<p>*foo<code>*</code></p>\n"},
    {.name = "example_352",
     .source = "[not a `link](/foo`)\n",
     .expected = "<p>[not a <code>link](/foo</code>)</p>\n"},
    {.name = "example_353",
     .source = "`<a href=\"`\">`\n",
     .expected = "<p><code>&lt;a href=&quot;</code>&quot;&gt;`</p>\n"},
    {.name = "example_354",
     .source = "<a href=\"`\">`\n",
     .expected = "<p><a href=\"`\">`</p>\n"},
    {.name = "example_355",
     .source = "`<http://foo.bar.`baz>`\n",
     .expected = "<p><code>&lt;http://foo.bar.</code>baz&gt;`</p>\n"},
    {.name = "example_356",
     .source = "<http://foo.bar.`baz>`\n",
     .expected =
         "<p><a href=\"http://foo.bar.%60baz\">http://foo.bar.`baz</a>`</p>\n"},
    {.name = "example_357",
     .source = "```foo``\n",
     .expected = "<p>```foo``</p>\n"},
    {.name = "example_358", .source = "`foo\n", .expected = "<p>`foo</p>\n"},
    {.name = "example_359",
     .source = "`foo``bar``\n",
     .expected = "<p>`foo<code>bar</code></p>\n"},
    {.name = "example_360",
     .source = "*foo bar*\n",
     .expected = "<p><em>foo bar</em></p>\n"},
    {.name = "example_361",
     .source = "a * foo bar*\n",
     .expected = "<p>a * foo bar*</p>\n"},
    {.name = "example_362",
     .source = "a*\"foo\"*\n",
     .expected = "<p>a*&quot;foo&quot;*</p>\n"},
    // The specification example renders the no-break space as is, which is the
    // same HTML
    {.name = "example_363",
     .source = "*\xC2\xA0"
               "a\xC2\xA0*\n",
     .expected = "<p>*&nbsp;a&nbsp;*</p>\n"},
    {.name = "example_364",
     .source = "foo*bar*\n",
     .expected = "<p>foo<em>bar</em></p>\n"},
    {.name = "example_365",
     .source = "5*6*78\n",
     .expected = "<p>5<em>6</em>78</p>\n"},
    {.name = "example_366",
     .source = "_foo bar_\n",
     .expected = "<p><em>foo bar</em></p>\n"},
    {.name = "example_367",
     .source = "_ foo bar_\n",
     .expected = "<p>_ foo bar_</p>\n"},
    {.name = "example_368",
     .source = "a_\"foo\"_\n",
     .expected = "<p>a_&quot;foo&quot;_</p>\n"},
    {.name = "example_369",
     .source = "foo_bar_\n",
     .expected = "<p>foo_bar_</p>\n"},
    {.name = "example_370",
     .source = "5_6_78\n",
     .expected = "<p>5_6_78</p>\n"},
    {.name = "example_371",
     .source =
         "\xD0\xBF\xD1\x80\xD0\xB8\xD1\x81\xD1\x82\xD0\xB0\xD0\xBD\xD1\x8F\xD0"
         "\xBC"
         "_\xD1\x81\xD1\x82\xD1\x80\xD0\xB5\xD0\xBC\xD1\x8F\xD1\x82\xD1\x81\xD1"
         "\x8F_\n",
     .expected =
         "<p>"
         "\xD0\xBF\xD1\x80\xD0\xB8\xD1\x81\xD1\x82\xD0\xB0\xD0\xBD\xD1\x8F\xD0"
         "\xBC"
         "_\xD1\x81\xD1\x82\xD1\x80\xD0\xB5\xD0\xBC\xD1\x8F\xD1\x82\xD1\x81\xD1"
         "\x8F_</p>\n"},
    {.name = "example_372",
     .source = "aa_\"bb\"_cc\n",
     .expected = "<p>aa_&quot;bb&quot;_cc</p>\n"},
    {.name = "example_373",
     .source = "foo-_(bar)_\n",
     .expected = "<p>foo-<em>(bar)</em></p>\n"},
    {.name = "example_374", .source = "_foo*\n", .expected = "<p>_foo*</p>\n"},
    {.name = "example_375",
     .source = "*foo bar *\n",
     .expected = "<p>*foo bar *</p>\n"},
    {.name = "example_376",
     .source = "*foo bar\n"
               "*\n",
     .expected = "<p>*foo bar\n"
                 "*</p>\n"},
    {.name = "example_377",
     .source = "*(*foo)\n",
     .expected = "<p>*(*foo)</p>\n"},
    {.name = "example_378",
     .source = "*(*foo*)*\n",
     .expected = "<p><em>(<em>foo</em>)</em></p>\n"},
    {.name = "example_379",
     .source = "*foo*bar\n",
     .expected = "<p><em>foo</em>bar</p>\n"},
    {.name = "example_380",
     .source = "_foo bar _\n",
     .expected = "<p>_foo bar _</p>\n"},
    {.name = "example_381",
     .source = "_(_foo)\n",
     .expected = "<p>_(_foo)</p>\n"},
    {.name = "example_382",
     .source = "_(_foo_)_\n",
     .expected = "<p><em>(<em>foo</em>)</em></p>\n"},
    {.name = "example_383",
     .source = "_foo_bar\n",
     .expected = "<p>_foo_bar</p>\n"},
    {.name = "example_384",
     .source =
         "_\xD0\xBF\xD1\x80\xD0\xB8\xD1\x81\xD1\x82\xD0\xB0\xD0\xBD\xD1\x8F\xD0"
         "\xBC_"
         "\xD1\x81\xD1\x82\xD1\x80\xD0\xB5\xD0\xBC\xD1\x8F\xD1\x82\xD1\x81\xD1"
         "\x8F"
         "\n",
     .expected =
         "<p>_"
         "\xD0\xBF\xD1\x80\xD0\xB8\xD1\x81\xD1\x82\xD0\xB0\xD0\xBD\xD1\x8F\xD0"
         "\xBC"
         "_\xD1\x81\xD1\x82\xD1\x80\xD0\xB5\xD0\xBC\xD1\x8F\xD1\x82\xD1\x81\xD1"
         "\x8F</p>\n"},
    {.name = "example_385",
     .source = "_foo_bar_baz_\n",
     .expected = "<p><em>foo_bar_baz</em></p>\n"},
    {.name = "example_386",
     .source = "_(bar)_.\n",
     .expected = "<p><em>(bar)</em>.</p>\n"},
    {.name = "example_387",
     .source = "**foo bar**\n",
     .expected = "<p><strong>foo bar</strong></p>\n"},
    {.name = "example_388",
     .source = "** foo bar**\n",
     .expected = "<p>** foo bar**</p>\n"},
    {.name = "example_389",
     .source = "a**\"foo\"**\n",
     .expected = "<p>a**&quot;foo&quot;**</p>\n"},
    {.name = "example_390",
     .source = "foo**bar**\n",
     .expected = "<p>foo<strong>bar</strong></p>\n"},
    {.name = "example_391",
     .source = "__foo bar__\n",
     .expected = "<p><strong>foo bar</strong></p>\n"},
    {.name = "example_392",
     .source = "__ foo bar__\n",
     .expected = "<p>__ foo bar__</p>\n"},
    {.name = "example_393",
     .source = "__\n"
               "foo bar__\n",
     .expected = "<p>__\n"
                 "foo bar__</p>\n"},
    {.name = "example_394",
     .source = "a__\"foo\"__\n",
     .expected = "<p>a__&quot;foo&quot;__</p>\n"},
    {.name = "example_395",
     .source = "foo__bar__\n",
     .expected = "<p>foo__bar__</p>\n"},
    {.name = "example_396",
     .source = "5__6__78\n",
     .expected = "<p>5__6__78</p>\n"},
    {.name = "example_397",
     .source = "\xD0\xBF\xD1\x80\xD0\xB8\xD1\x81\xD1\x82\xD0\xB0\xD0\xBD\xD1"
               "\x8F\xD0\xBC"
               "__"
               "\xD1\x81\xD1\x82\xD1\x80\xD0\xB5\xD0\xBC\xD1\x8F\xD1\x82\xD1"
               "\x81\xD1\x8F"
               "__\n",
     .expected = "<p>"
                 "\xD0\xBF\xD1\x80\xD0\xB8\xD1\x81\xD1\x82\xD0\xB0\xD0\xBD"
                 "\xD1\x8F\xD0\xBC__"
                 "\xD1\x81\xD1\x82\xD1\x80\xD0\xB5\xD0\xBC\xD1\x8F\xD1\x82"
                 "\xD1\x81\xD1\x8F__</p>\n"},
    {.name = "example_398",
     .source = "__foo, __bar__, baz__\n",
     .expected = "<p><strong>foo, <strong>bar</strong>, baz</strong></p>\n"},
    {.name = "example_399",
     .source = "foo-__(bar)__\n",
     .expected = "<p>foo-<strong>(bar)</strong></p>\n"},
    {.name = "example_400",
     .source = "**foo bar **\n",
     .expected = "<p>**foo bar **</p>\n"},
    {.name = "example_401",
     .source = "**(**foo)\n",
     .expected = "<p>**(**foo)</p>\n"},
    {.name = "example_402",
     .source = "*(**foo**)*\n",
     .expected = "<p><em>(<strong>foo</strong>)</em></p>\n"},
    {.name = "example_403",
     .source = "**Gomphocarpus (*Gomphocarpus physocarpus*, syn.\n"
               "*Asclepias physocarpa*)**\n",
     .expected =
         "<p><strong>Gomphocarpus (<em>Gomphocarpus physocarpus</em>, syn.\n"
         "<em>Asclepias physocarpa</em>)</strong></p>\n"},
    {.name = "example_404",
     .source = "**foo \"*bar*\" foo**\n",
     .expected = "<p><strong>foo &quot;<em>bar</em>&quot; foo</strong></p>\n"},
    {.name = "example_405",
     .source = "**foo**bar\n",
     .expected = "<p><strong>foo</strong>bar</p>\n"},
    {.name = "example_406",
     .source = "__foo bar __\n",
     .expected = "<p>__foo bar __</p>\n"},
    {.name = "example_407",
     .source = "__(__foo)\n",
     .expected = "<p>__(__foo)</p>\n"},
    {.name = "example_408",
     .source = "_(__foo__)_\n",
     .expected = "<p><em>(<strong>foo</strong>)</em></p>\n"},
    {.name = "example_409",
     .source = "__foo__bar\n",
     .expected = "<p>__foo__bar</p>\n"},
    {.name = "example_410",
     .source = "__"
               "\xD0\xBF\xD1\x80\xD0\xB8\xD1\x81\xD1\x82\xD0\xB0\xD0\xBD\xD1"
               "\x8F\xD0\xBC"
               "__"
               "\xD1\x81\xD1\x82\xD1\x80\xD0\xB5\xD0\xBC\xD1\x8F\xD1\x82\xD1"
               "\x81\xD1\x8F"
               "\n",
     .expected = "<p>__"
                 "\xD0\xBF\xD1\x80\xD0\xB8\xD1\x81\xD1\x82\xD0\xB0\xD0\xBD"
                 "\xD1\x8F\xD0\xBC__"
                 "\xD1\x81\xD1\x82\xD1\x80\xD0\xB5\xD0\xBC\xD1\x8F\xD1\x82"
                 "\xD1\x81\xD1\x8F</p>\n"},
    {.name = "example_411",
     .source = "__foo__bar__baz__\n",
     .expected = "<p><strong>foo__bar__baz</strong></p>\n"},
    {.name = "example_412",
     .source = "__(bar)__.\n",
     .expected = "<p><strong>(bar)</strong>.</p>\n"},
    {.name = "example_413",
     .source = "*foo [bar](/url)*\n",
     .expected = "<p><em>foo <a href=\"/url\">bar</a></em></p>\n"},
    {.name = "example_414",
     .source = "*foo\n"
               "bar*\n",
     .expected = "<p><em>foo\n"
                 "bar</em></p>\n"},
    {.name = "example_415",
     .source = "_foo __bar__ baz_\n",
     .expected = "<p><em>foo <strong>bar</strong> baz</em></p>\n"},
    {.name = "example_416",
     .source = "_foo _bar_ baz_\n",
     .expected = "<p><em>foo <em>bar</em> baz</em></p>\n"},
    {.name = "example_417",
     .source = "__foo_ bar_\n",
     .expected = "<p><em><em>foo</em> bar</em></p>\n"},
    {.name = "example_418",
     .source = "*foo *bar**\n",
     .expected = "<p><em>foo <em>bar</em></em></p>\n"},
    {.name = "example_419",
     .source = "*foo **bar** baz*\n",
     .expected = "<p><em>foo <strong>bar</strong> baz</em></p>\n"},
    {.name = "example_420",
     .source = "*foo**bar**baz*\n",
     .expected = "<p><em>foo<strong>bar</strong>baz</em></p>\n"},
    {.name = "example_421",
     .source = "*foo**bar*\n",
     .expected = "<p><em>foo**bar</em></p>\n"},
    {.name = "example_422",
     .source = "***foo** bar*\n",
     .expected = "<p><em><strong>foo</strong> bar</em></p>\n"},
    {.name = "example_423",
     .source = "*foo **bar***\n",
     .expected = "<p><em>foo <strong>bar</strong></em></p>\n"},
    {.name = "example_424",
     .source = "*foo**bar***\n",
     .expected = "<p><em>foo<strong>bar</strong></em></p>\n"},
    {.name = "example_425",
     .source = "foo***bar***baz\n",
     .expected = "<p>foo<em><strong>bar</strong></em>baz</p>\n"},
    {.name = "example_426",
     .source = "foo******bar*********baz\n",
     .expected = "<p>foo<strong><strong><strong>bar</strong></strong></"
                 "strong>***baz</p>\n"},
    {.name = "example_427",
     .source = "*foo **bar *baz* bim** bop*\n",
     .expected =
         "<p><em>foo <strong>bar <em>baz</em> bim</strong> bop</em></p>\n"},
    {.name = "example_428",
     .source = "*foo [*bar*](/url)*\n",
     .expected = "<p><em>foo <a href=\"/url\"><em>bar</em></a></em></p>\n"},
    {.name = "example_429",
     .source = "** is not an empty emphasis\n",
     .expected = "<p>** is not an empty emphasis</p>\n"},
    {.name = "example_430",
     .source = "**** is not an empty strong emphasis\n",
     .expected = "<p>**** is not an empty strong emphasis</p>\n"},
    {.name = "example_431",
     .source = "**foo [bar](/url)**\n",
     .expected = "<p><strong>foo <a href=\"/url\">bar</a></strong></p>\n"},
    {.name = "example_432",
     .source = "**foo\n"
               "bar**\n",
     .expected = "<p><strong>foo\n"
                 "bar</strong></p>\n"},
    {.name = "example_433",
     .source = "__foo _bar_ baz__\n",
     .expected = "<p><strong>foo <em>bar</em> baz</strong></p>\n"},
    {.name = "example_434",
     .source = "__foo __bar__ baz__\n",
     .expected = "<p><strong>foo <strong>bar</strong> baz</strong></p>\n"},
    {.name = "example_435",
     .source = "____foo__ bar__\n",
     .expected = "<p><strong><strong>foo</strong> bar</strong></p>\n"},
    {.name = "example_436",
     .source = "**foo **bar****\n",
     .expected = "<p><strong>foo <strong>bar</strong></strong></p>\n"},
    {.name = "example_437",
     .source = "**foo *bar* baz**\n",
     .expected = "<p><strong>foo <em>bar</em> baz</strong></p>\n"},
    {.name = "example_438",
     .source = "**foo*bar*baz**\n",
     .expected = "<p><strong>foo<em>bar</em>baz</strong></p>\n"},
    {.name = "example_439",
     .source = "***foo* bar**\n",
     .expected = "<p><strong><em>foo</em> bar</strong></p>\n"},
    {.name = "example_440",
     .source = "**foo *bar***\n",
     .expected = "<p><strong>foo <em>bar</em></strong></p>\n"},
    {.name = "example_441",
     .source = "**foo *bar **baz**\n"
               "bim* bop**\n",
     .expected = "<p><strong>foo <em>bar <strong>baz</strong>\n"
                 "bim</em> bop</strong></p>\n"},
    {.name = "example_442",
     .source = "**foo [*bar*](/url)**\n",
     .expected =
         "<p><strong>foo <a href=\"/url\"><em>bar</em></a></strong></p>\n"},
    {.name = "example_443",
     .source = "__ is not an empty emphasis\n",
     .expected = "<p>__ is not an empty emphasis</p>\n"},
    {.name = "example_444",
     .source = "____ is not an empty strong emphasis\n",
     .expected = "<p>____ is not an empty strong emphasis</p>\n"},
    {.name = "example_445",
     .source = "foo ***\n",
     .expected = "<p>foo ***</p>\n"},
    {.name = "example_446",
     .source = "foo *\\**\n",
     .expected = "<p>foo <em>*</em></p>\n"},
    {.name = "example_447",
     .source = "foo *_*\n",
     .expected = "<p>foo <em>_</em></p>\n"},
    {.name = "example_448",
     .source = "foo *****\n",
     .expected = "<p>foo *****</p>\n"},
    {.name = "example_449",
     .source = "foo **\\***\n",
     .expected = "<p>foo <strong>*</strong></p>\n"},
    {.name = "example_450",
     .source = "foo **_**\n",
     .expected = "<p>foo <strong>_</strong></p>\n"},
    {.name = "example_451",
     .source = "**foo*\n",
     .expected = "<p>*<em>foo</em></p>\n"},
    {.name = "example_452",
     .source = "*foo**\n",
     .expected = "<p><em>foo</em>*</p>\n"},
    {.name = "example_453",
     .source = "***foo**\n",
     .expected = "<p>*<strong>foo</strong></p>\n"},
    {.name = "example_454",
     .source = "****foo*\n",
     .expected = "<p>***<em>foo</em></p>\n"},
    {.name = "example_455",
     .source = "**foo***\n",
     .expected = "<p><strong>foo</strong>*</p>\n"},
    {.name = "example_456",
     .source = "*foo****\n",
     .expected = "<p><em>foo</em>***</p>\n"},
    {.name = "example_457",
     .source = "foo ___\n",
     .expected = "<p>foo ___</p>\n"},
    {.name = "example_458",
     .source = "foo _\\__\n",
     .expected = "<p>foo <em>_</em></p>\n"},
    {.name = "example_459",
     .source = "foo _*_\n",
     .expected = "<p>foo <em>*</em></p>\n"},
    {.name = "example_460",
     .source = "foo _____\n",
     .expected = "<p>foo _____</p>\n"},
    {.name = "example_461",
     .source = "foo __\\___\n",
     .expected = "<p>foo <strong>_</strong></p>\n"},
    {.name = "example_462",
     .source = "foo __*__\n",
     .expected = "<p>foo <strong>*</strong></p>\n"},
    {.name = "example_463",
     .source = "__foo_\n",
     .expected = "<p>_<em>foo</em></p>\n"},
    {.name = "example_464",
     .source = "_foo__\n",
     .expected = "<p><em>foo</em>_</p>\n"},
    {.name = "example_465",
     .source = "___foo__\n",
     .expected = "<p>_<strong>foo</strong></p>\n"},
    {.name = "example_466",
     .source = "____foo_\n",
     .expected = "<p>___<em>foo</em></p>\n"},
    {.name = "example_467",
     .source = "__foo___\n",
     .expected = "<p><strong>foo</strong>_</p>\n"},
    {.name = "example_468",
     .source = "_foo____\n",
     .expected = "<p><em>foo</em>___</p>\n"},
    {.name = "example_469",
     .source = "**foo**\n",
     .expected = "<p><strong>foo</strong></p>\n"},
    {.name = "example_470",
     .source = "*_foo_*\n",
     .expected = "<p><em><em>foo</em></em></p>\n"},
    {.name = "example_471",
     .source = "__foo__\n",
     .expected = "<p><strong>foo</strong></p>\n"},
    {.name = "example_472",
     .source = "_*foo*_\n",
     .expected = "<p><em><em>foo</em></em></p>\n"},
    {.name = "example_473",
     .source = "****foo****\n",
     .expected = "<p><strong><strong>foo</strong></strong></p>\n"},
    {.name = "example_474",
     .source = "____foo____\n",
     .expected = "<p><strong><strong>foo</strong></strong></p>\n"},
    {.name = "example_475",
     .source = "******foo******\n",
     .expected =
         "<p><strong><strong><strong>foo</strong></strong></strong></p>\n"},
    {.name = "example_476",
     .source = "***foo***\n",
     .expected = "<p><em><strong>foo</strong></em></p>\n"},
    {.name = "example_477",
     .source = "_____foo_____\n",
     .expected = "<p><em><strong><strong>foo</strong></strong></em></p>\n"},
    {.name = "example_478",
     .source = "*foo _bar* baz_\n",
     .expected = "<p><em>foo _bar</em> baz_</p>\n"},
    {.name = "example_479",
     .source = "*foo __bar *baz bim__ bam*\n",
     .expected = "<p><em>foo <strong>bar *baz bim</strong> bam</em></p>\n"},
    {.name = "example_480",
     .source = "**foo **bar baz**\n",
     .expected = "<p>**foo <strong>bar baz</strong></p>\n"},
    {.name = "example_481",
     .source = "*foo *bar baz*\n",
     .expected = "<p>*foo <em>bar baz</em></p>\n"},
    {.name = "example_482",
     .source = "*[bar*](/url)\n",
     .expected = "<p>*<a href=\"/url\">bar*</a></p>\n"},
    {.name = "example_483",
     .source = "_foo [bar_](/url)\n",
     .expected = "<p>_foo <a href=\"/url\">bar_</a></p>\n"},
    {.name = "example_484",
     .source = "*<img src=\"foo\" title=\"*\"/>\n",
     .expected = "<p>*<img src=\"foo\" title=\"*\"/></p>\n"},
    {.name = "example_485",
     .source = "**<a href=\"**\">\n",
     .expected = "<p>**<a href=\"**\"></p>\n"},
    {.name = "example_486",
     .source = "__<a href=\"__\">\n",
     .expected = "<p>__<a href=\"__\"></p>\n"},
    {.name = "example_487",
     .source = "*a `*`*\n",
     .expected = "<p><em>a <code>*</code></em></p>\n"},
    {.name = "example_488",
     .source = "_a `_`_\n",
     .expected = "<p><em>a <code>_</code></em></p>\n"},
    {.name = "example_489",
     .source = "**a<http://foo.bar/?q=**>\n",
     .expected =
         "<p>**a<a "
         "href=\"http://foo.bar/?q=**\">http://foo.bar/?q=**</a></p>\n"},
    {.name = "example_490",
     .source = "__a<http://foo.bar/?q=__>\n",
     .expected =
         "<p>__a<a "
         "href=\"http://foo.bar/?q=__\">http://foo.bar/?q=__</a></p>\n"},
    {.name = "example_491",
     .source = "~~Hi~~ Hello, ~there~ world!\n",
     .expected = "<p><del>Hi</del> Hello, <del>there</del> world!</p>\n"},
    {.name = "example_492",
     .source = "This ~~has a\n"
               "\n"
               "new paragraph~~.\n",
     .expected = "<p>This ~~has a</p>\n"
                 "<p>new paragraph~~.</p>\n"},
    {.name = "example_493",
     .source = "This will ~~~not~~~ strike.\n",
     .expected = "<p>This will ~~~not~~~ strike.</p>\n"},
    {.name = "example_494",
     .source = "[link](/uri \"title\")\n",
     .expected = "<p><a href=\"/uri\" title=\"title\">link</a></p>\n"},
    {.name = "example_495",
     .source = "[link](/uri)\n",
     .expected = "<p><a href=\"/uri\">link</a></p>\n"},
    {.name = "example_496",
     .source = "[link]()\n",
     .expected = "<p><a href=\"\">link</a></p>\n"},
    {.name = "example_497",
     .source = "[link](<>)\n",
     .expected = "<p><a href=\"\">link</a></p>\n"},
    {.name = "example_498",
     .source = "[link](/my uri)\n",
     .expected = "<p>[link](/my uri)</p>\n"},
    {.name = "example_499",
     .source = "[link](</my uri>)\n",
     .expected = "<p><a href=\"/my%20uri\">link</a></p>\n"},
    {.name = "example_500",
     .source = "[link](foo\n"
               "bar)\n",
     .expected = "<p>[link](foo\n"
                 "bar)</p>\n"},
    {.name = "example_501",
     .source = "[link](<foo\n"
               "bar>)\n",
     .expected = "<p>[link](<foo\n"
                 "bar>)</p>\n"},
    {.name = "example_502",
     .source = "[a](<b)c>)\n",
     .expected = "<p><a href=\"b)c\">a</a></p>\n"},
    {.name = "example_503",
     .source = "[link](<foo\\>)\n",
     .expected = "<p>[link](&lt;foo&gt;)</p>\n"},
    {.name = "example_504",
     .source = "[a](<b)c\n"
               "[a](<b)c>\n"
               "[a](<b>c)\n",
     .expected = "<p>[a](&lt;b)c\n"
                 "[a](&lt;b)c&gt;\n"
                 "[a](<b>c)</p>\n"},
    {.name = "example_505",
     .source = "[link](\\(foo\\))\n",
     .expected = "<p><a href=\"(foo)\">link</a></p>\n"},
    {.name = "example_506",
     .source = "[link](foo(and(bar)))\n",
     .expected = "<p><a href=\"foo(and(bar))\">link</a></p>\n"},
    {.name = "example_507",
     .source = "[link](foo\\(and\\(bar\\))\n",
     .expected = "<p><a href=\"foo(and(bar)\">link</a></p>\n"},
    {.name = "example_508",
     .source = "[link](<foo(and(bar)>)\n",
     .expected = "<p><a href=\"foo(and(bar)\">link</a></p>\n"},
    {.name = "example_509",
     .source = "[link](foo\\)\\:)\n",
     .expected = "<p><a href=\"foo):\">link</a></p>\n"},
    {.name = "example_510",
     .source = "[link](#fragment)\n"
               "\n"
               "[link](http://example.com#fragment)\n"
               "\n"
               "[link](http://example.com?foo=3#frag)\n",
     .expected = "<p><a href=\"#fragment\">link</a></p>\n"
                 "<p><a href=\"http://example.com#fragment\">link</a></p>\n"
                 "<p><a href=\"http://example.com?foo=3#frag\">link</a></p>\n"},
    {.name = "example_511",
     .source = "[link](foo\\bar)\n",
     .expected = "<p><a href=\"foo%5Cbar\">link</a></p>\n"},
    {.name = "example_512",
     .source = "[link](foo%20b&auml;)\n",
     .expected = "<p><a href=\"foo%20b%C3%A4\">link</a></p>\n"},
    {.name = "example_513",
     .source = "[link](\"title\")\n",
     .expected = "<p><a href=\"%22title%22\">link</a></p>\n"},
    {.name = "example_514",
     .source = "[link](/url \"title\")\n"
               "[link](/url 'title')\n"
               "[link](/url (title))\n",
     .expected = "<p><a href=\"/url\" title=\"title\">link</a>\n"
                 "<a href=\"/url\" title=\"title\">link</a>\n"
                 "<a href=\"/url\" title=\"title\">link</a></p>\n"},
    {.name = "example_515",
     .source = "[link](/url \"title \\\"&quot;\")\n",
     .expected =
         "<p><a href=\"/url\" title=\"title &quot;&quot;\">link</a></p>\n"},
    {.name = "example_516",
     .source = "[link](/url\xC2\xA0\"title\")\n",
     .expected = "<p><a href=\"/url%C2%A0%22title%22\">link</a></p>\n"},
    {.name = "example_517",
     .source = "[link](/url \"title \"and\" title\")\n",
     .expected =
         "<p>[link](/url &quot;title &quot;and&quot; title&quot;)</p>\n"},
    {.name = "example_518",
     .source = "[link](/url 'title \"and\" title')\n",
     .expected = "<p><a href=\"/url\" title=\"title &quot;and&quot; "
                 "title\">link</a></p>\n"},
    {.name = "example_519",
     .source = "[link](   /uri\n"
               "  \"title\"  )\n",
     .expected = "<p><a href=\"/uri\" title=\"title\">link</a></p>\n"},
    {.name = "example_520",
     .source = "[link] (/uri)\n",
     .expected = "<p>[link] (/uri)</p>\n"},
    {.name = "example_521",
     .source = "[link [foo [bar]]](/uri)\n",
     .expected = "<p><a href=\"/uri\">link [foo [bar]]</a></p>\n"},
    {.name = "example_522",
     .source = "[link] bar](/uri)\n",
     .expected = "<p>[link] bar](/uri)</p>\n"},
    {.name = "example_523",
     .source = "[link [bar](/uri)\n",
     .expected = "<p>[link <a href=\"/uri\">bar</a></p>\n"},
    {.name = "example_524",
     .source = "[link \\[bar](/uri)\n",
     .expected = "<p><a href=\"/uri\">link [bar</a></p>\n"},
    {.name = "example_525",
     .source = "[link *foo **bar** `#`*](/uri)\n",
     .expected = "<p><a href=\"/uri\">link <em>foo <strong>bar</strong> "
                 "<code>#</code></em></a></p>\n"},
    {.name = "example_526",
     .source = "[![moon](moon.jpg)](/uri)\n",
     .expected =
         "<p><a href=\"/uri\"><img src=\"moon.jpg\" alt=\"moon\" /></a></p>\n"},
    {.name = "example_527",
     .source = "[foo [bar](/uri)](/uri)\n",
     .expected = "<p>[foo <a href=\"/uri\">bar</a>](/uri)</p>\n"},
    {.name = "example_528",
     .source = "[foo *[bar [baz](/uri)](/uri)*](/uri)\n",
     .expected =
         "<p>[foo <em>[bar <a href=\"/uri\">baz</a>](/uri)</em>](/uri)</p>\n"},
    {.name = "example_529",
     .source = "![[[foo](uri1)](uri2)](uri3)\n",
     .expected = "<p><img src=\"uri3\" alt=\"[foo](uri2)\" /></p>\n"},
    {.name = "example_530",
     .source = "*[foo*](/uri)\n",
     .expected = "<p>*<a href=\"/uri\">foo*</a></p>\n"},
    {.name = "example_531",
     .source = "[foo *bar](baz*)\n",
     .expected = "<p><a href=\"baz*\">foo *bar</a></p>\n"},
    {.name = "example_532",
     .source = "*foo [bar* baz]\n",
     .expected = "<p><em>foo [bar</em> baz]</p>\n"},
    {.name = "example_533",
     .source = "[foo <bar attr=\"](baz)\">\n",
     .expected = "<p>[foo <bar attr=\"](baz)\"></p>\n"},
    {.name = "example_534",
     .source = "[foo`](/uri)`\n",
     .expected = "<p>[foo<code>](/uri)</code></p>\n"},
    {.name = "example_535",
     .source = "[foo<http://example.com/?search=](uri)>\n",
     .expected = "<p>[foo<a "
                 "href=\"http://example.com/?search=%5D(uri)\">http://"
                 "example.com/?search=](uri)</a></p>\n"},
    {.name = "example_536",
     .source = "[foo][bar]\n"
               "\n"
               "[bar]: /url \"title\"\n",
     .expected = "<p><a href=\"/url\" title=\"title\">foo</a></p>\n"},
    {.name = "example_537",
     .source = "[link [foo [bar]]][ref]\n"
               "\n"
               "[ref]: /uri\n",
     .expected = "<p><a href=\"/uri\">link [foo [bar]]</a></p>\n"},
    {.name = "example_538",
     .source = "[link \\[bar][ref]\n"
               "\n"
               "[ref]: /uri\n",
     .expected = "<p><a href=\"/uri\">link [bar</a></p>\n"},
    {.name = "example_539",
     .source = "[link *foo **bar** `#`*][ref]\n"
               "\n"
               "[ref]: /uri\n",
     .expected = "<p><a href=\"/uri\">link <em>foo <strong>bar</strong> "
                 "<code>#</code></em></a></p>\n"},
    {.name = "example_540",
     .source = "[![moon](moon.jpg)][ref]\n"
               "\n"
               "[ref]: /uri\n",
     .expected =
         "<p><a href=\"/uri\"><img src=\"moon.jpg\" alt=\"moon\" /></a></p>\n"},
    {.name = "example_541",
     .source = "[foo [bar](/uri)][ref]\n"
               "\n"
               "[ref]: /uri\n",
     .expected =
         "<p>[foo <a href=\"/uri\">bar</a>]<a href=\"/uri\">ref</a></p>\n"},
    {.name = "example_542",
     .source = "[foo *bar [baz][ref]*][ref]\n"
               "\n"
               "[ref]: /uri\n",
     .expected = "<p>[foo <em>bar <a href=\"/uri\">baz</a></em>]<a "
                 "href=\"/uri\">ref</a></p>\n"},
    {.name = "example_543",
     .source = "*[foo*][ref]\n"
               "\n"
               "[ref]: /uri\n",
     .expected = "<p>*<a href=\"/uri\">foo*</a></p>\n"},
    {.name = "example_544",
     .source = "[foo *bar][ref]*\n"
               "\n"
               "[ref]: /uri\n",
     .expected = "<p><a href=\"/uri\">foo *bar</a>*</p>\n"},
    {.name = "example_545",
     .source = "[foo <bar attr=\"][ref]\">\n"
               "\n"
               "[ref]: /uri\n",
     .expected = "<p>[foo <bar attr=\"][ref]\"></p>\n"},
    {.name = "example_546",
     .source = "[foo`][ref]`\n"
               "\n"
               "[ref]: /uri\n",
     .expected = "<p>[foo<code>][ref]</code></p>\n"},
    {.name = "example_547",
     .source = "[foo<http://example.com/?search=][ref]>\n"
               "\n"
               "[ref]: /uri\n",
     .expected = "<p>[foo<a "
                 "href=\"http://example.com/?search=%5D%5Bref%5D\">http://"
                 "example.com/?search=][ref]</a></p>\n"},
    {.name = "example_548",
     .source = "[foo][BaR]\n"
               "\n"
               "[bar]: /url \"title\"\n",
     .expected = "<p><a href=\"/url\" title=\"title\">foo</a></p>\n"},
    {.name = "example_549",
     .source = "[\xE1\xBA\x9E]\n"
               "\n"
               "[SS]: /url\n",
     .expected = "<p><a href=\"/url\">\xE1\xBA\x9E</a></p>\n"},
    {.name = "example_550",
     .source = "[Foo\n"
               "  bar]: /url\n"
               "\n"
               "[Baz][Foo bar]\n",
     .expected = "<p><a href=\"/url\">Baz</a></p>\n"},
    {.name = "example_551",
     .source = "[foo] [bar]\n"
               "\n"
               "[bar]: /url \"title\"\n",
     .expected = "<p>[foo] <a href=\"/url\" title=\"title\">bar</a></p>\n"},
    {.name = "example_552",
     .source = "[foo]\n"
               "[bar]\n"
               "\n"
               "[bar]: /url \"title\"\n",
     .expected = "<p>[foo]\n"
                 "<a href=\"/url\" title=\"title\">bar</a></p>\n"},
    {.name = "example_553",
     .source = "[foo]: /url1\n"
               "\n"
               "[foo]: /url2\n"
               "\n"
               "[bar][foo]\n",
     .expected = "<p><a href=\"/url1\">bar</a></p>\n"},
    {.name = "example_554",
     .source = "[bar][foo\\!]\n"
               "\n"
               "[foo!]: /url\n",
     .expected = "<p>[bar][foo!]</p>\n"},
    {.name = "example_555",
     .source = "[foo][ref[]\n"
               "\n"
               "[ref[]: /uri\n",
     .expected = "<p>[foo][ref[]</p>\n"
                 "<p>[ref[]: /uri</p>\n"},
    {.name = "example_556",
     .source = "[foo][ref[bar]]\n"
               "\n"
               "[ref[bar]]: /uri\n",
     .expected = "<p>[foo][ref[bar]]</p>\n"
                 "<p>[ref[bar]]: /uri</p>\n"},
    {.name = "example_557",
     .source = "[[[foo]]]\n"
               "\n"
               "[[[foo]]]: /url\n",
     .expected = "<p>[[[foo]]]</p>\n"
                 "<p>[[[foo]]]: /url</p>\n"},
    {.name = "example_558",
     .source = "[foo][ref\\[]\n"
               "\n"
               "[ref\\[]: /uri\n",
     .expected = "<p><a href=\"/uri\">foo</a></p>\n"},
    {.name = "example_559",
     .source = "[bar\\\\]: /uri\n"
               "\n"
               "[bar\\\\]\n",
     .expected = "<p><a href=\"/uri\">bar\\</a></p>\n"},
    {.name = "example_560",
     .source = "[]\n"
               "\n"
               "[]: /uri\n",
     .expected = "<p>[]</p>\n"
                 "<p>[]: /uri</p>\n"},
    {.name = "example_561",
     .source = "[\n"
               " ]\n"
               "\n"
               "[\n"
               " ]: /uri\n",
     .expected = "<p>[\n"
                 "]</p>\n"
                 "<p>[\n"
                 "]: /uri</p>\n"},
    {.name = "example_562",
     .source = "[foo][]\n"
               "\n"
               "[foo]: /url \"title\"\n",
     .expected = "<p><a href=\"/url\" title=\"title\">foo</a></p>\n"},
    {.name = "example_563",
     .source = "[*foo* bar][]\n"
               "\n"
               "[*foo* bar]: /url \"title\"\n",
     .expected =
         "<p><a href=\"/url\" title=\"title\"><em>foo</em> bar</a></p>\n"},
    {.name = "example_564",
     .source = "[Foo][]\n"
               "\n"
               "[foo]: /url \"title\"\n",
     .expected = "<p><a href=\"/url\" title=\"title\">Foo</a></p>\n"},
    {.name = "example_565",
     .source = "[foo] \n"
               "[]\n"
               "\n"
               "[foo]: /url \"title\"\n",
     .expected = "<p><a href=\"/url\" title=\"title\">foo</a>\n"
                 "[]</p>\n"},
    {.name = "example_566",
     .source = "[foo]\n"
               "\n"
               "[foo]: /url \"title\"\n",
     .expected = "<p><a href=\"/url\" title=\"title\">foo</a></p>\n"},
    {.name = "example_567",
     .source = "[*foo* bar]\n"
               "\n"
               "[*foo* bar]: /url \"title\"\n",
     .expected =
         "<p><a href=\"/url\" title=\"title\"><em>foo</em> bar</a></p>\n"},
    {.name = "example_568",
     .source = "[[*foo* bar]]\n"
               "\n"
               "[*foo* bar]: /url \"title\"\n",
     .expected =
         "<p>[<a href=\"/url\" title=\"title\"><em>foo</em> bar</a>]</p>\n"},
    {.name = "example_569",
     .source = "[[bar [foo]\n"
               "\n"
               "[foo]: /url\n",
     .expected = "<p>[[bar <a href=\"/url\">foo</a></p>\n"},
    {.name = "example_570",
     .source = "[Foo]\n"
               "\n"
               "[foo]: /url \"title\"\n",
     .expected = "<p><a href=\"/url\" title=\"title\">Foo</a></p>\n"},
    {.name = "example_571",
     .source = "[foo] bar\n"
               "\n"
               "[foo]: /url\n",
     .expected = "<p><a href=\"/url\">foo</a> bar</p>\n"},
    {.name = "example_572",
     .source = "\\[foo]\n"
               "\n"
               "[foo]: /url \"title\"\n",
     .expected = "<p>[foo]</p>\n"},
    {.name = "example_573",
     .source = "[foo*]: /url\n"
               "\n"
               "*[foo*]\n",
     .expected = "<p>*<a href=\"/url\">foo*</a></p>\n"},
    {.name = "example_574",
     .source = "[foo][bar]\n"
               "\n"
               "[foo]: /url1\n"
               "[bar]: /url2\n",
     .expected = "<p><a href=\"/url2\">foo</a></p>\n"},
    {.name = "example_575",
     .source = "[foo][]\n"
               "\n"
               "[foo]: /url1\n",
     .expected = "<p><a href=\"/url1\">foo</a></p>\n"},
    {.name = "example_576",
     .source = "[foo]()\n"
               "\n"
               "[foo]: /url1\n",
     .expected = "<p><a href=\"\">foo</a></p>\n"},
    {.name = "example_577",
     .source = "[foo](not a link)\n"
               "\n"
               "[foo]: /url1\n",
     .expected = "<p><a href=\"/url1\">foo</a>(not a link)</p>\n"},
    {.name = "example_578",
     .source = "[foo][bar][baz]\n"
               "\n"
               "[baz]: /url\n",
     .expected = "<p>[foo]<a href=\"/url\">bar</a></p>\n"},
    {.name = "example_579",
     .source = "[foo][bar][baz]\n"
               "\n"
               "[baz]: /url1\n"
               "[bar]: /url2\n",
     .expected = "<p><a href=\"/url2\">foo</a><a href=\"/url1\">baz</a></p>\n"},
    {.name = "example_580",
     .source = "[foo][bar][baz]\n"
               "\n"
               "[baz]: /url1\n"
               "[foo]: /url2\n",
     .expected = "<p>[foo]<a href=\"/url1\">bar</a></p>\n"},
    {.name = "example_581",
     .source = "![foo](/url \"title\")\n",
     .expected = "<p><img src=\"/url\" alt=\"foo\" title=\"title\" /></p>\n"},
    {.name = "example_582",
     .source = "![foo *bar*]\n"
               "\n"
               "[foo *bar*]: train.jpg \"train & tracks\"\n",
     .expected = "<p><img src=\"train.jpg\" alt=\"foo bar\" title=\"train "
                 "&amp; tracks\" /></p>\n"},
    {.name = "example_583",
     .source = "![foo ![bar](/url)](/url2)\n",
     .expected = "<p><img src=\"/url2\" alt=\"foo bar\" /></p>\n"},
    {.name = "example_584",
     .source = "![foo [bar](/url)](/url2)\n",
     .expected = "<p><img src=\"/url2\" alt=\"foo bar\" /></p>\n"},
    {.name = "example_585",
     .source = "![foo *bar*][]\n"
               "\n"
               "[foo *bar*]: train.jpg \"train & tracks\"\n",
     .expected = "<p><img src=\"train.jpg\" alt=\"foo bar\" title=\"train "
                 "&amp; tracks\" /></p>\n"},
    {.name = "example_586",
     .source = "![foo *bar*][foobar]\n"
               "\n"
               "[FOOBAR]: train.jpg \"train & tracks\"\n",
     .expected = "<p><img src=\"train.jpg\" alt=\"foo bar\" title=\"train "
                 "&amp; tracks\" /></p>\n"},
    {.name = "example_587",
     .source = "![foo](train.jpg)\n",
     .expected = "<p><img src=\"train.jpg\" alt=\"foo\" /></p>\n"},
    {.name = "example_588",
     .source = "My ![foo bar](/path/to/train.jpg  \"title\"   )\n",
     .expected = "<p>My <img src=\"/path/to/train.jpg\" alt=\"foo bar\" "
                 "title=\"title\" /></p>\n"},
    {.name = "example_589",
     .source = "![foo](<url>)\n",
     .expected = "<p><img src=\"url\" alt=\"foo\" /></p>\n"},
    {.name = "example_590",
     .source = "![](/url)\n",
     .expected = "<p><img src=\"/url\" alt=\"\" /></p>\n"},
    {.name = "example_591",
     .source = "![foo][bar]\n"
               "\n"
               "[bar]: /url\n",
     .expected = "<p><img src=\"/url\" alt=\"foo\" /></p>\n"},
    {.name = "example_592",
     .source = "![foo][bar]\n"
               "\n"
               "[BAR]: /url\n",
     .expected = "<p><img src=\"/url\" alt=\"foo\" /></p>\n"},
    {.name = "example_593",
     .source = "![foo][]\n"
               "\n"
               "[foo]: /url \"title\"\n",
     .expected = "<p><img src=\"/url\" alt=\"foo\" title=\"title\" /></p>\n"},
    {.name = "example_594",
     .source = "![*foo* bar][]\n"
               "\n"
               "[*foo* bar]: /url \"title\"\n",
     .expected =
         "<p><img src=\"/url\" alt=\"foo bar\" title=\"title\" /></p>\n"},
    {.name = "example_595",
     .source = "![Foo][]\n"
               "\n"
               "[foo]: /url \"title\"\n",
     .expected = "<p><img src=\"/url\" alt=\"Foo\" title=\"title\" /></p>\n"},
    {.name = "example_596",
     .source = "![foo] \n"
               "[]\n"
               "\n"
               "[foo]: /url \"title\"\n",
     .expected = "<p><img src=\"/url\" alt=\"foo\" title=\"title\" />\n"
                 "[]</p>\n"},
    {.name = "example_597",
     .source = "![foo]\n"
               "\n"
               "[foo]: /url \"title\"\n",
     .expected = "<p><img src=\"/url\" alt=\"foo\" title=\"title\" /></p>\n"},
    {.name = "example_598",
     .source = "![*foo* bar]\n"
               "\n"
               "[*foo* bar]: /url \"title\"\n",
     .expected =
         "<p><img src=\"/url\" alt=\"foo bar\" title=\"title\" /></p>\n"},
    {.name = "example_599",
     .source = "![[foo]]\n"
               "\n"
               "[[foo]]: /url \"title\"\n",
     .expected = "<p>![[foo]]</p>\n"
                 "<p>[[foo]]: /url &quot;title&quot;</p>\n"},
    {.name = "example_600",
     .source = "![Foo]\n"
               "\n"
               "[foo]: /url \"title\"\n",
     .expected = "<p><img src=\"/url\" alt=\"Foo\" title=\"title\" /></p>\n"},
    {.name = "example_601",
     .source = "!\\[foo]\n"
               "\n"
               "[foo]: /url \"title\"\n",
     .expected = "<p>![foo]</p>\n"},
    {.name = "example_602",
     .source = "\\![foo]\n"
               "\n"
               "[foo]: /url \"title\"\n",
     .expected = "<p>!<a href=\"/url\" title=\"title\">foo</a></p>\n"},
    {.name = "example_603",
     .source = "<http://foo.bar.baz>\n",
     .expected =
         "<p><a href=\"http://foo.bar.baz\">http://foo.bar.baz</a></p>\n"},
    {.name = "example_604",
     .source = "<http://foo.bar.baz/test?q=hello&id=22&boolean>\n",
     .expected = "<p><a "
                 "href=\"http://foo.bar.baz/"
                 "test?q=hello&amp;id=22&amp;boolean\">http://"
                 "foo.bar.baz/test?q=hello&amp;id=22&amp;boolean</a></p>\n"},
    {.name = "example_605",
     .source = "<irc://foo.bar:2233/baz>\n",
     .expected =
         "<p><a "
         "href=\"irc://foo.bar:2233/baz\">irc://foo.bar:2233/baz</a></p>\n"},
    {.name = "example_606",
     .source = "<MAILTO:FOO@BAR.BAZ>\n",
     .expected =
         "<p><a href=\"MAILTO:FOO@BAR.BAZ\">MAILTO:FOO@BAR.BAZ</a></p>\n"},
    {.name = "example_607",
     .source = "<a+b+c:d>\n",
     .expected = "<p><a href=\"a+b+c:d\">a+b+c:d</a></p>\n"},
    {.name = "example_608",
     .source = "<made-up-scheme://foo,bar>\n",
     .expected = "<p><a "
                 "href=\"made-up-scheme://foo,bar\">made-up-scheme://foo,bar</"
                 "a></p>\n"},
    {.name = "example_609",
     .source = "<http://../>\n",
     .expected = "<p><a href=\"http://../\">http://../</a></p>\n"},
    {.name = "example_610",
     .source = "<localhost:5001/foo>\n",
     .expected =
         "<p><a href=\"localhost:5001/foo\">localhost:5001/foo</a></p>\n"},
    {.name = "example_611",
     .source = "<http://foo.bar/baz bim>\n",
     .expected = "<p>&lt;http://foo.bar/baz bim&gt;</p>\n"},
    {.name = "example_612",
     .source = "<http://example.com/\\[\\>\n",
     .expected = "<p><a "
                 "href=\"http://example.com/%5C%5B%5C\">http://example.com/"
                 "\\[\\</a></p>\n"},
    {.name = "example_613",
     .source = "<foo@bar.example.com>\n",
     .expected =
         "<p><a "
         "href=\"mailto:foo@bar.example.com\">foo@bar.example.com</a></p>\n"},
    {.name = "example_614",
     .source = "<foo+special@Bar.baz-bar0.com>\n",
     .expected = "<p><a "
                 "href=\"mailto:foo+special@Bar.baz-bar0.com\">foo+special@"
                 "Bar.baz-bar0.com</a></p>\n"},
    {.name = "example_615",
     .source = "<foo\\+@bar.example.com>\n",
     .expected = "<p>&lt;foo+@bar.example.com&gt;</p>\n"},
    {.name = "example_616", .source = "<>\n", .expected = "<p>&lt;&gt;</p>\n"},
    // GFM section 6.9 turns this into an extended autolink, which this example
    // of GFM section 6.8 does not account for
    {.name = "example_617",
     .source = "< http://foo.bar >\n",
     .expected =
         "<p>&lt; <a href=\"http://foo.bar\">http://foo.bar</a> &gt;</p>\n"},
    {.name = "example_618",
     .source = "<m:abc>\n",
     .expected = "<p>&lt;m:abc&gt;</p>\n"},
    {.name = "example_619",
     .source = "<foo.bar.baz>\n",
     .expected = "<p>&lt;foo.bar.baz&gt;</p>\n"},
    // GFM section 6.9 turns this into an extended autolink, which this example
    // of GFM section 6.8 does not account for
    {.name = "example_620",
     .source = "http://example.com\n",
     .expected =
         "<p><a href=\"http://example.com\">http://example.com</a></p>\n"},
    // GFM section 6.9 turns this into an extended autolink, which this example
    // of GFM section 6.8 does not account for
    {.name = "example_621",
     .source = "foo@bar.example.com\n",
     .expected =
         "<p><a "
         "href=\"mailto:foo@bar.example.com\">foo@bar.example.com</a></p>\n"},
    {.name = "example_622",
     .source = "www.commonmark.org\n",
     .expected =
         "<p><a "
         "href=\"http://www.commonmark.org\">www.commonmark.org</a></p>\n"},
    {.name = "example_623",
     .source = "Visit www.commonmark.org/help for more information.\n",
     .expected =
         "<p>Visit <a "
         "href=\"http://www.commonmark.org/help\">www.commonmark.org/help</"
         "a> for more information.</p>\n"},
    {.name = "example_624",
     .source = "Visit www.commonmark.org.\n"
               "\n"
               "Visit www.commonmark.org/a.b.\n",
     .expected =
         "<p>Visit <a "
         "href=\"http://www.commonmark.org\">www.commonmark.org</a>.</p>\n"
         "<p>Visit <a "
         "href=\"http://www.commonmark.org/a.b\">www.commonmark.org/a.b</"
         "a>.</p>\n"},
    {.name = "example_625",
     .source = "www.google.com/search?q=Markup+(business)\n"
               "\n"
               "www.google.com/search?q=Markup+(business)))\n"
               "\n"
               "(www.google.com/search?q=Markup+(business))\n"
               "\n"
               "(www.google.com/search?q=Markup+(business)\n",
     .expected = "<p><a "
                 "href=\"http://www.google.com/"
                 "search?q=Markup+(business)\">www.google.com/"
                 "search?q=Markup+(business)</a></p>\n"
                 "<p><a "
                 "href=\"http://www.google.com/"
                 "search?q=Markup+(business)\">www.google.com/"
                 "search?q=Markup+(business)</a>))</p>\n"
                 "<p>(<a "
                 "href=\"http://www.google.com/"
                 "search?q=Markup+(business)\">www.google.com/"
                 "search?q=Markup+(business)</a>)</p>\n"
                 "<p>(<a "
                 "href=\"http://www.google.com/"
                 "search?q=Markup+(business)\">www.google.com/"
                 "search?q=Markup+(business)</a></p>\n"},
    {.name = "example_626",
     .source = "www.google.com/search?q=(business))+ok\n",
     .expected = "<p><a "
                 "href=\"http://www.google.com/"
                 "search?q=(business))+ok\">www.google.com/"
                 "search?q=(business))+ok</a></p>\n"},
    {.name = "example_627",
     .source = "www.google.com/search?q=commonmark&hl=en\n"
               "\n"
               "www.google.com/search?q=commonmark&hl;\n",
     .expected =
         "<p><a "
         "href=\"http://www.google.com/"
         "search?q=commonmark&amp;hl=en\">www.google.com/"
         "search?q=commonmark&amp;hl=en</a></p>\n"
         "<p><a "
         "href=\"http://www.google.com/search?q=commonmark\">www.google.com/"
         "search?q=commonmark</a>&amp;hl;</p>\n"},
    {.name = "example_628",
     .source = "www.commonmark.org/he<lp\n",
     .expected = "<p><a "
                 "href=\"http://www.commonmark.org/he\">www.commonmark.org/"
                 "he</a>&lt;lp</p>\n"},
    {.name = "example_629",
     .source =
         "http://commonmark.org\n"
         "\n"
         "(Visit https://encrypted.google.com/search?q=Markup+(business))\n",
     .expected =
         "<p><a href=\"http://commonmark.org\">http://commonmark.org</a></p>\n"
         "<p>(Visit <a "
         "href=\"https://encrypted.google.com/"
         "search?q=Markup+(business)\">https:/"
         "/encrypted.google.com/search?q=Markup+(business)</a>)</p>\n"},
    {.name = "example_630",
     .source = "foo@bar.baz\n",
     .expected = "<p><a href=\"mailto:foo@bar.baz\">foo@bar.baz</a></p>\n"},
    // The specification example renders the apostrophe as is, which is the same
    // HTML
    {.name = "example_631",
     .source =
         "hello@mail+xyz.example isn't valid, but hello+xyz@mail.example is.\n",
     .expected = "<p>hello@mail+xyz.example isn&#39;t valid, but <a "
                 "href=\"mailto:hello+xyz@mail.example\">hello+xyz@mail."
                 "example</a> is.</p>\n"},
    {.name = "example_632",
     .source = "a.b-c_d@a.b\n"
               "\n"
               "a.b-c_d@a.b.\n"
               "\n"
               "a.b-c_d@a.b-\n"
               "\n"
               "a.b-c_d@a.b_\n",
     .expected = "<p><a href=\"mailto:a.b-c_d@a.b\">a.b-c_d@a.b</a></p>\n"
                 "<p><a href=\"mailto:a.b-c_d@a.b\">a.b-c_d@a.b</a>.</p>\n"
                 "<p>a.b-c_d@a.b-</p>\n"
                 "<p>a.b-c_d@a.b_</p>\n"},
    {.name = "example_633",
     .source = "mailto:foo@bar.baz\n"
               "\n"
               "mailto:a.b-c_d@a.b\n"
               "\n"
               "mailto:a.b-c_d@a.b.\n"
               "\n"
               "mailto:a.b-c_d@a.b/\n"
               "\n"
               "mailto:a.b-c_d@a.b-\n"
               "\n"
               "mailto:a.b-c_d@a.b_\n"
               "\n"
               "xmpp:foo@bar.baz\n"
               "\n"
               "xmpp:foo@bar.baz.\n",
     .expected =
         "<p><a href=\"mailto:foo@bar.baz\">mailto:foo@bar.baz</a></p>\n"
         "<p><a href=\"mailto:a.b-c_d@a.b\">mailto:a.b-c_d@a.b</a></p>\n"
         "<p><a href=\"mailto:a.b-c_d@a.b\">mailto:a.b-c_d@a.b</a>.</p>\n"
         "<p><a href=\"mailto:a.b-c_d@a.b\">mailto:a.b-c_d@a.b</a>/</p>\n"
         "<p>mailto:a.b-c_d@a.b-</p>\n"
         "<p>mailto:a.b-c_d@a.b_</p>\n"
         "<p><a href=\"xmpp:foo@bar.baz\">xmpp:foo@bar.baz</a></p>\n"
         "<p><a href=\"xmpp:foo@bar.baz\">xmpp:foo@bar.baz</a>.</p>\n"},
    {.name = "example_634",
     .source = "xmpp:foo@bar.baz/txt\n"
               "\n"
               "xmpp:foo@bar.baz/txt@bin\n"
               "\n"
               "xmpp:foo@bar.baz/txt@bin.com\n",
     .expected =
         "<p><a href=\"xmpp:foo@bar.baz/txt\">xmpp:foo@bar.baz/txt</a></p>\n"
         "<p><a "
         "href=\"xmpp:foo@bar.baz/txt@bin\">xmpp:foo@bar.baz/txt@bin</a></p>\n"
         "<p><a "
         "href=\"xmpp:foo@bar.baz/txt@bin.com\">xmpp:foo@bar.baz/txt@bin.com</"
         "a></"
         "p>\n"},
    {.name = "example_635",
     .source = "xmpp:foo@bar.baz/txt/bin\n",
     .expected =
         "<p><a "
         "href=\"xmpp:foo@bar.baz/txt\">xmpp:foo@bar.baz/txt</a>/bin</p>\n"},
    {.name = "example_636",
     .source = "<a><bab><c2c>\n",
     .expected = "<p><a><bab><c2c></p>\n"},
    {.name = "example_637",
     .source = "<a/><b2/>\n",
     .expected = "<p><a/><b2/></p>\n"},
    {.name = "example_638",
     .source = "<a  /><b2\n"
               "data=\"foo\" >\n",
     .expected = "<p><a  /><b2\n"
                 "data=\"foo\" ></p>\n"},
    {.name = "example_639",
     .source = "<a foo=\"bar\" bam = 'baz <em>\"</em>'\n"
               "_boolean zoop:33=zoop:33 />\n",
     .expected = "<p><a foo=\"bar\" bam = 'baz <em>\"</em>'\n"
                 "_boolean zoop:33=zoop:33 /></p>\n"},
    {.name = "example_640",
     .source = "Foo <responsive-image src=\"foo.jpg\" />\n",
     .expected = "<p>Foo <responsive-image src=\"foo.jpg\" /></p>\n"},
    {.name = "example_641",
     .source = "<33> <__>\n",
     .expected = "<p>&lt;33&gt; &lt;__&gt;</p>\n"},
    {.name = "example_642",
     .source = "<a h*#ref=\"hi\">\n",
     .expected = "<p>&lt;a h*#ref=&quot;hi&quot;&gt;</p>\n"},
    // The specification example renders the apostrophe as is, which is the same
    // HTML
    {.name = "example_643",
     .source = "<a href=\"hi'> <a href=hi'>\n",
     .expected =
         "<p>&lt;a href=&quot;hi&#39;&gt; &lt;a href=hi&#39;&gt;</p>\n"},
    {.name = "example_644",
     .source = "< a><\n"
               "foo><bar/ >\n"
               "<foo bar=baz\n"
               "bim!bop />\n",
     .expected = "<p>&lt; a&gt;&lt;\n"
                 "foo&gt;&lt;bar/ &gt;\n"
                 "&lt;foo bar=baz\n"
                 "bim!bop /&gt;</p>\n"},
    // The specification example renders the apostrophe as is, which is the same
    // HTML
    {.name = "example_645",
     .source = "<a href='bar'title=title>\n",
     .expected = "<p>&lt;a href=&#39;bar&#39;title=title&gt;</p>\n"},
    {.name = "example_646",
     .source = "</a></foo >\n",
     .expected = "<p></a></foo ></p>\n"},
    {.name = "example_647",
     .source = "</a href=\"foo\">\n",
     .expected = "<p>&lt;/a href=&quot;foo&quot;&gt;</p>\n"},
    {.name = "example_648",
     .source = "foo <!-- this is a\n"
               "comment - with hyphen -->\n",
     .expected = "<p>foo <!-- this is a\n"
                 "comment - with hyphen --></p>\n"},
    {.name = "example_649",
     .source = "foo <!-- not a comment -- two hyphens -->\n",
     .expected = "<p>foo &lt;!-- not a comment -- two hyphens --&gt;</p>\n"},
    {.name = "example_650",
     .source = "foo <!--> foo -->\n"
               "\n"
               "foo <!-- foo--->\n",
     .expected = "<p>foo &lt;!--&gt; foo --&gt;</p>\n"
                 "<p>foo &lt;!-- foo---&gt;</p>\n"},
    {.name = "example_651",
     .source = "foo <?php echo $a; ?>\n",
     .expected = "<p>foo <?php echo $a; ?></p>\n"},
    {.name = "example_652",
     .source = "foo <!ELEMENT br EMPTY>\n",
     .expected = "<p>foo <!ELEMENT br EMPTY></p>\n"},
    {.name = "example_653",
     .source = "foo <![CDATA[>&<]]>\n",
     .expected = "<p>foo <![CDATA[>&<]]></p>\n"},
    {.name = "example_654",
     .source = "foo <a href=\"&ouml;\">\n",
     .expected = "<p>foo <a href=\"&ouml;\"></p>\n"},
    {.name = "example_655",
     .source = "foo <a href=\"\\*\">\n",
     .expected = "<p>foo <a href=\"\\*\"></p>\n"},
    {.name = "example_656",
     .source = "<a href=\"\\\"\">\n",
     .expected = "<p>&lt;a href=&quot;&quot;&quot;&gt;</p>\n"},
    {.name = "example_657",
     .source = "<strong> <title> <style> <em>\n"
               "\n"
               "<blockquote>\n"
               "  <xmp> is disallowed.  <XMP> is also disallowed.\n"
               "</blockquote>\n",
     .expected = "<p><strong> &lt;title> &lt;style> <em></p>\n"
                 "<blockquote>\n"
                 "  &lt;xmp> is disallowed.  &lt;XMP> is also disallowed.\n"
                 "</blockquote>\n"},
    {.name = "example_658",
     .source = "foo  \n"
               "baz\n",
     .expected = "<p>foo<br />\n"
                 "baz</p>\n"},
    {.name = "example_659",
     .source = "foo\\\n"
               "baz\n",
     .expected = "<p>foo<br />\n"
                 "baz</p>\n"},
    {.name = "example_660",
     .source = "foo       \n"
               "baz\n",
     .expected = "<p>foo<br />\n"
                 "baz</p>\n"},
    {.name = "example_661",
     .source = "foo  \n"
               "     bar\n",
     .expected = "<p>foo<br />\n"
                 "bar</p>\n"},
    {.name = "example_662",
     .source = "foo\\\n"
               "     bar\n",
     .expected = "<p>foo<br />\n"
                 "bar</p>\n"},
    {.name = "example_663",
     .source = "*foo  \n"
               "bar*\n",
     .expected = "<p><em>foo<br />\n"
                 "bar</em></p>\n"},
    {.name = "example_664",
     .source = "*foo\\\n"
               "bar*\n",
     .expected = "<p><em>foo<br />\n"
                 "bar</em></p>\n"},
    {.name = "example_665",
     .source = "`code  \n"
               "span`\n",
     .expected = "<p><code>code   span</code></p>\n"},
    {.name = "example_666",
     .source = "`code\\\n"
               "span`\n",
     .expected = "<p><code>code\\ span</code></p>\n"},
    {.name = "example_667",
     .source = "<a href=\"foo  \n"
               "bar\">\n",
     .expected = "<p><a href=\"foo  \n"
                 "bar\"></p>\n"},
    {.name = "example_668",
     .source = "<a href=\"foo\\\n"
               "bar\">\n",
     .expected = "<p><a href=\"foo\\\n"
                 "bar\"></p>\n"},
    {.name = "example_669", .source = "foo\\\n", .expected = "<p>foo\\</p>\n"},
    {.name = "example_670", .source = "foo  \n", .expected = "<p>foo</p>\n"},
    {.name = "example_671",
     .source = "### foo\\\n",
     .expected = "<h3>foo\\</h3>\n"},
    {.name = "example_672",
     .source = "### foo  \n",
     .expected = "<h3>foo</h3>\n"},
    {.name = "example_673",
     .source = "foo\n"
               "baz\n",
     .expected = "<p>foo\n"
                 "baz</p>\n"},
    {.name = "example_674",
     .source = "foo \n"
               " baz\n",
     .expected = "<p>foo\n"
                 "baz</p>\n"},
    // The specification example renders the apostrophe as is, which is the same
    // HTML
    {.name = "example_675",
     .source = "hello $.;'there\n",
     .expected = "<p>hello $.;&#39;there</p>\n"},
    {.name = "example_676",
     .source = "Foo \xCF\x87\xCF\x81\xE1\xBF\x86\xCE\xBD\n",
     .expected = "<p>Foo \xCF\x87\xCF\x81\xE1\xBF\x86\xCE\xBD</p>\n"},
    {.name = "example_677",
     .source = "Multiple     spaces\n",
     .expected = "<p>Multiple     spaces</p>\n"}) {
  EXPECT_EQ(sourcemeta::core::markdown_to_html(test_case.source, false),
            test_case.expected);
}
