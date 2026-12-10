#include "catch.hpp"
#include <Serialization/ControlWidgets.h>
#include <Serialization/ObjectSerializer.h>
#include <Serialization/Protobuf.h>
#include <Serialization/Xml.h>
#include <Serialization/ProjectFonts.h>
#include <string>

using namespace Serialization;
namespace {
struct Events {unsigned changed=0,ready=0;};
void Count(lv_event_t* event){auto* counts=static_cast<Events*>(lv_event_get_user_data(event));if(lv_event_get_code(event)==LV_EVENT_VALUE_CHANGED)++counts->changed;if(lv_event_get_code(event)==LV_EVENT_READY)++counts->ready;}
void Track(lv_obj_t* object,Events& counts){lv_obj_add_event_cb(object,Count,LV_EVENT_VALUE_CHANGED,&counts);lv_obj_add_event_cb(object,Count,LV_EVENT_READY,&counts);}
}

TEST_CASE("Control schemas reject invalid durations schedules colors and rich spans atomically", "[control-widgets][widget-suite][validation]")
{
    CHECK(ControlWidgets::Minutes("23:59")==1439);CHECK(ControlWidgets::Time(480)=="08:00");
    for(const auto* text:{"24:00","08:60","8:30","08:3x","-1:00"})CHECK_THROWS(ControlWidgets::Minutes(text));
    CHECK_THROWS(ControlWidgets::Normalize("weeklySchedule",{{"periods",json::array({{{"days",0},{"start","08:00"},{"end","09:00"}}})}}));
    CHECK_THROWS(ControlWidgets::Normalize("weeklySchedule",{{"periods",json::array({{{"days",1},{"start","08:00"},{"end","08:00"}}})}}));
    CHECK_THROWS(ControlWidgets::Normalize("weeklySchedule",{{"maxPeriods",17}}));
    const auto overnight=ControlWidgets::Normalize("weeklySchedule",{{"periods",json::array({{{"days",64},{"start","22:30"},{"end","05:45"}}})}});
    CHECK(overnight.at("periods")[0].at("enabled")==true);
    for(const auto& record:{json{{"duration",0}},json{{"duration",604801}},json{{"duration",30},{"remaining",31}},json{{"duration",30},{"remaining",0},{"running",true}}})CHECK_THROWS(ControlWidgets::Normalize("countdownTimer",record));
    CHECK(ControlWidgets::Normalize("colorPicker",{{"color",0x123456}}).at("color")==0xff123456u);
    CHECK_THROWS(ControlWidgets::Normalize("colorPicker",{{"color",-1}}));CHECK_THROWS(ControlWidgets::Normalize("colorPicker",{{"presets",json::array({"red"})}}));
    CHECK_THROWS(ControlWidgets::Normalize("richText",{{"spans",json::array({{{"text","a"},{"size",19}}})}}));
    CHECK_THROWS(ControlWidgets::Normalize("richText",{{"spans",json::array({{{"text",std::string(16385,'a')}}})}}));
    CHECK_THROWS(ControlWidgets::Normalize("richText",{{"spans",json::array({{{"text","a"},{"font","bad"}}})}}));
    CHECK(ControlWidgets::Normalize("richText",{{"spans",json::array({{{"text","a"},{"font",{{"projectFont","f1"}}}}})}}).at("spans")[0].at("font").at("projectFont")=="f1");
    CHECK(ui_control_schedule_valid_text("31,480,1080,1;64,1350,345,0"));CHECK(ui_control_schedule_valid_text(""));
    for(const auto* text:{"0,480,1080,1","1,1440,100,1","1,60,60,1","1,0,10,2","1,0,10,1;","1,0,10,1x","1,0,10","1,0,10,1;2,-1,20,1"})CHECK_FALSE(ui_control_schedule_valid_text(text));
}

