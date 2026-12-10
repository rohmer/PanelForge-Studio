#include <lvgl_pb_esp32.h>
#include <Serialization/NumericTextBox.h>
#include <lv_advanced_keyboard.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>

#if !LVSERIAL_USE_NUMERIC_TEXTBOX || !LVSERIAL_USE_ADVANCED_KEYBOARD || !LV_USE_TEXTAREA || !LV_USE_LABEL || !LV_USE_BUTTON
#error The Numeric Text Box profile needs native textareas and its Advanced Keyboard
#endif
#if LVSERIAL_USE_ADVANCED_KEYBOARD_PREDICTION || LVSERIAL_USE_ADVANCED_KEYBOARD_BUILTIN_TRIE || LVSERIAL_USE_TEXTBOX || LVSERIAL_USE_ADVANCED_SLIDER || LVSERIAL_USE_CLOCK || LVSERIAL_USE_TIME_PICKER
#error The Numeric Text Box profile must exclude prediction, tries and unrelated composites
#endif
#if LV_USE_KEYBOARD || LV_USE_FLEX || LV_USE_SLIDER || LV_USE_CALENDAR || LV_USE_SCALE || LV_USE_CHART || LV_USE_ROLLER || LV_USE_IMAGE
#error The Numeric Text Box profile must exclude unused LVGL widget families
#endif
namespace {
void Check(bool value,const char* message){if(!value)throw std::runtime_error(message);}
void Flush(lv_display_t* display,const lv_area_t*,uint8_t*){lv_display_flush_ready(display);}
struct Settings {
    unsigned writes=0,commits=0;double saved=0;
    static lvgl_settings_result_t Read(void*,const char*,const char*,lvgl_settings_type_t,lvgl_settings_value_t*){return LVGL_SETTINGS_MISSING;}
    static lvgl_settings_result_t Write(void* context,const char*,const char* key,const lvgl_settings_value_t* value) {
        if(std::strcmp(key,"fraction")||value->type!=LVGL_SETTINGS_DOUBLE)return LVGL_SETTINGS_ERROR;
        auto& settings=*static_cast<Settings*>(context);++settings.writes;settings.saved=value->real_value;return LVGL_SETTINGS_OK;
    }
    static lvgl_settings_result_t Commit(void* context,const char*){++static_cast<Settings*>(context)->commits;return LVGL_SETTINGS_OK;}
};
const lvgl_settings_provider_t settingsProvider={Settings::Read,Settings::Write,Settings::Commit};
}
int main()
{
    try {
        using Serialization::NumericTextBox;
        lv_init();auto* display=lv_display_create(360,280);Check(display,"Display allocation failed");
        auto* pixels=std::malloc(360u*16u*2u);Check(pixels,"Display buffer allocation failed");
        lv_display_set_color_format(display,LV_COLOR_FORMAT_RGB565);
        lv_display_set_buffers(display,pixels,nullptr,360u*16u*2u,LV_DISPLAY_RENDER_MODE_PARTIAL);
        lv_display_set_flush_cb(display,Flush);
        Check(lvgl_pb_embedded_project_count==1,"Numeric Text Box fixture is missing");
        const auto& project=lvgl_pb_embedded_projects[0];
        for(unsigned cycle=0;cycle<3;++cycle) {
            lvgl_runtime_t* runtime=nullptr;char error[512]{};
            const bool loaded=cycle==1?lvgl_runtime_load_memory_borrowed_assets(project.data,project.size,nullptr,&runtime,error,sizeof error):
                lvgl_runtime_load_memory(project.data,project.size,nullptr,&runtime,error,sizeof error);
            Check(loaded,error);
            Settings settings;Check(lvgl_runtime_set_settings_provider(runtime,&settingsProvider,&settings),"Could not attach the settings provider");
            auto* keyboard=lvgl_runtime_object(runtime,0,0);auto* integer=lvgl_runtime_object(runtime,0,1);
            auto* decimal=lvgl_runtime_object(runtime,0,2);auto* ordinary=lvgl_runtime_object(runtime,0,3);auto* peer=lvgl_runtime_object(runtime,0,4);
            Check(keyboard&&integer&&decimal&&ordinary&&peer,"The numeric-only runtime omitted an object");
            Check(lv_advanced_keyboard_is_instance(keyboard)&&lv_advanced_keyboard_bound_textarea_count(keyboard)==3,"The numeric keyboard bound the wrong fields");
            Check(lv_obj_is_hidden(keyboard),"Numeric keyboard is initially visible");
            lv_obj_send_event(ordinary,LV_EVENT_FOCUSED,nullptr);Check(lv_obj_is_hidden(keyboard),"Ordinary input opened the numeric-only keyboard");
            lv_obj_send_event(integer,LV_EVENT_FOCUSED,nullptr);
            Check(lv_advanced_keyboard_get_textarea(keyboard)==integer&&!lv_obj_is_hidden(keyboard),"Numeric input did not open the keyboard");
            lv_textarea_set_text(integer,"-");Check(!std::strcmp(lv_textarea_get_text(integer),"-"),"A temporary sign draft was overwritten by variable binding");
            lv_textarea_set_text(integer,"-8");lv_obj_send_event(integer,LV_EVENT_READY,nullptr);
            lvgl_runtime_value_t value{};Check(lvgl_runtime_get_variable(runtime,"count",&value)&&value.integer_value==-8,"Signed integer input did not update its variable");
            lv_textarea_set_text(integer,"99");lv_obj_send_event(integer,LV_EVENT_DEFOCUSED,nullptr);
            Check(NumericTextBox::GetValue(integer)==-8&&!std::strcmp(lv_textarea_get_text(integer),"-8"),"Invalid integer draft did not restore the last valid value");
            value.type=LVGL_RUNTIME_FLOAT;value.real_value=5000000000.25;
            Check(lvgl_runtime_set_variable(runtime,"fraction",&value),"A numeric value was restricted to LVGL coordinate storage");
            Check(NumericTextBox::GetValue(decimal)==5000000000.25&&NumericTextBox::GetValue(peer)==5000000000.25,"A large Float binding was truncated");
            lv_obj_send_event(decimal,LV_EVENT_FOCUSED,nullptr);lv_textarea_set_text(decimal,"-1.75");
            Check(settings.writes==0,"An unfinished decimal draft flushed settings");
            lv_advanced_keyboard_close(keyboard);
            Check(lv_obj_is_hidden(keyboard)&&NumericTextBox::GetValue(decimal)==-1.75&&NumericTextBox::GetValue(peer)==-1.75,"Closing the keyboard did not commit a valid Float draft to its peers");
            Check(lvgl_runtime_get_variable(runtime,"fraction",&value)&&value.real_value==-1.75,"Closing the keyboard lost the bound Float value");
            Check(settings.writes==1&&settings.commits==1&&settings.saved==-1.75&&lvgl_runtime_settings_pending_count(runtime)==0,"Closing the keyboard did not save its committed setting exactly once");
            value.real_value=-3;Check(!lvgl_runtime_set_variable(runtime,"fraction",&value),"Out-of-range variables were accepted");
            lv_refr_now(display);lvgl_runtime_destroy(runtime);lv_tick_inc(1);lv_timer_handler();
        }
        lv_display_delete(display);lv_deinit();std::free(pixels);
        std::puts("PASS: Numeric Text Box minimal source closure, integer/Float limits, drafts, automatic keypad, shared bindings and repeated cleanup");return 0;
    }catch(const std::exception& error){std::fprintf(stderr,"%s\n",error.what());return 1;}
}
