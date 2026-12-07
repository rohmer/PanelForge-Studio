# Pagination

Provide a compact set of native page-selection Buttons. Use Pagination to choose among application data pages.

![Native LVGL Pagination component](images/widgets/bootstrap-pagination.png)

*An example of the Pagination recipe rendered by the bundled native LVGL implementation.*

## Add and configure

1. Select the intended parent in Hierarchy.
2. Choose **Tool Tray > Bootstrap > Pagination**.
3. Expand the inserted group in Hierarchy and select the native object to edit.
4. Use **Run (F6)** to test its controls.

| Edit | Guidance |
| --- | --- |
| Captions | Edit the previous, numbered, and next Buttons. |
| Selection | Configure the desired initial checked state. |
| Layout | Adjust button width, wrapping, and gaps for the available space. |

The recipe inserts an ordinary editable widget tree. Use parent padding, gaps, dimensions, and native Flex settings when a child is layout-managed. Theme application and local style overrides follow the normal [theme workflow](Themes-and-Components).

## Behavior and application data

All supplied sibling Buttons are checkable radio Buttons, including the previous/next-shaped entries. The recipe supplies selection behavior; it does not calculate page numbers or change the displayed records.

Add explicit application handlers for previous/next and numeric page selection. Store the application's current page in a variable rather than inferring data state from a caption alone.

Use [Events and actions](Events-and-Actions) on the actual interactive child and [Variables and bindings](Variables-and-Bindings) on its supported data property. A container's appearance does not create application behavior by itself.

## Native C example

This creates the recipe directly with the bundled LVGL 9.6 extension. Initialize LVGL and the display first; pass a live parent. `false` selects the light palette. Use `true` for the dark palette.

```c
#include <stddef.h>
#include <lvgl/widgets/lv_bootstrap.h>

lv_obj_t * docs_create_bootstrap_pagination(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_PAGINATION, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}
```

The factory returns `NULL` when its required native widget features are unavailable. See [Bootstrap components](Bootstrap-Components#native-factory-and-build-requirements) for requirements and a visitor-based customization example.

## Export and lifetime

Editor projects and device documents preserve the ordinary child objects, styles, values, and supported recipe actions. Generated C exports materialize those objects directly and do not require the recipe factory unless application code calls it separately. Keep application code outside generated output folders.

Deleting the root deletes its descendants. Reacquire generated object handles after UI reinitialization or runtime screen unloading. See [Runtime libraries](Runtime-Libraries).

See also: [Button Group](Component-Button-Group), [Data Table](Component-Data-Table), [Widget properties](Widget-Properties), [Widget catalog](Widgets).
