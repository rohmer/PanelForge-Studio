# Keyboard

Keyboard is LVGL’s standard on-screen keyboard. It types into an explicitly associated Text area and offers the native text, symbol, and numeric modes. It is separate from the project-level Advanced Keyboard.

![Native Keyboard example rendered with LVGL](images/widgets/keyboard.png)

*A native rendering of Keyboard. The reference image demonstrates the control; its content and styling are editable in your project.*

## Add and configure

1. Select the intended parent in the Hierarchy.
2. Open **Tool Tray > Advanced Widgets** and add **Keyboard**.
3. Set the object name, dimensions, and the settings below in Properties.
4. Use **Run (F6)** to test interaction; Design mode selects and edits the object.

| Property | Purpose |
| --- | --- |
| Mode | Lowercase, uppercase, special, number or available custom maps. |
| Popovers | Show enlarged character feedback where supported. |
| Target | The text field that receives key presses. |

Shared geometry, fonts, styles, states, and event controls are described in [Widget properties](Widget-Properties). Keep a suitable touch target and test the intended display resolution.

## Events and data

The associated Text area receives text/value/Ready events. Use `lv_keyboard_set_textarea()` to change the native target. The standard keyboard does not supply Advanced Keyboard’s prediction tries, spelling marks, language-profile switcher, or automatic project-wide target management.

Use [Events and actions](Events-and-Actions) for authored behavior and [Variables and bindings](Variables-and-Bindings) for shared application state. Native setters do not automatically become project-variable updates.

## C example

This standalone **LVGL 9.6** example creates a new control. Initialize LVGL and its display first, then call it with a valid parent. It illustrates the native API; normal editor exports already create the authored widget.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_keyboard(lv_obj_t *parent, lv_obj_t *textarea)
{
    lv_obj_t *keyboard = lv_keyboard_create(parent);
    lv_obj_set_size(keyboard, 320, 180);
    lv_keyboard_set_mode(keyboard, LV_KEYBOARD_MODE_TEXT_LOWER);
    lv_keyboard_set_popovers(keyboard, true);
    lv_keyboard_set_textarea(keyboard, textarea);
    return keyboard;
}
```

Run UI calls on the LVGL owner thread. Keep application code outside the generated folder so re-exporting can replace generated files safely.

## Integration notes

Keep the target Text area alive while associated, or clear the target before deleting it. Numeric mode is the native LVGL layout; Advanced Keyboard’s restricted numeric layout and per-field input policies are separate features.

Enable the named widget and its dependencies in `lv_conf.h`. Earlier LVGL targets can use different APIs; export preflight is authoritative for a PanelForge project.

See [Exporting projects](Exporting-Projects) and [Runtime libraries](Runtime-Libraries) for delivery formats, resource lifetimes, and runtime integration.

## Related

- [Widget catalog](Widgets)
- [Advanced Keyboard](Advanced-Keyboard)
- [Fonts and images](Fonts-and-Images)
