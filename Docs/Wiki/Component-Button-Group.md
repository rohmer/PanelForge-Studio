# Button group

Present related choices as a compact row of mutually exclusive checkable Buttons. Use Button group for an option such as alignment or a short display mode.

![Native LVGL Button group component](images/widgets/bootstrap-button-group.png)

*An example of the Button group recipe rendered by the bundled native LVGL implementation.*

## Add and configure

1. Select the intended parent in Hierarchy.
2. Choose **Tool Tray > Bootstrap > Button group**.
3. Expand the inserted group in Hierarchy and select the native object to edit.
4. Use **Run (F6)** to test its controls.

| Edit | Guidance |
| --- | --- |
| Captions | Rename the child button labels. |
| Checked state | Choose an initial checked button when the design requires one. |
| Layout | Resize the parent and adjust row gaps or wrapping. |

The recipe inserts an ordinary editable widget tree. Use parent padding, gaps, dimensions, and native Flex settings when a child is layout-managed. Theme application and local style overrides follow the normal [theme workflow](Themes-and-Components).

## Behavior and application data

The sibling buttons are checkable and use native radio-button exclusivity. A primary-colored caption is styling, not proof of its Checked state. The group is a document container rather than an Advanced Radio Group with a single selected-index property.

Bind or handle the individual buttons' checked/value events, or use their Clicked actions to set one shared mode variable. Use Advanced Radio Group when a dedicated indexed value is preferable.

Use [Events and actions](Events-and-Actions) on the actual interactive child and [Variables and bindings](Variables-and-Bindings) on its supported data property. A container's appearance does not create application behavior by itself.

## Native C example

This creates the recipe directly with the bundled LVGL 9.6 extension. Initialize LVGL and the display first; pass a live parent. `false` selects the light palette. Use `true` for the dark palette.

```c
#include <stddef.h>
#include <lvgl/widgets/lv_bootstrap.h>

lv_obj_t * docs_create_bootstrap_button_group(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_BUTTON_GROUP, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}
```

The factory returns `NULL` when its required native widget features are unavailable. See [Bootstrap components](Bootstrap-Components#native-factory-and-build-requirements) for requirements and a visitor-based customization example.

## Export and lifetime

Editor projects and device documents preserve the ordinary child objects, styles, values, and supported recipe actions. Generated C exports materialize those objects directly and do not require the recipe factory unless application code calls it separately. Keep application code outside generated output folders.

Deleting the root deletes its descendants. Reacquire generated object handles after UI reinitialization or runtime screen unloading. See [Runtime libraries](Runtime-Libraries).

See also: [Radio Group](Widget-Radio-Group), [Pagination](Component-Pagination), [Widget properties](Widget-Properties), [Widget catalog](Widgets).
