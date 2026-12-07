# Container

[Widget catalog](Widgets) · [Common properties](Widget-Properties)

Container groups related widgets into one parent. Children move with it and use its coordinates, scrolling, and layout rules.

![Native Container widget example](images/widgets/container.png)

*Container rendered with native LVGL controls. Colors, dimensions, and content are editable.*

## Add and configure

1. Add **Widgets > Container** and set its size.
2. Select it in Hierarchy before adding children, or drop existing widgets onto it.
3. Use **Edit > Layout designer...** for Flex/Grid, or keep manual positions.

| Property | Use |
| --- | --- |
| Width / Height | Requested container dimensions. |
| Padding and gaps | Interior spacing and distance between layout items. |
| Flex / Grid | Native automatic placement and sizing rules. |
| Scrolling | Direction, scrollbars, snapping, and motion behavior. |
| Docking | Parent relationship; Undock to screen returns a child to the root. |

## Events and data

A container has no built-in application value. Use its events for deliberate pointer, scroll, or layout handling. Bind the data-bearing child controls rather than treating the group as one numeric or text value.

Use [Events and actions](Events-and-Actions) for behavior and [Variables and bindings](Variables-and-Bindings) for connected application state.

## C example

This standalone example targets the bundled **LVGL 9.6** API. Initialize LVGL and the display/input drivers before calling it with a valid parent; continue processing LVGL ticks and timers. The example inherits the current font and theme.

For an exported screen, use `ui_get_object(screen_index, saved_object_id)` to retrieve the authored control instead of creating a duplicate. Keep application code outside generated files and run UI calls on the LVGL owner thread.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_container(lv_obj_t *parent)
{
    lv_obj_t *container = lv_obj_create(parent);
    lv_obj_set_size(container, 260, 140);
    lv_obj_set_flex_flow(container, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(container, 14, LV_PART_MAIN);
    lv_obj_set_style_pad_row(container, 10, LV_PART_MAIN);
    lv_obj_t *title = lv_label_create(container);
    lv_label_set_text(title, "Display settings");
    lv_obj_t *toggle = lv_switch_create(container);
    lv_obj_set_checked(toggle, true);
    return container;
}
```

## Usage notes

Resizing a parent does not uniformly scale every child or its font. Use percentage dimensions and native layouts when the content should reflow. A parent layout can override a child's manual position.

See also: [Screens and layout](Screens-and-Layout), [Label](Widget-Label), [Fonts and images](Fonts-and-Images), and [Exporting projects](Exporting-Projects).
