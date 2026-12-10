#include "ui.h"
#include "advanced_keyboard/include/lv_advanced_keyboard.h"
#include <stdio.h>
#include <string.h>

#define CHECK(x) do {if(!(x)){fprintf(stderr,"Numeric Text Box failed at line %d: %s\n",__LINE__,#x);return 1;}}while(0)
static unsigned setting_writes,setting_commits;
static double saved_fraction;
static lvgl_settings_result_t read_setting(void *context,const char *store,const char *key,lvgl_settings_type_t type,lvgl_settings_value_t *value)
{(void)context;(void)store;(void)key;(void)type;(void)value;return LVGL_SETTINGS_MISSING;}
static lvgl_settings_result_t write_setting(void *context,const char *store,const char *key,const lvgl_settings_value_t *value)
{(void)context;(void)store;if(strcmp(key,"fraction")||value->type!=LVGL_SETTINGS_DOUBLE)return LVGL_SETTINGS_ERROR;++setting_writes;saved_fraction=value->real_value;return LVGL_SETTINGS_OK;}
static lvgl_settings_result_t commit_setting(void *context,const char *store)
{(void)context;(void)store;++setting_commits;return LVGL_SETTINGS_OK;}
static const lvgl_settings_provider_t settings_provider={read_setting,write_setting,commit_setting};
int main(void)
{
    lv_display_t *display;
    lv_obj_t *keyboard,*integer,*floating,*ordinary,*peer;
    double value;
    lv_init();display=lv_display_create(480,320);
    CHECK(ui_init());
    CHECK(ui_set_settings_provider(&settings_provider,NULL));
    keyboard=ui_get_object(0,0);integer=ui_get_object(0,1);floating=ui_get_object(0,2);
    ordinary=ui_get_object(0,3);peer=ui_get_object(0,4);
    CHECK(lv_advanced_keyboard_is_instance(keyboard));
#if NUMERIC_TEXTBOX_LEGACY_KEYBOARD
    /* set_textarea retains the legacy explicit target as a bound textarea. */
    CHECK(lv_advanced_keyboard_bound_textarea_count(keyboard)==4);
    CHECK(lv_advanced_keyboard_get_textarea(keyboard)==ordinary);
    lv_advanced_keyboard_close(keyboard);
#else
    CHECK(lv_advanced_keyboard_bound_textarea_count(keyboard)==3);
#endif
    CHECK(lv_obj_is_hidden(keyboard));
    lv_obj_send_event(ordinary,LV_EVENT_FOCUSED,NULL);
#if NUMERIC_TEXTBOX_LEGACY_KEYBOARD
    CHECK(lv_advanced_keyboard_get_textarea(keyboard)==ordinary);CHECK(!lv_obj_is_hidden(keyboard));
    lv_advanced_keyboard_close(keyboard);
#endif
    CHECK(lv_obj_is_hidden(keyboard));
    lv_obj_send_event(integer,LV_EVENT_FOCUSED,NULL);
    CHECK(lv_advanced_keyboard_get_textarea(keyboard)==integer);CHECK(!lv_obj_is_hidden(keyboard));
    CHECK(lv_advanced_keyboard_get_textarea_input_mode(integer)==LV_ADVANCED_KEYBOARD_INPUT_INTEGER);
    CHECK(lv_advanced_keyboard_get_textarea_input_mode(floating)==LV_ADVANCED_KEYBOARD_INPUT_FLOAT);
    lv_textarea_set_text(integer,"-");
    CHECK(strcmp(lv_textarea_get_text(integer),"-")==0);CHECK(ui_variables.v_count==-2);
    lv_obj_send_event(integer,LV_EVENT_READY,NULL);
    CHECK(strcmp(lv_textarea_get_text(integer),"-2")==0);CHECK(ui_variables.v_count==-2);
    lv_textarea_set_text(integer,"-8");lv_obj_send_event(integer,LV_EVENT_READY,NULL);
    CHECK(ui_variables.v_count==-8);
    lv_textarea_set_text(integer,"99");lv_obj_send_event(integer,LV_EVENT_READY,NULL);
    CHECK(ui_variables.v_count==-8);CHECK(strcmp(lv_textarea_get_text(integer),"-8")==0);
    CHECK(!ui_set_v_count(11));CHECK(ui_variables.v_count==-8);
    CHECK(!ui_set_v_fraction(-3));CHECK(ui_variables.v_fraction==0.25);
    CHECK(ui_set_v_fraction(5000000000.25));
    CHECK(lv_advanced_keyboard_get_textarea_numeric_value(floating,&value));CHECK(value==5000000000.25);
    lv_obj_send_event(floating,LV_EVENT_FOCUSED,NULL);
    CHECK(lv_advanced_keyboard_get_textarea(keyboard)==floating);
    lv_textarea_set_text(floating,"-1.75");CHECK(setting_writes==0);
    lv_advanced_keyboard_close(keyboard);
    CHECK(ui_variables.v_fraction==-1.75);
    CHECK(setting_writes==1&&setting_commits==1&&saved_fraction==-1.75&&ui_settings_pending_count()==0);
    CHECK(lv_advanced_keyboard_get_textarea_numeric_value(peer,&value));CHECK(value==-1.75);
    lv_textarea_set_text(floating,"-.");CHECK(strcmp(lv_textarea_get_text(floating),"-.")==0);
    lv_obj_send_event(floating,LV_EVENT_DEFOCUSED,NULL);
    CHECK(ui_variables.v_fraction==-1.75);CHECK(strcmp(lv_textarea_get_text(floating),"-1.75")==0);
    ui_deinit();CHECK(ui_get_object(0,1)==NULL);
    CHECK(ui_init());ui_deinit();
    lv_display_delete(display);lv_deinit();
    puts("Generated Numeric Text Box C passed");return 0;
}
