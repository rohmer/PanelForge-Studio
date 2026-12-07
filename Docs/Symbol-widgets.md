# Symbols and Symbol Buttons

Choose **Symbol** in the Widgets palette to add an image from Font Awesome
Free. Its properties include **Choose symbol...** and **Symbol color**. The
picker searches names and keywords and filters Solid, Regular, and Brands.
Choose an icon and press **Apply symbol**; Cancel keeps the existing image.

Choose **Symbol Button** to add a normal LVGL button with a symbol image inside
it. The button and its image appear separately in the Hierarchy. Select the
button to resize them together, or use **Select symbol to edit** (or select its
Hierarchy child) to move and resize the image without changing the button.
The image keeps its proportions when its button changes size. Edge/corner
resizing, inspector sizes, Escape cancellation, Undo and Redo are supported.

Symbols are stored as embedded LVGL alpha images. Saved projects keep their
Font Awesome identity and color for further editing. Device projects and C or
MicroPython exports contain the selected image data; they do not need the Font
Awesome font files or a font renderer. Exported buttons receive taps on their
symbols as button taps. Exported symbol projects include Font Awesome license
and attribution information.
