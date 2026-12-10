# Numeric Text Box

Numeric Text Box is a single-line numeric entry with inclusive minimum and maximum limits. Add it from **Tool Tray → Advanced Widgets**, configure it in Properties, and use **Run (F6)** to edit it.

![Native Numeric Text Box rendered with LVGL](images/widgets/numeric-text-box.png)

| Property | Meaning |
| --- | --- |
| Value type | **Integer** for whole numbers, or **Float** for decimal values |
| Minimum | Lowest accepted value; negative limits enable the minus key |
| Maximum | Highest accepted value; must be greater than or equal to Minimum |
| Value | Initial numeric value, within the limits |
| Placeholder | Hint displayed while the entry is empty |
| Disabled | Prevent editing while keeping the control visible |

Integer accepts digits `0`–`9` and one leading minus sign when negative values are permitted. Float also accepts one decimal point (`.`). Letters, exponent notation, thousands separators and additional signs or decimal points are excluded, including pasted input.

Press Enter or leave a numeric property field to apply its complete value. Invalid property edits retain the previous valid configuration. Set whole-number limits and value before switching a Float field to Integer.

## Keyboard and validation

Clicking the field automatically opens the Advanced Keyboard numeric layout. **Project → Advanced Keyboard** does not need to be enabled. The keyboard follows the selected numeric field and uses the correct Integer or Float keys; numeric layouts have no language key. Ordinary text areas keep their existing keyboard behavior.

During editing, an empty field or a partial number such as `-`, `.`, or `-.` is a temporary draft. Enter, leaving the field, switching keyboard targets, or closing the keyboard validates that draft. A finite number within the inclusive limits becomes the committed value. An incomplete or out-of-range draft restores the previous committed value; values are not silently clamped.

Integer values and limits support the exact range **−9,007,199,254,740,991 to 9,007,199,254,740,991**. Float uses finite double-precision values. Displayed decimals use a portable `.` separator.

## Variables and persistent settings

Connect **Value** (`/numericTextBox/value`) in [Variables and Bindings](Variables-and-Bindings), or use **Set variable → Widget value** in [Events and Actions](Events-and-Actions). Connections read the committed number, keeping temporary editing drafts out of application data. Float fields require Float variables.

The **ESP-OS persistent setting** section connects the same value to device storage. Integer fields default to `int64`; Float fields use `double`. Configure the key, store, direction and save policy as described in [Persistent settings](Persistent-Settings).

## Saving, export and memory

JSON projects, Protobuf and Creator XML preserve the number type, limits, committed value and appearance. F6 edits operate on a preview copy. Native C export and on-device display libraries support Numeric Text Box with the bundled **LVGL 9.6** backend. Export preflight rejects older native targets and MicroPython, whose binding does not provide this native Advanced Keyboard extension.

The control reuses LVGL's native textarea and its label. It inherits the current font unless a font is selected in Properties. **Screen Memory** includes that native widget allocation, used font resources and one shared numeric keyboard per screen.

For application updates, use the generated setter of a bound variable so its other connections and history remain synchronized. The canonical native API is also available for an unbound field:

```c
#include "ui.h"
#include <lv_textarea_input_mode.h>

bool set_temperature(int saved_object_id, double temperature)
{
    lv_obj_t *field = ui_get_object(0, saved_object_id);
    return field &&
        lv_advanced_keyboard_set_textarea_numeric_value(field, temperature);
}
```

The setter rejects nonfinite, out-of-range or fractional Integer values. Call it from the LVGL thread. See [Advanced Keyboard](Advanced-Keyboard) and [Runtime libraries](Runtime-Libraries).
