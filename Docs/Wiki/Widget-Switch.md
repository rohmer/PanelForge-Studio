# Switch

[Widget catalog](Widgets) · [Common properties](Widget-Properties)

Switch represents an immediate on/off setting. It exposes a checked state with a sliding visual indicator.

![Native Switch widget example](images/widgets/switch.png)

*Switch rendered with native LVGL controls. Colors, dimensions, and content are editable.*

## Add and configure

1. Add **Widgets > Switch**.
2. Choose its starting Checked state.
3. Set orientation, dimensions, and checked/disabled styles.

| Property | Use |
| --- | --- |
| Checked | Initial on/off state. |
| Orientation | Automatic, horizontal, or vertical where supported. |
| Disabled | Keep visible while preventing interaction. |
| Size | Track and knob geometry. |
| Part / State styles | Main, indicator, knob, and checked/focused appearances. |

## Events and data

Use **Value changed** to react to user toggling. Read `lv_obj_is_checked(toggle)` and bind Checked to a Boolean variable for two-way state. A separate application service performs any physical hardware operation.

Use [Events and actions](Events-and-Actions) for behavior and [Variables and bindings](Variables-and-Bindings) for connected application state.

## C example

This standalone example targets the bundled **LVGL 9.6** API. Initialize LVGL and the display/input drivers before calling it with a valid parent; continue processing LVGL ticks and timers. The example inherits the current font and theme.

For an exported screen, use `ui_get_object(screen_index, saved_object_id)` to retrieve the authored control instead of creating a duplicate. Keep application code outside generated files and run UI calls on the LVGL owner thread.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_switch(lv_obj_t *parent)
{
    lv_obj_t *toggle = lv_switch_create(parent);
    lv_obj_set_size(toggle, 64, 32);
    lv_obj_set_checked(toggle, true);
    return toggle;
}
```

## Usage notes

Use a switch for a setting that takes effect directly. For a form requiring explicit Save, use a widget-value action to commit its state at that moment. Native programmatic checked-state changes do not stand in for the application's persistence policy.

See also: [Check box](Widget-Check-Box), [Variables and bindings](Variables-and-Bindings), [Fonts and images](Fonts-and-Images), and [Exporting projects](Exporting-Projects).
