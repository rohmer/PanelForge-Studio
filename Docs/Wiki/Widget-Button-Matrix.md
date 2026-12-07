# Button matrix

Button matrix packs several labeled actions or choices into one control. Use it for mode selectors, compact command panels, and custom key grids when individual Button objects would be cumbersome.

![Native Button matrix example rendered with LVGL](images/widgets/button-matrix.png)

*A native rendering of Button matrix. The reference image demonstrates the control; its content and styling are editable in your project.*

## Add and configure

1. Select the intended parent in the Hierarchy.
2. Open **Tool Tray > Advanced Widgets** and add **Button matrix**.
3. Set the object name, dimensions, and the settings below in Properties.
4. Use **Run (F6)** to test interaction; Design mode selects and edits the object.

| Property | Purpose |
| --- | --- |
| Button map | Captions and row breaks; button indexes count buttons rather than line separators. |
| Per-button controls | Checkable/checked, disabled, hidden, width and other exposed flags. |
| Selected button | The button index currently selected. |
| One checked | Retain a single checked button when the checkable controls are enabled. |

Shared geometry, fonts, styles, states, and event controls are described in [Widget properties](Widget-Properties). Keep a suitable touch target and test the intended display resolution.

## Events and data

Use Value changed and read `lv_buttonmatrix_get_selected_button()` for a native matrix. A pressed/selected index and a retained checked state are different concepts. Attach a built-in action only when its event and desired source value are supported by the picker.

Use [Events and actions](Events-and-Actions) for authored behavior and [Variables and bindings](Variables-and-Bindings) for shared application state. Native setters do not automatically become project-variable updates.

## C example

This standalone **LVGL 9.6** example creates a new control. Initialize LVGL and its display first, then call it with a valid parent. It illustrates the native API; normal editor exports already create the authored widget.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_button_matrix(lv_obj_t *parent)
{
    static const char *const map[] = {"Low", "Medium", "High", ""};
    lv_obj_t *matrix = lv_buttonmatrix_create(parent);
    lv_obj_set_size(matrix, 280, 60);
    lv_buttonmatrix_set_map(matrix, map);
    lv_buttonmatrix_set_button_ctrl_all(matrix, LV_BUTTONMATRIX_CTRL_CHECKABLE);
    lv_buttonmatrix_set_one_checked(matrix, true);
    lv_buttonmatrix_set_button_ctrl(matrix, 1, LV_BUTTONMATRIX_CTRL_CHECKED);
    return matrix;
}
```

Run UI calls on the LVGL owner thread. Keep application code outside the generated folder so re-exporting can replace generated files safely.

## Integration notes

The map and control arrays passed to native LVGL must remain valid. The static map in the example has that lifetime. Add row breaks as `"\n"` entries and terminate the native map with `""`. There is no child Button object for each key.

Enable the named widget and its dependencies in `lv_conf.h`. Earlier LVGL targets can use different APIs; export preflight is authoritative for a PanelForge project.

See [Exporting projects](Exporting-Projects) and [Runtime libraries](Runtime-Libraries) for delivery formats, resource lifetimes, and runtime integration.

## Related

- [Widget catalog](Widgets)
- [Advanced Widgets](Advanced-Widgets)
- [Fonts and images](Fonts-and-Images)
