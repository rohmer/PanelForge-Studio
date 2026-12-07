# Project themes

The Theme gallery contains 66 coordinated screen palettes. Open **Assets → Theme gallery**, preview sample controls or your current screen, and apply a palette to the project or selected objects. Previewing and canceling leaves the project unchanged; applying a palette supports Undo. See the full palette catalog in [Project themes and reusable components](../../Docs/Themes-and-components.md).

The original 14 palettes and their saved-project IDs remain available: Porcelain, Midnight Slate, Ocean Mist, Deep Ocean, Sage Studio, Forest Night, Warm Sand, Amber Atelier, Lavender Paper, Amethyst, Rose Quartz, Velvet Rose, Architect, and Carbon.

## Additional palettes

| Palette | Saved ID | Appearance | Style |
| --- | --- | --- | --- |
| Signal Paper | `contrast-light` | Light | Strong outlines, white surfaces, deep blue actions |
| Signal Night | `contrast-dark` | Dark | True black, yellow actions, crisp cyan details |
| Blueprint | `blueprint-light` | Light | Square technical controls, navy and teal |
| Blueprint Night | `blueprint-dark` | Dark | Technical navy, blue and turquoise highlights |
| Kiln | `copper-light` | Light | Ivory surfaces, warm clay and copper |
| Copper Foundry | `copper-dark` | Dark | Earthen surfaces, soft copper and pale teal |
| Glacier | `arctic-light` | Light | Ice-white, deep teal and indigo |
| Polar Night | `arctic-dark` | Dark | Deep teal, icy cyan and lavender |
| Citrus Grove | `citrus-light` | Light | Rounded olive controls, lime paper and orange |
| Citrus After Dark | `citrus-dark` | Dark | Rounded olive surfaces, bright citrus highlights |
| Editorial | `editorial-light` | Light | Square controls, warm paper and burgundy |
| Edition Night | `editorial-dark` | Dark | Warm charcoal, rose and calm blue details |
| Paper Ink | `paper-ink` | Light | Sharp grayscale controls and restrained spacing |
| Black Glass | `black-glass` | Dark | True-black canvas, rounded blue actions and mint |
| Vault | `vault-light` | Light | Indigo finance controls, white cards and electric lime |
| Vault Night | `vault-dark` | Dark | Midnight indigo, bright lime and lilac |
| Bloom | `bloom-light` | Light | Cream, terracotta and botanical green |
| Bloom Night | `bloom-dark` | Dark | Cocoa, peach and soft green |
| Studio | `studio-light` | Light | Violet controls, airy lavender and orange |
| Studio Night | `studio-dark` | Dark | Ink purple, lilac and apricot |
| Estate | `estate-light` | Light | Stone white, deep forest and brass |
| Estate Night | `estate-dark` | Dark | Evergreen, pale sage and understated brass |

These 22 additions provide at least 4.5:1 contrast for body and secondary text against both the canvas and surface colors, and for primary-button text. Signal Paper and Signal Night provide at least 7:1 for those pairs. These are palette checks; authored local colors, overlays and images still need their own accessibility review.

## Thirty more palettes

The latest additions are 15 original light/dark families. Each pair has coordinated status colors, primary controls, spacing and corner radius, with at least 4.5:1 contrast for body and secondary text against both canvas and surface colors, and for primary-button text.

| Palette | Saved ID | Appearance | Style |
| --- | --- | --- | --- |
| Lagoon | `lagoon-light` | Light | Seafoam, porcelain and deep turquoise |
| Lagoon Night | `lagoon-dark` | Dark | Blue-green, luminous seafoam and warm sand |
| Olive Terrace | `terrace-light` | Light | Chalk white, olive and terracotta |
| Olive Twilight | `terrace-dark` | Dark | Earthy olive, pale citron and soft peach |
| Marina | `marina-light` | Light | Waterfront white, tailored navy and coral |
| Marina Night | `marina-dark` | Dark | Harbor blue, cool blue and pale coral |
| Aubergine Silk | `aubergine-light` | Light | Mauve, aubergine and eucalyptus |
| Aubergine Night | `aubergine-dark` | Dark | Rich plum, orchid and silver green |
| Saffron Canvas | `saffron-light` | Light | Golden cream, burnt saffron and cobalt |
| Saffron Dusk | `saffron-dark` | Dark | Bronze, glowing saffron and powder blue |
| Cobalt Grid | `cobalt-light` | Light | Cobalt, cool white and mulberry |
| Cobalt Midnight | `cobalt-dark` | Dark | Saturated navy, luminous blue and soft pink |
| Orchid Air | `orchid-light` | Light | Orchid white, magenta and peacock blue |
| Orchid Ink | `orchid-dark` | Dark | Inky violet, orchid and bright aqua |
| Dune | `dune-light` | Light | Desert ivory, toasted caramel and oasis teal |
| Dune Night | `dune-dark` | Dark | Sandy charcoal, pale caramel and mist blue |
| Juniper | `juniper-light` | Light | Botanical white, deep juniper and muted heather |
| Juniper Night | `juniper-dark` | Dark | Blue green, mint and heather |
| Ceramic Mosaic | `mosaic-light` | Light | Glazed ivory, ceramic blue and warm earth |
| Mosaic Night | `mosaic-dark` | Dark | Slate-blue ceramics, pale blue and peach |
| Graphite | `graphite-light` | Light | Cool gray, steel and restrained red |
| Graphite Night | `graphite-dark` | Dark | Graphite, brushed silver and soft red |
| Matcha | `matcha-light` | Light | Pistachio paper, matcha green and dusty rose |
| Matcha Night | `matcha-dark` | Dark | Leaf green, soft pistachio and rose |
| Merlot | `merlot-light` | Light | Soft rose paper, deep wine and antique gold |
| Merlot Night | `merlot-dark` | Dark | Velvet wine, pale rose and champagne |
| Aurora | `aurora-light` | Light | Luminous white, iris and jade |
| Aurora Night | `aurora-dark` | Dark | Twilight blue, luminous iris and northern-light mint |
| Cloudberry | `cloudberry-light` | Light | Apricot white, berry copper and soft plum |
| Cloudberry Night | `cloudberry-dark` | Dark | Warm cocoa, peach and misty plum |

Each palette supplies 11 RGB colors plus corner-radius and spacing tokens. Existing local style overrides and authored content remain intact. QR and barcode colors remain independently controlled. Saved projects retain theme bindings; device exports resolve them into ordinary LVGL styles without the authoring metadata.

The catalog is defined in `LVSerial/Serialization/ProjectDesign.h`. Metadata, token ranges, saved IDs and contrast are checked by `Tests/Design/ProjectDesign.cpp`; native gallery tests cover real screen previews, confirmation, cancel and Undo.
