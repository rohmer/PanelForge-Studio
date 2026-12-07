/* Standalone LVGL 9.6 examples used by the widget reference pages.
 * Initialize LVGL/display first; call on the LVGL owner thread.
 * These create demonstration controls, not replacements for generated UI code.
 */
#include <lvgl/lvgl.h>
#include <string.h>

lv_obj_t *docs_create_button_matrix(lv_obj_t *parent)
{
    static const char *const map[] = {"Low", "Medium", "High", ""};
    lv_obj_t *matrix = lv_buttonmatrix_create(parent);
    lv_obj_set_size(matrix, 280, 60);
    lv_buttonmatrix_set_map(matrix, map);
    lv_buttonmatrix_set_button_ctrl_all(matrix, LV_BUTTONMATRIX_CTRL_CHECKABLE);
    lv_buttonmatrix_set_one_checked(matrix, true);
    lv_buttonmatrix_set_button_ctrl(matrix, 1, LV_BUTTONMATRIX_CTRL_CHECKED);
    return matrix;
}

lv_obj_t *docs_create_calendar(lv_obj_t *parent)
{
    static lv_calendar_date_t highlights[] = {{2026, 12, 7}, {2026, 12, 14}};
    lv_obj_t *calendar = lv_calendar_create(parent);
    lv_obj_set_size(calendar, 300, 260);
    lv_calendar_set_today_date(calendar, 2026, 12, 7);
    lv_calendar_set_month_shown(calendar, 2026, 12);
    lv_calendar_set_highlighted_dates(calendar, highlights, 2);
    lv_calendar_header_arrow_create(calendar);
    return calendar;
}

lv_obj_t *docs_create_canvas(lv_obj_t *parent)
{
    /* One demo instance: the backing storage must outlive the canvas. */
    static uint32_t pixels[160 * 80];
    lv_obj_t *canvas = lv_canvas_create(parent);
    lv_canvas_set_buffer(canvas, pixels, 160, 80, LV_COLOR_FORMAT_ARGB8888);
    lv_canvas_fill_bg(canvas, lv_color_hex(0x164e63), LV_OPA_COVER);
    for (int32_t x = 10; x < 150; ++x)
        lv_canvas_set_px(canvas, x, 40, lv_color_hex(0x67e8f9), LV_OPA_COVER);
    return canvas;
}

