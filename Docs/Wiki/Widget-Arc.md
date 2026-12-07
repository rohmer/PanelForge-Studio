# Arc

[Widget catalog](Widgets) · [Common properties](Widget-Properties)

Arc displays a bounded numeric value on a circular track. Keep its knob for touch adjustment, or use it as a compact circular indicator.

![Native Arc widget example](images/widgets/arc.png)

*Arc rendered with native LVGL controls. Colors, dimensions, and content are editable.*

## Add and configure

1. Add **Widgets > Arc** and set its dimensions.
2. Set Minimum, Maximum, and Value; choose Normal, Symmetrical, or Reverse mode.
3. Adjust rotation and background/indicator angles, then use **Run (F6)** to try input.

| Property | Use |
| --- | --- |
| Minimum / Maximum / Value | Integer range and initial value. |
| Mode | Direction and relationship between the value and track. |
| Rotation and arc angles | Placement and visible sweep around the circle. |
| Knob offset / Change rate | Knob placement and the maximum rate of touch-driven changes. |
| Styles: Main / Indicator / Knob | Track, filled arc, knob, and state appearance. |

The palette's starting Arc hides the indicator. To show its numeric value, choose the Indicator style part and set its arc opacity to 255 with a visible color. Knob styling controls whether the adjustment handle is visible. The rendered example enables the indicator.

## Events and data

Use **Value changed** to react to user adjustment and read `lv_arc_get_value(arc)`. Bind Value to an Integer variable for a shared setpoint. A display-only indicator can use a variable-to-widget connection and disable pointer input.

Use [Events and actions](Events-and-Actions) for behavior and [Variables and bindings](Variables-and-Bindings) for connected application state.

## C example

This standalone example targets the bundled **LVGL 9.6** API. Initialize LVGL and the display/input drivers before calling it with a valid parent; continue processing LVGL ticks and timers. The example inherits the current font and theme.

For an exported screen, use `ui_get_object(screen_index, saved_object_id)` to retrieve the authored control instead of creating a duplicate. Keep application code outside generated files and run UI calls on the LVGL owner thread.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_arc(lv_obj_t *parent)
{
    lv_obj_t *arc = lv_arc_create(parent);
    lv_obj_set_size(arc, 160, 160);
    lv_arc_set_range(arc, 0, 100);
    lv_arc_set_rotation(arc, 135);
    lv_arc_set_bg_angles(arc, 0, 270);
    lv_arc_set_value(arc, 65);
    return arc;
}
```

## Usage notes

Arc angles describe geometry, while Minimum/Maximum describe data. Changing a rotation does not change the numeric range. Use a **Gauge** when the design needs scale labels and a needle.

See also: [Slider](Widget-Slider), [Advanced Slider](Advanced-Slider), [Fonts and images](Fonts-and-Images), and [Exporting projects](Exporting-Projects).
