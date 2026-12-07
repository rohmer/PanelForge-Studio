# Third-party notices

LVGL UI Creator is MIT licensed. Bundled libraries and tools retain their own licenses.

| Component | License / notice location |
| --- | --- |
| LVGL | MIT, licenses/LVGL |
| SDL3 | zlib, licenses/SDL3 |
| FreeType | FreeType License or GPLv2, licenses/freetype-2.15.0 |
| Font Awesome Free 7.3.1 | SIL OFL 1.1 fonts, CC BY 4.0 icons and MIT metadata/code; fonts/fontawesome/LICENSE.txt and SOURCE.json |
| Built-in typefaces | 148 SIL OFL 1.1 families, plus four preserved user-provided fonts (152 total); fonts/builtin/NOTICES.txt, catalog.json and per-family OFL notices |
| spdlog | MIT, licenses/spdlog-1.x |
| Breakpad | BSD-style, licenses/Breakpad |
| libimagequant | GPLv3 or commercial license, licenses/libimagequant |
| nanopb | zlib, licenses/nanopb |
| nlohmann JSON | MIT, license text in licenses/JSON/json.hpp |
| stb image utilities | Public domain / MIT dual license, license text in licenses/stb headers |
| Native font/image converter ports | MIT upstream notices in licenses/lv_font_conv and licenses/lvgl_image_converter |
| Brotli decoder | MIT, licenses/brotli |
| resvg and native SVG dependencies | licenses/resvg; source/version metadata in the resvg build integration |
| Firmware project tools and bundled Python packages | project-creator/_internal package metadata and included licenses |
| Language model vocabulary data | Original source and public-domain / CC BY-SA 4.0 notices in language-models/wordlists/LICENSE.md; provenance in language-models/PROVENANCE.md |

Bootstrap-inspired presets are original native LVGL compositions. Bootstrap documentation is the component reference; this package does not embed Bootstrap CSS, JavaScript, or commercial admin-template assets.

The built-in font catalog includes the earlier 40-family expansion and another
100 open source families. The pre-existing 52 font files and their license
notices are preserved; each new family includes its full upstream OFL notice
and pinned source provenance in the catalog.

Review the included license terms before redistributing a binary. In particular, the source-distribution obligations of libimagequant apply to distributions using its GPL license. Microsoft runtime files are redistributed under their vendor terms.