lv_obj_t *docs_create_chart(lv_obj_t *parent)
{
    static const int32_t values[] = {18, 42, 30, 75, 60};
    lv_obj_t *chart = lv_chart_create(parent);
    lv_obj_set_size(chart, 280, 160);
    lv_chart_set_type(chart, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(chart, 5);
    lv_chart_set_axis_range(chart, LV_CHART_AXIS_PRIMARY_Y, 0, 100);
    lv_chart_series_t *series = lv_chart_add_series(
        chart, lv_color_hex(0x0284c7), LV_CHART_AXIS_PRIMARY_Y);
    lv_chart_set_series_values(chart, series, values, 5);
    return chart;
}

lv_obj_t *docs_create_gauge(lv_obj_t *parent)
{
    lv_obj_t *scale = lv_scale_create(parent);
    lv_obj_set_size(scale, 180, 180);
    lv_scale_set_mode(scale, LV_SCALE_MODE_ROUND_INNER);
    lv_scale_set_range(scale, 0, 100);
    lv_scale_set_total_tick_count(scale, 21);
    lv_scale_set_major_tick_every(scale, 5);
    lv_scale_set_angle_range(scale, 270);
    lv_scale_set_rotation(scale, 135);
    lv_obj_t *needle = lv_line_create(scale);
    lv_obj_set_style_line_width(needle, 3, LV_PART_MAIN);
    lv_obj_set_style_line_color(needle, lv_color_hex(0x0284c7), LV_PART_MAIN);
    lv_scale_set_line_needle_value(scale, needle, 65, 50);
    return scale;
}

lv_obj_t *docs_create_image_button(lv_obj_t *parent,
                                  const lv_image_dsc_t *released,
                                  const lv_image_dsc_t *pressed)
{
    lv_obj_t *button = lv_imagebutton_create(parent);
    lv_obj_set_size(button, 140, 44);
    lv_imagebutton_set_src(button, LV_IMAGEBUTTON_STATE_RELEASED,
                           NULL, released, NULL);
    lv_imagebutton_set_src(button, LV_IMAGEBUTTON_STATE_PRESSED,
                           NULL, pressed, NULL);
    return button;
}

lv_obj_t *docs_create_keyboard(lv_obj_t *parent, lv_obj_t *textarea)
{
    lv_obj_t *keyboard = lv_keyboard_create(parent);
    lv_obj_set_size(keyboard, 320, 180);
    lv_keyboard_set_mode(keyboard, LV_KEYBOARD_MODE_TEXT_LOWER);
    lv_keyboard_set_popovers(keyboard, true);
    lv_keyboard_set_textarea(keyboard, textarea);
    return keyboard;
}

lv_obj_t *docs_create_line_meter(lv_obj_t *parent)
{
    lv_obj_t *scale = lv_scale_create(parent);
    lv_obj_set_size(scale, 180, 180);
    lv_scale_set_mode(scale, LV_SCALE_MODE_ROUND_INNER);
    lv_scale_set_range(scale, 0, 100);
    lv_scale_set_total_tick_count(scale, 21);
    lv_scale_set_major_tick_every(scale, 5);
    lv_scale_set_label_show(scale, true);
    lv_scale_set_angle_range(scale, 270);
    lv_scale_set_rotation(scale, 135);
    return scale;
}

lv_obj_t *docs_create_page(lv_obj_t *parent)
{
    lv_obj_t *page = lv_obj_create(parent);
    lv_obj_set_size(page, 260, 140);
    lv_obj_set_scroll_dir(page, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(page, LV_SCROLLBAR_MODE_AUTO);
    lv_obj_set_flex_flow(page, LV_FLEX_FLOW_COLUMN);
    for (unsigned row = 1; row <= 6; ++row) {
        lv_obj_t *label = lv_label_create(page);
        lv_label_set_text_fmt(label, "Settings row %u", row);
    }
    return page;
}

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

lv_obj_t *docs_create_tabview(lv_obj_t *parent)
{
    lv_obj_t *tabs = lv_tabview_create(parent);
    lv_obj_set_size(tabs, 300, 180);
    lv_tabview_set_tab_bar_position(tabs, LV_DIR_TOP);
    lv_tabview_set_tab_bar_size(tabs, 38);
    lv_obj_t *overview = lv_tabview_add_tab(tabs, "Overview");
    lv_tabview_add_tab(tabs, "Settings");
    lv_obj_t *label = lv_label_create(overview);
    lv_label_set_text(label, "System ready");
    lv_obj_center(label);
    lv_tabview_set_active(tabs, 0, LV_ANIM_OFF);
    return tabs;
}

lv_obj_t *docs_create_tile_view(lv_obj_t *parent)
{
    lv_obj_t *view = lv_tileview_create(parent);
    lv_obj_set_size(view, 300, 180);
    lv_obj_t *first = lv_tileview_add_tile(view, 0, 0, LV_DIR_RIGHT);
    lv_obj_t *second = lv_tileview_add_tile(view, 1, 0, LV_DIR_LEFT);
    lv_obj_t *label = lv_label_create(first);
    lv_label_set_text(label, "Swipe to Settings");
    lv_obj_center(label);
    label = lv_label_create(second);
    lv_label_set_text(label, "Settings");
    lv_obj_center(label);
    lv_tileview_set_tile(view, first, LV_ANIM_OFF);
    return view;
}

lv_obj_t *docs_create_barcode(lv_obj_t *parent)
{
    lv_obj_t *barcode = lv_barcode_create(parent);
    lv_barcode_set_encoding(barcode, LV_BARCODE_ENCODING_CODE128_RAW);
    lv_barcode_set_scale(barcode, 2);
    lv_barcode_set_dark_color(barcode, lv_color_black());
    lv_barcode_set_light_color(barcode, lv_color_white());
    lv_obj_set_height(barcode, 80);
    if (lv_barcode_update(barcode, "12345678") != LV_RESULT_OK) {
        lv_obj_delete(barcode);
        return NULL;
    }
    return barcode;
}

lv_obj_t *docs_create_qr_code(lv_obj_t *parent)
{
    static const char payload[] = "https://github.com/rohmer/PanelForge-Studio";
    lv_obj_t *code = lv_qrcode_create(parent);
    lv_qrcode_set_size(code, 180);
    lv_qrcode_set_dark_color(code, lv_color_black());
    lv_qrcode_set_light_color(code, lv_color_white());
    lv_qrcode_set_quiet_zone(code, true);
    if (lv_qrcode_update(code, payload, sizeof payload - 1) != LV_RESULT_OK) {
        lv_obj_delete(code);
        return NULL;
    }
    return code;
}

lv_obj_t *docs_create_message_box(lv_obj_t *parent)
{
    lv_obj_t *message = lv_msgbox_create(parent);
    lv_obj_set_width(message, 280);
    lv_msgbox_add_title(message, "Apply settings?");
    lv_msgbox_add_text(message, "Your changes will take effect immediately.");
    lv_msgbox_add_footer_button(message, "Apply");
    lv_msgbox_add_footer_button(message, "Cancel");
    lv_msgbox_add_close_button(message);
    return message;
}

lv_obj_t *docs_create_window(lv_obj_t *parent)
{
    /* Mirrors the editor's header/content composition, not lv_win_class. */
    lv_obj_t *window = lv_obj_create(parent);
    lv_obj_set_size(window, 300, 180);
    lv_obj_set_flex_flow(window, LV_FLEX_FLOW_COLUMN);
    lv_obj_t *header = lv_obj_create(window);
    lv_obj_set_size(header, LV_PCT(100), 38);
    lv_obj_t *title = lv_label_create(header);
    lv_label_set_text(title, "Device status");
    lv_obj_center(title);
    lv_obj_t *content = lv_obj_create(window);
    lv_obj_set_width(content, LV_PCT(100));
    lv_obj_set_flex_grow(content, 1);
    lv_obj_t *label = lv_label_create(content);
    lv_label_set_text(label, "Connected");
    return window;
}
