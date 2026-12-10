# Weekly Schedule

Weekly Schedule edits recurring periods directly on the display. Each period has selected weekdays, a start and end time, and its own enable switch. A separate switch enables the whole schedule.

![Native Weekly Schedule editor rendered with LVGL](images/widgets/weekly-schedule.png)

## Add and configure

1. Select a parent in the Hierarchy and add **Tool Tray > Advanced Widgets > Weekly Schedule**.
2. Edit its title and maximum number of periods in Properties.
3. Add periods, select their weekdays, and enter start and end times as `HH:MM`.
4. Use **Run (F6)** to operate the weekday buttons, time dropdowns, switches, and Add/Remove controls.

| Property | Purpose |
| --- | --- |
| Title | Caption above the schedule. |
| Enabled | Master enable state, independent of individual periods. |
| Maximum periods | Bounded capacity from 1 to 16. |
| Period weekdays | One or more days, Monday through Sunday. |
| Start / End | 24-hour times, from `00:00` to `23:59`. Equal times are rejected. |
| Period enabled | Retain a period while disabling it. |

An end earlier than the start represents an overnight period. The selected weekdays describe the start days. Overlapping periods are permitted; the application decides how to combine them. The editor configures a schedule; firmware supplies the clock and applies the resulting periods to equipment.

## Values, events, and persistence

Bind `/weeklySchedule/enabled` to a Boolean and `/weeklySchedule/schedule` to a String. The latter captures every edited period, including weekdays and individual enable states, and can be connected to [ESP-OS persistent settings](Persistent-Settings).

The string uses `days,startMinute,endMinute,enabled` records separated by semicolons. Days are a bit mask: Monday is 1, Tuesday 2, through Sunday 64. Minutes are counted from midnight. For example:

```text
31,480,1080,1;96,540,720,0
```

This enables Monday–Friday from 08:00 to 18:00 and retains a disabled Saturday–Sunday period from 09:00 to 12:00. An empty string means no periods. Use canonical decimal numbers without spaces, leading zeros, or a trailing semicolon.

User edits emit `LV_EVENT_VALUE_CHANGED` on the widget root. Programmatic setters are silent. For a bound value, call its generated `ui_set_v_*` setter so other connected widgets receive the same update.

## C example

Use the generated `ui.h` after successful `ui_init()`. Replace the object ID with the saved ID from your export.

```c
#include "ui.h"

bool set_weekday_schedule(int object_id)
{
    lv_obj_t *schedule = ui_get_object(0, object_id);
    if (!schedule) return false;
    if (!ui_weekly_schedule_set_schedule(schedule, "31,480,1080,1"))
        return false;
    return ui_weekly_schedule_set_enabled(schedule, true);
}
```

`ui_weekly_schedule_get_schedule()` returns widget-owned text; copy it before retaining it beyond another edit or the widget's lifetime. `ui_weekly_schedule_get_enabled()` reads the master switch.

## Runtime and memory

Rows are limited to 16 and the schedule cache is bounded. The runtime allocates the configured controls, not an unbounded recurrence history. The native dropdowns work with touch without requiring the project keyboard.

Project JSON, Protobuf, and Creator XML preserve the structured periods. Native C export and the Protobuf/XML display libraries require the bundled LVGL 9.6 backend. MicroPython export rejects this extension and recommends a native C extension or native export.

See [Variables and bindings](Variables-and-Bindings), [Events and actions](Events-and-Actions), [Exporting projects](Exporting-Projects), and [Widget properties](Widget-Properties).
