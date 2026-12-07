# Value spinner

Value spinner combines a caption, editable text, and optional increment/decrement buttons. Use it for a bounded whole-number setting or a labeled text field that benefits from the same composition.

![Native Value spinner example rendered with LVGL](images/widgets/value-spinner.png)

*A native rendering of Value spinner. The reference image demonstrates the control; its content and styling are editable in your project.*

## Add and configure

1. Select the intended parent in the Hierarchy.
2. Open **Tool Tray > Custom** and add **Value spinner**.
3. Set the object name, dimensions, and the settings below in Properties.
4. Use **Run (F6)** to test interaction; Design mode selects and edits the object.

| Property | Purpose |
| --- | --- |
| Title / text | Caption and editable text. |
| Numeric / value | Enable the integer stepper and set its value. |
| Minimum / maximum / step | Integer stepping range and increment. |
| Read only / button visibility | Control editing and the plus/minus buttons. |
| Text input settings | Placeholder, password/length restrictions and Input mode. |

Shared geometry, fonts, styles, states, and event controls are described in [Widget properties](Widget-Properties). Keep a suitable touch target and test the intended display resolution.

## Events and data

Text changes and stepping report Value changed through the root. Bind `/textBox/text` for String data or `/textBox/value` for the integer stepper. Text can preserve an incomplete edit independently of the reconciled integer value.

Use [Events and actions](Events-and-Actions) for authored behavior and [Variables and bindings](Variables-and-Bindings) for shared application state. Native setters do not automatically become project-variable updates.

## C example

This **generated C UI** example uses the public `ui.h` from an export containing this widget. Call it after successful `ui_init()` and substitute the saved object ID from the export manifest where required.

```c
#include "ui.h"

bool docs_set_quantity(int32_t value)
{
    /* Authored variable: quantity, Integer/int32_t, bound to Value spinner Value. */
    return ui_set_v_quantity(value);
}
```

Run UI calls on the LVGL owner thread. Keep application code outside the generated folder so re-exporting can replace generated files safely.

## Integration notes

The saved key remains `textBox` for compatibility. It is not a native Textarea root, and its stepper is not a Float control. In the example author an Integer variable named quantity with C type int32_t, bound to Value. The setter updates through that shared data model.

Native Creator controls use the bundled LVGL 9.6 implementation. The exporter includes the required helpers when this control is present; it does not add these APIs to an arbitrary upstream LVGL build. Check the generated requirements and target support before deployment.

See [Exporting projects](Exporting-Projects) and [Runtime libraries](Runtime-Libraries) for delivery formats, resource lifetimes, and runtime integration.

## Related

- [Widget catalog](Widgets)
- [Variables and Bindings](Variables-and-Bindings)
- [Fonts and images](Fonts-and-Images)
