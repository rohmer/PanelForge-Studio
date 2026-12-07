# Check box

[Widget catalog](Widgets) · [Common properties](Widget-Properties)

Check box is the compact native LVGL checkbox with a text caption. It represents an independent Boolean choice.

![Native Check box widget example](images/widgets/check-box.png)

*Check box rendered with native LVGL controls. Colors, dimensions, and content are editable.*

## Add and configure

1. Add **Widgets > Check box**.
2. Set Text and the initial Checked state.
3. Use the inactive/disabled option and part/state styles where needed.

| Property | Use |
| --- | --- |
| Text | Label beside the indicator. |
| Checked | Initial Boolean state. |
| Inactive / Disabled | Prevent interaction while keeping the control visible. |
| Indicator styles | Checkbox marker, border, and checked appearance. |
| Font | Inherited font or an explicit project font. |

## Events and data

Use **Value changed** after user toggling. `lv_obj_is_checked(checkbox)` returns the native state. Bind Checked to a Boolean variable when several controls should reflect the same preference.

Use [Events and actions](Events-and-Actions) for behavior and [Variables and bindings](Variables-and-Bindings) for connected application state.

## C example

This standalone example targets the bundled **LVGL 9.6** API. Initialize LVGL and the display/input drivers before calling it with a valid parent; continue processing LVGL ticks and timers. The example inherits the current font and theme.

For an exported screen, use `ui_get_object(screen_index, saved_object_id)` to retrieve the authored control instead of creating a duplicate. Keep application code outside generated files and run UI calls on the LVGL owner thread.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_check_box(lv_obj_t *parent)
{
    lv_obj_t *checkbox = lv_checkbox_create(parent);
    lv_checkbox_set_text(checkbox, "Automatic updates");
    lv_obj_set_checked(checkbox, true);
    return checkbox;
}
```

## Usage notes

This is the basic **Check box**, not the button-style **Checkbox** in Advanced Widgets. The advanced labeled variant adds a larger card and description; choose the control that fits the target touch area.

See also: [Switch](Widget-Switch), [Advanced widgets](Advanced-Widgets), [Fonts and images](Fonts-and-Images), and [Exporting projects](Exporting-Projects).
