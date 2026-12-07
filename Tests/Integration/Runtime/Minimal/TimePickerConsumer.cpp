#include <lvgl_pb_esp32.h>
#include <Serialization/AdvancedControls.h>
#include <Serialization/ObjectSerializer.h>
#include <Serialization/Protobuf.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>

#if !LVSERIAL_USE_TIME_PICKER || !LV_USE_ROLLER || !LV_USE_LABEL
#error The time picker profile must include its roller and label primitives
#endif
#if LVSERIAL_USE_CLOCK || LVSERIAL_USE_CLOCK_COMPACT_FONT || LVSERIAL_USE_ADVANCED_KEYBOARD || LVSERIAL_USE_RADIO_GROUP || LVSERIAL_USE_CHECKBOX_BUTTON || LVSERIAL_USE_LABELED_CHECKBOX || LVSERIAL_USE_DATE_PICKER || LVSERIAL_USE_MENU
#error The time picker profile must exclude unrelated composite implementations and optional fonts
#endif
#if LV_USE_BUTTON || LV_USE_FLEX || LV_USE_CALENDAR || LV_USE_KEYBOARD || LV_USE_TEXTAREA || LV_USE_CHART || LV_USE_CANVAS || LV_USE_IMAGE || LV_USE_CHECKBOX || LV_USE_BUTTONMATRIX
#error The time picker profile must not link unrelated widgets or layout engines
#endif

namespace {
void Check(bool condition,const char* message) {if(!condition)throw std::runtime_error(message);}
void Flush(lv_display_t* display,const lv_area_t*,uint8_t*) {lv_display_flush_ready(display);}
void Changed(lv_event_t* event) {++*static_cast<unsigned*>(lv_event_get_user_data(event));}
void Wheel(lv_obj_t* wheel,unsigned value) {
    Check(wheel,"A native time wheel is missing");
    lv_roller_set_selected(wheel,value,LV_ANIM_OFF);
    lv_obj_send_event(wheel,LV_EVENT_VALUE_CHANGED,nullptr);
}
size_t TimerCount() {
    size_t result=0;for(auto* timer=lv_timer_get_next(nullptr);timer;timer=lv_timer_get_next(timer))++result;return result;
}
lv_obj_t* Part(lv_obj_t* picker,const char* name) {return Serialization::AdvancedControls::Part(picker,name);}
void Closed(lv_obj_t* picker) {
    Check(Part(picker,"Display"),"The compact time value display is missing");
    Check(!Part(picker,"Popup")&&!Part(picker,"Hours")&&!Part(picker,"Minutes")&&!Part(picker,"Period"),"A closed compact picker retained wheel allocations");
}
void Open(lv_obj_t* picker) {
    Check(ui_adv_time_open(picker)&&Part(picker,"Popup")&&Part(picker,"Hours")&&Part(picker,"Minutes")&&Part(picker,"Period"),"The compact value did not open its lazy wheel popup");
}
}

