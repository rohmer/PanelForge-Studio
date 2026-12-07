# QR code

QR code encodes text or a URL into a two-dimensional symbol. Use it for onboarding links, device information, or transferring a short payload to another device.

![Native QR code example rendered with LVGL](images/widgets/qr-code.png)

*A native rendering of QR code. The reference image demonstrates the control; its content and styling are editable in your project.*

## Add and configure

1. Select the intended parent in the Hierarchy.
2. Open **Tool Tray > Advanced Widgets** and add **QR code**.
3. Set the object name, dimensions, and the settings below in Properties.
4. Use **Run (F6)** to test interaction; Design mode selects and edits the object.

| Property | Purpose |
| --- | --- |
| Payload | Encoded text; capacity also depends on the generated code. |
| Size | Square bitmap from 29 to 2048 pixels. |
| Quiet zone | Keep the border needed by readers. |
| Dark / light colors | High-contrast symbol and background. |

Shared geometry, fonts, styles, states, and event controls are described in [Widget properties](Widget-Properties). Keep a suitable touch target and test the intended display resolution.

## Events and data

The code is a display value. Native `lv_qrcode_update()` returns a result, which must be checked because a requested payload or bitmap size can fail. Pointer events are optional application actions; scanning is performed by an external reader.

Use [Events and actions](Events-and-Actions) for authored behavior and [Variables and bindings](Variables-and-Bindings) for shared application state. Native setters do not automatically become project-variable updates.

## C example

This standalone **LVGL 9.6** example creates a new control. Initialize LVGL and its display first, then call it with a valid parent. It illustrates the native API; normal editor exports already create the authored widget.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_qr_code(lv_obj_t *parent)
{
    static const char payload[] = "https://github.com/rohmer/PanelForge-Studio";
    lv_obj_t *code = lv_qrcode_create(parent);
    lv_qrcode_set_size(code, 180);
    lv_qrcode_set_dark_color(code, lv_color_black());
    lv_qrcode_set_light_color(code, lv_color_white());
    lv_qrcode_set_quiet_zone(code, true);
    if (lv_qrcode_update(code, payload, sizeof payload - 1) != LV_RESULT_OK) {
        lv_obj_delete(code);
        return NULL;
    }
    return code;
}
```

Run UI calls on the LVGL owner thread. Keep application code outside the generated folder so re-exporting can replace generated files safely.

## Integration notes

The project limit is 2953 payload bytes, but the actual content must fit its code. Avoid transparent or decorative backgrounds that impair scanning. Test the final display. Native support uses bundled LVGL 9.6; MicroPython output uses the authored bitmap.

Enable the named widget and its dependencies in `lv_conf.h`. Earlier LVGL targets can use different APIs; export preflight is authoritative for a PanelForge project.

See [Exporting projects](Exporting-Projects) and [Runtime libraries](Runtime-Libraries) for delivery formats, resource lifetimes, and runtime integration.

## Related

- [Widget catalog](Widgets)
- [Barcode](Widget-Barcode)
- [Fonts and images](Fonts-and-Images)