#if LVSERIAL_USE_WEEKLY_SCHEDULE
TEST_CASE("Weekly schedule edits retain committed rows and round trip the complete schedule", "[control-widgets][widget-suite][weekly-schedule]")
{
    auto* object=ControlWidgets::Create("weeklySchedule");REQUIRE(object);
    auto config=ControlWidgets::Normalize("weeklySchedule",{{"title","Grow routines"},{"maxPeriods",3},{"periods",json::array({{{"days",31},{"start","08:15"},{"end","18:30"},{"enabled",true}},{{"days",96},{"start","22:00"},{"end","05:30"},{"enabled",false}}})}});
    ControlWidgets::Apply(object,config);Events events;Track(object,events);
    CHECK(ControlWidgets::Get(object,"schedule")=="31,495,1110,1;96,1320,330,0");CHECK(ControlWidgets::Get(object,"enabled")==true);
    CHECK(ControlWidgets::Set(object,"schedule","1,0,1439,1"));CHECK(events.changed==0);
    const auto valid=ControlWidgets::ToJSON(object);CHECK_FALSE(ControlWidgets::Set(object,"schedule","0,0,1439,1"));CHECK(ControlWidgets::ToJSON(object)==valid);
    auto* state=ui_control_schedule_state(object);REQUIRE(state);auto* first=state->rows[0].days[1];lv_obj_send_event(first,LV_EVENT_CLICKED,nullptr);
    CHECK(ControlWidgets::Get(object,"schedule")=="3,0,1439,1");CHECK(events.changed==1);
    lv_obj_send_event(state->add,LV_EVENT_CLICKED,nullptr);CHECK(ui_control_schedule_period_count(object)==2);CHECK(events.changed==2);
    lv_obj_send_event(state->rows[0].remove,LV_EVENT_CLICKED,nullptr);CHECK(ui_control_schedule_period_count(object)==1);CHECK(ControlWidgets::Get(object,"schedule")=="31,480,1080,1");
    ControlWidgets::SetInteractive(object,false);lv_obj_send_event(state->add,LV_EVENT_CLICKED,nullptr);CHECK(ui_control_schedule_period_count(object)==1);ControlWidgets::SetInteractive(object,true);
    const auto saved=ControlWidgets::ToJSON(object);
    const auto protobuf=Protobuf::Decode(Protobuf::Encode(EntityKind::Widget,"weeklySchedule",saved)).data;
    auto* copy=ControlWidgets::FromJSON(protobuf);REQUIRE(copy);CHECK(ControlWidgets::ToJSON(copy).at("weeklySchedule")==saved.at("weeklySchedule"));lv_obj_delete(copy);
#if LVSERIAL_USE_XML
    const auto xml=Xml::Decode(Xml::Encode(EntityKind::Widget,"weeklySchedule",saved)).data;copy=ControlWidgets::FromJSON(xml);REQUIRE(copy);CHECK(ControlWidgets::ToJSON(copy).at("weeklySchedule")==saved.at("weeklySchedule"));lv_obj_delete(copy);
#endif
    lv_obj_delete(object);
}
#endif

