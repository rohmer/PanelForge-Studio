# Live Trend

Live Trend plots timestamped measurements in a bounded rolling history. Its horizontal position follows elapsed time, so unevenly spaced samples remain unevenly spaced on the chart.

![Native Live Trend chart rendered with LVGL](images/widgets/live-trend.png)

## Add and configure

Add **Tool Tray > Advanced Widgets > Live Trend**. Set the display range, retained sample capacity, and initial history window in Properties. Use **Run (F6)** to change the history window on the control.

| Property | Purpose |
| --- | --- |
| Title / Unit | Plot caption and measurement unit. |
| Minimum / Maximum | Vertical display bounds; minimum must be less than maximum. |
| Capacity | Maximum retained samples, from 16 to 1,024. |
| History | 1, 5, 15, or 60 minutes. |
| Threshold low / high | Ordered reference values. |
| Show thresholds | Display the threshold references. |
| Samples | Optional initial timestamp/value pairs. |
| Value | Current finite measurement. |

Timestamps are monotonically nondecreasing milliseconds from an application-defined clock, up to 9,007,199,254,740,991. Use the same clock for a series. Append chronological samples; a timestamp older than the latest retained sample is rejected, and an equal timestamp replaces the latest sample. Values outside the display bounds remain in the data rather than being clamped.

## Values and events

Bind `/liveTrend/value` to a Float and `/liveTrend/historySeconds` to an Integer. Legal history values are `60`, `300`, `900`, and `3600`. The on-screen history selector emits `LV_EVENT_VALUE_CHANGED` on the root.

The value setter appends a sample using the control's logical time. Use `ui_live_trend_append()` when your data source has an explicit timestamp. Both are silent programmatic updates. Use generated `ui_set_v_*` setters for bound application state.

Changing the visible history window does not increase the sample capacity. When full, the ring buffer replaces the oldest sample. Select capacity based on sample rate as well as desired visible duration.

## C example

Call from the LVGL owner thread after `ui_init()`, using the saved object ID and a consistent monotonic millisecond timestamp.

```c
#include "ui.h"

bool append_pressure(int object_id, double pressure, uint64_t timestamp_ms)
{
    lv_obj_t *trend = ui_get_object(0, object_id);
    if (!trend) return false;
    return ui_live_trend_append(trend, pressure, timestamp_ms);
}
```

`ui_live_trend_set_history_seconds(trend, 300)` selects a five-minute view. `ui_live_trend_get_value()` reads the current measurement.

## Runtime and memory

Storage is proportional to the configured capacity and stays bounded during operation. The LVGL chart uses timestamp-aware X coordinates; it does not allocate an unbounded log or retain every historical reading. Keep long-term logging in your application or backend.

Project JSON, Protobuf, and Creator XML preserve the configuration and authored samples. Native C export and the Protobuf/XML display libraries require the bundled LVGL 9.6 backend. MicroPython export rejects this extension; use a native C extension or native export.

See [Telemetry Card](Widget-Telemetry-Card), [Variables and bindings](Variables-and-Bindings), [Performance and memory](Performance-and-Memory), and [Widget properties](Widget-Properties).
