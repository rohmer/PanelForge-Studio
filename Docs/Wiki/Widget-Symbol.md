# Symbol

[Widget catalog](Widgets) · [Common properties](Widget-Properties)

Symbol displays a selected Font Awesome Free icon as an embedded LVGL image. It is useful for status graphics, navigation marks, and compact visual cues.

![Native Symbol widget example](images/widgets/symbol.png)

*A selected symbol rendered as an image. Its source identity, color, and dimensions are saved with the project.*

## Add and configure

1. Add **Widgets > Symbol**.
2. Select **Choose symbol...**, search by name/keyword, and filter Solid, Regular, or Brands when useful.
3. Select an icon and choose **Apply symbol**. Set **Symbol color** and choose **Apply color**.
4. Drag its edges/corners, or edit dimensions, to resize it.

| Property | Use |
| --- | --- |
| Choose symbol | Select a bundled Font Awesome identity and style |
| Symbol color | Recolor the embedded alpha image using `#RRGGBB` |
| Width / Height | Set image bounds and authored size |
| Image styles | Recolor, opacity, transforms, and exposed image appearance |
| Docking | Keep the symbol attached to its containing group |

## Events and data

A Symbol is normally decorative. To use it as an input target, enable pointer input and attach **Clicked**. For an action with an explicit touch target and button states, use [Symbol Button](Widget-Symbol-Button).

It does not contain editable text or a numeric application value. Use ordinary visibility/style changes for status, or place an explanatory Label alongside it.

## Generated C example

Symbols export as ordinary Image objects. There is no separate `lv_symbol_create()` API. Export a C project containing a Symbol, initialize it using `ui_init()`, then retrieve that Symbol's saved ID from the generated manifest.

The following application function recolors that already-exported image. It requires the generated `ui.h`; pass the image's actual saved ID and screen index. It does not load a font or replace the exported pixel asset.

```c
#include "ui.h"

bool docs_recolor_symbol(size_t screen_index, int symbol_id)
{
    lv_obj_t *symbol = ui_get_object(screen_index, symbol_id);
    if (!symbol) return false;
    lv_obj_set_style_image_recolor(symbol, lv_color_hex(0x0e928b), LV_PART_MAIN);
    lv_obj_set_style_image_recolor_opa(symbol, LV_OPA_COVER, LV_PART_MAIN);
    return true;
}
```

Run this on the LVGL owner thread and retain the generated UI while using its object handle. Keep this function outside the generated output directory.

## Usage notes

Changing the text font does not change the symbol. The exported screen needs the selected image data, not the complete Font Awesome font/catalog. Applicable attribution and license files accompany symbol exports.

Use clear contrast and sufficient size for recognition. A symbol alone can be ambiguous; pair it with a caption or other cue when its meaning matters.

See also: [Symbols and Symbol Buttons](Symbols-and-Symbol-Buttons), [Image](Widget-Image), [Fonts and images](Fonts-and-Images), and [Exporting projects](Exporting-Projects).
