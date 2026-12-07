# Built-in font sources

The editor includes 152 TrueType choices: 148 open-source regular faces and the
original four fonts supplied by the user from `C:\tmp`. The original 12 choices
and both curated expansions (40 and 100 distinct families) retain stable IDs.
Existing font binaries and catalog records are preserved when adding families.

The latest 100 additions cover all five picker categories:

| Category | Additional families |
| --- | --- |
| Sans serif | Abel, Alata, Albert Sans, Asap, Atkinson Hyperlegible, Barlow Condensed, Be Vietnam Pro, Comfortaa, Cuprum, Didact Gothic, Epilogue, Exo 2, Gabarito, Hanken Grotesk, Heebo, Hind, Jost, Kanit, Lexend, Manrope, Maven Pro, Mukta, Mulish, Onest, Outfit, Overpass, Plus Jakarta Sans, Questrial, Rajdhani, Red Hat Display, Red Hat Text, Sarabun, Sora, Space Grotesk, Syne, Titillium Web, Urbanist, Varela Round |
| Serif | Bodoni Moda, DM Serif Display, DM Serif Text, Domine, EB Garamond, Frank Ruhl Libre, Gloock, Libre Caslon Display, Libre Caslon Text, Literata, Marcellus, Prata, Slabo 27px, Spectral, Vidaloka, Vollkorn, Zilla Slab |
| Monospace | B612 Mono, Cutive Mono, DM Mono, Fragment Mono, Martian Mono, PT Mono, Red Hat Mono, Share Tech Mono, Space Mono |
| Display | Abril Fatface, Alfa Slab One, Amatic SC, Black Ops One, Bungee, Cinzel, Concert One, Fugaz One, Gruppo, Lilita One, Passion One, Patua One, Paytone One, Poiret One, Righteous, Russo One, Staatliches, Unica One |
| Handwriting | Allura, Architects Daughter, Caveat, Charm, Cookie, Courgette, Gloria Hallelujah, Great Vibes, Handlee, Indie Flower, Kalam, Kaushan Script, Lobster, Marck Script, Parisienne, Patrick Hand, Sacramento, Shadows Into Light |

The preceding 40-family expansion remains available:

| Category | Earlier additions |
| --- | --- |
| Sans serif | Alegreya Sans, Barlow, Cabin, DM Sans, Fira Sans, IBM Plex Sans, Josefin Sans, Karla, Libre Franklin, Nunito, Nunito Sans, Oswald, Poppins, PT Sans, Quicksand, Raleway, Roboto Condensed, Rubik, Work Sans |
| Serif | Alegreya, Arvo, Bitter, Crimson Pro, IBM Plex Serif, Libre Baskerville, Lora, Merriweather, Noto Serif, Playfair Display, PT Serif, Source Serif 4 |
| Monospace | Fira Code, IBM Plex Mono, Inconsolata, Noto Sans Mono, Source Code Pro |
| Display | Anton, Bebas Neue |
| Handwriting | Dancing Script, Pacifico |

`catalog.json` records original filenames, source URLs, pinned revisions or
release versions, byte counts, SHA-256 hashes, naming records and embedding flags.
The 148 upstream fonts use SIL Open Font License 1.1; each complete original
license is included in its `*-OFL.txt` file. `NOTICES.txt` preserves embedded
notices. The original four user-provided fonts retain their own embedded
copyright notices and are not represented as open-source fonts. Embedding
flags are metadata, not a replacement for a font license.

All font binaries are original upstream/user files, not local subsets or
renamed font-family derivatives. The 148 open-source choices include 99 static
Regular TTFs and 49 variable TTFs whose default weight is Regular (400).
Original variation axes, the actual OS/2 weight, italic flags and printable
ASCII coverage are audited before adding each family. Eleven earlier families
use pinned original static revisions because their newer variable binaries
default to Thin, Light or ExtraLight. No font binary is rewritten to alter
its default instance.

Both expansions primarily use the official Google Fonts repository snapshot
`4662aa00aa3cbe69de11428b65ead922c2ab9683`. Four latest additions (Manrope, Mulish,
Outfit and Space Grotesk) use original static Regular files from their official
upstream repositories at the exact commits pinned by that snapshot's
`METADATA.pb`. Their Google Fonts metadata URLs/revisions and upstream font
and license URLs are recorded separately. These static sources provide genuine
Regular instances without modifying a variable font.

The latest selection prioritizes recognized families while balancing all five
categories. Each new family has a `popularityRank` from the official
[Google Fonts metadata](https://fonts.google.com/metadata/fonts), captured on
2026-12-05 (lower ranks are more popular). Selected ranks range from 30 to 714.
This is a curated addition to the existing library; it is not a claim to contain
the first 100 families in that popularity ranking.

`expand_catalog.py` reproduces the first 40-family expansion and preserves the
later additions. `expand_catalog_100.py` reproduces the second, exact 100-family
expansion and verifies/preserves the preceding 52 entries and their source and
license hashes. Both require Python and fontTools only when refreshing the
catalog. Downloads use pinned revisions and are cached outside the shipped
font folder under `build/font-catalog`. The complete 152-font source catalog
is 33,010,208 bytes (about 31.5 MiB); the latest 100 add 16,202,504 bytes.

The editor installs these files under `fonts/builtin` and resolves them relative
to its resource directory. It does not depend on temporary import folders or a
network connection. Fonts are rasterized on demand after selection; browsing
the picker does not add them to a project. Device exports include only raster
data for fonts referenced by rendered screens, never this desktop TTF catalog.
Complete applicable font license notices accompany generated C/MicroPython
sources under `font-licenses/`.
