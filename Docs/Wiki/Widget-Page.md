# Page

Page is a scrollable content parent. Use it when a form, settings group, or list needs more room than its visible viewport.

![Native Page example rendered with LVGL](images/widgets/page.png)

*A native rendering of Page. The reference image demonstrates the control; its content and styling are editable in your project.*

## Add and configure

1. Select the intended parent in the Hierarchy.
2. Open **Tool Tray > Advanced Widgets** and add **Page**.
3. Set the object name, dimensions, and the settings below in Properties.
4. Use **Run (F6)** to test interaction; Design mode selects and edits the object.

| Property | Purpose |
| --- | --- |
| Scroll direction | Vertical, horizontal, both or disabled scrolling. |
| Scrollbar mode | Automatic, active, always visible or hidden as supported. |
| Layout / spacing | Manual positions, Flex/Grid, gaps and padding. |
| Children | Widgets docked within the content area. |

Shared geometry, fonts, styles, states, and event controls are described in [Widget properties](Widget-Properties). Keep a suitable touch target and test the intended display resolution.

## Events and data

Use scroll-started, scrolling, and scroll-finished events when the application needs them. Child controls retain their own events and data bindings. A Page has no single text or numeric value of its own.

Use [Events and actions](Events-and-Actions) for authored behavior and [Variables and bindings](Variables-and-Bindings) for shared application state. Native setters do not automatically become project-variable updates.

## C example

This standalone **LVGL 9.6** example creates a new control. Initialize LVGL and its display first, then call it with a valid parent. It illustrates the native API; normal editor exports already create the authored widget.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_page(lv_obj_t *parent)
{
    lv_obj_t *page = lv_obj_create(parent);
    lv_obj_set_size(page, 260, 140);
    lv_obj_set_scroll_dir(page, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(page, LV_SCROLLBAR_MODE_AUTO);
    lv_obj_set_flex_flow(page, LV_FLEX_FLOW_COLUMN);
    for (unsigned row = 1; row <= 6; ++row) {
        lv_obj_t *label = lv_label_create(page);
        lv_label_set_text_fmt(label, "Settings row %u", row);
    }
    return page;
}
```

Run UI calls on the LVGL owner thread. Keep application code outside the generated folder so re-exporting can replace generated files safely.

## Integration notes

PanelForge represents Page with a native scrollable Object. There is no `lv_page_create()` in current LVGL. Dock child widgets into it, and use Undock to screen if they should move independently.

Enable the named widget and its dependencies in `lv_conf.h`. Earlier LVGL targets can use different APIs; export preflight is authoritative for a PanelForge project.

See [Exporting projects](Exporting-Projects) and [Runtime libraries](Runtime-Libraries) for delivery formats, resource lifetimes, and runtime integration.

## Related

- [Widget catalog](Widgets)
- [Screens and Layout](Screens-and-Layout)
- [Fonts and images](Fonts-and-Images)
