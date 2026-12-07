# Primary button

Provide a strongly emphasized action using a styled native Button. Use it for the main action in a form or panel.

![Native LVGL Primary button component](images/widgets/bootstrap-primary-button.png)

*An example of the Primary button recipe rendered by the bundled native LVGL implementation.*

## Add and configure

1. Select the intended parent in Hierarchy.
2. Choose **Tool Tray > Bootstrap > Primary button**.
3. Expand the inserted group in Hierarchy and select the native object to edit.
4. Use **Run (F6)** to test its controls.

| Edit | Guidance |
| --- | --- |
| Text | Edit the button caption. |
| State | Use Disabled to block an unavailable action; configure Toggle only when a checked state is intended. |
| Appearance | Review default, pressed, focused, and disabled styles. |

The recipe inserts an ordinary editable widget tree. Use parent padding, gaps, dimensions, and native Flex settings when a child is layout-managed. Theme application and local style overrides follow the normal [theme workflow](Themes-and-Components).

## Behavior and application data

The recipe creates a native Button and caption with primary colors and a pressed appearance. It does not submit a form or call application code until you add an Events binding.

Use Clicked for an action such as Set variable or Navigate to screen. Keep device operations in the application callback and run UI updates on the LVGL thread.

Use [Events and actions](Events-and-Actions) on the actual interactive child and [Variables and bindings](Variables-and-Bindings) on its supported data property. A container's appearance does not create application behavior by itself.

## Native C example

This creates the recipe directly with the bundled LVGL 9.6 extension. Initialize LVGL and the display first; pass a live parent. `false` selects the light palette. Use `true` for the dark palette.

```c
#include <stddef.h>
#include <lvgl/widgets/lv_bootstrap.h>

lv_obj_t * docs_create_bootstrap_primary_button(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_BUTTON, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}
```

The factory returns `NULL` when its required native widget features are unavailable. See [Bootstrap components](Bootstrap-Components#native-factory-and-build-requirements) for requirements and a visitor-based customization example.

## Export and lifetime

Editor projects and device documents preserve the ordinary child objects, styles, values, and supported recipe actions. Generated C exports materialize those objects directly and do not require the recipe factory unless application code calls it separately. Keep application code outside generated output folders.

Deleting the root deletes its descendants. Reacquire generated object handles after UI reinitialization or runtime screen unloading. See [Runtime libraries](Runtime-Libraries).

See also: [Button](Widget-Button), [Events and Actions](Events-and-Actions), [Widget properties](Widget-Properties), [Widget catalog](Widgets).
