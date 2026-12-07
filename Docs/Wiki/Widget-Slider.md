# Slider

[Widget catalog](Widgets) · [Common properties](Widget-Properties)

Slider lets a user adjust an integer value by dragging a knob. It can also present a selected interval in Range mode.

![Native Slider widget example](images/widgets/slider.png)

*Slider rendered with native LVGL controls. Colors, dimensions, and content are editable.*

## Add and configure

1. Add **Widgets > Slider**.
2. Set Minimum, Maximum, Value, and Mode.
3. For Range mode, set the left value; choose orientation and styles before testing in Run.

| Property | Use |
| --- | --- |
| Range and Value | Integer bounds and main knob value. |
| Mode | Normal, Symmetrical, or Range. |
| Left value | Lower selected endpoint in Range mode. |
| Orientation | Automatic, horizontal, or vertical where supported. |
| Main / Indicator / Knob styles | Track, selected span, knobs, and states. |

## Events and data

Use **Value changed** for interactive updates and read `lv_slider_get_value(slider)`. For Range mode, `lv_slider_get_left_value()` reads the other endpoint. Use an Integer binding for the main Value; a generated setter updates its related output connections.

Use [Events and actions](Events-and-Actions) for behavior and [Variables and bindings](Variables-and-Bindings) for connected application state.

## C example

This standalone example targets the bundled **LVGL 9.6** API. Initialize LVGL and the display/input drivers before calling it with a valid parent; continue processing LVGL ticks and timers. The example inherits the current font and theme.

For an exported screen, use `ui_get_object(screen_index, saved_object_id)` to retrieve the authored control instead of creating a duplicate. Keep application code outside generated files and run UI calls on the LVGL owner thread.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_slider(lv_obj_t *parent)
{
    lv_obj_t *slider = lv_slider_create(parent);
    lv_obj_set_size(slider, 240, 24);
    lv_slider_set_range(slider, 0, 100);
    lv_slider_set_value(slider, 40, LV_ANIM_OFF);
    return slider;
}
```

## Usage notes

Standard Slider values are integers. Use Advanced Slider for logical Float values, explicit tick increments, and a centered value readout. Setting a native slider value programmatically does not automatically emit a user-change event.

See also: [Advanced Slider](Advanced-Slider), [Arc](Widget-Arc), [Fonts and images](Fonts-and-Images), and [Exporting projects](Exporting-Projects).