int main() {
    try {
        using namespace Serialization;
        lv_init();
        auto* display=lv_display_create(360,260);Check(display,"Display allocation failed");
        lv_display_set_color_format(display,LV_COLOR_FORMAT_RGB565);
        const size_t bytes=360u*16u*2u;auto* pixels=std::malloc(bytes);Check(pixels,"Display buffer allocation failed");
        lv_display_set_buffers(display,pixels,nullptr,bytes,LV_DISPLAY_RENDER_MODE_PARTIAL);
        lv_display_set_flush_cb(display,Flush);
        auto* otherDisplay=lv_display_create(320,240);Check(otherDisplay,"Secondary display allocation failed");
        lv_display_set_color_format(otherDisplay,LV_COLOR_FORMAT_RGB565);
        const size_t otherBytes=320u*16u*2u;auto* otherPixels=std::malloc(otherBytes);Check(otherPixels,"Secondary display buffer allocation failed");
        lv_display_set_buffers(otherDisplay,otherPixels,nullptr,otherBytes,LV_DISPLAY_RENDER_MODE_PARTIAL);
        lv_display_set_flush_cb(otherDisplay,Flush);lv_display_set_default(display);
        const auto types=ObjectSerializer::SupportedTypes();
        Check(std::find(types.begin(),types.end(),"timePicker")!=types.end(),"The minimal registry omitted the time picker");
        for(const auto* unused:{"clock","datePicker","menu","radioGroup","advancedKeyboard"})
            Check(std::find(types.begin(),types.end(),unused)==types.end(),"An unused composite entered the minimal registry");
        Check(lvgl_pb_embedded_project_count==1,"Exactly one time-picker fixture must be embedded");
        const auto& project=lvgl_pb_embedded_projects[0];
        const auto document=Protobuf::Decode(project.data,project.size).data;
        int objectId=-1;size_t count=0;
        for(const auto& record:document.at("obj"))if(record.contains("timePicker")){objectId=record.at("oid").get<int>();++count;}
        Check(count==1,"The minimal fixture must contain one authored time picker");
        lv_timer_handler();const auto baselineTimers=TimerCount();
        auto* top=lv_display_get_layer_top(display);auto* otherTop=lv_display_get_layer_top(otherDisplay);
        const auto baselineOverlays=lv_obj_get_child_count(top),otherBaselineOverlays=lv_obj_get_child_count(otherTop);
        for(unsigned cycle=0;cycle<3;++cycle) {
            lvgl_runtime_t* runtime=nullptr;char error[512]{};
            const bool loaded=cycle==1?lvgl_runtime_load_memory_borrowed_assets(project.data,project.size,nullptr,&runtime,error,sizeof error):
                lvgl_runtime_load_memory(project.data,project.size,nullptr,&runtime,error,sizeof error);
            Check(loaded,error);
            auto* picker=lvgl_runtime_object(runtime,0,objectId);Check(picker,"The runtime did not create the authored time picker");
            Check(AdvancedControls::Type(picker)&&std::strcmp(AdvancedControls::Type(picker),"timePicker")==0,"The minimal picker lost its composite type");
            Closed(picker);
            Check(std::strcmp(ui_adv_time_get_time(picker),"23:45")==0&&ui_adv_time_get_minute_step(picker)==15&&!ui_adv_time_get_use_24_hour(picker),"The embedded time/options were not loaded");
            Check(std::strcmp(ui_adv_time_get_display_text(picker),"11:45 PM")==0,"The compact time does not display 11:45 PM");
            const auto* font=lv_obj_get_style_text_font(picker,LV_PART_MAIN);
            Check(lv_obj_get_style_text_font(Part(picker,"Display"),LV_PART_MAIN)==font,"The compact time display did not inherit its root font");
            unsigned events=0;lv_obj_add_event_cb(picker,Changed,LV_EVENT_VALUE_CHANGED,&events);
            Check(ui_adv_time_set_time(picker,"00:00")&&std::strcmp(ui_adv_time_get_display_text(picker),"12:00 AM")==0,"Midnight does not display 12 AM");
            Check(ui_adv_time_set_time(picker,"12:00")&&std::strcmp(ui_adv_time_get_display_text(picker),"12:00 PM")==0,"Noon does not display 12 PM");
            Check(ui_adv_time_set_options(picker,true,15,false)&&std::strcmp(ui_adv_time_get_display_text(picker),"12:00")==0,"24-hour format did not preserve noon");
            Check(events==0,"Silent public setters emitted user change events");
            Closed(picker);lv_display_set_default(otherDisplay);Open(picker);
            auto* popup=Part(picker,"Popup");
            Check(lv_obj_get_display(popup)==display&&lv_obj_get_parent(popup)==top,"The popup opened on the default display instead of its owner's display");
            Check(lv_obj_get_child_count(top)==baselineOverlays+1&&lv_obj_get_child_count(otherTop)==otherBaselineOverlays,"Opening a time picker allocated an overlay on another display");
            auto* hours=Part(picker,"Hours");auto* minutes=Part(picker,"Minutes");auto* period=Part(picker,"Period");
            Check(lv_obj_is_hidden(period)&&lv_roller_get_selected(hours)==12&&lv_roller_get_selected(minutes)==0,"Lazy wheels did not initialize from the committed time");
            Check(lv_obj_get_style_text_font(popup,LV_PART_MAIN)==font&&lv_obj_get_style_text_font(hours,LV_PART_MAIN)==font&&
                lv_obj_get_style_text_font(hours,LV_PART_SELECTED)==font,"The detached time picker popup did not inherit its owner font");
            Wheel(hours,1);Wheel(minutes,1);
            Check(std::strcmp(ui_adv_time_get_time(picker),"12:00")==0&&std::strcmp(ui_adv_time_get_display_text(picker),"12:00")==0&&events==0,"A draft wheel change reached the committed compact value");
            ui_adv_time_close(picker);Closed(picker);
            Check(std::strcmp(ui_adv_time_get_time(picker),"12:00")==0&&events==0,"Cancel committed or notified a draft time");
            Open(picker);hours=Part(picker,"Hours");minutes=Part(picker,"Minutes");
            Check(lv_roller_get_selected(hours)==12&&lv_roller_get_selected(minutes)==0,"Reopening retained a cancelled draft");
            Wheel(hours,1);Wheel(minutes,1);
            Check(!ui_adv_time_set_time(picker,"13:17")&&!ui_adv_time_set_time(picker,"24:00")&&Part(picker,"Popup"),"Rejected times mutated or dismissed a draft");
            Check(!ui_adv_time_set_options(picker,false,7,false)&&ui_adv_time_get_minute_step(picker)==15&&Part(picker,"Popup"),"An invalid interval changed the options or dismissed a draft");
            Check(ui_adv_time_confirm(picker)&&std::strcmp(ui_adv_time_get_time(picker),"01:15")==0&&events==1,"Done did not commit the selected time exactly once");Closed(picker);
            Open(picker);Check(ui_adv_time_confirm(picker)&&events==1,"Confirming an unchanged time emitted a duplicate event");Closed(picker);
            Check(ui_adv_time_set_options(picker,false,15,false),"Repeated 12-hour switching failed");
            Open(picker);period=Part(picker,"Period");Check(!lv_obj_is_hidden(period),"12-hour format did not restore AM/PM");
            Wheel(period,1);Check(std::strcmp(ui_adv_time_get_time(picker),"01:15")==0&&events==1,"The AM/PM draft bypassed Done");
            Check(ui_adv_time_confirm(picker)&&std::strcmp(ui_adv_time_get_time(picker),"13:15")==0&&events==2,"Done did not commit canonical 24-hour time after AM/PM selection");Closed(picker);
            Check(ui_adv_time_set_options(picker,false,15,true)&&ui_adv_time_get_disabled(picker)&&!ui_adv_time_open(picker),"A disabled compact field opened its popup");Closed(picker);
            Check(ui_adv_time_set_options(picker,true,15,false)&&!ui_adv_time_get_disabled(picker),"The minimal picker could not be re-enabled");
            const auto saved=ObjectSerializer::SerializeObject(picker).at("timePicker");
            Check(saved.at("time")=="13:15"&&saved.at("use24Hour")==true&&saved.at("minuteStep")==15&&saved.at("disabled")==false,"The minimal picker did not save its current value/options");
            Open(picker);Wheel(Part(picker,"Minutes"),2);Check(events==2,"A destruction-time draft emitted an event");
            lv_refr_now(display);lvgl_runtime_destroy(runtime);
            Check(lv_obj_get_child_count(top)==baselineOverlays&&lv_obj_get_child_count(otherTop)==otherBaselineOverlays,"Destroying a runtime with an open picker retained a display overlay");
            Check(TimerCount()==baselineTimers,"Time picker resources left a timer after runtime destruction");
            lv_display_set_default(display);lv_tick_inc(30000);lv_timer_handler();
        }
        lv_display_delete(otherDisplay);std::free(otherPixels);lv_display_delete(display);std::free(pixels);lv_deinit();
        std::puts("PASS: compact roller/label-only time picker, lazy owner-display popup, staged Done/Cancel, embedded Protobuf, midnight/noon, validation, disabled state and repeated popup cleanup");return 0;
    }catch(const std::exception& error){std::fprintf(stderr,"%s\n",error.what());return 1;}
}