#if LVSERIAL_USE_WEEKLY_SCHEDULE && LVSERIAL_USE_COLOR_PICKER
TEST_CASE("Transparent composite rows inherit text colors without recoloring opaque inputs", "[control-widgets][widget-suite][theme]")
{
    const auto light=lv_color_hex(0xe5edf6),dark=lv_color_hex(0x182430);
    auto* schedule=ControlWidgets::Create("weeklySchedule");REQUIRE(schedule);
    auto* weekly=ui_control_schedule_state(schedule);REQUIRE(weekly);REQUIRE(weekly->count);
    const auto periodColor=lv_obj_get_style_text_color(weekly->rows[0].row,LV_PART_MAIN);
    lv_obj_set_style_text_color(schedule,light,LV_PART_MAIN);
    CHECK(lv_color_to_u32(lv_obj_get_style_text_color(weekly->title,LV_PART_MAIN))==lv_color_to_u32(light));
    CHECK(lv_color_to_u32(lv_obj_get_style_text_color(weekly->rows[0].row,LV_PART_MAIN))==lv_color_to_u32(periodColor));
    auto* from=lv_obj_get_child(lv_obj_get_parent(weekly->rows[0].hours[0]),0);
    CHECK(lv_color_to_u32(lv_obj_get_style_text_color(from,LV_PART_MAIN))==lv_color_to_u32(periodColor));
    auto* picker=ControlWidgets::Create("colorPicker");REQUIRE(picker);auto* color=ui_control_color_state(picker);REQUIRE(color);
    const auto inputColor=lv_obj_get_style_text_color(color->hex,LV_PART_MAIN);
    for(const auto wanted:{light,dark}) {
        lv_obj_set_style_text_color(picker,wanted,LV_PART_MAIN);
        for(unsigned index=0;index<4;++index) {
            CHECK(lv_color_to_u32(lv_obj_get_style_text_color(color->names[index],LV_PART_MAIN))==lv_color_to_u32(wanted));
            CHECK(lv_color_to_u32(lv_obj_get_style_text_color(color->values[index],LV_PART_MAIN))==lv_color_to_u32(wanted));
        }
        CHECK(lv_color_to_u32(lv_obj_get_style_text_color(color->hex,LV_PART_MAIN))==lv_color_to_u32(inputColor));
    }
    lv_obj_delete(picker);lv_obj_delete(schedule);
}
#endif

#if LVSERIAL_USE_WEEKLY_SCHEDULE && LVSERIAL_USE_COUNTDOWN_TIMER && LVSERIAL_USE_COLOR_PICKER
TEST_CASE("Composite control layout survives partial native style snapshots", "[control-widgets][widget-suite][layout]")
{
    for(const auto* type:{"weeklySchedule","countdownTimer","colorPicker"}) {
        auto* source=ControlWidgets::Create(type);REQUIRE(source);
        auto record=ControlWidgets::ToJSON(source);lv_obj_delete(source);
        record["base"]["coords"]={{"x",4},{"y",8},{"width",420},{"height",320}};
        record["base"]["nativeStyles"]=json::array({{{"selector",0},{"values",{{"bg_color",0xff203040u},{"radius",12},{"pad_top",10}}}}});
        auto* object=ControlWidgets::FromJSON(record);REQUIRE(object);lv_obj_update_layout(object);
        CHECK(lv_obj_get_style_layout(object,LV_PART_MAIN)==LV_LAYOUT_FLEX);
        CHECK(lv_obj_get_style_flex_flow(object,LV_PART_MAIN)==LV_FLEX_FLOW_COLUMN);
        CHECK(lv_obj_get_width(object)==420);CHECK(lv_obj_get_height(object)==320);
        CHECK(lv_obj_get_style_radius(object,LV_PART_MAIN)==12);
        CHECK(lv_color_to_u32(lv_obj_get_style_bg_color(object,LV_PART_MAIN))==lv_color_to_u32(lv_color_hex(0x203040)));
        const auto count=lv_obj_get_child_count(object);REQUIRE(count>=3);
        CHECK(lv_obj_get_y(lv_obj_get_child(object,1))>lv_obj_get_y(lv_obj_get_child(object,0)));
        CHECK(lv_obj_get_y(lv_obj_get_child(object,2))>lv_obj_get_y(lv_obj_get_child(object,1)));
        // Later generic style restoration must retain the same intrinsic flow.
        LVObject::FromJSON(record.at("base"),object);lv_obj_update_layout(object);
        CHECK(lv_obj_get_style_layout(object,LV_PART_MAIN)==LV_LAYOUT_FLEX);
        CHECK(lv_obj_get_y(lv_obj_get_child(object,1))>lv_obj_get_y(lv_obj_get_child(object,0)));
        lv_obj_delete(object);
    }
}
#endif

