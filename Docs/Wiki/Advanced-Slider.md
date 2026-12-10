# Advanced Slider

Advanced Slider is a stepped numeric input with its current value centered above the track and minimum/maximum captions below it. It supports whole numbers and decimal values.

Add **Advanced Slider** from **Advanced Widgets**. Use Properties to set its range and appearance, then **Run (F6)** to drag the thumb or try directional keys.

![Native Advanced Slider with its value, track, ticks, and range captions](images/widgets/advanced-slider.png)

*Advanced Slider renders a single stepped control with its value above the track and endpoint captions below it.*

## Properties

| Property | Meaning |
| --- | --- |
| Value type | **Integer** for whole numbers or **Float** for decimal values |
| Decimal places | Float precision and fixed readout format, from 0 through 6 |
| Minimum | Lowest permitted logical value |
| Maximum | Highest permitted logical value; must exceed Minimum |
| Tick value | Positive increment between selectable values |
| Value | Authored initial value |
| Show tick marks | Draw the visual scale below the track |
| Disabled | Show the control while preventing user interaction |

The captions inherit the current font. Use **Choose font...** for an explicit font override. Resize the control using its edges/corners or geometry fields; the current value stays centered above its track.

![Advanced Slider with a decimal range, tick increment and formatted value in the editor](images/advanced-slider-float.png)

*The inspector edits the saved range, tick increment, number type, and initial value. Run mode changes belong to the preview copy.*

## Integer example

To set fan speed in steps of five:

| Property | Value |
| --- | --- |
| Value type | Integer |
| Minimum | `0` |
| Maximum | `100` |
| Tick value | `5` |
| Value | `50` |

Selectable values include `0`, `5`, `10`, and so on through `100`. Existing saved sliders without a number-type field continue to use Integer mode.

## Float example

To set a decimal adjustment:

| Property | Value |
| --- | --- |
| Value type | Float |
| Decimal places | `2` |
| Minimum | `-1.50` |
| Maximum | `2.35` |
| Tick value | `0.25` |
| Value | `0.50` |

The readout keeps two decimal places, including trailing zeros. Values are on the grid starting at Minimum: `-1.50`, `-1.25`, `-1.00`, and so on. Maximum `2.35` is also selectable even though it is between the regular grid points.

Press Enter or leave a Minimum, Maximum, or Tick value field to apply the complete edit. This prevents partially typed numbers from repeatedly changing the range. A range/tick edit snaps the current value to the nearest available value. Invalid settings retain the previous valid configuration.

## Tick and precision rules

- Minimum must be smaller than Maximum.
- Tick value must be positive and representable at the chosen precision.
- Regular values follow `Minimum + n × Tick value`; Maximum is an additional legal endpoint.
- Values snap to the nearest tick, with ties toward the larger value.
- Dense ranges retain their full numeric step while drawing only a bounded selection of tick marks.

Float mode uses scaled 32-bit integer units internally. This avoids accumulated stepping drift and allows decimal captions without requiring floating-point `printf`. API values remain ordinary logical numbers; application code should not apply the internal scale.

Both scaled endpoints and the scaled span must fit the supported 32-bit range. Increasing Decimal places reduces the available numeric range. For example, six decimal places are appropriate for a small fractional range, not a range spanning billions. The editor rejects an unrepresentable configuration.

Switching to Float normally starts at two decimal places. A very wide existing integer range may require fewer. Switching back to Integer rounds the range, step and value; the step remains at least one. Reducing decimal places rounds consistently. A conversion that collapses the range is rejected instead of partially updating it.

## Variables and actions

Bind the `/advancedSlider/value` property to share its value with application state or other widgets. A **Float** slider requires a **Float** project variable. This prevents fractional values being silently truncated into an integer destination.

For an event-driven assignment, use **Set variable → Widget value** and select the Advanced Slider's value. See [Variables and Bindings](Variables-and-Bindings) and [Events and Actions](Events-and-Actions).

Runtime assignments must be finite, within range, and on a legal tick or at Maximum. Off-grid or out-of-range values are rejected before changing the bound storage or history. Do not rely on runtime setters to snap arbitrary application values as the authoring inspector does.

## ESP-OS persistent setting

Select the Advanced Slider and expand **ESP-OS persistent setting** in Properties. Enable **Connect to persistent storage**, choose **Value** as Widget data, and enter a setting key such as `display/gain`. Select the store, connection direction and save policy, then choose **Connect setting**.

Integer sliders default to `int64` storage. Float sliders use `double`, preserving fractional values without integer truncation. Sliders sharing a store and key share one setting and must use compatible value types and save policies.

**When editing finishes** saves when the slider track is released. Delayed and manual save policies work the same way as other persistent controls. The connection survives JSON, Protobuf and Creator XML save/load and is included in generated C and on-device runtime projects.

Firmware must register the ESP-OS persistent-settings adapter. The designer and F6 preview do not access device storage. See [Persistent settings](Persistent-Settings) for the adapter, commit and error-handling APIs.

## Saving and export

Value type, precision, range, tick increment, value and appearance options survive project save/load, Undo/Redo, Protobuf, Creator XML and supported exports. F6 value changes exercise runtime behavior without rewriting the authored initial value.

Native C export exposes these public helpers in the generated API when the project uses an Advanced Slider:

| Helper | Purpose |
| --- | --- |
| `ui_advanced_slider_set_value(object, value)` | Set a legal logical value; returns success/failure |
| `ui_advanced_slider_get_value(object)` | Read the logical value as `double` |
| `ui_advanced_slider_configure(...)` | Atomically configure Integer range, tick, value and flags |
| `ui_advanced_slider_configure_number(...)` | Atomically configure Float range, tick, value, decimal places and flags |

### Generated C example

Export a project containing the slider, include its generated `ui.h`, and call after successful `ui_init()`. Use the saved ID from the export manifest:

```c
#include "ui.h"

bool docs_set_float_slider(int saved_object_id)
{
    lv_obj_t *slider = ui_get_object(0, saved_object_id);
    if (!slider) return false;
    return ui_advanced_slider_configure_number(
        slider, 0.0, 100.0, 0.25, 25.5, 2, false, true);
}
```

This configures a two-decimal `0.00`–`100.00` slider in quarter steps. `ui_advanced_slider_get_value(slider)` returns its logical value as `double`. Use the bound variable's generated setter when the update must also maintain variable storage, other connections, and history. Keep application code outside generated files.

Setters are silent. User interaction raises the control's value-change event when the selected value actually changes. Named parts **Value**, **Slider**, **Minimum**, and **Maximum** are available through the generated advanced-part lookup.

Native export/runtime uses the bundled LVGL 9.6 implementation. The control requires Slider, Bar and Label, adds no timer or font asset, and is included only when the project needs it. MicroPython export preserves the same logical-value and tick semantics. See [Exporting Projects](Exporting-Projects) and [Runtime Libraries](Runtime-Libraries).

## Troubleshooting

| Symptom | Check |
| --- | --- |
| Decimal places is missing | Set Value type to Float |
| Decimal input is rejected | Check precision, positive tick, increasing bounds and scaled range |
| Range appears unchanged while typing | Press Enter or leave the range/tick field |
| Value changes to a nearby number | It snapped to the nearest legal tick during authoring |
| Variable assignment fails | Check Float destination type, range and tick alignment |
| Not every tick mark is visible | Dense scales limit visual marks without changing the step |
| Dragging selects the control | Enter Run (F6) to operate it |

See also [Widgets](Widgets) and [Widget Properties](Widget-Properties).
