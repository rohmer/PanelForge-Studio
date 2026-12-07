# Barcode

Barcode encodes a text payload as a Code 128 image. Use it for device identifiers, inventory codes, or a short machine-readable value displayed on a screen.

![Native Barcode example rendered with LVGL](images/widgets/barcode.png)

*A native rendering of Barcode. The reference image demonstrates the control; its content and styling are editable in your project.*

## Add and configure

1. Select the intended parent in the Hierarchy.
2. Open **Tool Tray > Advanced Widgets** and add **Barcode**.
3. Set the object name, dimensions, and the settings below in Properties.
4. Use **Run (F6)** to test interaction; Design mode selects and edits the object.

| Property | Purpose |
| --- | --- |
| Payload | 1–1024 ASCII bytes without NUL characters. |
| Encoding | Code 128 raw or GS1. |
| Scale | Module scale from 1 to 16 pixels. |
| Direction / tiling | Horizontal or vertical drawing and repeated fill. |
| Dark / light colors | High-contrast foreground and background. |

Shared geometry, fonts, styles, states, and event controls are described in [Widget properties](Widget-Properties). Keep a suitable touch target and test the intended display resolution.

## Events and data

Barcode presents data rather than editing it. Attach pointer actions only when the code itself should be interactive. In native code, check the result from `lv_barcode_update()` before presenting a newly requested value.

Use [Events and actions](Events-and-Actions) for authored behavior and [Variables and bindings](Variables-and-Bindings) for shared application state. Native setters do not automatically become project-variable updates.

## C example

This standalone **LVGL 9.6** example creates a new control. Initialize LVGL and its display first, then call it with a valid parent. It illustrates the native API; normal editor exports already create the authored widget.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_barcode(lv_obj_t *parent)
{
    lv_obj_t *barcode = lv_barcode_create(parent);
    lv_barcode_set_encoding(barcode, LV_BARCODE_ENCODING_CODE128_RAW);
    lv_barcode_set_scale(barcode, 2);
    lv_barcode_set_dark_color(barcode, lv_color_black());
    lv_barcode_set_light_color(barcode, lv_color_white());
    lv_obj_set_height(barcode, 80);
    if (lv_barcode_update(barcode, "12345678") != LV_RESULT_OK) {
        lv_obj_delete(barcode);
        return NULL;
    }
    return barcode;
}
```

Run UI calls on the LVGL owner thread. Keep application code outside the generated folder so re-exporting can replace generated files safely.

## Integration notes

Preserve quiet space, adequate module width, and contrast. Test a scanner against the actual panel. The native widget is part of the bundled LVGL 9.6 build. MicroPython exports authored codes as bitmaps, so changing their content requires re-exporting.

Enable the named widget and its dependencies in `lv_conf.h`. Earlier LVGL targets can use different APIs; export preflight is authoritative for a PanelForge project.

See [Exporting projects](Exporting-Projects) and [Runtime libraries](Runtime-Libraries) for delivery formats, resource lifetimes, and runtime integration.

## Related

- [Widget catalog](Widgets)
- [QR Code](Widget-QR-Code)
- [Fonts and images](Fonts-and-Images)
