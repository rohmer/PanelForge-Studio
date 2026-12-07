/* Generated-UI examples require the authored controls/variables described in each page. */
#include "ui.h"

bool docs_select_radio_mode(int saved_object_id)
{
    lv_obj_t *group = ui_get_object(0, saved_object_id);
    /* Authored options: Off (0), Eco (1), Boost (2). */
    return group && ui_advanced_set_selected(group, 1);
}

bool docs_enable_notifications(int saved_object_id)
{
    lv_obj_t *checkbox = ui_get_object(0, saved_object_id);
    return checkbox && ui_advanced_set_checked(checkbox, true);
}

bool docs_accept_terms(int saved_object_id)
{
    lv_obj_t *choice = ui_get_object(0, saved_object_id);
    return choice && ui_advanced_set_checked(choice, true);
}

bool docs_set_booking_date(int saved_object_id)
{
    lv_obj_t *picker = ui_get_object(0, saved_object_id);
    /* The date must fall within the bounds authored in Properties. */
    return picker && ui_advanced_set_date(picker, "2026-12-14");
}

bool docs_select_display_menu(int saved_object_id)
{
    lv_obj_t *menu = ui_get_object(0, saved_object_id);
    /* Authored item ID 2 is an enabled leaf named Display. */
    return menu && ui_advanced_set_selected(menu, 2);
}

bool docs_show_clock_and_date(int saved_object_id)
{
    lv_obj_t *clock = ui_get_object(0, saved_object_id);
    if (!clock || !ui_clock_set_format(clock, true, true)) return false;
    return ui_clock_refresh(clock);
}

bool docs_set_quantity(int32_t value)
{
    /* Authored variable: quantity, Integer/int32_t, bound to Value spinner Value. */
    return ui_set_v_quantity(value);
}

bool docs_select_layer(uint32_t node_id)
{
    /* Authored variable: selected_layer, Integer/uint32_t, bound to Selected. */
    return ui_set_v_selected_layer(node_id);
}

bool docs_set_float_slider(int saved_object_id)
{
    lv_obj_t *slider = ui_get_object(0, saved_object_id);
    if (!slider) return false;
    return ui_advanced_slider_configure_number(
        slider, 0.0, 100.0, 0.25, 25.5, 2, false, true);
}

bool docs_configure_time_picker(int saved_object_id)
{
    lv_obj_t *picker = ui_get_object(0, saved_object_id);
    if (!picker || !ui_time_picker_set_options(picker, true, 1, false))
        return false;
    if (!ui_time_picker_set_time(picker, "09:30")) return false;
    return ui_time_picker_set_options(picker, false, 15, false);
}
