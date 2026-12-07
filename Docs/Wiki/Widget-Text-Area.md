# Text area

[Widget catalog](Widgets) · [Common properties](Widget-Properties)

Text area accepts editable text. It supports physical keyboard input and the project-level Advanced Keyboard at runtime.

![Native Text area widget example](images/widgets/text-area.png)

*Text area rendered with native LVGL controls. Colors, dimensions, and content are editable.*

## Add and configure

1. Add **Widgets > Text area**.
2. Set initial Text, Placeholder, one-line behavior, and maximum length.
3. Choose Input mode and optional accepted characters; enable Advanced Keyboard on Project if touch typing is needed.

| Property | Use |
| --- | --- |
| Text / Placeholder | Initial content and the hint shown while empty. |
| Input mode | Alpha Numeric, Upper case, Lower case, or Numeric. |
| Accepted characters / Maximum length | Additional input restrictions. |
| One line / Password | Line breaks and protected text presentation. |
| Cursor / Selection / Font | Editing behavior, text selection, and rendering. |

## Events and data

**Value changed** observes edits; **Ready / Enter** is useful for an explicit commit. `lv_textarea_get_text(entry)` returns its current UTF-8 text. Bind Text to a String variable, or copy it with a Set variable → Widget value action on Save.

Use [Events and actions](Events-and-Actions) for behavior and [Variables and bindings](Variables-and-Bindings) for connected application state.

## C example

This standalone example targets the bundled **LVGL 9.6** API. Initialize LVGL and the display/input drivers before calling it with a valid parent; continue processing LVGL ticks and timers. The example inherits the current font and theme.

For an exported screen, use `ui_get_object(screen_index, saved_object_id)` to retrieve the authored control instead of creating a duplicate. Keep application code outside generated files and run UI calls on the LVGL owner thread.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_text_area(lv_obj_t *parent)
{
    lv_obj_t *entry = lv_textarea_create(parent);
    lv_obj_set_size(entry, 260, 44);
    lv_textarea_set_one_line(entry, true);
    lv_textarea_set_max_length(entry, 32);
    lv_textarea_set_placeholder_text(entry, "Device name");
    lv_textarea_set_text(entry, "Greenhouse");
    return entry;
}
```

## Usage notes

The native example is unrestricted one-line text. Creator's case conversion and one-decimal-point Numeric rules are integration behavior; a plain LVGL accepted-character list is not a complete equivalent. Project Advanced Keyboard automatically changes layouts to match the target field's mode.

See also: [Advanced Keyboard](Advanced-Keyboard), [Label](Widget-Label), [Fonts and images](Fonts-and-Images), and [Exporting projects](Exporting-Projects).
