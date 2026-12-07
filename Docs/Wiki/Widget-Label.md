# Label

[Widget catalog](Widgets) · [Common properties](Widget-Properties)

Label displays text such as captions, status messages, and variable readouts. It can wrap, truncate, scroll, or clip text to match the design.

![Native Label widget example](images/widgets/label.png)

*Label rendered with native LVGL controls. Colors, dimensions, and content are editable.*

## Add and configure

1. Add **Widgets > Label** and enter Text.
2. Set the width and choose Long mode.
3. Choose alignment, maximum lines, font, and text styles.

| Property | Use |
| --- | --- |
| Text | UTF-8 display text. |
| Long mode | Expand, Wrap, Ellipsis, Scroll, Circular scroll, or Clip. |
| Maximum lines | A configured limit; zero means unlimited. |
| Inline text colors | Enable LVGL recolor markup when needed. |
| Font and text styles | Family/size, color, alignment, and spacing. |

## Events and data

Bind Text using **Display variable** for status or numeric readouts. Native application code uses `lv_label_set_text()` or `lv_label_set_text_fmt()` to update it. A Label accepts pointer events only when input is explicitly enabled.

Use [Events and actions](Events-and-Actions) for behavior and [Variables and bindings](Variables-and-Bindings) for connected application state.

## C example

This standalone example targets the bundled **LVGL 9.6** API. Initialize LVGL and the display/input drivers before calling it with a valid parent; continue processing LVGL ticks and timers. The example inherits the current font and theme.

For an exported screen, use `ui_get_object(screen_index, saved_object_id)` to retrieve the authored control instead of creating a duplicate. Keep application code outside generated files and run UI calls on the LVGL owner thread.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_label(lv_obj_t *parent)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_set_width(label, 240);
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_WRAP);
    lv_label_set_text(label, "System ready\nAll sensors are connected.");
    return label;
}
```

## Usage notes

Wrapping requires a useful width. Prepared fonts must contain every needed glyph; a font family selection alone does not add unprepared characters. Keep strings out of static-text APIs unless their storage lifetime is guaranteed.

See also: [Fonts and images](Fonts-and-Images), [Text area](Widget-Text-Area), [Fonts and images](Fonts-and-Images), and [Exporting projects](Exporting-Projects).
