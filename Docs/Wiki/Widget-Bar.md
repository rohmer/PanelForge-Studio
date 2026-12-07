# Bar

[Widget catalog](Widgets) · [Common properties](Widget-Properties)

Bar displays progress or another value within a known range. It is a display control rather than a thumb-driven input.

![Native Bar widget example](images/widgets/bar.png)

*Bar rendered with native LVGL controls. Colors, dimensions, and content are editable.*

## Add and configure

1. Add **Widgets > Bar**.
2. Set Minimum, Maximum, and Value.
3. Choose its orientation and mode; configure a range start only for Range mode.

| Property | Use |
| --- | --- |
| Range and Value | Bounds and initial progress. |
| Mode | Normal, Symmetrical, or Range presentation. |
| Range start value | Second endpoint used by Range mode. |
| Orientation | Automatic, horizontal, or vertical where supported by the export target. |
| Animation time | Value transition duration; firmware continues processing LVGL timers. |

## Events and data

Drive Value from an Integer variable or application updates. Ordinary Bar values are display properties, so use **Display variable** rather than expecting user drag input. `lv_bar_get_value(bar)` reads the current value.

Use [Events and actions](Events-and-Actions) for behavior and [Variables and bindings](Variables-and-Bindings) for connected application state.

## C example

This standalone example targets the bundled **LVGL 9.6** API. Initialize LVGL and the display/input drivers before calling it with a valid parent; continue processing LVGL ticks and timers. The example inherits the current font and theme.

For an exported screen, use `ui_get_object(screen_index, saved_object_id)` to retrieve the authored control instead of creating a duplicate. Keep application code outside generated files and run UI calls on the LVGL owner thread.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_bar(lv_obj_t *parent)
{
    lv_obj_t *bar = lv_bar_create(parent);
    lv_obj_set_size(bar, 240, 24);
    lv_bar_set_range(bar, 0, 100);
    lv_bar_set_value(bar, 65, LV_ANIM_OFF);
    return bar;
}
```

## Usage notes

Use determinate progress only when the application can measure completion. For an operation with no known percentage, use Preloader. Visual animation does not advance the underlying application task.

See also: [Preloader](Widget-Preloader), [Slider](Widget-Slider), [Fonts and images](Fonts-and-Images), and [Exporting projects](Exporting-Projects).
