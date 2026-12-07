#include <lvgl_pb_esp32.h>
#include <Serialization/AdvancedControls.h>
#include <Serialization/ObjectSerializer.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <limits>
#include <string>
#include <stdexcept>

#if !LVSERIAL_USE_ADVANCED_SLIDER || !LV_USE_SLIDER || !LV_USE_BAR || !LV_USE_LABEL
#error Advanced Slider needs its slider, bar and label primitives
#endif
#if LVSERIAL_USE_CLOCK || LVSERIAL_USE_CLOCK_COMPACT_FONT || LVSERIAL_USE_TIME_PICKER || LVSERIAL_USE_ADVANCED_KEYBOARD || LVSERIAL_USE_RADIO_GROUP || LVSERIAL_USE_CHECKBOX_BUTTON || LVSERIAL_USE_LABELED_CHECKBOX || LVSERIAL_USE_DATE_PICKER || LVSERIAL_USE_MENU || LVSERIAL_USE_TEXTBOX || LVSERIAL_USE_LAYERVIEW || LVSERIAL_USE_WINDOW
#error The Advanced Slider profile must exclude unrelated composites and fonts
#endif
#if LV_USE_BUTTON || LV_USE_FLEX || LV_USE_CALENDAR || LV_USE_ROLLER || LV_USE_KEYBOARD || LV_USE_TEXTAREA || LV_USE_CHART || LV_USE_CANVAS || LV_USE_IMAGE || LV_USE_CHECKBOX || LV_USE_BUTTONMATRIX || LV_USE_SCALE || LV_USE_LINE
#error The Advanced Slider profile must exclude unrelated widget families
#endif

namespace {
void Check(bool condition,const char* message) {if(!condition)throw std::runtime_error(message);}
void Flush(lv_display_t* display,const lv_area_t*,uint8_t*) {lv_display_flush_ready(display);}
void Changed(lv_event_t* event) {++*static_cast<unsigned*>(lv_event_get_user_data(event));}
void Input(lv_obj_t* slider,int32_t value) {
    lv_slider_set_value(slider,value,LV_ANIM_OFF);lv_obj_send_event(slider,LV_EVENT_VALUE_CHANGED,nullptr);
}
void Key(lv_obj_t* slider,uint32_t key) {lv_obj_send_event(slider,LV_EVENT_KEY,&key);}
}

