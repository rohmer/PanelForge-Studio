# Button

[Widget catalog](Widgets) · [Common properties](Widget-Properties)

Button triggers an action. Its optional Toggle setting turns it into a checkable control with a persistent checked state.

![Native Button widget example](images/widgets/button.png)

*Button rendered with native LVGL controls. Colors, dimensions, and content are editable.*

## Add and configure

1. Add **Widgets > Button** and edit Text.
2. Set its dimensions and normal/pressed/focused styles.
3. Enable Toggle only for a two-state action; use Events to define what activation does.

| Property | Use |
| --- | --- |
| Text | The button caption. |
| Toggle | Retain a checked state when activated. |
| Checked / Disabled states | Starting checked state or disabled input. |
| Styles by part and state | Normal, pressed, focused, checked, and disabled appearances. |
| Events | Navigation, variable actions, or C/C++ callbacks. |

## Events and data

Use **Clicked** for a momentary action. For a toggle, **Value changed** can handle state changes and `lv_obj_is_checked(button)` reads the state. A checked-state variable connection is useful for on/off application state.

Use [Events and actions](Events-and-Actions) for behavior and [Variables and bindings](Variables-and-Bindings) for connected application state.

## C example

This standalone example targets the bundled **LVGL 9.6** API. Initialize LVGL and the display/input drivers before calling it with a valid parent; continue processing LVGL ticks and timers. The example inherits the current font and theme.

For an exported screen, use `ui_get_object(screen_index, saved_object_id)` to retrieve the authored control instead of creating a duplicate. Keep application code outside generated files and run UI calls on the LVGL owner thread.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_button(lv_obj_t *parent)
{
    lv_obj_t *button = lv_button_create(parent);
    lv_obj_set_size(button, 140, 48);
    lv_obj_t *caption = lv_label_create(button);
    lv_label_set_text(caption, "Save settings");
    lv_obj_center(caption);
    return button;
}
```

## Usage notes

Use a full button as the touch target even when its caption or image is small. The example creates a momentary button; add `lv_obj_set_checkable(button, true)` for native toggle behavior.

See also: [Symbol Button](Widget-Symbol-Button), [Switch](Widget-Switch), [Fonts and images](Fonts-and-Images), and [Exporting projects](Exporting-Projects).
