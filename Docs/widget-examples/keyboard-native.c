#include <lvgl/lvgl.h>
#include <lv_advanced_keyboard.h>

lv_obj_t *docs_create_native_keyboard(lv_obj_t *parent)
{
    lv_obj_t *field = lv_textarea_create(parent);
    if (!field) return NULL;
    lv_obj_set_size(field, LV_PCT(90), 44);
    lv_obj_align(field, LV_ALIGN_TOP_MID, 0, 16);
    lv_textarea_set_one_line(field, true);
    lv_textarea_set_placeholder_text(field, "Device name");

    lv_obj_t *keyboard = lv_advanced_keyboard_create(parent);
    if (!keyboard) {
        lv_obj_delete(field);
        return NULL;
    }
    lv_obj_set_size(keyboard, LV_PCT(100), 192);
    lv_obj_align(keyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
    if (!lv_advanced_keyboard_bind_textarea(keyboard, field)) {
        lv_obj_delete(keyboard);
        lv_obj_delete(field);
        return NULL;
    }
    return keyboard;
}