int main() {
    try {
        using namespace Serialization;
        lv_init();auto* display=lv_display_create(360,280);Check(display,"Display allocation failed");
        lv_display_set_color_format(display,LV_COLOR_FORMAT_RGB565);
        auto* pixels=std::malloc(360u*16u*2u);Check(pixels,"Display buffer allocation failed");
        lv_display_set_buffers(display,pixels,nullptr,360u*16u*2u,LV_DISPLAY_RENDER_MODE_PARTIAL);
        lv_display_set_flush_cb(display,Flush);
        const auto types=ObjectSerializer::SupportedTypes();
        Check(std::find(types.begin(),types.end(),"advancedSlider")!=types.end(),"The minimal registry omitted Advanced Slider");
        for(const auto* type:{"clock","timePicker","datePicker","menu","radioGroup","advancedKeyboard"})
            Check(std::find(types.begin(),types.end(),type)==types.end(),"An unrelated composite entered the minimal registry");
        Check(lvgl_pb_embedded_project_count==1,"One slider project must be embedded");
        const auto& project=lvgl_pb_embedded_projects[0];
        for(unsigned cycle=0;cycle<3;++cycle) {
            lvgl_runtime_t* runtime=nullptr;char error[512]{};
            const bool loaded=cycle==1?lvgl_runtime_load_memory_borrowed_assets(project.data,project.size,nullptr,&runtime,error,sizeof error):
                lvgl_runtime_load_memory(project.data,project.size,nullptr,&runtime,error,sizeof error);
            Check(loaded,error);
            auto* root=lvgl_runtime_object(runtime,0,7);Check(root,"The runtime omitted its advanced slider");
            auto* slider=AdvancedControls::Part(root,"Slider");auto* caption=AdvancedControls::Part(root,"Value");
            Check(slider&&caption&&AdvancedControls::Part(root,"Minimum")&&AdvancedControls::Part(root,"Maximum"),"The slider's parts are missing");
            const auto childCount=lv_obj_get_child_count(root);
            Check(childCount<=6&&ui_adv_slider_get_value(root)==45&&!std::strcmp(lv_label_get_text(caption),"45"),"The control lost its initial value or allocated per-tick objects");
            unsigned events=0;lv_obj_add_event_cb(root,Changed,LV_EVENT_VALUE_CHANGED,&events);
            Check(ui_adv_slider_set_value(root,55)&&events==0&&!std::strcmp(lv_label_get_text(caption),"55"),"Silent setter did not refresh its centered readout");
            Check(!ui_adv_slider_set_value(root,54)&&!ui_adv_slider_set_value(root,INT64_MAX)&&ui_adv_slider_get_value(root)==55,"An invalid setter mutated the value");
            Input(slider,62);Check(ui_adv_slider_get_value(root)==65&&events==1,"Pointer input did not snap and notify exactly once");
            Input(slider,62);Check(events==1,"An unchanged snapped value emitted another event");
            Key(slider,LV_KEY_RIGHT);Check(ui_adv_slider_get_value(root)==75&&events==2,"Keyboard input did not advance one tick");
            Key(slider,LV_KEY_LEFT);Check(ui_adv_slider_get_value(root)==65&&events==3,"Keyboard input did not retreat one tick");
            lvgl_runtime_value_t value{};Check(lvgl_runtime_get_variable(runtime,"position",&value)&&value.integer_value==65,"User input did not update its bound variable");
            lv_obj_send_event(root,LV_EVENT_READY,nullptr);
            Check(lvgl_runtime_get_variable(runtime,"captured",&value)&&value.integer_value==65,"Set Variable did not read the current slider value");
            const auto history=lvgl_runtime_history_count(runtime,"position");
            value.type=LVGL_RUNTIME_INTEGER;value.integer_value=64;
            Check(!lvgl_runtime_set_variable(runtime,"position",&value)&&lvgl_runtime_history_count(runtime,"position")==history,"Off-tick input changed variable history");
            Check(lvgl_runtime_get_variable(runtime,"position",&value)&&value.integer_value==65&&ui_adv_slider_get_value(root)==65,"Rejected variable input changed stored values");
            value.integer_value=102;Check(lvgl_runtime_set_variable(runtime,"position",&value)&&ui_adv_slider_get_value(root)==102,"The non-multiple maximum endpoint was rejected");
            Check(ui_adv_slider_configure(root,-5,102,10,65,true,false),"Disabling the control failed");
            Input(slider,85);Key(slider,LV_KEY_RIGHT);Check(ui_adv_slider_get_value(root)==65&&events==3,"Disabled input changed the control");
            Check(!ui_adv_slider_configure(root,INT32_MIN,INT32_MAX,1,0,false,true),"An overflowing native range was accepted");
            Check(ui_adv_slider_configure(root,INT32_MIN,-1,1,-1,false,true)&&lv_obj_get_child_count(root)==childCount,"A huge tick range allocated more parts");
            Check(ui_adv_slider_snap(INT64_MIN,INT32_MIN,-1,1)==INT32_MIN&&ui_adv_slider_snap(INT64_MAX,INT32_MIN,-1,1)==-1,"Extreme values overflowed snapping");
            Check(ui_adv_slider_configure(root,-5,102,10,45,false,true),"The original range could not be restored");
            lv_obj_set_size(root,280,100);lv_obj_update_layout(root);
            Check(std::abs(lv_obj_get_x(caption)+lv_obj_get_width(caption)/2-lv_obj_get_x(slider)-lv_obj_get_width(slider)/2)<=2,"The value is not centered above its resized track");
            Check(lv_obj_get_y(caption)+lv_obj_get_height(caption)<=lv_obj_get_y(slider),"The value overlaps the track");
            Check(lv_obj_get_style_text_font(caption,LV_PART_MAIN)==lv_obj_get_style_text_font(root,LV_PART_MAIN),"The readout did not inherit its font");
            const auto saved=ObjectSerializer::SerializeObject(root).at("advancedSlider");
            Check(saved.at("value")==45&&saved.at("min")==-5&&saved.at("max")==102&&saved.at("tick")==10&&saved.at("showTicks")==true,"Current slider settings were not serialized");
            auto* decimal=lvgl_runtime_object(runtime,0,8);Check(decimal&&ui_adv_slider_is_float(decimal),"The embedded decimal slider was not restored");
            auto* decimalTrack=AdvancedControls::Part(decimal,"Slider");auto* decimalLabel=AdvancedControls::Part(decimal,"Value");
            Check(decimalTrack&&decimalLabel&&std::string(lv_label_get_text(decimalLabel))=="-0.50","The decimal readout lost its precision");
            const auto decimalChildren=lv_obj_get_child_count(decimal);
            value={};value.type=LVGL_RUNTIME_FLOAT;value.real_value=0.1;
            Check(lvgl_runtime_set_variable(runtime,"positionDecimal",&value)&&ui_adv_slider_get_value(decimal)==0.1,"A fractional variable was truncated in the minimal runtime");
            const auto decimalHistory=lvgl_runtime_history_count(runtime,"positionDecimal");
            value.real_value=0.11;
            Check(!lvgl_runtime_set_variable(runtime,"positionDecimal",&value)&&lvgl_runtime_history_count(runtime,"positionDecimal")==decimalHistory,"Rejected decimal input changed minimal history");
            Check(ui_adv_slider_set_value(decimal,double(float(0.3)))&&!std::strcmp(lv_label_get_text(decimalLabel),"0.30"),"A canonical C float value was rejected");
            Check(!ui_adv_slider_set_value(decimal,std::numeric_limits<double>::infinity())&&!ui_adv_slider_set_value(decimal,std::numeric_limits<double>::quiet_NaN()),"Non-finite decimal values were accepted");
            Input(decimalTrack,125);
            Check(lvgl_runtime_get_variable(runtime,"positionDecimal",&value)&&std::abs(value.real_value-1.3)<1e-12,"Fractional native input did not update its Float binding");
            lv_obj_send_event(decimal,LV_EVENT_READY,nullptr);
            Check(lvgl_runtime_get_variable(runtime,"capturedDecimal",&value)&&std::abs(value.real_value-1.3)<1e-12,"A minimal widget-value action truncated a fraction");
            for(unsigned step=0;step<20;++step)Key(decimalTrack,LV_KEY_RIGHT);
            Check(ui_adv_slider_get_value(decimal)==2.35&&!std::strcmp(lv_label_get_text(decimalLabel),"2.35"),"Repeated decimal key steps drifted or lost the endpoint");
            Key(decimalTrack,LV_KEY_LEFT);Check(ui_adv_slider_get_value(decimal)==2.3,"The decimal partial endpoint did not step backwards");
            Check(lv_obj_get_child_count(decimal)==decimalChildren,"Decimal ticks allocated per-tick widgets");
            const auto decimalSaved=ObjectSerializer::SerializeObject(decimal).at("advancedSlider");
            Check(decimalSaved.at("numberType")=="float"&&decimalSaved.at("decimalPlaces")==2&&decimalSaved.at("value")==2.3,"The decimal snapshot lost its logical value or mode");
            lv_refr_now(display);lvgl_runtime_destroy(runtime);lv_tick_inc(1);lv_timer_handler();
        }
        lv_display_delete(display);lv_deinit();std::free(pixels);
        std::puts("PASS: slider/bar/label-only integer/decimal Advanced Slider, bounded ticks, centered value, exact keyboard/pointer steps, embedded protobuf, Float binding/action validation and repeated cleanup");return 0;
    }catch(const std::exception& error){std::fprintf(stderr,"%s\n",error.what());return 1;}
}
