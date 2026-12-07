# Toast

Present a short notification in an editable native panel. Use Toast for information that can be acknowledged without navigating away.

![Native LVGL Toast component](images/widgets/bootstrap-toast.png)

*An example of the Toast recipe rendered by the bundled native LVGL implementation.*

## Add and configure

1. Select the intended parent in Hierarchy.
2. Choose **Tool Tray > Bootstrap > Toast**.
3. Expand the inserted group in Hierarchy and select the native object to edit.
4. Use **Run (F6)** to test its controls.

| Edit | Guidance |
| --- | --- |
| Content | Select Toast to edit its title and message in the Content section. |
| Message height | Content editing allows wrapped/multiline text to grow. |
| Dismiss control | Retain the close Button inside Toast for its built-in dismiss action. |

The recipe inserts an ordinary editable widget tree. Use parent padding, gaps, dimensions, and native Flex settings when a child is layout-managed. Theme application and local style overrides follow the normal [theme workflow](Themes-and-Components).

## Behavior and application data

The close control hides the Toast panel. There is no automatic timeout, global notification queue, stacking service, or operating-system notification integration.

Update the title/message Labels and reveal the panel when an application event occurs. Add a timer in application code only when automatic dismissal is desired, and manage its lifetime with the UI.

Use [Events and actions](Events-and-Actions) on the actual interactive child and [Variables and bindings](Variables-and-Bindings) on its supported data property. A container's appearance does not create application behavior by itself.

## Native C example

This creates the recipe directly with the bundled LVGL 9.6 extension. Initialize LVGL and the display first; pass a live parent. `false` selects the light palette. Use `true` for the dark palette.

```c
#include <stddef.h>
#include <lvgl/widgets/lv_bootstrap.h>

lv_obj_t * docs_create_bootstrap_toast(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_TOAST, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}
```

The factory returns `NULL` when its required native widget features are unavailable. See [Bootstrap components](Bootstrap-Components#native-factory-and-build-requirements) for requirements and a visitor-based customization example.

## Export and lifetime

Editor projects and device documents preserve the ordinary child objects, styles, values, and supported recipe actions. Generated C exports materialize those objects directly and do not require the recipe factory unless application code calls it separately. Keep application code outside generated output folders.

Deleting the root deletes its descendants. Reacquire generated object handles after UI reinitialization or runtime screen unloading. See [Runtime libraries](Runtime-Libraries).

See also: [Alert](Component-Alert), [Card](Component-Card), [Widget properties](Widget-Properties), [Widget catalog](Widgets).
