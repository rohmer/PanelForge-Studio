# Professional editor workflows

The Screens dock and **View > Screens and navigation** manage screen names,
duplication, order, start screen, transition animations and click navigation.
Browsing screens is a view change; it leaves the saved project clean. Undo
restores screen edits, references and the screen being edited. The Run command
previews the current screen; **Debug > Run application from start** follows the
project start screen. Runtime previews load screens as needed.

Right-click a blank area or a screen row in the **Screens** dock and choose
**Add screen** to create and select a blank screen. Double-click a screen row
to rename it, or right-click the row and choose **Rename screen...**. The name
dialog starts with the existing name; press **Enter** or **Rename** to confirm,
or **Escape**, **Cancel**, or the close button to leave it unchanged. Screen
creation and renaming support Undo/Redo and preserve widgets and navigation.

**Debug > Performance dashboard** shows measured frame, render, flush, load,
input and prediction distributions. Enable profiling before collecting a run.
Named device budgets are targets, not device measurements: desktop measurements
remain labeled as host values. Import a device measurement report and firmware
file to compare actual hardware memory/timing and compiled size. See
`../Runtime/PERFORMANCE.md` for the measurement format.

**View > Device previews** compares isolated renders at selected device sizes
and orientations. It does not rewrite authored coordinates. **Edit > Layout
designer** edits native Flex/Grid settings. Themes preview the actual document;
Apply commits a change and Cancel restores the starting theme. Linked components
have searchable thumbnails and show affected instances before updating a master.

**View > Problems** opens the persistent panel in the Tools dock. Analysis is
debounced against document revisions. Findings include references, geometry,
known solid-background contrast, focus order and translation fit. Select a
finding to reveal its screen and object; offered fixes participate in undo.
Set `base.accessibility.tabIndex` to a nonnegative integer for explicit focus
order or -1 to exclude a control and its internal focus targets.

Use **Ctrl+S** to save to the known JSON path and **Ctrl+Shift+S** to choose a
new path. **Ctrl+Shift+P** searches available commands; **Ctrl+Shift+F** finds
properties of the current selection and focuses the matching inspector field.
Idle document reads use a revision cache. Undo stores byte patches so repeated
small edits do not duplicate large embedded image or trie strings.

The project creator can pass a generated project directly to the device tools.
Named target presets keep configure, build, run, flash and monitor settings with
the document. Builds show the current tool phase and logs. Raspberry Pi/Linux
commands can use WSL from Windows. Flashing and monitoring remain explicit user
actions.

Automated native tests cover these workflows. `Tests/Visual` provides explicit
visual-baseline updates, exact pixel comparison and measured input-replay
performance budgets. Run fixtures with the same LVGL build, fonts and renderer;
desktop timing thresholds must be calibrated for the test machine.

Font selectors open **Choose font**, a visual browser with searchable family
names, category filters, font specimens and an editable preview. The built-in
library contains 152 families: 148 open source families plus the four previously
supplied fonts. The earlier expansion added 40 open source families; the latest
adds another 100 while preserving the original 52 font files and saved source
identities. Eight specimens appear per page and are prepared on demand. Enter a
**Size (px)** from 1 to 256 to preview and apply a font at that pixel size, or
use **Browse font...** to preview a local TTF/OTF/WOFF font. Known default fonts
and project fonts with a stored source can be prepared at a new size directly
in this browser. Changing one widget's size creates a separate font variant;
other widgets keep their existing font and size. A bitmap font without its
original source can still be selected at its saved size; choose a source family
to prepare it at a different size. **Assets > Project fonts > Edit font...**
continues to expose advanced conversion settings.

The widget **Font** field and **Choose font...** button apply a selected font
directly. **Part / state font** opens the same browser for the chosen style
part and state. The converter's **Source font** field previews source families,
and the project font manager previews saved project fonts. Browsing, changing
preview text or size, and Cancel/Escape leave the project unchanged. **Use font**
commits a widget choice as one undoable edit. New font data is saved in the
project; C and device exports contain only used fonts and their required
license notices. Custom bitmap fonts still require a native binding extension
for MicroPython export.
