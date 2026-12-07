# Checks and radios

Start a settings section combining a checkbox, switch, and exclusive choices. Use Checks and radios when a form needs several Boolean and selection controls.

![Native LVGL Checks and radios component](images/widgets/bootstrap-checks-and-radios.png)

*An example of the Checks and radios recipe rendered by the bundled native LVGL implementation.*

## Add and configure

1. Select the intended parent in Hierarchy.
2. Choose **Tool Tray > Bootstrap > Checks and radios**.
3. Expand the inserted group in Hierarchy and select the native object to edit.
4. Use **Run (F6)** to test its controls.

| Edit | Guidance |
| --- | --- |
| Checkbox | Edit Enable notifications and its initial checked state. |
| Switch | Configure Dark mode and its initial state. |
| Radio choices | Edit the three checkboxes inside Radio group; their native radio flag enforces sibling exclusivity. |

The recipe inserts an ordinary editable widget tree. Use parent padding, gaps, dimensions, and native Flex settings when a child is layout-managed. Theme application and local style overrides follow the normal [theme workflow](Themes-and-Components).

## Behavior and application data

The recipe contains independent notification and switch values plus a radio set. Dark mode starts checked and Immediately starts selected. Toggling Dark mode does not automatically change the project theme.

Bind individual checked properties or add appropriate value actions. For one indexed selection with a dedicated inspector, use Advanced Radio Group instead.

Use [Events and actions](Events-and-Actions) on the actual interactive child and [Variables and bindings](Variables-and-Bindings) on its supported data property. A container's appearance does not create application behavior by itself.

## Native C example

This creates the recipe directly with the bundled LVGL 9.6 extension. Initialize LVGL and the display first; pass a live parent. `false` selects the light palette. Use `true` for the dark palette.

```c
#include <stddef.h>
#include <lvgl/widgets/lv_bootstrap.h>

lv_obj_t * docs_create_bootstrap_checks_and_radios(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_CHECKS_RADIOS, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}
```

The factory returns `NULL` when its required native widget features are unavailable. See [Bootstrap components](Bootstrap-Components#native-factory-and-build-requirements) for requirements and a visitor-based customization example.

## Export and lifetime

Editor projects and device documents preserve the ordinary child objects, styles, values, and supported recipe actions. Generated C exports materialize those objects directly and do not require the recipe factory unless application code calls it separately. Keep application code outside generated output folders.

Deleting the root deletes its descendants. Reacquire generated object handles after UI reinitialization or runtime screen unloading. See [Runtime libraries](Runtime-Libraries).

See also: [Check Box](Widget-Check-Box), [Switch](Widget-Switch), [Radio Group](Widget-Radio-Group), [Widget properties](Widget-Properties), [Widget catalog](Widgets).
