# Clock

Clock displays current local time and optionally the date. It refreshes immediately and every 30 seconds, so the saved project contains display options rather than a frozen clock value.

![Native Clock example rendered with LVGL](images/widgets/clock.png)

*A native rendering of Clock. The reference image demonstrates the control; its content and styling are editable in your project.*

## Add and configure

1. Select the intended parent in the Hierarchy.
2. Open **Tool Tray > Advanced Widgets** and add **Clock**.
3. Set the object name, dimensions, and the settings below in Properties.
4. Use **Run (F6)** to test interaction; Design mode selects and edits the object.

| Property | Purpose |
| --- | --- |
| 24-hour time | 00–23 time or 12-hour time with AM/PM. |
| Display | Time only or Time and date. |
| Use compact clock font | Opt into the dedicated small clock font. |
| Font | Inherit the current font or select a project font. |

Shared geometry, fonts, styles, states, and event controls are described in [Widget properties](Widget-Properties). Keep a suitable touch target and test the intended display resolution.

## Events and data

Clock is a display, not a time-setting control. Use Time Picker for a chosen time of day. Its label text reflects the system clock or application time-source callback; ordinary variable history is not an RTC service.

Use [Events and actions](Events-and-Actions) for authored behavior and [Variables and bindings](Variables-and-Bindings) for shared application state. Native setters do not automatically become project-variable updates.

## C example

This **generated C UI** example uses the public `ui.h` from an export containing this widget. Call it after successful `ui_init()` and substitute the saved object ID from the export manifest where required.

```c
#include "ui.h"

bool docs_show_clock_and_date(int saved_object_id)
{
    lv_obj_t *clock = ui_get_object(0, saved_object_id);
    if (!clock || !ui_clock_set_format(clock, true, true)) return false;
    return ui_clock_refresh(clock);
}
```

Run UI calls on the LVGL owner thread. Keep application code outside the generated folder so re-exporting can replace generated files safely.

## Integration notes

Configure the device RTC/system time and timezone in firmware. Only used fonts are included. The compact font can be enabled at runtime only if it was included by an authored clock. A custom time-source callback fills a local broken-down `struct tm`.

Native Creator controls use the bundled LVGL 9.6 implementation. The exporter includes the required helpers when this control is present; it does not add these APIs to an arbitrary upstream LVGL build. Check the generated requirements and target support before deployment.

See [Exporting projects](Exporting-Projects) and [Runtime libraries](Runtime-Libraries) for delivery formats, resource lifetimes, and runtime integration.

## Related

- [Widget catalog](Widgets)
- [Time Picker](Time-Picker)
- [Fonts and images](Fonts-and-Images)
