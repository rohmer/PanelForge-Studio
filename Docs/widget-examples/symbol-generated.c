/* Application functions for exported Symbol images and Symbol Buttons. */
#include "ui.h"

bool docs_recolor_symbol(size_t screen_index, int symbol_id)
{
    lv_obj_t *symbol = ui_get_object(screen_index, symbol_id);
    if (!symbol) return false;
    lv_obj_set_style_image_recolor(symbol, lv_color_hex(0x0e928b), LV_PART_MAIN);
    lv_obj_set_style_image_recolor_opa(symbol, LV_OPA_COVER, LV_PART_MAIN);
    return true;
}

#include "ui.h"

bool docs_style_symbol_button(size_t screen_index, int button_id, int symbol_id)
{
    lv_obj_t *button = ui_get_object(screen_index, button_id);
    lv_obj_t *symbol = ui_get_object(screen_index, symbol_id);
    if (!button || !symbol) return false;
    lv_obj_set_style_bg_color(button, lv_color_hex(0x036caa), LV_PART_MAIN);
    lv_obj_set_style_image_recolor(symbol, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_image_recolor_opa(symbol, LV_OPA_COVER, LV_PART_MAIN);
    return true;
}
