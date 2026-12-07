# Radio Group

Radio Group presents named choices with at most one selection. Use it for mutually exclusive modes such as Off, Eco, and Boost.

![Native Radio Group example rendered with LVGL](images/widgets/radio-group.png)

*A native rendering of Radio Group. The reference image demonstrates the control; its content and styling are editable in your project.*

## Add and configure

1. Select the intended parent in the Hierarchy.
2. Open **Tool Tray > Advanced Widgets** and add **Radio Group**.
3. Set the object name, dimensions, and the settings below in Properties.
4. Use **Run (F6)** to test interaction; Design mode selects and edits the object.

| Property | Purpose |
| --- | --- |
| Title | Caption above the choices. |
| Options | 1–128 named choices with individual disabled states. |
| Selected option | Zero-based index; -1 means no selection. |
| Arrange horizontally | Horizontal or vertical arrangement. |
| Disabled | Prevent user interaction with the group. |

Shared geometry, fonts, styles, states, and event controls are described in [Widget properties](Widget-Properties). Keep a suitable touch target and test the intended display resolution.

## Events and data

The root emits Value changed when the user changes selection. Bind its supported selected-index property to an Integer variable, or read it with `ui_advanced_get_selected()`. Selecting a disabled or unavailable option is rejected.

Use [Events and actions](Events-and-Actions) for authored behavior and [Variables and bindings](Variables-and-Bindings) for shared application state. Native setters do not automatically become project-variable updates.

## C example

This **generated C UI** example uses the public `ui.h` from an export containing this widget. Call it after successful `ui_init()` and substitute the saved object ID from the export manifest where required.

```c
#include "ui.h"

bool docs_select_radio_mode(int saved_object_id)
{
    lv_obj_t *group = ui_get_object(0, saved_object_id);
    /* Authored options: Off (0), Eco (1), Boost (2). */
    return group && ui_advanced_set_selected(group, 1);
}
```

Run UI calls on the LVGL owner thread. Keep application code outside the generated folder so re-exporting can replace generated files safely.

## Integration notes

Internal option buttons are managed parts of one document widget. Use the generated helper on the root; do not treat it as a native Buttonmatrix. Programmatic selection is silent and does not substitute for updating a bound project variable.

Native Creator controls use the bundled LVGL 9.6 implementation. The exporter includes the required helpers when this control is present; it does not add these APIs to an arbitrary upstream LVGL build. Check the generated requirements and target support before deployment.

See [Exporting projects](Exporting-Projects) and [Runtime libraries](Runtime-Libraries) for delivery formats, resource lifetimes, and runtime integration.

## Related

- [Widget catalog](Widgets)
- [Variables and Bindings](Variables-and-Bindings)
- [Fonts and images](Fonts-and-Images)
