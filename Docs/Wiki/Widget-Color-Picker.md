# Color Picker

Color Picker provides a live swatch, RGB or HSV sliders, a hexadecimal field, and preset colors. An optional alpha channel controls transparency.

![Native Color Picker rendered with LVGL](images/widgets/color-picker.png)

## Add and configure

Add **Tool Tray > Advanced Widgets > Color Picker**, set its initial color and display options in Properties, and use **Run (F6)** to operate the sliders and presets.

| Property | Purpose |
| --- | --- |
| Color | Initial 32-bit ARGB color. |
| Show alpha | Enable transparency editing; otherwise colors are opaque. |
| Format | Start with RGB or HSV channel controls. |
| Presets | Up to 16 selectable colors. |
| Disabled | Prevent user changes while displaying the current color. |

The on-screen mode control switches RGB/HSV without changing the selected color. RGB channels use 0–255. HSV expresses hue, saturation, and value; converting between these views can introduce ordinary integer rounding.

The hex field accepts `#RRGGBB`, or `#RRGGBBAA` when alpha editing is enabled. The underlying value uses **ARGB** order, `0xAARRGGBB`. For example, half-transparent red is stored as `0x80FF0000` and appears in the alpha-enabled hex field as `#FF000080`. Invalid text restores the previous valid color on commit.

The editor's Properties color field uses `#RRGGBB` or `#AARRGGBB` to match the stored ARGB value.

## Values and events

Bind `/colorPicker/color` to an Integer variable capable of holding unsigned 32-bit colors (0 through 4,294,967,295). When alpha is disabled, bind opaque values with alpha `FF`.

User slider movement emits `LV_EVENT_VALUE_CHANGED` for live preview. Releasing a slider, committing the hex field, or selecting a preset also emits `LV_EVENT_READY`. Use Ready to apply an expensive device update or commit a persistent setting after interaction finishes.

Programmatic setters are silent. Use a generated `ui_set_v_*` variable setter for a color shared with other widgets. The RGB/HSV views are editing formats; they do not add additional bound variables for every channel.

## C example

Use the generated `ui.h` after `ui_init()` and substitute the saved object ID.

```c
#include "ui.h"

bool set_accent_color(int object_id)
{
    lv_obj_t *picker = ui_get_object(0, object_id);
    return picker && ui_color_picker_set_value(picker, 0xFF287DDAu);
}
```

`ui_color_picker_get_value(picker)` returns the ARGB value. For RGB-only applications, mask or extract channels explicitly rather than treating ARGB as a platform pixel-buffer format.

## Runtime and memory

The widget has a fixed set of sliders, labels, and a small text field, plus a bounded preset list. It does not allocate a full color-wheel image. Fonts follow the shared widget font settings.

Project JSON, Protobuf, and Creator XML preserve the color and options. Native C export and the Protobuf/XML display libraries require the bundled LVGL 9.6 backend. MicroPython export rejects this extension; use a native C extension or native export.

See [Variables and bindings](Variables-and-Bindings), [Events and actions](Events-and-Actions), [Persistent settings](Persistent-Settings), and [Widget properties](Widget-Properties).
