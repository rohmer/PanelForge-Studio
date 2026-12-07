# Carousel

Let users move between related slides in a bounded area. Use Carousel for onboarding, feature summaries, or a small collection of panels.

![Native LVGL Carousel component](images/widgets/bootstrap-carousel.png)

*An example of the Carousel recipe rendered by the bundled native LVGL implementation.*

## Add and configure

1. Select the intended parent in Hierarchy.
2. Choose **Tool Tray > Bootstrap > Carousel**.
3. Expand the inserted group in Hierarchy and select the native object to edit.
4. Use **Run (F6)** to test its controls.

| Edit | Guidance |
| --- | --- |
| Slides | Select its native Tabview and edit the tab/page collection. |
| Content | Edit or add widgets inside each slide page. |
| Size | Allow enough content height and review tab-bar dimensions. |

The recipe inserts an ordinary editable widget tree. Use parent padding, gaps, dimensions, and native Flex settings when a child is layout-managed. Theme application and local style overrides follow the normal [theme workflow](Themes-and-Components).

## Behavior and application data

Carousel uses a native Tabview with Overview, Details, and Activity pages. Users can swipe or choose a tab directly. It does not start a timer or automatically advance slides.

Use the Tabview's active selection or Value changed behavior for application state. Add an application timer only when automatic advancement is actually required.

Use [Events and actions](Events-and-Actions) on the actual interactive child and [Variables and bindings](Variables-and-Bindings) on its supported data property. A container's appearance does not create application behavior by itself.

## Native C example

This creates the recipe directly with the bundled LVGL 9.6 extension. Initialize LVGL and the display first; pass a live parent. `false` selects the light palette. Use `true` for the dark palette.

```c
#include <stddef.h>
#include <lvgl/widgets/lv_bootstrap.h>

lv_obj_t * docs_create_bootstrap_carousel(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_CAROUSEL, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}
```

The factory returns `NULL` when its required native widget features are unavailable. See [Bootstrap components](Bootstrap-Components#native-factory-and-build-requirements) for requirements and a visitor-based customization example.

## Export and lifetime

Editor projects and device documents preserve the ordinary child objects, styles, values, and supported recipe actions. Generated C exports materialize those objects directly and do not require the recipe factory unless application code calls it separately. Keep application code outside generated output folders.

Deleting the root deletes its descendants. Reacquire generated object handles after UI reinitialization or runtime screen unloading. See [Runtime libraries](Runtime-Libraries).

See also: [Tabview](Widget-Tabview), [Navs and Tabs](Component-Navs-and-Tabs), [Widget properties](Widget-Properties), [Widget catalog](Widgets).
