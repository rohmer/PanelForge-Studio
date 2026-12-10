# Telemetry Card

Telemetry Card displays a live measurement with its unit, configurable precision, and a status indicator. It distinguishes a missing sample from a real zero and can show when the most recent sample is stale.

![Native Telemetry Card rendered with LVGL](images/widgets/telemetry-card.png)

## Add and configure

Add **Tool Tray > Advanced Widgets > Telemetry Card**, then configure the card in Properties. Use **Run (F6)** to test the screen with your application data.

| Property | Purpose |
| --- | --- |
| Title / Unit | Measurement caption and unit, such as Temperature and °C. |
| Value | Initial finite numeric value. |
| Has sample | Whether the saved value represents a received sample. |
| Precision | Decimal places, from 0 to 6. |
| Critical low / Warning low / Warning high / Critical high | Ordered boundaries for Current, Warning, and Critical status. |
| Stale after | Maximum sample age in milliseconds, up to 86,400,000; 0 disables staleness. |
| Show status | Display or hide the status caption. |

Thresholds must satisfy `criticalLow <= warningLow <= warningHigh <= criticalHigh`. Fresh values inside the warning limits are Current; values outside those limits enter Warning or Critical status. A card with no received sample shows No data. A sample that ages past the configured timeout becomes Stale.

## Values and events

Connect `/telemetryCard/value` to a Float variable. Precision changes presentation, not the stored double-precision value. Non-finite input is rejected.

Calling the generated value setter marks the card as having a sample and refreshes its sample age, including when the number has not changed. The card does not poll a sensor or subscribe to a network service. Send readings to the LVGL owner thread from your existing data source.

The value setter is silent. Use a generated `ui_set_v_*` variable setter for application state shared across multiple widgets. Stale-state presentation is not a new sensor measurement and should not be used as one.

## C example

This example uses the generated `ui.h` after `ui_init()`. Substitute the saved object ID.

```c
#include "ui.h"

bool publish_temperature(int object_id, double celsius)
{
    lv_obj_t *card = ui_get_object(0, object_id);
    return card && ui_telemetry_card_set_value(card, celsius);
}
```

`ui_telemetry_card_get_value(card)` reads the current numeric value. Keep sensor acquisition outside the generated files and outside the LVGL event loop when it can block.

## Runtime and memory

The card stores one current measurement, its status, and small caption buffers. It has no growing sample history. Use [Live Trend](Widget-Live-Trend) when a bounded history is needed.

Project JSON, Protobuf, and Creator XML preserve the card configuration. Native C export and the Protobuf/XML display libraries require the bundled LVGL 9.6 backend. MicroPython export rejects this extension; use a native C extension or native export.

See [Variables and bindings](Variables-and-Bindings), [Events and actions](Events-and-Actions), [Performance and memory](Performance-and-Memory), and [Widget properties](Widget-Properties).
