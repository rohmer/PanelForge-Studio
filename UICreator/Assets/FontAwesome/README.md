# Font Awesome symbols

PanelForge Studio bundles the solid, regular and brands fonts from
[Font Awesome Free 7.3.1](https://github.com/FortAwesome/Font-Awesome/releases/tag/7.3.1).
The official OpenType files are unmodified. `FontAwesomeData.inc` is generated
from that release's free icon metadata and includes names, style variants and
search terms. Run `python generate.py` to reproduce the catalog, or supply
`--metadata path/to/icons.json` for an offline regeneration.

The editor rasterizes only the selected glyph into an antialiased, 8-bit alpha
LVGL image. Project files and exports store that image and its source metadata;
an embedded device needs neither FreeType nor these font files. Each image uses
its LVGL image recolor style for the selected foreground color. Resizing the
widget uses the image's aspect-preserving contain fit.

Fonts are licensed under SIL OFL 1.1. Font Awesome's SVG/JS icon assets use
CC BY 4.0 and its metadata/code use MIT; the complete upstream notice is in
[LICENSE.txt](LICENSE.txt). Brand symbols represent their respective owners.
The deployed editor resources belong in `fonts/fontawesome` alongside the
font assets already installed by the application.
