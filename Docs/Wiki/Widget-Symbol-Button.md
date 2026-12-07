# Symbol Button

[Widget catalog](Widgets) · [Common properties](Widget-Properties)

Symbol Button combines a native button and a separately selectable symbol image. Use it for icon actions while preserving a full-sized touch target.

![Native Symbol Button widget example](images/widgets/symbol-button.png)

*A symbol image placed on a button. The button and its symbol remain separately addressable authored objects.*

## Add and configure

1. Add **Widgets > Symbol Button**.
2. Select the button and choose **Choose symbol...** to change its image.
3. Set **Symbol color**, then **Apply color**.
4. Select the button to resize it together with the image. Select its Symbol child, or **Select symbol to edit**, to move/resize the image independently.
5. Attach the action to the button's Events section.

| Property | Use |
| --- | --- |
| Choose symbol / Symbol color | Set the icon identity and displayed color |
| Select symbol to edit | Switch from owner selection to its child image |
| Button dimensions | Size the control; owner resizing scales its symbol |
| Symbol dimensions | Independently size the selected image |
| Button styles / Toggle / States | Configure action appearance, optional checking, and disabled behavior |

## Events and data

Use **Clicked** for a momentary command. A button with Toggle enabled can bind its Checked state to a Boolean variable. Exported decorative symbol images route pointer input to their owning button so the icon does not create a dead area.

The child image has its own saved object ID. Do not assume it is always the first generated child or that another widget's ID differs by one.

## Generated C example

Export a C project containing a Symbol Button and call `ui_init()` after driver initialization. Look up the button and its Symbol image IDs in the generated manifest. The function below styles those already-created objects; it requires the generated `ui.h`.

```c
#include "ui.h"

bool docs_style_symbol_button(size_t screen_index, int button_id, int symbol_id)
{
    lv_obj_t *button = ui_get_object(screen_index, button_id);
    lv_obj_t *symbol = ui_get_object(screen_index, symbol_id);
    if (!button || !symbol) return false;
    lv_obj_set_style_bg_color(button, lv_color_hex(0x036caa), LV_PART_MAIN);
    lv_obj_set_style_image_recolor(symbol, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_image_recolor_opa(symbol, LV_OPA_COVER, LV_PART_MAIN);
    return true;
}
```

Add application callbacks with `lv_obj_add_event_cb(button, callback, LV_EVENT_CLICKED, user_data)` when the behavior is not already authored. Run UI calls on the LVGL owner thread and keep application functions outside regenerated files.

## Usage notes

Keep useful padding around the icon and choose a touch target large enough for the intended display. The symbol keeps its proportions during owner resizing; changing the text font does not alter the image.

Use distinct pressed, focused, checked, and disabled styles where those states apply. Retain an understandable label or surrounding context when the icon's meaning is not obvious.

See also: [Symbol](Widget-Symbol), [Button](Widget-Button), [Symbols and Symbol Buttons](Symbols-and-Symbol-Buttons), [Events and actions](Events-and-Actions), and [Exporting projects](Exporting-Projects).
