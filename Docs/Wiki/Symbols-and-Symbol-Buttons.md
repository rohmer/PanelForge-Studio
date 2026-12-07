# Symbols and Symbol Buttons

Use Symbol for an icon image and Symbol Button for an actionable button containing an icon. Both use the bundled Font Awesome Free catalog, with searchable Solid, Regular and Brands styles.

Selected symbols are stored as embedded LVGL images. Device code does not need to load the Font Awesome font or run a font renderer to draw them.

## Add and choose a symbol

1. In **Tool Tray → Widgets**, add **Symbol**.
2. Select the object and click **Choose symbol...** in Properties.
3. Search by name or keyword, and filter by style if needed.
4. Select an icon and press **Apply symbol**.

Cancel keeps the existing selection. The inspector shows the selected symbol identity so it can be changed later.

To change its color, enter a **Symbol color** as `#RRGGBB`, then click **Apply color**. Changes participate in Undo/Redo.

## Symbol Buttons

Add **Symbol Button** from the same palette. Its button and symbol image appear separately in the Hierarchy.

| Selection | Result |
| --- | --- |
| Button | Move or resize the control as a whole; the symbol scales with the button |
| Symbol child | Move or resize the image independently of the button |
| **Select symbol to edit** | Switch selection directly from the button to its symbol |

![Symbol Button selected with edge and corner resize handles, its separate Symbol child in the Hierarchy, and a standalone heart symbol](images/symbol-button-resizing.png)

*Select the button to resize the control together, or select its Symbol child to adjust only the image.*

Use edge/corner handles or the inspector dimensions for precise resizing. The symbol keeps its proportions when the button changes size. Escape cancels an active resize, and Undo/Redo restores completed edits.

Attach actions or callbacks to the button's Events section. Exported symbol images route taps to their button so the image does not create a dead area in the touch target. See [Events and Actions](Events-and-Actions).

## Styling guidance

Choose a symbol size that leaves useful padding inside the button. Keep the entire button large enough for the intended touch input even if the icon itself is small.

Symbol color controls the embedded alpha image's displayed color. Use normal button part/state styles for the button background, border, focus, pressed and disabled appearances. See [Widget Properties](Widget-Properties).

Symbols are images rather than text glyphs, so changing the text font does not change their design. Use an ordinary Label when text is the appropriate content.

## Project and export behavior

Saved projects preserve the Font Awesome identity, chosen color, embedded image data and dimensions. Device Protobuf/XML and C or MicroPython exports contain the selected images. Exported symbol projects include Font Awesome license and attribution information.

Only used image data is needed by the exported design. Avoid needlessly large symbol images on constrained targets; inspect Screen Memory and the target's actual build output when sizing assets.

See [Fonts and Images](Fonts-and-Images), [Exporting Projects](Exporting-Projects), and [Runtime Libraries](Runtime-Libraries).
