# Tile view

Tile view arranges full-page content on a row/column grid and navigates by swiping in allowed directions. Use it for touch-driven dashboards and a small number of related views.

![Native Tile view example rendered with LVGL](images/widgets/tile-view.png)

*A native rendering of Tile view. The reference image demonstrates the control; its content and styling are editable in your project.*

## Add and configure

1. Select the intended parent in the Hierarchy.
2. Open **Tool Tray > Advanced Widgets** and add **Tile view**.
3. Set the object name, dimensions, and the settings below in Properties.
4. Use **Run (F6)** to test interaction; Design mode selects and edits the object.

| Property | Purpose |
| --- | --- |
| Tiles | Row and column positions. |
| Allowed directions | Which neighboring tiles can be reached from each tile. |
| Active tile | Initial visible tile. |
| Children | Content docked into the selected tile. |

Shared geometry, fonts, styles, states, and event controls are described in [Widget properties](Widget-Properties). Keep a suitable touch target and test the intended display resolution.

## Events and data

Use Value changed and `lv_tileview_get_tile_active()` to react to a native tile change. Tile coordinates identify location, not a project screen ID. Keep navigation discoverable when the design relies on swipe gestures.

Use [Events and actions](Events-and-Actions) for authored behavior and [Variables and bindings](Variables-and-Bindings) for shared application state. Native setters do not automatically become project-variable updates.

## C example

This standalone **LVGL 9.6** example creates a new control. Initialize LVGL and its display first, then call it with a valid parent. It illustrates the native API; normal editor exports already create the authored widget.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_tile_view(lv_obj_t *parent)
{
    lv_obj_t *view = lv_tileview_create(parent);
    lv_obj_set_size(view, 300, 180);
    lv_obj_t *first = lv_tileview_add_tile(view, 0, 0, LV_DIR_RIGHT);
    lv_obj_t *second = lv_tileview_add_tile(view, 1, 0, LV_DIR_LEFT);
    lv_obj_t *label = lv_label_create(first);
    lv_label_set_text(label, "Swipe to Settings");
    lv_obj_center(label);
    label = lv_label_create(second);
    lv_label_set_text(label, "Settings");
    lv_obj_center(label);
    lv_tileview_set_tile(view, first, LV_ANIM_OFF);
    return view;
}
```

Run UI calls on the LVGL owner thread. Keep application code outside the generated folder so re-exporting can replace generated files safely.

## Integration notes

The example creates two horizontal neighbors. Each tile permits only the direction leading to the other tile. Add a visible hint or explicit action when users might not discover the swipe.

Enable the named widget and its dependencies in `lv_conf.h`. Earlier LVGL targets can use different APIs; export preflight is authoritative for a PanelForge project.

See [Exporting projects](Exporting-Projects) and [Runtime libraries](Runtime-Libraries) for delivery formats, resource lifetimes, and runtime integration.

## Related

- [Widget catalog](Widgets)
- [Tabview](Widget-Tabview)
- [Fonts and images](Fonts-and-Images)
