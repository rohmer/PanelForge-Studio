# Line

[Widget catalog](Widgets) · [Common properties](Widget-Properties)

Line draws a polyline through an ordered list of points. Use it for separators, simple diagrams, and custom outlines.

![Native Line widget example](images/widgets/line.png)

*Line rendered with native LVGL controls. Colors, dimensions, and content are editable.*

## Add and configure

1. Add **Widgets > Line**.
2. Edit the point list or drag the selected Line's individual point handles.
3. Set line width, color, rounding, and optional inverted Y direction.

| Property | Use |
| --- | --- |
| Points | Ordered X/Y pairs; the editor keeps at least two. |
| Add / Remove / Reorder | Edit the polyline structure. |
| Invert Y | Change the vertical direction used for points. |
| Line style | Width, color, opacity, rounded ends, and related line appearance. |
| Bounds and resize | Resize the line or edit individual coordinates. |

## Events and data

Line has no built-in data value or selection model. Enable pointer input for deliberate hit interaction, or use it as a decorative child. For a changing data series with axes and history, use Chart instead.

Use [Events and actions](Events-and-Actions) for behavior and [Variables and bindings](Variables-and-Bindings) for connected application state.

## C example

This standalone example targets the bundled **LVGL 9.6** API. Initialize LVGL and the display/input drivers before calling it with a valid parent; continue processing LVGL ticks and timers. The example inherits the current font and theme.

For an exported screen, use `ui_get_object(screen_index, saved_object_id)` to retrieve the authored control instead of creating a duplicate. Keep application code outside generated files and run UI calls on the LVGL owner thread.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_line(lv_obj_t *parent)
{
    static const lv_point_precise_t points[] = {
        { 0, 60 }, { 60, 20 }, { 120, 45 }, { 180, 0 }
    };
    lv_obj_t *line = lv_line_create(parent);
    lv_line_set_points(line, points, 4);
    lv_obj_set_style_line_width(line, 4, LV_PART_MAIN);
    lv_obj_set_style_line_color(line, lv_color_hex(0x036caa), LV_PART_MAIN);
    lv_obj_set_style_line_rounded(line, true, LV_PART_MAIN);
    return line;
}
```

## Usage notes

Native `lv_line_set_points()` retains the supplied point array; the example uses static storage. Keep it valid for the object lifetime. Pixel coordinates and percentages have different authoring semantics; canvas handle edits use pixels.

See also: [Screens and layout](Screens-and-Layout), [Widget properties](Widget-Properties), [Fonts and images](Fonts-and-Images), and [Exporting projects](Exporting-Projects).
