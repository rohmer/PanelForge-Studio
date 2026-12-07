# Fonts and images

Fonts and images are project assets. Prepare them once, reuse them across controls, and let the exporter choose the generated asset names. The editor does not require you to manage intermediate font C files.

## Choose a font visually

1. Select a widget and open its **Font** selector or **Choose font...** button.
2. Search by family name or filter by category.
3. Select a specimen and enter **Size (px)**, from `1` to `256` for a newly prepared size.
4. Enter representative **Preview text**, including the characters your interface needs.
5. Choose **Use font** to apply it, or **Cancel** to leave the project unchanged.

![Choose font window with searchable specimens, pixel size, and text preview](images/font-picker.png)

The built-in catalog has 152 source fonts: 148 open source families and four previously supplied fonts. It spans sans serif, serif, monospace, display, and handwriting choices. **Browse font...** accepts local TTF, OTF, WOFF, and WOFF2 sources. Font license notices accompany the catalog and applicable generated output; check the license for any font you add yourself.

Browsing previews does not embed every catalog font. Applying a prepared font stores its rendered data in the project. Export includes fonts actually referenced by the rendered design rather than the entire desktop TTF collection.

## Default fonts and overrides

Leave **Font** at **Default / theme font** to inherit the normal theme font. **Default / applied style font** indicates that an applied style supplies the baseline. Choosing Default clears the widget's main-font override; it does not erase deliberately authored part/state styles.

**Part / state font** uses the same browser for an exposed style part and state. A Date Picker popup follows its owner's font. Clock uses the current font unless **Use compact clock font** is explicitly enabled.

Changing one widget's font size prepares a separate variant. It does not resize every widget sharing the original font. To update a project font everywhere it is used, edit that library entry through **Assets > Project fonts...**.

## Manage project fonts

Use **Assets > Project fonts...** to inspect usage, add, rename, edit, apply, and remove unused fonts. Stable asset IDs keep references intact after renaming. Widgets using the same library entry share its prepared font instance.

Font data includes bitmaps, metrics, character maps, and kerning. Saving or exporting an existing prepared font does not require the original TTF. Preparing another size or a different glyph set requires its source. Built-in sources resolve by stable catalog ID on another installation; keep local source files available for fonts you supplied yourself.

## Advanced font preparation

Open **Assets > Add font...** or edit a font in the project font manager for conversion settings.

| Setting | Purpose |
| --- | --- |
| Source font(s) | Choose built-in sources or local font files; merge sources when needed |
| Size | Rasterization size in pixels |
| Ranges and symbols | Select Unicode glyphs; avoid unused alphabets on constrained devices |
| Glyph quality | Select supported bitmap bit depth: 1, 2, 3, 4, or 8 bits |
| Smoothing/hinting | Control rasterization for your display and source font |
| Compression and kerning | Trade storage and spacing behavior according to the target |

Ranges accept decimal or hexadecimal codepoints, comma-separated ranges, and remapping. For example, `0x20-0x7E` selects printable ASCII. Include accented letters, non-Latin text, punctuation, and symbols actually used by your interface. A font family name alone does not guarantee that every desired glyph was prepared.

**Preview** is temporary. **Add to project** stores the result; **Add and apply** stores it and applies it to the current widget. Preparation runs in the background and can be cancelled by closing the window.

## Import and reuse images

Select an Image widget and use **Load image from disk...** to import GIF, PNG, JPG/JPEG, BMP, or SVG. The project preserves its original image data, so reopening does not rely on that disk path. Animated GIFs retain their frames.

**Assets > Project images...** manages reusable image assets. Import or convert files, preview them, rename them, apply them to selected Image widgets, and remove unused entries. The image selector in Properties references a stable library ID.

## Convert images for the device

Open **Assets > Convert images...** or **Image conversion options...** in an Image widget's properties. The converter accepts multiple PNG/JPEG/BMP/GIF/SVG files and recursive folders, or the selected widget's embedded original.

| Choice | Consideration |
| --- | --- |
| Pixel format | Match color depth, alpha needs, and target display/decoder support |
| Indexed/alpha formats | Reduce storage where the artwork allows it |
| RGB565 byte order | Match the device pipeline |
| Dithering and quantization | Balance visual quality against palette/color reduction |
| Stride alignment | Match decoder or accelerator constraints |
| NONE / RLE / LZ4 compression | Ensure firmware enables the required codecs and RAM loading support |
| C arrays / binary / converted PNG | Standalone converter output format; project export manages its own assets |

**Apply first image** previews the converted result on the selected Image widget. Saving preserves original data, conversion options, exact device bytes, and animation frame timing. No per-widget file-versus-C storage choice is required for normal project export.

Native converters run in C++; normal font/image preparation does not start Node or Python conversion processes. Device project creation has separate toolchain prerequisites.

## Export and memory considerations

C export emits used bitmap assets and deduplicates shared fonts. Device Protobuf and PanelForge XML carry font/image data for compatible runtimes. MicroPython has separate font and binding limitations; review [Exporting projects](Exporting-Projects) before relying on custom bitmap fonts there.

**Screen Memory** includes used font storage once per screen, including inherited and part/state fonts. Source TTF catalog size is not device font memory. Image framebuffers, decoder allocations, and target-specific storage need separate measurement; see [Performance and memory](Performance-and-Memory).
