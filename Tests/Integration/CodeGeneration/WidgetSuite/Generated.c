#include "ui.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(value,message) do{if(!(value)){fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,message);return 1;}}while(0)
static void flush(lv_display_t* display,const lv_area_t* area,uint8_t* bytes){(void)area;(void)bytes;lv_display_flush_ready(display);}
static lvgl_settings_result_t read_setting(void* context,const char* store,const char* key,lvgl_settings_type_t type,lvgl_settings_value_t* value)
{(void)context;(void)store;if(strcmp(key,"duration")||type!=LVGL_SETTINGS_INT64)return LVGL_SETTINGS_ERROR;value->type=type;value->integer_value=20;return LVGL_SETTINGS_OK;}
static lvgl_settings_result_t write_setting(void* context,const char* store,const char* key,const lvgl_settings_value_t* value){(void)context;(void)store;(void)key;(void)value;return LVGL_SETTINGS_OK;}
static lvgl_settings_result_t commit_setting(void* context,const char* store){(void)context;(void)store;return LVGL_SETTINGS_OK;}
static const lvgl_settings_provider_t provider={read_setting,write_setting,commit_setting};
int main(void)
{
    lv_init();lv_display_t* display=lv_display_create(800,600);CHECK(display,"display");
    void* pixels=malloc(800*16*4);CHECK(pixels,"pixels");lv_display_set_buffers(display,pixels,NULL,800*16*4,LV_DISPLAY_RENDER_MODE_PARTIAL);lv_display_set_flush_cb(display,flush);
    for(unsigned cycle=0;cycle<3;++cycle) {
        CHECK(ui_init(),"generated C init");
        lv_obj_t* schedule=ui_get_object(0,1);lv_obj_t* sensor=ui_get_object(0,2);lv_obj_t* trend=ui_get_object(0,3);
        lv_obj_t* alarms=ui_get_object(0,4);lv_obj_t* timer=ui_get_object(0,5);lv_obj_t* list=ui_get_object(0,6);lv_obj_t* color=ui_get_object(0,7);lv_obj_t* rich=ui_get_object(0,8);
        CHECK(schedule&&sensor&&trend&&alarms&&timer&&list&&color&&rich,"all eight controls exported");
        for(int id=1;id<=7;++id) {
            lv_obj_t* root=ui_get_object(0,id);lv_obj_update_layout(root);
            lv_obj_t* first=lv_obj_get_child(root,0);lv_obj_t* second=lv_obj_get_child(root,1);
            CHECK(first&&second&&lv_obj_get_y(second)>=lv_obj_get_y(first)+lv_obj_get_height(first),"Serialized generic styles overlapped intrinsic controls");
        }
        CHECK(!strcmp(ui_weekly_schedule_get_schedule(schedule),"31,480,1080,1"),"schedule state");
        CHECK(ui_set_v_schedule("127,1200,360,1")&&!strcmp(ui_weekly_schedule_get_schedule(schedule),"127,1200,360,1"),"overnight schedule binding");
        CHECK(!ui_set_v_schedule("127,1440,360,1"),"invalid schedule rejected");
        CHECK(ui_set_v_sensor(5000000000.25)&&ui_telemetry_card_get_value(sensor)==5000000000.25,"double telemetry must not truncate to int32");
        CHECK(ui_set_v_sample(-5000000000.125)&&ui_live_trend_get_value(trend)==-5000000000.125,"double trend binding");
        CHECK(ui_live_trend_append(trend,9.25,UINT64_C(5000000002000)),"64-bit sample timestamp");
        CHECK(!ui_set_v_history(61)&&ui_set_v_history(900),"history window constraints");
        CHECK(ui_alarm_list_append(alarms,400,UINT64_C(5000000003000),1,"Pressure warning",true,false),"64-bit alarm timestamp");
        CHECK(ui_set_v_alarm(400)&&ui_alarm_list_get_selected(alarms)==400,"stable alarm ID binding");
        CHECK(ui_alarm_list_acknowledge(alarms,400,true),"alarm acknowledgement");
        CHECK(ui_set_v_selected(30)&&ui_searchable_list_get_selected_id(list)==30&&!ui_set_v_selected(90),"enabled stable list IDs");
        CHECK(ui_set_v_query("Sec")&&!strcmp(ui_searchable_list_get_query(list),"Sec"),"live search query");
        CHECK(ui_set_v_color(INT64_C(4294901760))&&ui_color_picker_get_value(color)==UINT32_C(0xffff0000),"full unsigned ARGB binding");
        CHECK(!ui_set_v_color(0x00ff0000),"hidden alpha cannot drift from bound ARGB");
        CHECK(ui_set_v_rich("Updated rich document")&&!strcmp(ui_rich_text_get_text(rich),"Updated rich document"),"rich whole-text binding");
        int64_t remaining=300;bool running=false;
        CHECK(ui_bind_v_remaining(&remaining)&&ui_bind_v_running(&running),"dependent application storage");
        CHECK(ui_set_v_running(true)&&running,"start countdown");
        CHECK(ui_set_v_duration(40)&&remaining==40&&!running&&ui_variables.v_remaining==40&&!ui_variables.v_running,"duration synchronizes derived model/external storage");
        CHECK(ui_set_settings_provider(&provider,NULL)&&ui_commit_settings()&&ui_refresh_settings(),"persistent duration restored after committing the pending edit");
        CHECK(ui_countdown_get_duration(timer)==20&&remaining==20&&!running&&ui_variables.v_remaining==20,"saved shorter duration resets and synchronizes remaining");
        CHECK(ui_history_v_remaining_count()>0&&ui_history_v_running_count()>0,"derived histories recorded");
        lv_refr_now(display);ui_deinit();lv_tick_inc(1);lv_timer_handler();
    }
    lv_display_delete(display);lv_deinit();free(pixels);puts("PASS: eight native controls exported as C11, precise values, bindings and countdown transactions");return 0;
}