#if LVSERIAL_USE_COUNTDOWN_TIMER
TEST_CASE("Countdown supports duration editing elapsed time pause reset and a single completion event", "[control-widgets][widget-suite][countdown]")
{
    auto* object=ControlWidgets::Create("countdownTimer");REQUIRE(object);Events events;Track(object,events);
    ControlWidgets::Apply(object,{{"duration",3},{"remaining",3},{"running",false}});auto* state=ui_control_countdown_state(object);REQUIRE(state);
    ControlWidgets::SetInteractive(object,false);CHECK(ui_control_countdown_set_running(object,true));lv_tick_inc(2000);ui_control_countdown_tick(state->timer);CHECK(ui_control_countdown_get_remaining(object)==3);
    ControlWidgets::SetInteractive(object,true);CHECK(ui_control_countdown_set_running(object,false));lv_obj_send_event(state->start,LV_EVENT_CLICKED,nullptr);CHECK(ui_control_countdown_get_running(object));CHECK(events.changed==1);
    lv_tick_inc(1100);ui_control_countdown_tick(state->timer);CHECK(ui_control_countdown_get_remaining(object)==2);CHECK(events.changed==2);
    lv_obj_send_event(state->start,LV_EVENT_CLICKED,nullptr);CHECK_FALSE(ui_control_countdown_get_running(object));lv_tick_inc(5000);ui_control_countdown_tick(state->timer);CHECK(ui_control_countdown_get_remaining(object)==2);
    CHECK(ui_control_countdown_set_duration(object,10));CHECK(ui_control_countdown_get_remaining(object)==10);CHECK_FALSE(ui_control_countdown_get_running(object));
    CHECK(ui_control_countdown_set_remaining(object,4));CHECK(ui_control_countdown_set_duration(object,10));CHECK(ui_control_countdown_get_remaining(object)==4);
    CHECK_FALSE(ui_control_countdown_set_remaining(object,11));CHECK_FALSE(ui_control_countdown_set_duration(object,0));
    CHECK(ui_control_countdown_set_remaining(object,1));CHECK(ui_control_countdown_set_running(object,true));const auto ready=events.ready;lv_tick_inc(1200);ui_control_countdown_tick(state->timer);
    CHECK(ui_control_countdown_get_remaining(object)==0);CHECK_FALSE(ui_control_countdown_get_running(object));CHECK(events.ready==ready+1);
    lv_tick_inc(5000);ui_control_countdown_tick(state->timer);CHECK(events.ready==ready+1);
    const auto saved=ControlWidgets::ToJSON(object);auto* copy=ControlWidgets::FromJSON(saved);REQUIRE(copy);CHECK(ControlWidgets::ToJSON(copy).at("countdownTimer")==saved.at("countdownTimer"));lv_obj_delete(copy);lv_obj_delete(object);
}
TEST_CASE("Countdown callbacks may delete their own widget at completion", "[control-widgets][widget-suite][countdown][lifetime]")
{
    auto* object=ControlWidgets::Create("countdownTimer");REQUIRE(object);ControlWidgets::Apply(object,{{"duration",1},{"remaining",1},{"running",true}});auto* state=ui_control_countdown_state(object);REQUIRE(state);
    lv_obj_add_event_cb(object,[](lv_event_t* event){lv_obj_delete(lv_event_get_target_obj(event));},LV_EVENT_VALUE_CHANGED,nullptr);lv_tick_inc(1100);ui_control_countdown_tick(state->timer);CHECK_FALSE(lv_obj_is_valid(object));
}
#endif

