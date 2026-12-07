# Tooltip

Provide a small explanatory hint that users can reveal explicitly. Use Tooltip where touch devices cannot rely on hover.

![Native LVGL Tooltip component](images/widgets/bootstrap-tooltip.png)

*Tooltip rendered after activating its trigger. The hint starts hidden and is shown by the recipe's click action.*

## Add and configure

1. Select the intended parent in Hierarchy.
2. Choose **Tool Tray > Bootstrap > Tooltip**.
3. Expand the inserted group in Hierarchy and select the native object to edit.
4. Use **Run (F6)** to test its controls.

| Edit | Guidance |
| --- | --- |
| Trigger | Edit Show hint. |
| Hint | Edit the native heading/body Labels in Hint content. |
| Geometry | Allow enough space for the expanded hint and translated text. |

The recipe inserts an ordinary editable widget tree. Use parent padding, gaps, dimensions, and native Flex settings when a child is layout-managed. Theme application and local style overrides follow the normal [theme workflow](Themes-and-Components).

## Behavior and application data

The supplied hint starts hidden and toggles on trigger activation. It does not automatically appear on hover, track a pointer, or position itself at a viewport edge.

Retain the trigger/body structure for its portable collapse action. For transient hover help on desktop, implement the intended hover, focus, and dismissal behavior in application code.

Use [Events and actions](Events-and-Actions) on the actual interactive child and [Variables and bindings](Variables-and-Bindings) on its supported data property. A container's appearance does not create application behavior by itself.

## Native C example

This creates the recipe directly with the bundled LVGL 9.6 extension. Initialize LVGL and the display first; pass a live parent. `false` selects the light palette. Use `true` for the dark palette.

```c
#include <stddef.h>
#include <lvgl/widgets/lv_bootstrap.h>

lv_obj_t * docs_create_bootstrap_tooltip(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_TOOLTIP, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}
```

The factory returns `NULL` when its required native widget features are unavailable. See [Bootstrap components](Bootstrap-Components#native-factory-and-build-requirements) for requirements and a visitor-based customization example.

## Export and lifetime

Editor projects and device documents preserve the ordinary child objects, styles, values, and supported recipe actions. Generated C exports materialize those objects directly and do not require the recipe factory unless application code calls it separately. Keep application code outside generated output folders.

Deleting the root deletes its descendants. Reacquire generated object handles after UI reinitialization or runtime screen unloading. See [Runtime libraries](Runtime-Libraries).

See also: [Popover](Component-Popover), [Accessibility and Translations](Accessibility-and-Translations), [Widget properties](Widget-Properties), [Widget catalog](Widgets).
