# Form controls

Start an account-style form with native text entry and a primary action. Use Form controls as a layout recipe rather than an application account system.

![Native LVGL Form controls component](images/widgets/bootstrap-form-controls.png)

*An example of the Form controls recipe rendered by the bundled native LVGL implementation.*

## Add and configure

1. Select the intended parent in Hierarchy.
2. Choose **Tool Tray > Bootstrap > Form controls**.
3. Expand the inserted group in Hierarchy and select the native object to edit.
4. Use **Run (F6)** to test its controls.

| Edit | Guidance |
| --- | --- |
| Fields | Edit the Full name and Email address Text Areas, placeholders, and restrictions. |
| Action | Edit Save details and add the desired Events sequence. |
| Layout | Adjust the parent width, vertical spacing, and field sizes. |

The recipe inserts an ordinary editable widget tree. Use parent padding, gaps, dimensions, and native Flex settings when a child is layout-managed. Theme application and local style overrides follow the normal [theme workflow](Themes-and-Components).

## Behavior and application data

Fields accept normal LVGL text input. The recipe does not validate an email address, save settings, authenticate, or communicate with a server.

Use variables for editable values, built-in validation where suitable, and an explicit Save action to commit the form. Enable project-level Advanced Keyboard when on-screen entry is needed.

Use [Events and actions](Events-and-Actions) on the actual interactive child and [Variables and bindings](Variables-and-Bindings) on its supported data property. A container's appearance does not create application behavior by itself.

## Native C example

This creates the recipe directly with the bundled LVGL 9.6 extension. Initialize LVGL and the display first; pass a live parent. `false` selects the light palette. Use `true` for the dark palette.

```c
#include <stddef.h>
#include <lvgl/widgets/lv_bootstrap.h>

lv_obj_t * docs_create_bootstrap_form_controls(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_FORM, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}
```

The factory returns `NULL` when its required native widget features are unavailable. See [Bootstrap components](Bootstrap-Components#native-factory-and-build-requirements) for requirements and a visitor-based customization example.

## Export and lifetime

Editor projects and device documents preserve the ordinary child objects, styles, values, and supported recipe actions. Generated C exports materialize those objects directly and do not require the recipe factory unless application code calls it separately. Keep application code outside generated output folders.

Deleting the root deletes its descendants. Reacquire generated object handles after UI reinitialization or runtime screen unloading. See [Runtime libraries](Runtime-Libraries).

See also: [Validation](Component-Validation), [Text Area](Widget-Text-Area), [Widget properties](Widget-Properties), [Widget catalog](Widgets).
