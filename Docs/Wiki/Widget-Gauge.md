# Gauge

Gauge combines a native Scale with a needle. Use it for speed, pressure, level, or another bounded measurement where direction and position matter.

![Native Gauge example rendered with LVGL](images/widgets/gauge.png)

*A native rendering of Gauge. The reference image demonstrates the control; its content and styling are editable in your project.*

## Add and configure

1. Select the intended parent in the Hierarchy.
2. Open **Tool Tray > Advanced Widgets** and add **Gauge**.
3. Set the object name, dimensions, and the settings below in Properties.
4. Use **Run (F6)** to test interaction; Design mode selects and edits the object.

| Property | Purpose |
| --- | --- |
| Range / value | Scale endpoints and initial needle value. |
| Ticks / major interval | Total ticks and labeled major marks. |
| Rotation / angle range | Orientation and sweep of the round scale. |
| Labels / sections | Visible labels and optional colored ranges. |
| Needle | Line or image needle and its length, color, width and value. |

Shared geometry, fonts, styles, states, and event controls are described in [Widget properties](Widget-Properties). Keep a suitable touch target and test the intended display resolution.

## Events and data

Gauge is built with LVGL Scale. It displays a value; it is not a dial input by default. Application updates use the appropriate needle setter, or a compatible value property offered by the binding picker.

Use [Events and actions](Events-and-Actions) for authored behavior and [Variables and bindings](Variables-and-Bindings) for shared application state. Native setters do not automatically become project-variable updates.

## C example

This standalone **LVGL 9.6** example creates a new control. Initialize LVGL and its display first, then call it with a valid parent. It illustrates the native API; normal editor exports already create the authored widget.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_gauge(lv_obj_t *parent)
{
    lv_obj_t *scale = lv_scale_create(parent);
    lv_obj_set_size(scale, 180, 180);
    lv_scale_set_mode(scale, LV_SCALE_MODE_ROUND_INNER);
    lv_scale_set_range(scale, 0, 100);
    lv_scale_set_total_tick_count(scale, 21);
    lv_scale_set_major_tick_every(scale, 5);
    lv_scale_set_angle_range(scale, 270);
    lv_scale_set_rotation(scale, 135);
    lv_obj_t *needle = lv_line_create(scale);
    lv_obj_set_style_line_width(needle, 3, LV_PART_MAIN);
    lv_obj_set_style_line_color(needle, lv_color_hex(0x0284c7), LV_PART_MAIN);
    lv_scale_set_line_needle_value(scale, needle, 65, 50);
    return scale;
}
```

Run UI calls on the LVGL owner thread. Keep application code outside the generated folder so re-exporting can replace generated files safely.

## Integration notes

A round scale is required for a needle. The example creates a child Line and lets Scale manage the needle point storage. Reuse that Line when updating its value. Do not call removed `lv_gauge_*` APIs from older LVGL releases.

Enable the named widget and its dependencies in `lv_conf.h`. Earlier LVGL targets can use different APIs; export preflight is authoritative for a PanelForge project.

See [Exporting projects](Exporting-Projects) and [Runtime libraries](Runtime-Libraries) for delivery formats, resource lifetimes, and runtime integration.

## Related

- [Widget catalog](Widgets)
- [Line Meter](Widget-Line-Meter)
- [Fonts and images](Fonts-and-Images)
