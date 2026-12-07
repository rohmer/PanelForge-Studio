# Tabview

Tabview separates content into named pages with a visible tab bar. Use it for a few related categories that users should discover directly.

![Native Tabview example rendered with LVGL](images/widgets/tabview.png)

*A native rendering of Tabview. The reference image demonstrates the control; its content and styling are editable in your project.*

## Add and configure

1. Select the intended parent in the Hierarchy.
2. Open **Tool Tray > Advanced Widgets** and add **Tabview**.
3. Set the object name, dimensions, and the settings below in Properties.
4. Use **Run (F6)** to test interaction; Design mode selects and edits the object.

| Property | Purpose |
| --- | --- |
| Tabs | Names and child content for each tab. |
| Active tab | Initial zero-based selected tab. |
| Tab-bar position / size | Location and thickness of the navigation bar. |
| Child layout | Containers and content within each tab. |

Shared geometry, fonts, styles, states, and event controls are described in [Widget properties](Widget-Properties). Keep a suitable touch target and test the intended display resolution.

## Events and data

Use Value changed when active-tab changes matter to the application. Query `lv_tabview_get_tab_active()` for the native selected index. Tab content remains part of the same screen and is distinct from project screen navigation.

Use [Events and actions](Events-and-Actions) for authored behavior and [Variables and bindings](Variables-and-Bindings) for shared application state. Native setters do not automatically become project-variable updates.

## C example

This standalone **LVGL 9.6** example creates a new control. Initialize LVGL and its display first, then call it with a valid parent. It illustrates the native API; normal editor exports already create the authored widget.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_tabview(lv_obj_t *parent)
{
    lv_obj_t *tabs = lv_tabview_create(parent);
    lv_obj_set_size(tabs, 300, 180);
    lv_tabview_set_tab_bar_position(tabs, LV_DIR_TOP);
    lv_tabview_set_tab_bar_size(tabs, 38);
    lv_obj_t *overview = lv_tabview_add_tab(tabs, "Overview");
    lv_tabview_add_tab(tabs, "Settings");
    lv_obj_t *label = lv_label_create(overview);
    lv_label_set_text(label, "System ready");
    lv_obj_center(label);
    lv_tabview_set_active(tabs, 0, LV_ANIM_OFF);
    return tabs;
}
```

Run UI calls on the LVGL owner thread. Keep application code outside the generated folder so re-exporting can replace generated files safely.

## Integration notes

Add children to the intended tab’s content host. `lv_tabview_create()` in LVGL 9 takes only a parent; position/size setters replace older constructor arguments. Preserve saved IDs instead of depending on internal child indexes in generated projects.

Enable the named widget and its dependencies in `lv_conf.h`. Earlier LVGL targets can use different APIs; export preflight is authoritative for a PanelForge project.

See [Exporting projects](Exporting-Projects) and [Runtime libraries](Runtime-Libraries) for delivery formats, resource lifetimes, and runtime integration.

## Related

- [Widget catalog](Widgets)
- [Tile View](Widget-Tile-View)
- [Fonts and images](Fonts-and-Images)
