# Date Picker

Date Picker is a compact date field that opens a calendar when activated. Use it for a scheduled date while keeping the closed form small.

![Native Date Picker example rendered with LVGL](images/widgets/date-picker.png)

*A native rendering of Date Picker. The reference image demonstrates the control; its content and styling are editable in your project.*

## Add and configure

1. Select the intended parent in the Hierarchy.
2. Open **Tool Tray > Advanced Widgets** and add **Date Picker**.
3. Set the object name, dimensions, and the settings below in Properties.
4. Use **Run (F6)** to test interaction; Design mode selects and edits the object.

| Property | Purpose |
| --- | --- |
| Date | Canonical YYYY-MM-DD value. |
| Display format | yyyy-mm-dd, dd/mm/yyyy, or mm/dd/yyyy. |
| Earliest / latest date | Optional inclusive bounds; blank leaves that end unrestricted. |
| First weekday | Calendar start-of-week setting. |
| Placeholder / disabled | Empty-field guidance and interaction state. |

Shared geometry, fonts, styles, states, and event controls are described in [Widget properties](Widget-Properties). Keep a suitable touch target and test the intended display resolution.

## Events and data

The root emits Value changed after a valid day selection. Bind `/datePicker/date` to a String variable in YYYY-MM-DD form. The caption can be localized in format while the stored value stays canonical.

Use [Events and actions](Events-and-Actions) for authored behavior and [Variables and bindings](Variables-and-Bindings) for shared application state. Native setters do not automatically become project-variable updates.

## C example

This **generated C UI** example uses the public `ui.h` from an export containing this widget. Call it after successful `ui_init()` and substitute the saved object ID from the export manifest where required.

```c
#include "ui.h"

bool docs_set_booking_date(int saved_object_id)
{
    lv_obj_t *picker = ui_get_object(0, saved_object_id);
    /* The date must fall within the bounds authored in Properties. */
    return picker && ui_advanced_set_date(picker, "2026-12-14");
}
```

Run UI calls on the LVGL owner thread. Keep application code outside the generated folder so re-exporting can replace generated files safely.

## Integration notes

Impossible dates, inverted bounds, or assignments outside the authored range are rejected. Returned getter text is borrowed until the next update or deletion. It has no timezone or timestamp conversion. The popup is created on demand.

Native Creator controls use the bundled LVGL 9.6 implementation. The exporter includes the required helpers when this control is present; it does not add these APIs to an arbitrary upstream LVGL build. Check the generated requirements and target support before deployment.

See [Exporting projects](Exporting-Projects) and [Runtime libraries](Runtime-Libraries) for delivery formats, resource lifetimes, and runtime integration.

## Related

- [Widget catalog](Widgets)
- [Calendar](Widget-Calendar)
- [Fonts and images](Fonts-and-Images)
