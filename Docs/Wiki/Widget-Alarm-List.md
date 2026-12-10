# Alarm List

Alarm List displays timestamped events with severity, active state, and acknowledgment. Users can filter events, select a row, and acknowledge the selected event.

![Native Alarm List rendered with LVGL](images/widgets/alarm-list.png)

## Add and configure

Add **Tool Tray > Advanced Widgets > Alarm List**. Configure the title, capacity, filter, and optional initial events in Properties. Use **Run (F6)** to try filtering, row selection, and acknowledgment.

| Property | Purpose |
| --- | --- |
| Title | Caption above the events. |
| Capacity | Maximum retained events, from 1 to 1,024. |
| Filter | All, Active, or Unacknowledged. |
| Selected | Event ID; 0 means no selection. |
| Event ID | Unique positive identifier, independent of the displayed row. |
| Timestamp | Millisecond timestamp supplied by the application. |
| Severity | Info, Warning, or Critical. |
| Text | Event message, up to 512 bytes. |
| Active / Acknowledged | Independent event states. |

Acknowledging an active alarm does not clear its active state. Firmware decides when the alarm condition has ended and supplies the updated event data.

## Values and events

Bind `/alarmList/selected` to an Integer variable. Selection retains the event ID rather than a row index, so filters do not change its meaning.

User row selection and filter edits emit `LV_EVENT_VALUE_CHANGED`. User acknowledgment additionally emits `LV_EVENT_READY` on the root. Attach an event action or callback when acknowledgment needs to reach a device service.

The generated setters and append/acknowledge helpers are silent. They update presentation; they do not create a persistent alarm database. Use a bound variable's generated `ui_set_v_*` setter when changing shared selection.

## C example

This example publishes a new critical event after `ui_init()`. Replace the object ID, event ID, and timestamp with application values.

```c
#include "ui.h"

bool report_pump_alarm(int object_id, uint32_t event_id, uint64_t timestamp_ms)
{
    lv_obj_t *alarms = ui_get_object(0, object_id);
    if (!alarms) return false;
    /* Severity: 0 = info, 1 = warning, 2 = critical. */
    return ui_alarm_list_append(alarms, event_id, timestamp_ms, 2,
                               "Pump pressure is low", true, false);
}
```

Use `ui_alarm_list_acknowledge(alarms, event_id, true)` for an application acknowledgment and `ui_alarm_list_get_selected()` to read selection. `ui_alarm_list_set_filter()` takes `0` for All, `1` for Active, or `2` for Unacknowledged.

## Runtime and memory

The event buffer is bounded by capacity; appending past capacity discards the oldest event. Eight recycled row controls display the filtered events, so the number of LVGL row objects does not grow with the log.

Project JSON, Protobuf, and Creator XML preserve configuration and authored events. Native C export and the Protobuf/XML display libraries require the bundled LVGL 9.6 backend. MicroPython export rejects this extension; use a native C extension or native export.

See [Events and actions](Events-and-Actions), [Variables and bindings](Variables-and-Bindings), [Performance and memory](Performance-and-Memory), and [Widget properties](Widget-Properties).
