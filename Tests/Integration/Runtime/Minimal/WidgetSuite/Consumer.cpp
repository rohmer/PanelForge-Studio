#include <lvgl_pb_esp32.h>
#include <Serialization/ControlWidgets.h>
#include <Serialization/DataWidgets.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#if !LVSERIAL_USE_WEEKLY_SCHEDULE || !LVSERIAL_USE_TELEMETRY_CARD || !LVSERIAL_USE_LIVE_TREND || !LVSERIAL_USE_ALARM_LIST || !LVSERIAL_USE_COUNTDOWN_TIMER || !LVSERIAL_USE_SEARCHABLE_LIST || !LVSERIAL_USE_COLOR_PICKER || !LVSERIAL_USE_RICH_TEXT
#error All eight native composites must be included
#endif
#if LVSERIAL_USE_ADVANCED_KEYBOARD || LVSERIAL_USE_ADVANCED_KEYBOARD_PREDICTION || LVSERIAL_USE_ADVANCED_KEYBOARD_BUILTIN_TRIE || LV_USE_KEYBOARD || LV_USE_IMAGE || LV_USE_CANVAS || LV_USE_CALENDAR || LV_USE_SCALE || LVSERIAL_USE_ADVANCED_SLIDER || LVSERIAL_USE_TIME_PICKER || LVSERIAL_USE_CLOCK
#error A widget suite project must not compile unrelated widget/keyboard/font-model code
#endif
#if !LV_USE_SPAN || !LV_FONT_MONTSERRAT_18 || LV_FONT_MONTSERRAT_24 || LV_FONT_MONTSERRAT_32
#error Rich text must compile its selected built-in font, without unused font sizes
#endif
namespace {
void Check(bool value,const char* message){if(!value)throw std::runtime_error(message);}
void Progress(const char* stage){std::fprintf(stderr,"%s\n",stage);std::fflush(stderr);}
void Flush(lv_display_t* display,const lv_area_t*,uint8_t*){lv_display_flush_ready(display);}
lvgl_settings_result_t Read(void*,const char*,const char* key,lvgl_settings_type_t type,lvgl_settings_value_t* value){if(std::strcmp(key,"duration")||type!=LVGL_SETTINGS_INT64)return LVGL_SETTINGS_ERROR;value->type=type;value->integer_value=20;return LVGL_SETTINGS_OK;}
lvgl_settings_result_t Write(void*,const char*,const char*,const lvgl_settings_value_t*){return LVGL_SETTINGS_OK;}
lvgl_settings_result_t Commit(void*,const char*){return LVGL_SETTINGS_OK;}
const lvgl_settings_provider_t provider={Read,Write,Commit};
}
int main()
{
    try {
        lv_init();auto* display=lv_display_create(800,600);Check(display,"Display allocation failed");
        auto* pixels=std::malloc(800*16*2);Check(pixels,"Buffer allocation failed");lv_display_set_color_format(display,LV_COLOR_FORMAT_RGB565);
        lv_display_set_buffers(display,pixels,nullptr,800*16*2,LV_DISPLAY_RENDER_MODE_PARTIAL);lv_display_set_flush_cb(display,Flush);
        Check(lvgl_pb_embedded_project_count==1,"Missing embedded fixture");const auto& project=lvgl_pb_embedded_projects[0];
        for(unsigned cycle=0;cycle<3;++cycle) {
            Progress("cycle: loading project");lvgl_runtime_t* runtime=nullptr;char error[512]{};
            Check(lvgl_runtime_load_memory_ex(project.data,project.size,nullptr,LVGL_RUNTIME_LAZY_SCREENS,&runtime,error,sizeof error),error);
            Progress("cycle: project loaded");
            auto object=[&](int id){auto* value=lvgl_runtime_object(runtime,0,id);Check(value,"Missing native composite");return value;};
            for(int id=1;id<=7;++id) {
                auto* root=object(id);lv_obj_update_layout(root);auto* first=lv_obj_get_child(root,0);auto* second=lv_obj_get_child(root,1);
                Check(first&&second&&lv_obj_get_y(second)>=lv_obj_get_y(first)+lv_obj_get_height(first),"Generic serialized layout styles overlapped intrinsic controls");
            }
            Progress("cycle: intrinsic layouts verified");
            Check(!std::strcmp(ui_control_schedule_get_schedule(object(1)),"31,480,1080,1"),"Weekly schedule PB state");
            Check(ui_data_trend_get_value(object(3))==2.5,"Trend initial double history");
            lvgl_runtime_value_t value{};value.type=LVGL_RUNTIME_FLOAT;value.real_value=5000000000.25;
            Check(lvgl_runtime_set_variable(runtime,"sensor",&value),"Large Float binding rejected");Check(ui_data_telemetry_get_value(object(2))==value.real_value,"Telemetry truncation");
            value.real_value=3.5;Check(lvgl_runtime_set_variable(runtime,"sample",&value),"Trend variable rejected");
            Check(ui_data_trend_append(object(3),3.5,UINT64_C(5000000002000)),"64-bit sample timestamp rejected");
            const ui_data_alarm_event_t event={400,UINT64_C(5000000003000),1,"New event",true,false};
            Check(ui_data_alarm_append(object(4),&event),"64-bit event timestamp rejected");
            value.type=LVGL_RUNTIME_INTEGER;value.integer_value=30;Check(lvgl_runtime_set_variable(runtime,"selected",&value)&&ui_data_list_get_value(object(6))==30,"Stable list binding");
            value.integer_value=90;Check(!lvgl_runtime_set_variable(runtime,"selected",&value),"Disabled selection accepted");
            value.integer_value=INT64_C(4294901760);Check(lvgl_runtime_set_variable(runtime,"color",&value)&&ui_control_color_get_value(object(7))==UINT32_C(0xffff0000),"ARGB truncated to signed int32");
            value.type=LVGL_RUNTIME_STRING;value.string_value="Updated rich text";Check(lvgl_runtime_set_variable(runtime,"rich",&value)&&!std::strcmp(ui_control_rich_get_text(object(8)),value.string_value),"Rich binding failed");
            Progress("cycle: values verified, loading settings");
            Check(lvgl_runtime_set_settings_provider(runtime,&provider,nullptr),"Settings provider rejected");
            Check(ui_control_countdown_get_duration(object(5))==20&&ui_control_countdown_get_remaining(object(5))==20&&!ui_control_countdown_get_running(object(5)),"Shorter saved duration did not reset timer");
            Check(lvgl_runtime_get_variable(runtime,"remaining",&value)&&value.integer_value==20,"Derived remaining model did not follow persistent duration restore");
            Check(lvgl_runtime_get_variable(runtime,"running",&value)&&!value.boolean_value,"Derived running model drifted");
            Progress("cycle: saved duration verified");
            value.type=LVGL_RUNTIME_BOOLEAN;value.boolean_value=true;Check(lvgl_runtime_set_variable(runtime,"running",&value),"Countdown start rejected");
            value.type=LVGL_RUNTIME_INTEGER;value.integer_value=45;Check(lvgl_runtime_set_variable(runtime,"duration",&value),"Countdown duration change rejected");
            Check(lvgl_runtime_get_variable(runtime,"remaining",&value)&&value.integer_value==45,"Derived remaining did not follow duration");
            Check(lvgl_runtime_get_variable(runtime,"running",&value)&&!value.boolean_value,"Duration change did not pause running model");
            const auto history=lvgl_runtime_history_count(runtime,"remaining");
            value.type=LVGL_RUNTIME_INTEGER;value.integer_value=40000;
            Check(!lvgl_runtime_set_variable(runtime,"duration",&value),"A derived int16 remaining overflow was accepted");
            Check(ui_control_countdown_get_duration(object(5))==45&&ui_control_countdown_get_remaining(object(5))==45&&!ui_control_countdown_get_running(object(5)),"Rejected derived value left partial countdown state");
            Check(lvgl_runtime_get_variable(runtime,"duration",&value)&&value.integer_value==45&&lvgl_runtime_history_count(runtime,"remaining")==history,"Countdown rollback changed model/history");
            Progress("cycle: countdown transaction verified");
            value.type=LVGL_RUNTIME_STRING;value.string_value="127,1200,360,1";Check(lvgl_runtime_set_variable(runtime,"schedule",&value),"Schedule edit rejected");
            value.string_value="Sec";Check(lvgl_runtime_set_variable(runtime,"query",&value),"Query edit rejected");
            Check(ui_data_alarm_acknowledge(object(4),400,true),"Alarm acknowledgement rejected");
            Serialization::ControlWidgets::Apply(object(8),{{"spans",nlohmann::json::array({{{"text","Updated "},{"size",18}},{{"text","rich text"}}})}});
            Progress("cycle: unloading screen");
            Check(lvgl_runtime_show_screen(runtime,1)&&lvgl_runtime_unload_screen(runtime,0),"Could not unload the controls screen");
            Check(!lvgl_runtime_object(runtime,0,1),"Unloaded widget pointer remained live");
            Progress("cycle: reloading screen");
            Check(lvgl_runtime_show_screen(runtime,0),"Could not reconstruct the controls screen");
            Check(!std::strcmp(ui_control_schedule_get_schedule(object(1)),"127,1200,360,1"),"Edited schedule lost after unload");
            Check(ui_data_telemetry_get_value(object(2))==5000000000.25,"Telemetry value lost after unload");
            const auto trend=Serialization::DataWidgets::ToJSON(object(3)).at("liveTrend");bool timestamp=false;
            for(const auto& sample:trend.at("samples"))timestamp|=sample.at("timestamp")==UINT64_C(5000000002000);
            Check(timestamp&&ui_data_trend_get_value(object(3))==3.5,"Trend precise history lost after unload");
            const auto alarms=Serialization::DataWidgets::ToJSON(object(4)).at("alarmList");bool acknowledged=false;
            for(const auto& event:alarms.at("events"))if(event.at("id")==400)acknowledged=event.at("acknowledged").get<bool>();
            Check(acknowledged,"Appended/acknowledged alarm lost after unload");
            Check(ui_control_countdown_get_duration(object(5))==45&&ui_control_countdown_get_remaining(object(5))==45&&!ui_control_countdown_get_running(object(5)),"Paused countdown lost after unload");
            Check(ui_data_list_get_value(object(6))==30&&!std::strcmp(ui_data_list_get_query(object(6)),"Sec"),"Selection/query lost after unload");
            Check(ui_control_color_get_value(object(7))==UINT32_C(0xffff0000),"Color lost after unload");
            ui_control_span_t span{};Check(ui_control_rich_count(object(8))==2&&ui_control_rich_get_span(object(8),0,&span)&&span.size==18,"Rich span fonts/styles lost after unload");
            Check(!std::strcmp(ui_control_rich_get_text(object(8)),"Updated rich text"),"Rich text lost after unload");
            Progress("cycle: rendering");lv_refr_now(display);Progress("cycle: destroying");lvgl_runtime_destroy(runtime);lv_tick_inc(1);lv_timer_handler();Progress("cycle: complete");
        }
        lv_display_delete(display);lv_deinit();std::free(pixels);std::puts("PASS: eight native controls in trimmed SDK, precise data, bindings, settings and repeated cleanup");return 0;
    }catch(const std::exception& error){std::fprintf(stderr,"%s\n",error.what());return 1;}
}
