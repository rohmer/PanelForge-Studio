# Canvas

Canvas is a widget backed by a pixel buffer. Use it for custom raster drawing or an application-controlled image that changes at runtime. Use Image for ordinary imported artwork.

![Native Canvas example rendered with LVGL](images/widgets/canvas.png)

*A native rendering of Canvas. The reference image demonstrates the control; its content and styling are editable in your project.*

## Add and configure

1. Select the intended parent in the Hierarchy.
2. Open **Tool Tray > Advanced Widgets** and add **Canvas**.
3. Set the object name, dimensions, and the settings below in Properties.
4. Use **Run (F6)** to test interaction; Design mode selects and edits the object.

| Property | Purpose |
| --- | --- |
| Buffer width / height | Pixel dimensions of the backing image. |
| Color format | Storage and alpha representation. |
| Fill color / opacity | Initial buffer content. |
| Image data | Saved pixel content where supplied by the editor. |

Shared geometry, fonts, styles, states, and event controls are described in [Widget properties](Widget-Properties). Keep a suitable touch target and test the intended display resolution.

## Events and data

Canvas has no semantic scalar value to bind as a slider or text field would. Use pointer events for application interaction, and draw through the native Canvas APIs on the LVGL thread.

Use [Events and actions](Events-and-Actions) for authored behavior and [Variables and bindings](Variables-and-Bindings) for shared application state. Native setters do not automatically become project-variable updates.

## C example

This standalone **LVGL 9.6** example creates a new control. Initialize LVGL and its display first, then call it with a valid parent. It illustrates the native API; normal editor exports already create the authored widget.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_canvas(lv_obj_t *parent)
{
    /* One demo instance: the backing storage must outlive the canvas. */
    static uint32_t pixels[160 * 80];
    lv_obj_t *canvas = lv_canvas_create(parent);
    lv_canvas_set_buffer(canvas, pixels, 160, 80, LV_COLOR_FORMAT_ARGB8888);
    lv_canvas_fill_bg(canvas, lv_color_hex(0x164e63), LV_OPA_COVER);
    for (int32_t x = 10; x < 150; ++x)
        lv_canvas_set_px(canvas, x, 40, lv_color_hex(0x67e8f9), LV_OPA_COVER);
    return canvas;
}
```

Run UI calls on the LVGL owner thread. Keep application code outside the generated folder so re-exporting can replace generated files safely.

## Integration notes

Account for the backing buffer in the hardware memory budget. The example has one static 160 × 80 ARGB8888 buffer (51,200 bytes); create separate lifetime-managed storage for multiple instances. Use aligned draw-buffer APIs when required by a target accelerator.

Enable the named widget and its dependencies in `lv_conf.h`. Earlier LVGL targets can use different APIs; export preflight is authoritative for a PanelForge project.

See [Exporting projects](Exporting-Projects) and [Runtime libraries](Runtime-Libraries) for delivery formats, resource lifetimes, and runtime integration.

## Related

- [Widget catalog](Widgets)
- [Image](Widget-Image)
- [Fonts and images](Fonts-and-Images)