#if LVSERIAL_USE_COLOR_PICKER
TEST_CASE("Color picker supports RGB HSV alpha hex presets and commit notifications", "[control-widgets][widget-suite][color-picker]")
{
    auto* object=ControlWidgets::Create("colorPicker");REQUIRE(object);ControlWidgets::Apply(object,{{"color",0xff336699u},{"showAlpha",true},{"presets",json::array({0xffff0000u,0x8000ff00u})}});Events events;Track(object,events);auto* state=ui_control_color_state(object);REQUIRE(state);
    lv_slider_set_value(state->sliders[0],255,LV_ANIM_OFF);lv_obj_send_event(state->sliders[0],LV_EVENT_VALUE_CHANGED,nullptr);CHECK(ui_control_color_get_value(object)==0xffff6699u);CHECK(events.changed==1);CHECK(events.ready==0);
    lv_obj_send_event(state->sliders[0],LV_EVENT_RELEASED,nullptr);CHECK(events.ready==1);
    lv_textarea_set_text(state->hex,"#0000FF80");lv_obj_send_event(state->hex,LV_EVENT_READY,nullptr);CHECK(ui_control_color_get_value(object)==0x800000ffu);CHECK(events.ready==2);
    const auto saved=ControlWidgets::ToJSON(object);lv_textarea_set_text(state->hex,"#");lv_obj_send_event(state->hex,LV_EVENT_READY,nullptr);CHECK(ControlWidgets::ToJSON(object).at("colorPicker")==saved.at("colorPicker"));
    lv_obj_send_event(state->mode,LV_EVENT_CLICKED,nullptr);CHECK(ControlWidgets::ToJSON(object).at("colorPicker").at("format")=="hsv");
    lv_obj_send_event(lv_obj_get_child(state->swatches,1),LV_EVENT_CLICKED,nullptr);CHECK(ui_control_color_get_value(object)==0x8000ff00u);
    ControlWidgets::Apply(object,{{"color",0xff010203u},{"showAlpha",false}});CHECK_FALSE(ControlWidgets::Set(object,"color",0x00112233u));CHECK(ControlWidgets::Set(object,"color",0xff112233u));CHECK(ControlWidgets::Get(object,"color")==0xff112233u);
    auto record=ControlWidgets::ToJSON(object);auto* copy=ControlWidgets::FromJSON(Protobuf::Decode(Protobuf::Encode(EntityKind::Widget,"colorPicker",record)).data);REQUIRE(copy);CHECK(ControlWidgets::ToJSON(copy).at("colorPicker")==record.at("colorPicker"));lv_obj_delete(copy);lv_obj_delete(object);
}
#endif

#if LVSERIAL_USE_RICH_TEXT
TEST_CASE("Rich text mixes actual span fonts colors and decorations while bindings update text", "[control-widgets][widget-suite][rich-text]")
{
    auto* object=ControlWidgets::Create("richText");REQUIRE(object);
    const auto defaults=ControlWidgets::ToJSON(object);for(const auto& span:defaults.at("richText").at("spans")){CHECK(span.at("size")==0);CHECK(span.at("font").is_null());}
    auto config=ControlWidgets::Normalize("richText",{{"spans",json::array({{{"text","Current "},{"color",0xffeaf3efu},{"size",14}},{{"text","value"},{"color",0xff00ff00u},{"size",24},{"underline",true}}})},{"align","center"}});
    ControlWidgets::Apply(object,config);CHECK(ControlWidgets::Get(object,"text")=="Current value");CHECK(ui_control_rich_count(object)==2);
    ui_control_span_t span{};REQUIRE(ui_control_rich_get_span(object,1,&span));CHECK(span.size==24);CHECK(span.underline);CHECK(span.font==ui_control_font(24));
    const auto saved=ControlWidgets::ToJSON(object);CHECK(saved.at("richText")==config);auto* copy=ControlWidgets::FromJSON(Protobuf::Decode(Protobuf::Encode(EntityKind::Widget,"richText",saved)).data);REQUIRE(copy);CHECK(ControlWidgets::ToJSON(copy).at("richText")==config);lv_obj_delete(copy);
    CHECK(ControlWidgets::Set(object,"text","Current value"));CHECK(ui_control_rich_count(object)==2);CHECK(ControlWidgets::ToJSON(object)==saved);
    Events events;Track(object,events);CHECK(ControlWidgets::Set(object,"text","Replacement"));CHECK(ControlWidgets::Get(object,"text")=="Replacement");CHECK(ui_control_rich_count(object)==1);CHECK(events.changed==0);
    CHECK_FALSE(ControlWidgets::Set(object,"text",std::string(16385,'x')));CHECK(ControlWidgets::Get(object,"text")=="Replacement");
    lv_obj_set_size(object,140,140);lv_obj_update_layout(object);CHECK(lv_obj_get_width(ControlWidgets::Part(object,"Text"))<=lv_obj_get_content_width(object));lv_obj_delete(object);
}
#endif
