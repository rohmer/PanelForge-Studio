# Window

Window is a titled content parent. Use it to group a small panel, status area, or dialog-like section with a separate header and content region.

![Native Window example rendered with LVGL](images/widgets/window.png)

*A native rendering of Window. The reference image demonstrates the control; its content and styling are editable in your project.*

## Add and configure

1. Select the intended parent in the Hierarchy.
2. Open **Tool Tray > Dialogs** and add **Window**.
3. Set the object name, dimensions, and the settings below in Properties.
4. Use **Run (F6)** to test interaction; Design mode selects and edits the object.

| Property | Purpose |
| --- | --- |
| Title | Header caption. |
| Header height | Height reserved for the header. |
| Header / content children | Authored widgets in the appropriate region. |
| Layout / scrolling | Content arrangement and viewport behavior. |

Shared geometry, fonts, styles, states, and event controls are described in [Widget properties](Widget-Properties). Keep a suitable touch target and test the intended display resolution.

## Events and data

Window has no single scalar value. Bind its children individually and attach actions to authored header buttons when needed. Moving the Window moves docked children; resizing still follows their layout and size settings.

Use [Events and actions](Events-and-Actions) for authored behavior and [Variables and bindings](Variables-and-Bindings) for shared application state. Native setters do not automatically become project-variable updates.

## C example

This standalone **LVGL 9.6** example creates a new control. Initialize LVGL and its display first, then call it with a valid parent. It illustrates the native API; normal editor exports already create the authored widget.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_window(lv_obj_t *parent)
{
    /* Mirrors the editor's header/content composition, not lv_win_class. */
    lv_obj_t *window = lv_obj_create(parent);
    lv_obj_set_size(window, 300, 180);
    lv_obj_set_flex_flow(window, LV_FLEX_FLOW_COLUMN);
    lv_obj_t *header = lv_obj_create(window);
    lv_obj_set_size(header, LV_PCT(100), 38);
    lv_obj_t *title = lv_label_create(header);
    lv_label_set_text(title, "Device status");
    lv_obj_center(title);
    lv_obj_t *content = lv_obj_create(window);
    lv_obj_set_width(content, LV_PCT(100));
    lv_obj_set_flex_grow(content, 1);
    lv_obj_t *label = lv_label_create(content);
    lv_label_set_text(label, "Connected");
    return window;
}
```

Run UI calls on the LVGL owner thread. Keep application code outside the generated folder so re-exporting can replace generated files safely.

## Integration notes

For cross-version consistency, the editor’s Window is a container composition, not necessarily `lv_win_class`. The example mirrors that structure with standard native objects. Use saved IDs and the documented content hosts when integrating generated designs.

Enable the named widget and its dependencies in `lv_conf.h`. Earlier LVGL targets can use different APIs; export preflight is authoritative for a PanelForge project.

See [Exporting projects](Exporting-Projects) and [Runtime libraries](Runtime-Libraries) for delivery formats, resource lifetimes, and runtime integration.

## Related

- [Widget catalog](Widgets)
- [Screens and Layout](Screens-and-Layout)
- [Fonts and images](Fonts-and-Images)
