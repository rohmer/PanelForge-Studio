# Table

Table shows rows and columns of cell values in a compact native grid. Use it for sensor readings, configuration summaries, or simple records without creating a widget for every cell.

![Native Table example rendered with LVGL](images/widgets/table.png)

*A native rendering of Table. The reference image demonstrates the control; its content and styling are editable in your project.*

## Add and configure

1. Select the intended parent in the Hierarchy.
2. Open **Tool Tray > Advanced Widgets** and add **Table**.
3. Set the object name, dimensions, and the settings below in Properties.
4. Use **Run (F6)** to test interaction; Design mode selects and edits the object.

| Property | Purpose |
| --- | --- |
| Columns | Count and widths. |
| Rows / cells | Text values and cell control flags. |
| Selection | Selected row/cell where exposed. |
| Styles | Main and item/cell styles, borders and spacing. |

Shared geometry, fonts, styles, states, and event controls are described in [Widget properties](Widget-Properties). Keep a suitable touch target and test the intended display resolution.

## Events and data

Use Value changed for native cell selection and query `lv_table_get_selected_cell()`. Cell text is not a Text area; a Table does not provide spreadsheet editing, formulas, sorting, or an automatic database connection.

Use [Events and actions](Events-and-Actions) for authored behavior and [Variables and bindings](Variables-and-Bindings) for shared application state. Native setters do not automatically become project-variable updates.

## C example

This standalone **LVGL 9.6** example creates a new control. Initialize LVGL and its display first, then call it with a valid parent. It illustrates the native API; normal editor exports already create the authored widget.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_table(lv_obj_t *parent)
{
    lv_obj_t *table = lv_table_create(parent);
    lv_table_set_row_count(table, 3);
    lv_table_set_column_count(table, 2);
    lv_table_set_column_width(table, 0, 150);
    lv_table_set_column_width(table, 1, 100);
    lv_table_set_cell_value(table, 0, 0, "Sensor");
    lv_table_set_cell_value(table, 0, 1, "Value");
    lv_table_set_cell_value(table, 1, 0, "Temperature");
    lv_table_set_cell_value(table, 1, 1, "21.5 C");
    lv_table_set_cell_value(table, 2, 0, "Humidity");
    lv_table_set_cell_value(table, 2, 1, "62%");
    return table;
}
```

Run UI calls on the LVGL owner thread. Keep application code outside the generated folder so re-exporting can replace generated files safely.

## Integration notes

The example writes copied text into three rows. Larger row/column counts increase cell storage and redraw work. For rich interactive rows, a scrollable container with normal controls can be more appropriate.

Enable the named widget and its dependencies in `lv_conf.h`. Earlier LVGL targets can use different APIs; export preflight is authoritative for a PanelForge project.

See [Exporting projects](Exporting-Projects) and [Runtime libraries](Runtime-Libraries) for delivery formats, resource lifetimes, and runtime integration.

## Related

- [Widget catalog](Widgets)
- [Page](Widget-Page)
- [Fonts and images](Fonts-and-Images)
