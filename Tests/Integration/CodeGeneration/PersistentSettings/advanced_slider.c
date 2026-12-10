#include "ui.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#define CHECK(value) do { if(!(value)){fprintf(stderr,"Advanced Slider settings check %d: %s (%s)\n",__LINE__,#value,ui_settings_error());return 1;} }while(0)

static unsigned reads,writes,commits;
static int64_t saved_level=20,staged_level;
static double saved_fraction=0.75,saved_delayed=0.5,staged_fraction,staged_delayed;
static bool level_pending,fraction_pending,delayed_pending,bad_fraction;
static lvgl_settings_type_t written_type;
static lvgl_settings_result_t read_setting(void *context,const char *store,const char *key,lvgl_settings_type_t type,lvgl_settings_value_t *value)
{
    (void)context;(void)store;(void)type;++reads;memset(value,0,sizeof *value);
    if(!strcmp(key,"level")){value->type=LVGL_SETTINGS_INT64;value->integer_value=saved_level;}
    else if(!strcmp(key,"fraction")){value->type=LVGL_SETTINGS_DOUBLE;value->real_value=bad_fraction?NAN:saved_fraction;}
    else if(!strcmp(key,"delayed")){value->type=LVGL_SETTINGS_DOUBLE;value->real_value=saved_delayed;}
    else return LVGL_SETTINGS_MISSING;
    return LVGL_SETTINGS_OK;
}
static lvgl_settings_result_t write_setting(void *context,const char *store,const char *key,const lvgl_settings_value_t *value)
{
    (void)context;(void)store;++writes;written_type=value->type;
    if(!strcmp(key,"level")){staged_level=value->integer_value;level_pending=true;}
    else if(!strcmp(key,"fraction")){staged_fraction=value->real_value;fraction_pending=true;}
    else if(!strcmp(key,"delayed")){staged_delayed=value->real_value;delayed_pending=true;}
    else return LVGL_SETTINGS_ERROR;
    return LVGL_SETTINGS_OK;
}
static lvgl_settings_result_t commit_setting(void *context,const char *store)
{
    (void)context;++commits;
    if(!strcmp(store,"nvs")&&level_pending){saved_level=staged_level;level_pending=false;}
    if(!strcmp(store,"fat")){
        if(fraction_pending){saved_fraction=staged_fraction;fraction_pending=false;}
        if(delayed_pending){saved_delayed=staged_delayed;delayed_pending=false;}
    }
    return LVGL_SETTINGS_OK;
}
static const lvgl_settings_provider_t provider={read_setting,write_setting,commit_setting};
static void flush(lv_display_t *display,const lv_area_t *area,uint8_t *pixels)
{(void)area;(void)pixels;lv_display_flush_ready(display);}
static void drag(lv_obj_t *root,int32_t units)
{
    lv_obj_t *track=ui_advanced_part(root,"Slider");
    lv_slider_set_value(track,units,LV_ANIM_OFF);lv_obj_send_event(track,LV_EVENT_VALUE_CHANGED,NULL);
}
static void release(lv_obj_t *root)
{lv_obj_send_event(ui_advanced_part(root,"Slider"),LV_EVENT_RELEASED,NULL);}

int main(void)
{
    unsigned before;
    lv_init();
    static uint8_t pixels[320*16*4];lv_display_t *display=lv_display_create(320,240);CHECK(display);
    lv_display_set_buffers(display,pixels,NULL,sizeof pixels,LV_DISPLAY_RENDER_MODE_PARTIAL);lv_display_set_flush_cb(display,flush);
    CHECK(ui_init());CHECK(ui_settings_pending_count()==0);CHECK(reads==0&&writes==0);
    CHECK(ui_set_settings_provider(&provider,NULL));CHECK(reads==3&&writes==0&&commits==0);
    lv_obj_t *integer=ui_get_object(0,1),*integer_peer=ui_get_object(0,2),*fraction=ui_get_object(0,3),*fraction_peer=ui_get_object(0,4);
    CHECK(integer&&integer_peer&&fraction&&fraction_peer);
    CHECK(ui_variables.v_level==20&&ui_advanced_slider_get_value(integer)==20&&ui_advanced_slider_get_value(integer_peer)==20);
    CHECK(ui_variables.v_fraction==0.75&&ui_advanced_slider_get_value(fraction)==0.75&&ui_advanced_slider_get_value(fraction_peer)==0.75);
    CHECK(ui_variables.v_delayed==0.5&&ui_settings_pending_count()==0);

    drag(integer,30);CHECK(ui_variables.v_level==30&&ui_advanced_slider_get_value(integer_peer)==30);
    CHECK(writes==0&&commits==0&&ui_settings_pending_count()==1);
    release(integer);CHECK(writes==1&&commits==1&&saved_level==30&&written_type==LVGL_SETTINGS_INT64);
    CHECK(ui_settings_pending_count()==0);release(integer);CHECK(writes==1);

    drag(fraction,125);CHECK(ui_variables.v_fraction==1.25&&ui_advanced_slider_get_value(fraction_peer)==1.25);
    CHECK(!strcmp(lv_label_get_text(ui_advanced_part(fraction_peer,"Value")),"1.25"));
    CHECK(writes==1&&commits==1&&ui_settings_pending_count()==1);
    release(fraction);CHECK(writes==2&&commits==2&&saved_fraction==1.25&&written_type==LVGL_SETTINGS_DOUBLE);
    CHECK(!ui_set_v_fraction(1.1)&&ui_variables.v_fraction==1.25&&ui_settings_pending_count()==0);
    before=writes;saved_fraction=0.25;CHECK(ui_refresh_settings());
    CHECK(ui_variables.v_fraction==0.25&&ui_advanced_slider_get_value(fraction_peer)==0.25&&writes==before);
    CHECK(ui_settings_pending_count()==0);

    CHECK(ui_set_v_delayed(0.75));lv_tick_inc(300);lv_timer_handler();CHECK(writes==before);
    CHECK(ui_set_v_delayed(1.0));lv_tick_inc(300);lv_timer_handler();CHECK(writes==before);
    lv_tick_inc(251);lv_timer_handler();
    CHECK(writes==before+1&&written_type==LVGL_SETTINGS_DOUBLE&&saved_delayed==1.0&&ui_settings_pending_count()==0);

    bad_fraction=true;CHECK(!ui_refresh_settings());CHECK(ui_variables.v_fraction==0.25);
    CHECK(ui_set_v_fraction(0.75));before=writes;CHECK(!ui_commit_settings());CHECK(writes==before);
    bad_fraction=false;CHECK(ui_refresh_settings());CHECK(ui_variables.v_fraction==0.75);
    CHECK(ui_commit_settings());CHECK(writes==before+1&&saved_fraction==0.75);
    before=writes;ui_deinit();CHECK(ui_init());CHECK(ui_set_settings_provider(&provider,NULL));
    CHECK(ui_variables.v_fraction==0.75&&ui_variables.v_level==30&&ui_variables.v_delayed==1.0);
    CHECK(writes==before&&ui_settings_pending_count()==0);ui_deinit();
    puts("Generated Advanced Slider settings: integer/double restore, shared peers, release saves, debounce and validation passed");
    return 0;
}
