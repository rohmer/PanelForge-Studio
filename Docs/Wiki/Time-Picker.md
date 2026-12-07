# Time Picker

Time picker displays a compact time field. Clicking it opens scrolling wheels for the hour and minute, with AM/PM in 12-hour mode. It is intended for a time of day, such as an alarm, scheduled start, or opening time.

Add **Time picker** from **Advanced Widgets**. Use **Run (F6)** to test the popup; a Design-mode click selects the widget.

![Native Time picker showing its compact time field](images/widgets/time-picker.png)

*The compact field keeps a form small; activating it opens the wheel popup.*

## Properties

| Property | Values | Purpose |
| --- | --- | --- |
| Time (HH:mm) | `00:00` through `23:59` | Authored time in canonical 24-hour notation |
| 24-hour time | On/off | Choose 00–23 display or 1–12 with AM/PM |
| Minute interval | 1, 5, 10, 15, 20, or 30 | Available minute choices |
| Disabled | On/off | Keep the field visible while preventing interaction |

The field and popup inherit the current font and theme. Use the shared font properties for an override.

For a quarter-hour schedule, choose a Minute interval of `15` and enter `09:30`. In 12-hour mode the field displays `9:30 AM`; the saved value remains `09:30`. `00:00` is midnight (`12:00 AM`); `12:00` is noon (`12:00 PM`).

Changing the interval in Properties rounds the selected minute down to an available minute in the same undoable edit. Programmatic assignment follows the stricter runtime validation described below.

## Confirming or canceling a selection

![Time picker popup with scrolling wheels and Done and Cancel actions](images/time-picker-popup.png)

*The popup edits a temporary time. Done commits it; Cancel, Escape, or an outside click discards the draft.*

1. Click the compact field to open the popup.
2. Scroll the hour and minute wheels. In 12-hour mode, choose AM or PM.
3. Press **Done** to save the draft.

**Cancel**, Escape, or an outside click closes the popup and discards the draft. In F6, Escape closes this popup before stopping the preview. Done updates the field and emits one value-change event if the confirmed time differs from the existing value.

Unconfirmed wheel positions do not update variables or persistent settings. Popup state is not stored in project files.

## Values and bindings

Bind `/timePicker/time` to a compatible String variable or persistent setting. Its value is always a five-character 24-hour `HH:mm` string, regardless of the display preference.

The value has no date, timezone or UTC offset. Time picker does not read or change the system clock. Use the Clock widget to display current time, and application logic for scheduling or timezone conversion.

See [Variables and Bindings](Variables-and-Bindings) and [Events and Actions](Events-and-Actions).

## Application and export behavior

Settings survive JSON project save/load, Protobuf, Creator XML, Undo/Redo and supported exports. Runtime changes in F6 do not replace the authored default.

Native C export exposes the following generated helpers when the project uses a Time picker:

| Helper | Behavior |
| --- | --- |
| `ui_time_picker_set_time(object, value)` | Assign a valid `HH:mm` value; returns success/failure |
| `ui_time_picker_get_time(object)` | Read canonical `HH:mm` |
| `ui_time_picker_get_display_text(object)` | Read the formatted field caption |
| `ui_time_picker_open(object)` | Open the wheel popup |
| `ui_time_picker_close(object)` | Close the popup and cancel its draft |
| `ui_time_picker_confirm(object)` | Confirm the draft |
| `ui_time_picker_set_options(...)` | Set display format, interval and disabled state |

### Generated C example

Export a project containing the picker and call this after successful `ui_init()`. The object ID comes from the export manifest:

```c
#include "ui.h"

bool docs_configure_time_picker(int saved_object_id)
{
    lv_obj_t *picker = ui_get_object(0, saved_object_id);
    if (!picker || !ui_time_picker_set_options(picker, true, 1, false))
        return false;
    if (!ui_time_picker_set_time(picker, "09:30")) return false;
    return ui_time_picker_set_options(picker, false, 15, false);
}
```

The example first allows single minutes, sets `09:30`, then selects 12-hour display and a 15-minute interval. This avoids depending on the previously authored interval. `ui_time_picker_get_time(picker)` remains `09:30`; the caption uses the selected display mode. Keep this integration code outside generated files and call on the LVGL thread.

Programmatic setters are silent, validate before changing state, and close any open draft before applying a new value or configuration. Minutes must match the configured interval; for a 15-minute interval, `09:37` is invalid. Changing options programmatically rejects an interval incompatible with the current time rather than silently rounding it.

Native getter strings are borrowed. Copy a string if it must remain valid after the picker changes or is deleted.

## Footprint and compatibility

The closed picker owns no popup or wheels. They are allocated when opened and released on dismissal. The popup belongs to the widget's display and does not appear as saved document children in the Hierarchy.

The native implementation requires Roller and Label support, adds no timer or dedicated font, and targets the bundled LVGL 9.6 backend. MicroPython export provides the corresponding wheel composition. See [Exporting Projects](Exporting-Projects) and [Runtime Libraries](Runtime-Libraries).

See also [Advanced Widgets](Advanced-Widgets), [Widget Properties](Widget-Properties), and [Fonts and Images](Fonts-and-Images).
