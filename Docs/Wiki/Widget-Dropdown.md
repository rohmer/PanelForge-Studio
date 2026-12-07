# Drop down list

[Widget catalog](Widgets) · [Common properties](Widget-Properties)

Drop down list selects one option from a popup. It saves screen space when the full option list does not need to remain visible.

![Native Drop down list widget example](images/widgets/dropdown.png)

*Drop down list rendered with native LVGL controls. Colors, dimensions, and content are editable.*

## Add and configure

1. Add **Widgets > Drop down list**.
2. Enter one option per line and choose its Selected index.
3. Set popup direction, selection highlight, and optional fixed caption or symbol.

| Property | Use |
| --- | --- |
| Options | Newline-separated choices. |
| Selected | Zero-based option index. |
| Direction | Popup placement relative to the control. |
| Use fixed caption | Display the authored caption instead of the selected option. |
| Show symbol / Selected highlight | Dropdown indicator and selected-row presentation. |

## Events and data

Use **Value changed** when a choice is accepted. `lv_dropdown_get_selected(dropdown)` reads its zero-based index; `lv_dropdown_get_selected_str()` copies its text to a caller buffer. Bind Selection to an Integer variable.

Use [Events and actions](Events-and-Actions) for behavior and [Variables and bindings](Variables-and-Bindings) for connected application state.

## C example

This standalone example targets the bundled **LVGL 9.6** API. Initialize LVGL and the display/input drivers before calling it with a valid parent; continue processing LVGL ticks and timers. The example inherits the current font and theme.

For an exported screen, use `ui_get_object(screen_index, saved_object_id)` to retrieve the authored control instead of creating a duplicate. Keep application code outside generated files and run UI calls on the LVGL owner thread.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_dropdown(lv_obj_t *parent)
{
    lv_obj_t *dropdown = lv_dropdown_create(parent);
    lv_obj_set_width(dropdown, 180);
    lv_dropdown_set_options(dropdown, "Off\nEco\nBoost");
    lv_dropdown_set_selected(dropdown, 1);
    lv_dropdown_set_dir(dropdown, LV_DIR_BOTTOM);
    return dropdown;
}
```

## Usage notes

An index refers to the current option ordering. Reordering options can change the meaning of a stored index, so keep application enums and authored lists aligned. A fixed caption changes presentation, not the selected value.

See also: [Roller](Widget-Roller), [Variables and bindings](Variables-and-Bindings), [Fonts and images](Fonts-and-Images), and [Exporting projects](Exporting-Projects).
