# Image button

Image button uses artwork for released, pressed, disabled, and checked states. Use it when an icon or custom control surface cannot be expressed well with ordinary button styles.

![Native Image button example rendered with LVGL](images/widgets/image-button.png)

*A native rendering of Image button. The reference image demonstrates the control; its content and styling are editable in your project.*

## Add and configure

1. Select the intended parent in the Hierarchy.
2. Open **Tool Tray > Advanced Widgets** and add **Image button**.
3. Set the object name, dimensions, and the settings below in Properties.
4. Use **Run (F6)** to test interaction; Design mode selects and edits the object.

| Property | Purpose |
| --- | --- |
| State images | Image sources for released, pressed, disabled and checked combinations. |
| Left / center / right | Optional segments; the center can tile across the width. |
| Checked state | Use the shared checkable/checked behavior when needed. |
| Geometry / styles | Button bounds and exposed image styling. |

Shared geometry, fonts, styles, states, and event controls are described in [Widget properties](Widget-Properties). Keep a suitable touch target and test the intended display resolution.

## Events and data

Use Clicked for an action. A checkable image button can expose checked-state behavior through the property picker. Supply meaningful visual states and a large enough touch target; a picture alone does not define application behavior.

Use [Events and actions](Events-and-Actions) for authored behavior and [Variables and bindings](Variables-and-Bindings) for shared application state. Native setters do not automatically become project-variable updates.

## C example

This standalone **LVGL 9.6** example creates a new control. Initialize LVGL and its display first, then call it with a valid parent. It illustrates the native API; normal editor exports already create the authored widget.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_image_button(lv_obj_t *parent,
                                  const lv_image_dsc_t *released,
                                  const lv_image_dsc_t *pressed)
{
    lv_obj_t *button = lv_imagebutton_create(parent);
    lv_obj_set_size(button, 140, 44);
    lv_imagebutton_set_src(button, LV_IMAGEBUTTON_STATE_RELEASED,
                           NULL, released, NULL);
    lv_imagebutton_set_src(button, LV_IMAGEBUTTON_STATE_PRESSED,
                           NULL, pressed, NULL);
    return button;
}
```

Run UI calls on the LVGL owner thread. Keep application code outside the generated folder so re-exporting can replace generated files safely.

## Integration notes

Pass converted image descriptors to the example. The descriptors and their pixel data must remain valid while the widget uses them. Configure every state the product needs. This is the native Imagebutton class, not an Image child placed on a normal Button.

Enable the named widget and its dependencies in `lv_conf.h`. Earlier LVGL targets can use different APIs; export preflight is authoritative for a PanelForge project.

See [Exporting projects](Exporting-Projects) and [Runtime libraries](Runtime-Libraries) for delivery formats, resource lifetimes, and runtime integration.

## Related

- [Widget catalog](Widgets)
- [Fonts and Images](Fonts-and-Images)
- [Fonts and images](Fonts-and-Images)
