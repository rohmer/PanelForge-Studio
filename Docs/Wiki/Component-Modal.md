# Modal

Build a reopenable confirmation panel within the design. Use Modal for a local review step or a panel that can be dismissed and reopened.

![Native LVGL Modal component](images/widgets/bootstrap-modal.png)

*An example of the Modal recipe rendered by the bundled native LVGL implementation.*

## Add and configure

1. Select the intended parent in Hierarchy.
2. Choose **Tool Tray > Bootstrap > Modal**.
3. Expand the inserted group in Hierarchy and select the native object to edit.
4. Use **Run (F6)** to test its controls.

| Edit | Guidance |
| --- | --- |
| Trigger | Edit Open dialog and its layout. |
| Dialog content | Edit the title, message, and Save changes action inside Dialog. |
| Dismiss | Retain the internal close button and its Dialog parent for the built-in action. |

The recipe inserts an ordinary editable widget tree. Use parent padding, gaps, dimensions, and native Flex settings when a child is layout-managed. Theme application and local style overrides follow the normal [theme workflow](Themes-and-Components).

## Behavior and application data

The trigger toggles the Dialog child, and its close button hides that child. This is an in-document composition; it does not create a global browser-style backdrop, trap all input, or implement save logic.

Wire the Save changes Button to validation, variable assignments, and the device action. If the application needs true screen-wide modality, implement focus/input ownership and an overlay deliberately.

Use [Events and actions](Events-and-Actions) on the actual interactive child and [Variables and bindings](Variables-and-Bindings) on its supported data property. A container's appearance does not create application behavior by itself.

## Native C example

This creates the recipe directly with the bundled LVGL 9.6 extension. Initialize LVGL and the display first; pass a live parent. `false` selects the light palette. Use `true` for the dark palette.

```c
#include <stddef.h>
#include <lvgl/widgets/lv_bootstrap.h>

lv_obj_t * docs_create_bootstrap_modal(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_MODAL, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}
```

The factory returns `NULL` when its required native widget features are unavailable. See [Bootstrap components](Bootstrap-Components#native-factory-and-build-requirements) for requirements and a visitor-based customization example.

## Export and lifetime

Editor projects and device documents preserve the ordinary child objects, styles, values, and supported recipe actions. Generated C exports materialize those objects directly and do not require the recipe factory unless application code calls it separately. Keep application code outside generated output folders.

Deleting the root deletes its descendants. Reacquire generated object handles after UI reinitialization or runtime screen unloading. See [Runtime libraries](Runtime-Libraries).

See also: [Message Box](Widget-Message-Box), [Offcanvas](Component-Offcanvas), [Widget properties](Widget-Properties), [Widget catalog](Widgets).
