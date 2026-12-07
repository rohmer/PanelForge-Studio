# Layer view

Layer view displays selectable, expandable rows in a tree. Use it for device hierarchy, layers, groups, or a compact nested selection model.

![Native Layer view example rendered with LVGL](images/widgets/layer-view.png)

*A native rendering of Layer view. The reference image demonstrates the control; its content and styling are editable in your project.*

## Add and configure

1. Select the intended parent in the Hierarchy.
2. Open **Tool Tray > Custom** and add **Layer view**.
3. Set the object name, dimensions, and the settings below in Properties.
4. Use **Run (F6)** to test interaction; Design mode selects and edits the object.

| Property | Purpose |
| --- | --- |
| Nodes | Stable positive IDs, text, and parent IDs; parent 0 is a root. |
| Expanded / disabled | Per-node presentation and interaction state. |
| Selected | Selected node ID. |
| Indent / row height | Tree depth spacing and touch/readability sizing. |

Shared geometry, fonts, styles, states, and event controls are described in [Widget properties](Widget-Properties). Keep a suitable touch target and test the intended display resolution.

## Events and data

Selecting a row updates the selected node ID and emits Value changed. Bind `/layerView/selected` to a compatible Integer variable. Expand/collapse state is separate from which node is selected.

Use [Events and actions](Events-and-Actions) for authored behavior and [Variables and bindings](Variables-and-Bindings) for shared application state. Native setters do not automatically become project-variable updates.

## C example

This **generated C UI** example uses the public `ui.h` from an export containing this widget. Call it after successful `ui_init()` and substitute the saved object ID from the export manifest where required.

```c
#include "ui.h"

bool docs_select_layer(uint32_t node_id)
{
    /* Authored variable: selected_layer, Integer/uint32_t, bound to Selected. */
    return ui_set_v_selected_layer(node_id);
}
```

Run UI calls on the LVGL owner thread. Keep application code outside the generated folder so re-exporting can replace generated files safely.

## Integration notes

Removing a node in Properties removes its descendants. Native implementation rows are managed children, so use stable node IDs rather than child indexes. In the example author selected_layer as an Integer/uint32_t variable and bind it to Layer view Selected; the requested node ID must exist and be enabled.

Native Creator controls use the bundled LVGL 9.6 implementation. The exporter includes the required helpers when this control is present; it does not add these APIs to an arbitrary upstream LVGL build. Check the generated requirements and target support before deployment.

See [Exporting projects](Exporting-Projects) and [Runtime libraries](Runtime-Libraries) for delivery formats, resource lifetimes, and runtime integration.

## Related

- [Widget catalog](Widgets)
- [Variables and Bindings](Variables-and-Bindings)
- [Fonts and images](Fonts-and-Images)
