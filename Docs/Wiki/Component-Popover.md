# Popover

Reveal supplementary information after an explicit tap or click. Use Popover when a short explanation would otherwise crowd the screen.

![Native LVGL Popover component](images/widgets/bootstrap-popover.png)

*Popover rendered after activating its trigger. The supplementary content starts hidden.*

## Add and configure

1. Select the intended parent in Hierarchy.
2. Choose **Tool Tray > Bootstrap > Popover**.
3. Expand the inserted group in Hierarchy and select the native object to edit.
4. Use **Run (F6)** to test its controls.

| Edit | Guidance |
| --- | --- |
| Trigger | Edit Toggle popover. |
| Hint content | Edit the heading/body Labels within Hint content. |
| Layout | Size the hint and parent so expanded content remains visible. |

The recipe inserts an ordinary editable widget tree. Use parent padding, gaps, dimensions, and native Flex settings when a child is layout-managed. Theme application and local style overrides follow the normal [theme workflow](Themes-and-Components).

## Behavior and application data

The hint starts hidden. Activating the trigger toggles the hint through the stored collapse action. It is suitable for touch as well as pointer input, and is not an automatically positioned web popover.

Preserve trigger/body ordering for the built-in action. Use custom positioning and dismissal logic when the product needs anchoring, outside-click dismissal, or exclusive popup ownership.

Use [Events and actions](Events-and-Actions) on the actual interactive child and [Variables and bindings](Variables-and-Bindings) on its supported data property. A container's appearance does not create application behavior by itself.

## Native C example

This creates the recipe directly with the bundled LVGL 9.6 extension. Initialize LVGL and the display first; pass a live parent. `false` selects the light palette. Use `true` for the dark palette.

```c
#include <stddef.h>
#include <lvgl/widgets/lv_bootstrap.h>

lv_obj_t * docs_create_bootstrap_popover(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_POPOVER, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}
```

The factory returns `NULL` when its required native widget features are unavailable. See [Bootstrap components](Bootstrap-Components#native-factory-and-build-requirements) for requirements and a visitor-based customization example.

## Export and lifetime

Editor projects and device documents preserve the ordinary child objects, styles, values, and supported recipe actions. Generated C exports materialize those objects directly and do not require the recipe factory unless application code calls it separately. Keep application code outside generated output folders.

Deleting the root deletes its descendants. Reacquire generated object handles after UI reinitialization or runtime screen unloading. See [Runtime libraries](Runtime-Libraries).

See also: [Tooltip](Component-Tooltip), [Collapse](Component-Collapse), [Widget properties](Widget-Properties), [Widget catalog](Widgets).
