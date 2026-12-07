# Spinbox

[Widget catalog](Widgets) · [Common properties](Widget-Properties)

Spinbox edits a signed integer digit by digit. A decimal separator can present that integer as a fixed-point value.

![Native Spinbox widget example](images/widgets/spinbox.png)

*Spinbox rendered with native LVGL controls. Colors, dimensions, and content are editable.*

## Add and configure

1. Add **Widgets > Spinbox**.
2. Set Minimum, Maximum, Value, digit count, and decimal position.
3. Choose the initially selected digit, step behavior, and rollover policy, then test keyboard/encoder input.

| Property | Use |
| --- | --- |
| Range / Value | Stored integer bounds and value. |
| Digit count | Number of digits, excluding sign and decimal separator. |
| Decimal position | Number of digits before the decimal point; zero hides it. |
| Initially selected digit / Step | Digit changed by native input and its integer step. |
| Rollover / Step direction | End behavior and digit stepping direction. |

## Events and data

Use **Value changed** to read `lv_spinbox_get_value(spinbox)`. Bind Value to an Integer variable. Decimal formatting does not convert the native value into a Float; the application must use the intended fixed-point scale.

Use [Events and actions](Events-and-Actions) for behavior and [Variables and bindings](Variables-and-Bindings) for connected application state.

## C example

This standalone example targets the bundled **LVGL 9.6** API. Initialize LVGL and the display/input drivers before calling it with a valid parent; continue processing LVGL ticks and timers. The example inherits the current font and theme.

For an exported screen, use `ui_get_object(screen_index, saved_object_id)` to retrieve the authored control instead of creating a duplicate. Keep application code outside generated files and run UI calls on the LVGL owner thread.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_spinbox(lv_obj_t *parent)
{
    lv_obj_t *spinbox = lv_spinbox_create(parent);
    lv_obj_set_width(spinbox, 160);
    lv_spinbox_set_range(spinbox, 0, 10000);
    lv_spinbox_set_digit_format(spinbox, 5, 3);
    lv_spinbox_set_step(spinbox, 1);
    lv_spinbox_set_value(spinbox, 2550); /* Displays 025.50. */
    return spinbox;
}
```

## Usage notes

The example has five digits and three before the separator: integer 2550 displays as 025.50. One stored unit represents 0.01. Selecting a digit can change the increment step. Use Advanced Slider when the model should expose a logical Float directly.

See also: [Advanced Slider](Advanced-Slider), [Text area](Widget-Text-Area), [Fonts and images](Fonts-and-Images), and [Exporting projects](Exporting-Projects).
