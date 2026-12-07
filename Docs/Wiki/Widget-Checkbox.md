# Checkbox

Advanced Checkbox is a button-style Boolean choice with a larger themed touch treatment than the basic Check box. Use it for on/off preferences in a form.

![Native Checkbox example rendered with LVGL](images/widgets/checkbox.png)

*A native rendering of Checkbox. The reference image demonstrates the control; its content and styling are editable in your project.*

## Add and configure

1. Select the intended parent in the Hierarchy.
2. Open **Tool Tray > Advanced Widgets** and add **Checkbox**.
3. Set the object name, dimensions, and the settings below in Properties.
4. Use **Run (F6)** to test interaction; Design mode selects and edits the object.

| Property | Purpose |
| --- | --- |
| Text | Choice caption. |
| Checked | Authored initial Boolean value. |
| Disabled | Keep visible while preventing user changes. |
| Shared appearance | Font, size, part/state styles and layout. |

Shared geometry, fonts, styles, states, and event controls are described in [Widget properties](Widget-Properties). Keep a suitable touch target and test the intended display resolution.

## Events and data

User toggles emit Value changed on the composite root. Use a Boolean binding for its checked property. The helper reads/writes the semantic checked state without depending on generated child indexes.

Use [Events and actions](Events-and-Actions) for authored behavior and [Variables and bindings](Variables-and-Bindings) for shared application state. Native setters do not automatically become project-variable updates.

## C example

This **generated C UI** example uses the public `ui.h` from an export containing this widget. Call it after successful `ui_init()` and substitute the saved object ID from the export manifest where required.

```c
#include "ui.h"

bool docs_enable_notifications(int saved_object_id)
{
    lv_obj_t *checkbox = ui_get_object(0, saved_object_id);
    return checkbox && ui_advanced_set_checked(checkbox, true);
}
```

Run UI calls on the LVGL owner thread. Keep application code outside the generated folder so re-exporting can replace generated files safely.

## Integration notes

This is not the basic LVGL Checkbox class. Use `ui_advanced_set_checked()` rather than `lv_checkbox_set_text()` or other native-checkbox functions on its root. Programmatic helpers are silent; use a variable setter when state should flow through bindings/history.

Native Creator controls use the bundled LVGL 9.6 implementation. The exporter includes the required helpers when this control is present; it does not add these APIs to an arbitrary upstream LVGL build. Check the generated requirements and target support before deployment.

See [Exporting projects](Exporting-Projects) and [Runtime libraries](Runtime-Libraries) for delivery formats, resource lifetimes, and runtime integration.

## Related

- [Widget catalog](Widgets)
- [Check Box](Widget-Check-Box)
- [Fonts and images](Fonts-and-Images)
