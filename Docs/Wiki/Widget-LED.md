# LED

[Widget catalog](Widgets) · [Common properties](Widget-Properties)

LED is a small illuminated status indicator. Choose its color and brightness, and set whether it starts on or off.

![Native LED widget example](images/widgets/led.png)

*LED rendered with native LVGL controls. Colors, dimensions, and content are editable.*

## Add and configure

1. Add **Widgets > LED**.
2. Set **On**, Brightness, and Color in Properties.
3. Resize it and review the lit/unlit appearances against the screen background.

| Property | Use |
| --- | --- |
| On | Initial illuminated state. |
| Brightness | Native LED intensity. |
| Color | Indicator color as #RRGGBB. |
| Size | Diameter or rectangular indicator bounds. |
| Styles | Border, radius, and other native appearance settings. |

## Events and data

Use an Integer variable-to-widget connection for Brightness or update it from application state. Native code provides `lv_led_on()`, `lv_led_off()`, and `lv_led_set_brightness()`. It is primarily a display, not a toggle input.

Use [Events and actions](Events-and-Actions) for behavior and [Variables and bindings](Variables-and-Bindings) for connected application state.

## C example

This standalone example targets the bundled **LVGL 9.6** API. Initialize LVGL and the display/input drivers before calling it with a valid parent; continue processing LVGL ticks and timers. The example inherits the current font and theme.

For an exported screen, use `ui_get_object(screen_index, saved_object_id)` to retrieve the authored control instead of creating a duplicate. Keep application code outside generated files and run UI calls on the LVGL owner thread.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_led(lv_obj_t *parent)
{
    lv_obj_t *led = lv_led_create(parent);
    lv_obj_set_size(led, 36, 36);
    lv_led_set_color(led, lv_color_hex(0x15835b));
    lv_led_on(led);
    return led;
}
```

## Usage notes

An on-screen LED does not control a physical board LED. Application code must update the UI and hardware service as required. Add text or another cue when a status should remain understandable without distinguishing colors.

See also: [Switch](Widget-Switch), [Label](Widget-Label), [Fonts and images](Fonts-and-Images), and [Exporting projects](Exporting-Projects).
