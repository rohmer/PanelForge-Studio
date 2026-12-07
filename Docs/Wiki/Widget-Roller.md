# Roller

[Widget catalog](Widgets) · [Common properties](Widget-Properties)

Roller presents a vertically scrolling list with a selected row. It works well for a short, ordered set of choices.

![Native Roller widget example](images/widgets/roller.png)

*Roller rendered with native LVGL controls. Colors, dimensions, and content are editable.*

## Add and configure

1. Add **Widgets > Roller**.
2. Enter one option per line and select the initial index.
3. Choose Normal or Infinite mode and the visible row count.

| Property | Use |
| --- | --- |
| Options | Newline-separated row captions. |
| Selected | Zero-based option index. |
| Mode | Normal ends or repeated Infinite scrolling. |
| Visible rows | How many rows the control displays. |
| Selected / Main styles | Highlight, font, colors, and spacing. |

## Events and data

Use **Value changed** after selection. `lv_roller_get_selected(roller)` reads the index and `lv_roller_get_selected_str()` copies its caption. Connect Selection to an Integer variable when it represents application state.

Use [Events and actions](Events-and-Actions) for behavior and [Variables and bindings](Variables-and-Bindings) for connected application state.

## C example

This standalone example targets the bundled **LVGL 9.6** API. Initialize LVGL and the display/input drivers before calling it with a valid parent; continue processing LVGL ticks and timers. The example inherits the current font and theme.

For an exported screen, use `ui_get_object(screen_index, saved_object_id)` to retrieve the authored control instead of creating a duplicate. Keep application code outside generated files and run UI calls on the LVGL owner thread.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_roller(lv_obj_t *parent)
{
    lv_obj_t *roller = lv_roller_create(parent);
    lv_roller_set_options(roller, "Off\nEco\nBoost", LV_ROLLER_MODE_NORMAL);
    lv_roller_set_visible_row_count(roller, 3);
    lv_roller_set_selected(roller, 1, LV_ANIM_OFF);
    return roller;
}
```

## Usage notes

Store the semantic meaning of an option in application logic, not just its displayed caption. Use Time Picker when hour/minute wheels and Done/Cancel behavior should be managed as a single control.

See also: [Drop down list](Widget-Dropdown), [Time Picker](Time-Picker), [Fonts and images](Fonts-and-Images), and [Exporting projects](Exporting-Projects).
