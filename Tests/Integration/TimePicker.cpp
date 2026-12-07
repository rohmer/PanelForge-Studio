#include <Serialization/AdvancedControls.h>
#include <Serialization/ObjectSerializer.h>
#include <Serialization/Project.h>
#include <Serialization/Xml.h>
#include <lvgl_runtime.h>
#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace Serialization;
namespace {
void Check(bool value,const char* message){if(!value)throw std::runtime_error(message);}
void Flush(lv_display_t* display,const lv_area_t*,uint8_t*){lv_display_flush_ready(display);}
void Changed(lv_event_t* event){++*static_cast<unsigned*>(lv_event_get_user_data(event));}
void Wheel(lv_obj_t* root,const char* part,unsigned selected){
    auto* wheel=AdvancedControls::Part(root,part);Check(wheel,"A time picker wheel is missing");
    lv_roller_set_selected(wheel,selected,LV_ANIM_OFF);lv_obj_send_event(wheel,LV_EVENT_VALUE_CHANGED,nullptr);
}
template<class Action> void Reject(lv_obj_t* object,Action action){
    const auto before=ObjectSerializer::SerializeObject(object);bool rejected=false;
    try{action();}catch(const std::exception&){rejected=true;}
    Check(rejected,"Invalid time picker settings were accepted");
    Check(ObjectSerializer::SerializeObject(object)==before,"Rejected time picker settings changed the live object");
}
json Fixture(){
    return {{"formatVersion",2},{"runtimeTarget","9.6"},{"canvas",{{"width",360},{"height",260}}},
        {"obj",json::array({{{"oid",0},{"par",-1},{"base",{{"name","Time picker"},{"coords",{{"x",20},{"y",20},{"width",300},{"height",200}}}}},
            {"timePicker",{{"time","23:45"},{"use24Hour",false},{"minuteStep",15},{"disabled",false}}}}})}};
}
void Validation(){
    const auto defaults=AdvancedControls::Normalize("timePicker",json::object());
    Check(defaults.at("time")=="09:30"&&!defaults.at("use24Hour").get<bool>()&&defaults.at("minuteStep")==1&&!defaults.at("disabled").get<bool>(),"Time picker defaults changed");
    auto* root=AdvancedControls::Create("timePicker");Check(root,"Time picker creation failed");
    for(const auto* time:{"","9:30","24:00","12:60","-1:00","01:1a","01:01:00","12-00"})
        Reject(root,[&]{AdvancedControls::Apply(root,{{"time",time}});});
    for(const auto& settings:json::array({{{"time",1230}},{{"use24Hour",1}},{{"disabled","false"}},{{"minuteStep",0}},{{"minuteStep",7}},{{"minuteStep",60}},{{"minuteStep",1.5}},{{"time","09:33"},{"minuteStep",5}}}))
        Reject(root,[&]{AdvancedControls::Apply(root,settings);});
    Check(ui_adv_time_valid("00:00",1)&&ui_adv_time_valid("23:59",1)&&!ui_adv_time_valid("09:33",5),"Canonical time validation is incorrect");
    Check(!ui_adv_time_create(lv_screen_active(),"24:00",false,1,false),"Invalid native time was accepted");
    lv_obj_delete(root);
}
void NativeWheels(){
    auto* root=AdvancedControls::Create("timePicker");Check(root,"Native time picker is missing");
    auto* display=AdvancedControls::Part(root,"Display");
    Check(display&&lv_obj_has_class(display,&lv_label_class),"Compact time field has no display label");
    Check(!AdvancedControls::Part(root,"Hours")&&!AdvancedControls::Part(root,"Popup"),"Closed time field allocated wheels");
    Check(std::string(ui_adv_time_get_display_text(root))=="9:30 AM","Initial compact display is incorrect");
    unsigned events=0;lv_obj_add_event_cb(root,Changed,LV_EVENT_VALUE_CHANGED,&events);
    Check(ui_adv_time_set_time(root,"00:00")&&std::string(ui_adv_time_get_display_text(root))=="12:00 AM","Midnight must show 12 AM");
    Check(ui_adv_time_set_time(root,"12:00")&&std::string(ui_adv_time_get_display_text(root))=="12:00 PM","Noon must show 12 PM");
    Check(ui_adv_time_set_time(root,"23:59"),"Valid time failed");
    for(unsigned repeat=0;repeat<10;++repeat){
        Check(ui_adv_time_set_options(root,true,1,false)&&std::string(ui_adv_time_get_display_text(root))=="23:59","24-hour display lost the time");
        Check(ui_adv_time_open(root),"24-hour popup did not open");
        Check(lv_roller_get_selected(AdvancedControls::Part(root,"Hours"))==23&&lv_obj_is_hidden(AdvancedControls::Part(root,"Period")),"24-hour wheel setup is incorrect");
        Check(ui_adv_time_set_options(root,false,1,false)&&!AdvancedControls::Part(root,"Popup"),"External format update did not discard the open draft");
        Check(std::string(ui_adv_time_get_display_text(root))=="11:59 PM"&&std::string(ui_adv_time_get_time(root))=="23:59","Repeated format changes drifted the selected time");
    }
    Check(events==0,"Programmatic time and format changes emitted user events");
    Check(ui_adv_time_set_time(root,"12:15")&&ui_adv_time_open(root),"Noon draft setup failed");
    Wheel(root,"Period",0);Wheel(root,"Hours",0);Wheel(root,"Minutes",16);
    Check(std::string(ui_adv_time_get_time(root))=="12:15"&&events==0,"Draft wheels changed the committed time");
    Check(ObjectSerializer::SerializeObject(root).at("timePicker").at("time")=="12:15","An unconfirmed draft leaked into serialization");
    Check(ui_adv_time_confirm(root)&&std::string(ui_adv_time_get_time(root))=="01:16"&&events==1,"Done did not commit exactly one time change");
    Check(!AdvancedControls::Part(root,"Popup")&&!AdvancedControls::Part(root,"Hours"),"Done did not release popup resources");
    Check(ui_adv_time_open(root)&&ui_adv_time_confirm(root)&&events==1,"Confirming an unchanged draft emitted an event");
    Check(ui_adv_time_open(root),"Cancel setup failed");Wheel(root,"Minutes",17);Check(ui_adv_time_close(root),"Cancel failed");
    Check(std::string(ui_adv_time_get_time(root))=="01:16"&&events==1,"Cancel committed a draft");
    Check(ui_adv_time_open(root),"Outside-click setup failed");Wheel(root,"Minutes",18);
    lv_obj_send_event(AdvancedControls::Part(root,"Popup"),LV_EVENT_CLICKED,nullptr);
    Check(!AdvancedControls::Part(root,"Popup")&&std::string(ui_adv_time_get_time(root))=="01:16"&&events==1,"Outside click committed a draft");
    Check(ui_adv_time_open(root),"Escape setup failed");Wheel(root,"Minutes",19);uint32_t escape=LV_KEY_ESC;
    lv_obj_send_event(AdvancedControls::Part(root,"Minutes"),LV_EVENT_KEY,&escape);
    Check(!AdvancedControls::Part(root,"Popup")&&std::string(ui_adv_time_get_time(root))=="01:16"&&events==1,"Escape committed a draft");
    AdvancedControls::Apply(root,{{"use24Hour",true}});
    Check(std::string(ui_adv_time_get_time(root))=="01:16","An inspector-only format edit restored stale time data");
    for(unsigned step:{1u,5u,10u,15u,20u,30u}){
        Check(ui_adv_time_configure(root,"12:00",true,step,false)&&ui_adv_time_open(root),"Supported minute interval failed");
        Wheel(root,"Minutes",60/step-1);const auto count=events;
        const auto expected=std::string("12:")+(60-step<10?"0":"")+std::to_string(60-step);
        Check(ui_adv_time_confirm(root)&&std::string(ui_adv_time_get_time(root))==expected&&events==count+1,"A minute interval did not map its committed wheel value");
    }
    Check(ui_adv_time_configure(root,"09:30",false,5,true)&&!ui_adv_time_open(root),"Disabled time picker opened");
    Check(ui_adv_time_configure(root,"09:30",false,5,false)&&ui_adv_time_open(root),"Validation draft setup failed");
    auto* popup=AdvancedControls::Part(root,"Popup");
    Check(!ui_adv_time_set_time(root,"09:33")&&std::string(ui_adv_time_get_time(root))=="09:30"&&AdvancedControls::Part(root,"Popup")==popup,"An off-grid native time changed committed state or closed the draft");
    Check(!ui_adv_time_set_options(root,false,7,false)&&ui_adv_time_get_minute_step(root)==5&&AdvancedControls::Part(root,"Popup")==popup,"An invalid interval changed native options");
    ui_adv_time_close(root);ui_adv_set_interactive(root,false);lv_obj_send_event(root,LV_EVENT_CLICKED,nullptr);
    Check(!AdvancedControls::Part(root,"Popup"),"Design-mode click opened the picker");
    Check(ui_adv_time_open(root),"Programmatic Design-mode preview was blocked");ui_adv_time_close(root);lv_obj_delete(root);
}
void LayoutAndLifecycle(){
    auto* originalDisplay=lv_display_get_default();auto* small=lv_display_create(240,240);Check(small,"Small display creation failed");
    uint8_t pixels[240*8*4]{};lv_display_set_buffers(small,pixels,nullptr,sizeof pixels,LV_DISPLAY_RENDER_MODE_PARTIAL);lv_display_set_flush_cb(small,Flush);
    auto* root=AdvancedControls::Create("timePicker",lv_display_get_screen_active(small));Check(root,"Compact field creation failed");
    lv_font_t font=*LV_FONT_DEFAULT;lv_obj_set_style_text_font(root,&font,LV_PART_MAIN);lv_obj_set_size(root,200,48);lv_obj_update_layout(root);
    Check(lv_obj_get_style_text_font(AdvancedControls::Part(root,"Display"),LV_PART_MAIN)==&font,"Display does not inherit the project font");
    auto* keyboard=lv_indev_create();lv_indev_set_type(keyboard,LV_INDEV_TYPE_KEYPAD);lv_indev_set_display(keyboard,small);
    auto* group=lv_group_create();lv_group_add_obj(group,root);lv_group_focus_obj(root);lv_indev_set_group(keyboard,group);
    lv_display_set_default(originalDisplay);Check(ui_adv_time_open(root),"Popup did not open on its owner display");
    auto* popup=AdvancedControls::Part(root,"Popup");auto* picker=AdvancedControls::Part(root,"Picker");
    Check(lv_obj_get_display(popup)==small&&lv_obj_get_parent(popup)==lv_display_get_layer_top(small),"Popup used the global default display");
    lv_obj_update_layout(popup);
    Check(lv_obj_get_width(picker)<=240&&lv_obj_get_height(picker)<=240&&lv_obj_get_x(picker)>=0&&lv_obj_get_y(picker)>=0,"Popup does not fit a small TFT");
    auto* hours=AdvancedControls::Part(root,"Hours");auto* period=AdvancedControls::Part(root,"Period");
    Check(lv_obj_get_style_text_font(hours,LV_PART_MAIN)==&font&&lv_obj_get_style_text_font(hours,LV_PART_SELECTED)==&font,"Popup font does not inherit the root/project font");
    Check(lv_obj_get_x(period)+lv_obj_get_width(period)<=lv_obj_get_content_width(picker),"Popup wheels overflow their sheet");
    Check(lv_indev_get_group(keyboard)!=group,"Popup did not isolate its keyboard group");
    lv_font_t otherFont=*LV_FONT_DEFAULT;lv_obj_set_style_text_font(root,&otherFont,LV_PART_MAIN);lv_obj_update_layout(popup);
    Check(lv_obj_get_style_text_font(hours,LV_PART_MAIN)==&otherFont,"An open popup did not track a root font change");
    lv_obj_send_event(lv_obj_get_screen(root),LV_EVENT_SCREEN_UNLOAD_START,nullptr);
    Check(!AdvancedControls::Part(root,"Popup")&&lv_indev_get_group(keyboard)==group,"Screen unload leaked the popup or lost the previous input group");
    Check(ui_adv_time_open(root),"Child deletion setup failed");lv_obj_delete(AdvancedControls::Part(root,"Hours"));
    Check(!ui_adv_time_confirm(root),"A popup with a deleted wheel accepted a draft");
    Check(ui_adv_time_set_time(root,"10:00")&&!AdvancedControls::Part(root,"Popup"),"An external update did not safely close a damaged popup");
    Check(ui_adv_time_open(root),"External popup deletion setup failed");lv_obj_delete(AdvancedControls::Part(root,"Popup"));
    Check(!AdvancedControls::Part(root,"Hours")&&lv_indev_get_group(keyboard)==group,"External popup deletion retained stale native parts or input capture");
    Check(ui_adv_time_open(root),"Input teardown setup failed");lv_indev_delete(keyboard);lv_obj_delete(root);lv_group_delete(group);lv_display_delete(small);
    auto* deleting=AdvancedControls::Create("timePicker");Check(ui_adv_time_open(deleting),"Subscriber deletion setup failed");bool deleted=false;
    struct Delete {lv_obj_t* root;bool* deleted;} context{deleting,&deleted};
    lv_obj_add_event_cb(deleting,[](lv_event_t* event){auto* context=static_cast<Delete*>(lv_event_get_user_data(event));*context->deleted=true;lv_obj_delete(context->root);},LV_EVENT_VALUE_CHANGED,&context);
    Wheel(deleting,"Minutes",31);Check(ui_adv_time_confirm(deleting)&&deleted,"A subscriber could not delete the field during confirmation");
}

void Persistence(const std::filesystem::path& output){
    const auto fixture=Fixture();const auto binary=Protobuf::Encode(EntityKind::Project,"project",fixture);
    Check(Protobuf::Decode(binary).data==fixture,"Protobuf lost time picker settings");
#if LVSERIAL_USE_XML
    const auto xml=Xml::Encode(EntityKind::Project,"project",fixture);Check(Xml::Decode(xml).data==fixture,"XML lost time picker settings");
#endif
    auto* root=ObjectSerializer::DeserializeObject(fixture.at("obj")[0]);Check(root&&ObjectSerializer::TypeName(root)=="timePicker","Time picker was not deserialized as its native type");
    Check(ObjectSerializer::SerializeObject(root).at("timePicker")==fixture.at("obj")[0].at("timePicker"),"Save/load changed picker settings");
    auto* copy=ObjectSerializer::FromProtobuf(ObjectSerializer::ToProtobuf(root));Check(std::string(ui_adv_time_get_time(copy))=="23:45","Widget Protobuf roundtrip lost the selected time");
    lv_obj_delete(copy);lv_obj_delete(root);
    for(bool borrowed:{false,true}){
        lvgl_runtime_t* runtime=nullptr;char error[512]{};
        const bool loaded=borrowed?lvgl_runtime_load_memory_borrowed_assets(binary.data(),binary.size(),nullptr,&runtime,error,sizeof error):lvgl_runtime_load_memory(binary.data(),binary.size(),nullptr,&runtime,error,sizeof error);
        Check(loaded,error);auto* picker=lvgl_runtime_object(runtime,0,0);
        Check(picker&&std::string(ui_adv_time_get_time(picker))=="23:45"&&ui_adv_time_get_minute_step(picker)==15,"Device runtime lost picker time/options");
        lvgl_runtime_destroy(runtime);
    }
    std::filesystem::create_directories(output);std::ofstream(output/"fixture.json")<<fixture.dump(2);
    std::ofstream file(output/"fixture.pb",std::ios::binary);file.write(reinterpret_cast<const char*>(binary.data()),static_cast<std::streamsize>(binary.size()));Check(bool(file),"Time picker fixture could not be written");
}
}
int main(int argc,char** argv){
    try{
        Check(argc==2,"Pass the time picker fixture output directory");lv_init();auto* display=lv_display_create(360,260);Check(display,"Display creation failed");
        uint8_t pixels[360*8*4]{};lv_display_set_buffers(display,pixels,nullptr,sizeof pixels,LV_DISPLAY_RENDER_MODE_PARTIAL);lv_display_set_flush_cb(display,Flush);
        lv_timer_handler();
        std::cout<<"Time picker: validation"<<std::endl;Validation();
        std::cout<<"Time picker: native wheel selection and events"<<std::endl;NativeWheels();
        std::cout<<"Time picker: responsive layout and lifecycle"<<std::endl;LayoutAndLifecycle();
        std::cout<<"Time picker: persistence and device runtime"<<std::endl;Persistence(std::filesystem::u8path(argv[1]));
        lv_display_delete(display);lv_deinit();std::cout<<"PASS: time picker wheels, 12/24-hour formats, AM/PM, minute intervals, validation, events, disabled state, responsive font inheritance, lifecycle, JSON/Protobuf/XML and runtime\n";return 0;
    }catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
}
