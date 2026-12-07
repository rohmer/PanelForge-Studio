# Chart

Chart plots changing values or a saved data series. It supports native chart types rather than embedding a web charting library. Use it for sensor trends, history summaries, and comparisons.

![Native Chart example rendered with LVGL](images/widgets/chart.png)

*A native rendering of Chart. The reference image demonstrates the control; its content and styling are editable in your project.*

## Add and configure

1. Select the intended parent in the Hierarchy.
2. Open **Tool Tray > Advanced Widgets** and add **Chart**.
3. Set the object name, dimensions, and the settings below in Properties.
4. Use **Run (F6)** to test interaction; Design mode selects and edits the object.

| Property | Purpose |
| --- | --- |
| Type | Line, bar, scatter or other types supported by the selected backend. |
| Point count / update mode | Number of retained points and shift/circular behavior. |
| Axes | Ranges and axis assignment for series. |
| Series | Values, colors and axis; scatter data also has X values. |
| Divisions / cursors | Grid lines and optional value cursors. |

Shared geometry, fonts, styles, states, and event controls are described in [Widget properties](Widget-Properties). Keep a suitable touch target and test the intended display resolution.

## Events and data

Chart interaction is available through the widget event catalog. Streaming application data normally updates a retained series with `lv_chart_set_next_value()`; a project variable is not a substitute for an entire time-series buffer.

Use [Events and actions](Events-and-Actions) for authored behavior and [Variables and bindings](Variables-and-Bindings) for shared application state. Native setters do not automatically become project-variable updates.

## C example

This standalone **LVGL 9.6** example creates a new control. Initialize LVGL and its display first, then call it with a valid parent. It illustrates the native API; normal editor exports already create the authored widget.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_chart(lv_obj_t *parent)
{
    static const int32_t values[] = {18, 42, 30, 75, 60};
    lv_obj_t *chart = lv_chart_create(parent);
    lv_obj_set_size(chart, 280, 160);
    lv_chart_set_type(chart, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(chart, 5);
    lv_chart_set_axis_range(chart, LV_CHART_AXIS_PRIMARY_Y, 0, 100);
    lv_chart_series_t *series = lv_chart_add_series(
        chart, lv_color_hex(0x0284c7), LV_CHART_AXIS_PRIMARY_Y);
    lv_chart_set_series_values(chart, series, values, 5);
    return chart;
}
```

Run UI calls on the LVGL owner thread. Keep application code outside the generated folder so re-exporting can replace generated files safely.

## Integration notes

The example copies five points into LVGL-managed series storage. External-series APIs have a different lifetime contract: keep their arrays alive. Point count, number of series, and optional X arrays affect RAM. Test historical LVGL targets through export preflight.

Enable the named widget and its dependencies in `lv_conf.h`. Earlier LVGL targets can use different APIs; export preflight is authoritative for a PanelForge project.

See [Exporting projects](Exporting-Projects) and [Runtime libraries](Runtime-Libraries) for delivery formats, resource lifetimes, and runtime integration.

## Related

- [Widget catalog](Widgets)
- [Variables and Bindings](Variables-and-Bindings)
- [Fonts and images](Fonts-and-Images)
