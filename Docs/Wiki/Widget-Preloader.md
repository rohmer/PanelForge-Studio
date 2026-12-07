# Preloader

[Widget catalog](Widgets) · [Common properties](Widget-Properties)

Preloader is the editor name for LVGL Spinner: a continuously animated arc indicating that an operation is in progress.

![Native Preloader widget example](images/widgets/preloader.png)

*Preloader rendered with native LVGL controls. Colors, dimensions, and content are editable.*

## Add and configure

1. Add **Widgets > Preloader**.
2. Set its animation Duration and arc Sweep.
3. Choose the size and track/indicator styles, then preview in Run.

| Property | Use |
| --- | --- |
| Duration | Time for the animation cycle. |
| Sweep | Angular extent used by the animated arc. |
| Dimensions | Bounds of the circular indicator. |
| Main / Indicator styles | Track and moving arc appearance. |
| Visibility | Show during work and hide when the operation finishes. |

## Events and data

An indeterminate Preloader has no progress percentage. Show or hide it through actions or application code as task state changes. Continue LVGL tick/timer processing so the animation can run while work is performed elsewhere.

Use [Events and actions](Events-and-Actions) for behavior and [Variables and bindings](Variables-and-Bindings) for connected application state.

## C example

This standalone example targets the bundled **LVGL 9.6** API. Initialize LVGL and the display/input drivers before calling it with a valid parent; continue processing LVGL ticks and timers. The example inherits the current font and theme.

For an exported screen, use `ui_get_object(screen_index, saved_object_id)` to retrieve the authored control instead of creating a duplicate. Keep application code outside generated files and run UI calls on the LVGL owner thread.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_preloader(lv_obj_t *parent)
{
    lv_obj_t *preloader = lv_spinner_create(parent);
    lv_obj_set_size(preloader, 72, 72);
    lv_spinner_set_anim_duration(preloader, 1000);
    lv_spinner_set_arc_sweep(preloader, 60);
    return preloader;
}
```

## Usage notes

Do not block the LVGL thread while waiting for the operation it represents. Use Bar for measurable progress. A running animation does not start, monitor, or complete the task itself.

See also: [Bar](Widget-Bar), [Events and actions](Events-and-Actions), [Fonts and images](Fonts-and-Images), and [Exporting projects](Exporting-Projects).
