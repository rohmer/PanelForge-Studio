# Calendar

Calendar keeps a complete month visible on the screen. Use it for scheduling overviews or a date selection area that should remain open. For a compact field that opens a popup, choose Date Picker instead.

![Native Calendar example rendered with LVGL](images/widgets/calendar.png)

*A native rendering of Calendar. The reference image demonstrates the control; its content and styling are editable in your project.*

## Add and configure

1. Select the intended parent in the Hierarchy.
2. Open **Tool Tray > Advanced Widgets** and add **Calendar**.
3. Set the object name, dimensions, and the settings below in Properties.
4. Use **Run (F6)** to test interaction; Design mode selects and edits the object.

| Property | Purpose |
| --- | --- |
| Today | Reference year, month and day; this does not synchronize a device clock. |
| Shown month | Month and year initially displayed. |
| Highlighted dates | Dates emphasized in the month grid. |
| Header | Arrow or dropdown navigation header, with an optional descending year list. |

Shared geometry, fonts, styles, states, and event controls are described in [Widget properties](Widget-Properties). Keep a suitable touch target and test the intended display resolution.

## Events and data

Use Value changed and `lv_calendar_get_pressed_date()` to read the day the user pressed. Check its return value before consuming the date. A Calendar selection is not a Unix timestamp or an automatic change to the system clock.

Use [Events and actions](Events-and-Actions) for authored behavior and [Variables and bindings](Variables-and-Bindings) for shared application state. Native setters do not automatically become project-variable updates.

## C example

This standalone **LVGL 9.6** example creates a new control. Initialize LVGL and its display first, then call it with a valid parent. It illustrates the native API; normal editor exports already create the authored widget.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_calendar(lv_obj_t *parent)
{
    static lv_calendar_date_t highlights[] = {{2026, 12, 7}, {2026, 12, 14}};
    lv_obj_t *calendar = lv_calendar_create(parent);
    lv_obj_set_size(calendar, 300, 260);
    lv_calendar_set_today_date(calendar, 2026, 12, 7);
    lv_calendar_set_month_shown(calendar, 2026, 12);
    lv_calendar_set_highlighted_dates(calendar, highlights, 2);
    lv_calendar_header_arrow_create(calendar);
    return calendar;
}
```

Run UI calls on the LVGL owner thread. Keep application code outside the generated folder so re-exporting can replace generated files safely.

## Integration notes

Native highlighted-date arrays must outlive the Calendar. The example uses a static array. The shown month and Today are independent; opening a calendar does not obtain time from an RTC or network.

Enable the named widget and its dependencies in `lv_conf.h`. Earlier LVGL targets can use different APIs; export preflight is authoritative for a PanelForge project.

See [Exporting projects](Exporting-Projects) and [Runtime libraries](Runtime-Libraries) for delivery formats, resource lifetimes, and runtime integration.

## Related

- [Widget catalog](Widgets)
- [Date Picker](Widget-Date-Picker)
- [Fonts and images](Fonts-and-Images)
