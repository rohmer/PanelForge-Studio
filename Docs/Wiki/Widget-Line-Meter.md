# Line meter

Line meter presents scale ticks and optional labels without a needle by default. Use it as a visual measurement scale or add the exposed needle settings when the design needs one.

![Native Line meter example rendered with LVGL](images/widgets/line-meter.png)

*A native rendering of Line meter. The reference image demonstrates the control; its content and styling are editable in your project.*

## Add and configure

1. Select the intended parent in the Hierarchy.
2. Open **Tool Tray > Advanced Widgets** and add **Line meter**.
3. Set the object name, dimensions, and the settings below in Properties.
4. Use **Run (F6)** to test interaction; Design mode selects and edits the object.

| Property | Purpose |
| --- | --- |
| Scale mode | Round or supported horizontal/vertical scale layout. |
| Range / ticks | Endpoints, tick count and major tick interval. |
| Labels | Visibility and optional explicit text. |
| Rotation / sweep | Round-scale orientation and angle range. |
| Sections / needle | Colored ranges and optional line/image needle. |

Shared geometry, fonts, styles, states, and event controls are described in [Widget properties](Widget-Properties). Keep a suitable touch target and test the intended display resolution.

## Events and data

The control is a Scale-based presentation. There is no separate animated fill representing progress; choose Bar, Arc or Gauge for those behaviors. The exact data properties offered for bindings depend on the configured scale variant.

Use [Events and actions](Events-and-Actions) for authored behavior and [Variables and bindings](Variables-and-Bindings) for shared application state. Native setters do not automatically become project-variable updates.

## C example

This standalone **LVGL 9.6** example creates a new control. Initialize LVGL and its display first, then call it with a valid parent. It illustrates the native API; normal editor exports already create the authored widget.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_line_meter(lv_obj_t *parent)
{
    lv_obj_t *scale = lv_scale_create(parent);
    lv_obj_set_size(scale, 180, 180);
    lv_scale_set_mode(scale, LV_SCALE_MODE_ROUND_INNER);
    lv_scale_set_range(scale, 0, 100);
    lv_scale_set_total_tick_count(scale, 21);
    lv_scale_set_major_tick_every(scale, 5);
    lv_scale_set_label_show(scale, true);
    lv_scale_set_angle_range(scale, 270);
    lv_scale_set_rotation(scale, 135);
    return scale;
}
```

Run UI calls on the LVGL owner thread. Keep application code outside the generated folder so re-exporting can replace generated files safely.

## Integration notes

The native equivalent is `lv_scale_create()`, not the removed `lv_linemeter_create()` API. A needle requires a round scale. Keep custom text arrays alive when using `lv_scale_set_text_src()`.

Enable the named widget and its dependencies in `lv_conf.h`. Earlier LVGL targets can use different APIs; export preflight is authoritative for a PanelForge project.

See [Exporting projects](Exporting-Projects) and [Runtime libraries](Runtime-Libraries) for delivery formats, resource lifetimes, and runtime integration.

## Related

- [Widget catalog](Widgets)
- [Gauge](Widget-Gauge)
- [Fonts and images](Fonts-and-Images)
