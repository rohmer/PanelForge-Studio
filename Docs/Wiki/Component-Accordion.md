# Accordion

Organize related content into independently expandable sections. Use Accordion for grouped settings or help where users do not need every section open at once.

![Native LVGL Accordion component](images/widgets/bootstrap-accordion.png)

*An example of the Accordion recipe rendered by the bundled native LVGL implementation.*

## Add and configure

1. Select the intended parent in Hierarchy.
2. Choose **Tool Tray > Bootstrap > Accordion**.
3. Expand the inserted group in Hierarchy and select the native object to edit.
4. Use **Run (F6)** to test its controls.

| Edit | Guidance |
| --- | --- |
| Header captions | Select a section header button and edit its Text. |
| Section content | Edit the text inside each section, or add children to its content parent. |
| Layout | Adjust the parent width, section padding, and gap rather than forcing flex-managed child coordinates. |

The recipe inserts an ordinary editable widget tree. Use parent padding, gaps, dimensions, and native Flex settings when a child is layout-managed. Theme application and local style overrides follow the normal [theme workflow](Themes-and-Components).

## Behavior and application data

Each header toggles its own body. The first section starts expanded and later sections start hidden. Opening one does not automatically close the others. Header activation uses Clicked; there is no single project-level selected-section value.

Keep each header and its body in the same Section parent. The portable collapse action addresses that parent's body child, so arbitrary reordering can change its target.

Use [Events and actions](Events-and-Actions) on the actual interactive child and [Variables and bindings](Variables-and-Bindings) on its supported data property. A container's appearance does not create application behavior by itself.

## Native C example

This creates the recipe directly with the bundled LVGL 9.6 extension. Initialize LVGL and the display first; pass a live parent. `false` selects the light palette. Use `true` for the dark palette.

```c
#include <stddef.h>
#include <lvgl/widgets/lv_bootstrap.h>

lv_obj_t * docs_create_bootstrap_accordion(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_ACCORDION, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}
```

The factory returns `NULL` when its required native widget features are unavailable. See [Bootstrap components](Bootstrap-Components#native-factory-and-build-requirements) for requirements and a visitor-based customization example.

## Export and lifetime

Editor projects and device documents preserve the ordinary child objects, styles, values, and supported recipe actions. Generated C exports materialize those objects directly and do not require the recipe factory unless application code calls it separately. Keep application code outside generated output folders.

Deleting the root deletes its descendants. Reacquire generated object handles after UI reinitialization or runtime screen unloading. See [Runtime libraries](Runtime-Libraries).

See also: [Collapse](Component-Collapse), [Container](Widget-Container), [Widget properties](Widget-Properties), [Widget catalog](Widgets).
