# Menu

Menu presents a hierarchy of named choices with Back navigation. Use it for settings categories or a tree of actions without occupying a complete screen for every branch.

![Native Menu example rendered with LVGL](images/widgets/menu.png)

*A native rendering of Menu. The reference image demonstrates the control; its content and styling are editable in your project.*

## Add and configure

1. Select the intended parent in the Hierarchy.
2. Open **Tool Tray > Advanced Widgets** and add **Menu**.
3. Set the object name, dimensions, and the settings below in Properties.
4. Use **Run (F6)** to test interaction; Design mode selects and edits the object.

| Property | Purpose |
| --- | --- |
| Title | Caption for the menu. |
| Items | Unique positive IDs, captions, parent IDs, and disabled state. |
| Parent | 0 for a root item, or another item’s ID for a submenu. |
| Selected item | Enabled leaf ID; 0 means no selected leaf. |

Shared geometry, fonts, styles, states, and event controls are described in [Widget properties](Widget-Properties). Keep a suitable touch target and test the intended display resolution.

## Events and data

Selecting a leaf emits Value changed. The selected value is its ID, not its position in the list. Bind it to an Integer variable or query `ui_advanced_get_selected()` in an event callback. Opening a branch navigates the menu rather than selecting that branch as a leaf.

Use [Events and actions](Events-and-Actions) for authored behavior and [Variables and bindings](Variables-and-Bindings) for shared application state. Native setters do not automatically become project-variable updates.

## C example

This **generated C UI** example uses the public `ui.h` from an export containing this widget. Call it after successful `ui_init()` and substitute the saved object ID from the export manifest where required.

```c
#include "ui.h"

bool docs_select_display_menu(int saved_object_id)
{
    lv_obj_t *menu = ui_get_object(0, saved_object_id);
    /* Authored item ID 2 is an enabled leaf named Display. */
    return menu && ui_advanced_set_selected(menu, 2);
}
```

Run UI calls on the LVGL owner thread. Keep application code outside the generated folder so re-exporting can replace generated files safely.

## Integration notes

Parent references cannot form cycles. Removing a branch also removes descendants. PanelForge builds this control from containers, buttons, labels and layout; it does not use LVGL’s deprecated native Menu widget.

Native Creator controls use the bundled LVGL 9.6 implementation. The exporter includes the required helpers when this control is present; it does not add these APIs to an arbitrary upstream LVGL build. Check the generated requirements and target support before deployment.

See [Exporting projects](Exporting-Projects) and [Runtime libraries](Runtime-Libraries) for delivery formats, resource lifetimes, and runtime integration.

## Related

- [Widget catalog](Widgets)
- [Events and Actions](Events-and-Actions)
- [Fonts and images](Fonts-and-Images)
