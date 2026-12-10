# Countdown Timer

Countdown Timer combines a time readout, hour/minute/second wheels, and Start/Pause/Reset controls. It uses elapsed LVGL time so a delayed UI tick does not make the countdown run slow.

![Native Countdown Timer rendered with LVGL](images/widgets/countdown-timer.png)

## Add and configure

Add **Tool Tray > Advanced Widgets > Countdown Timer**. Set its title, initial duration and remaining time in Properties, then use **Run (F6)** to operate it.

| Property | Purpose |
| --- | --- |
| Title | Caption above the timer. |
| Duration | Configured duration in seconds, from 1 to 604,800 (seven days). |
| Remaining | Initial seconds remaining, from 0 through Duration. |
| Running | Start counting when the live control is created. Requires remaining time above 0. |
| Show hours | Include hours in the readout. |
| Disabled | Prevent user interaction; an already running timer continues. |

The wheels change the duration and reset the countdown to that duration in a paused state. Start begins or resumes; starting a completed timer restarts it at its duration. Reset restores the duration and pauses. Design mode does not advance the authored timer.

## Values, events, and persistence

Bind `/countdownTimer/duration` and `/countdownTimer/remaining` to Integer variables and `/countdownTimer/running` to a Boolean.

User controls emit `LV_EVENT_VALUE_CHANGED` followed by `LV_EVENT_READY`. Each elapsed-second update emits Value changed; reaching zero emits Ready once. When using Ready as a completion action, also check that remaining is zero: Ready can represent a completed user edit.

Programmatic setters are silent. Setting a different duration resets remaining to the new duration and pauses; setting the same duration leaves progress intact. Setting remaining to zero stops the timer. Use generated `ui_set_v_*` setters for bound application state.

Persist the desired duration as an `int64` setting in seconds (`uint64` is also supported). The generic ESP-OS `duration` setting type uses milliseconds and is not offered for this widget. Avoid writing remaining time to flash every second. This widget is an in-memory timer while its LVGL instance exists; an application that must survive reboot, unloaded screens, or clock changes should retain a deadline separately.

## C example

Call this after `ui_init()` using the saved object ID.

```c
#include "ui.h"

bool start_two_minute_timer(int object_id)
{
    lv_obj_t *timer = ui_get_object(0, object_id);
    if (!timer || !ui_countdown_set_duration(timer, 120)) return false;
    if (!ui_countdown_set_remaining(timer, 120)) return false;
    return ui_countdown_set_running(timer, true);
}
```

`ui_countdown_get_remaining()` and `ui_countdown_get_running()` expose current state. Run all UI access on the LVGL owner thread.

## Runtime and memory

The widget owns one LVGL timer and a fixed set of wheels, buttons, and labels. It stores no growing tick history. Deleting the widget cancels its timer.

Project JSON, Protobuf, and Creator XML preserve the timer configuration. Native C export and the Protobuf/XML display libraries require the bundled LVGL 9.6 backend. MicroPython export rejects this extension; use a native C extension or native export.

See [Time picker](Time-Picker), [Events and actions](Events-and-Actions), [Persistent settings](Persistent-Settings), and [Widget properties](Widget-Properties).
