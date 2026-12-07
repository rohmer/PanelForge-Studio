# Checkbox nested in Label

Checkbox nested in Label combines a Boolean choice with a clickable card/label and optional explanatory text. Use it when the option needs a larger touch target or more context.

![Native Checkbox nested in Label example rendered with LVGL](images/widgets/labeled-checkbox.png)

*A native rendering of Checkbox nested in Label. The reference image demonstrates the control; its content and styling are editable in your project.*

## Add and configure

1. Select the intended parent in the Hierarchy.
2. Open **Tool Tray > Advanced Widgets** and add **Checkbox nested in Label**.
3. Set the object name, dimensions, and the settings below in Properties.
4. Use **Run (F6)** to test interaction; Design mode selects and edits the object.

| Property | Purpose |
| --- | --- |
| Text | Main choice caption. |
| Description | Optional wrapping explanatory text. |
| Checked | Initial Boolean value. |
| Disabled | Prevent toggling while preserving the content. |

Shared geometry, fonts, styles, states, and event controls are described in [Widget properties](Widget-Properties). Keep a suitable touch target and test the intended display resolution.

## Events and data

Clicking the surrounding label/card toggles the same checked value. The composite root emits Value changed for user changes. Bind its checked property to a Boolean variable and keep its caption/description as presentation.

Use [Events and actions](Events-and-Actions) for authored behavior and [Variables and bindings](Variables-and-Bindings) for shared application state. Native setters do not automatically become project-variable updates.

## C example

This **generated C UI** example uses the public `ui.h` from an export containing this widget. Call it after successful `ui_init()` and substitute the saved object ID from the export manifest where required.

```c
#include "ui.h"

bool docs_accept_terms(int saved_object_id)
{
    lv_obj_t *choice = ui_get_object(0, saved_object_id);
    return choice && ui_advanced_set_checked(choice, true);
}
```

Run UI calls on the LVGL owner thread. Keep application code outside the generated folder so re-exporting can replace generated files safely.

## Integration notes

Its label is part of the checkbox composition, not a separate variable value. Internal parts remain managed by the widget. Use the generated advanced helpers; the root is not a native LVGL Checkbox or Label.

Native Creator controls use the bundled LVGL 9.6 implementation. The exporter includes the required helpers when this control is present; it does not add these APIs to an arbitrary upstream LVGL build. Check the generated requirements and target support before deployment.

See [Exporting projects](Exporting-Projects) and [Runtime libraries](Runtime-Libraries) for delivery formats, resource lifetimes, and runtime integration.

## Related

- [Widget catalog](Widgets)
- [Checkbox](Widget-Checkbox)
- [Fonts and images](Fonts-and-Images)
