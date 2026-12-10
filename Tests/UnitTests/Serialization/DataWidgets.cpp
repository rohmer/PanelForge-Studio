#include "catch.hpp"
#include <Serialization/DataWidgets.h>
#include <Serialization/ObjectSerializer.h>
#include <Serialization/Protobuf.h>
#include <Serialization/Xml.h>
#include <cmath>
#include <limits>
#include <string>
#include <vector>

#if LVSERIAL_USE_TELEMETRY_CARD && LVSERIAL_USE_LIVE_TREND && LVSERIAL_USE_ALARM_LIST && LVSERIAL_USE_SEARCHABLE_LIST
using namespace Serialization;
namespace {
void CountDataEvents(lv_event_t* event) {if(lv_event_get_code(event)==LV_EVENT_VALUE_CHANGED)++*static_cast<unsigned*>(lv_event_get_user_data(event));}
json ExampleData(const std::string& type) {
    if(type=="telemetryCard")return {{"title","Temperature"},{"unit","C"},{"value",23.25},{"precision",2},{"hasSample",true}};
    if(type=="liveTrend")return {{"capacity",16},{"samples",json::array({{{"timestamp",1000},{"value",21.5}},{{"timestamp",2000},{"value",23.25}}})},{"showThresholds",true},{"thresholdLow",20},{"thresholdHigh",30}};
    if(type=="alarmList")return {{"selected",10},{"events",json::array({{{"id",10},{"timestamp",1000},{"severity","warning"},{"text","Low tank"},{"active",true},{"acknowledged",false}},{{"id",11},{"timestamp",2000},{"severity","info"},{"text","Refilled"},{"active",false},{"acknowledged",true}}})}};
    return {{"multiple",true},{"options",json::array({{{"id",10},{"text","Basil"},{"description","Herb"}},{{"id",20},{"text","Lettuce"},{"description","Leafy green"}},{{"id",30},{"text","Unavailable"},{"disabled",true}}})},{"selected",json::array({20})}};
}
}

TEST_CASE("Data widget records round trip through JSON Protobuf and XML with stable data", "[data-widgets][serialization]") {
    for(const std::string type:{"telemetryCard","liveTrend","alarmList","searchableList"}) {
        CAPTURE(type);const auto settings=DataWidgets::Normalize(type,ExampleData(type));
        auto* object=DataWidgets::FromJSON({{"base",{{"coords",{{"x",12},{"y",16},{"width",350},{"height",280}}}}},{type,settings}});
        REQUIRE(object);CHECK(std::string(DataWidgets::Type(object))==type);
        const auto original=DataWidgets::ToJSON(object);CHECK(original.at(type)==settings);
        CHECK(lv_obj_get_x(object)==12);CHECK(lv_obj_get_y(object)==16);CHECK(lv_obj_get_width(object)==350);CHECK(lv_obj_get_height(object)==280);
        for(const auto& serialized:{json::parse(original.dump()),Protobuf::Decode(Protobuf::Encode(EntityKind::Widget,type,original)).data,
              Xml::Decode(Xml::Encode(EntityKind::Widget,type,original)).data}) {
            auto* restored=DataWidgets::FromJSON(serialized);REQUIRE(restored);CHECK(DataWidgets::ToJSON(restored).at(type)==settings);lv_obj_delete(restored);
        }
        lv_obj_delete(object);
    }
}

TEST_CASE("Telemetry uses finite double values threshold states and stale detection", "[data-widgets][telemetry]") {
    auto* object=DataWidgets::Create("telemetryCard");REQUIRE(object);
    DataWidgets::Apply(object,{{"title","Temperature"},{"unit","C"},{"value",21.5},{"warningLow",10},{"warningHigh",35},{"criticalLow",0},{"criticalHigh",50},{"staleAfterMs",1000},{"hasSample",true}});
    unsigned events=0;lv_obj_add_event_cb(object,CountDataEvents,LV_EVENT_VALUE_CHANGED,&events);
    CHECK(DataWidgets::SetValue(object,26.25));CHECK(DataWidgets::GetValue(object)==26.25);CHECK(events==0);
    CHECK_FALSE(DataWidgets::SetValue(object,std::numeric_limits<double>::infinity()));CHECK(DataWidgets::GetValue(object)==26.25);
    CHECK(std::string(lv_label_get_text(DataWidgets::Part(object,"Status")))=="Current value");
    REQUIRE(DataWidgets::SetValue(object,51.0));CHECK(std::string(lv_label_get_text(DataWidgets::Part(object,"Status")))=="Critical threshold");
    lv_tick_inc(1001);ui_data_telemetry_timer(ui_data_telemetry_state(object)->timer);
    CHECK(std::string(lv_label_get_text(DataWidgets::Part(object,"Status")))=="Stale data");
    CHECK(DataWidgets::ToJSON(object).at("telemetryCard").at("hasSample")==true);
    CHECK_THROWS(DataWidgets::Normalize("telemetryCard",{{"warningLow",101},{"warningHigh",100}}));
    CHECK_THROWS(DataWidgets::Normalize("telemetryCard",{{"precision",7}}));lv_obj_delete(object);
}

TEST_CASE("Data widgets restore their intrinsic layout after authored root style snapshots", "[data-widgets][layout][fonts]") {
    for(const std::string type:{"telemetryCard","liveTrend","alarmList","searchableList"}) {
        CAPTURE(type);
        auto* object=DataWidgets::FromJSON({{"base",{{"coords",{{"width",350},{"height",280}}},{"nativeStyles",json::array({{{"selector",0},{"values",{{"width",350},{"height",280},{"bg_color",0x123456}}}}})}}},{type,ExampleData(type)}});
        REQUIRE(object);CHECK(lv_obj_get_style_layout(object,LV_PART_MAIN)==LV_LAYOUT_FLEX);CHECK(lv_obj_get_style_flex_flow(object,LV_PART_MAIN)==LV_FLEX_FLOW_COLUMN);CHECK((lv_color_to_u32(lv_obj_get_style_bg_color(object,LV_PART_MAIN))&0xffffffu)==0x123456u);
        lv_obj_update_layout(object);auto* title=DataWidgets::Part(object,"Title");REQUIRE(title);lv_area_t heading{},next{};lv_obj_get_coords(title,&heading);lv_obj_get_coords(lv_obj_get_child(object,1),&next);CHECK(next.y1>heading.y1);
#if LV_FONT_MONTSERRAT_24
        lv_obj_set_style_text_font(object,&lv_font_montserrat_24,LV_PART_MAIN);
        CHECK(lv_obj_get_style_text_font(title,LV_PART_MAIN)==&lv_font_montserrat_24);

#endif
        lv_obj_delete(object);
    }
}

TEST_CASE("Live trends bound their ring storage preserve timestamps and accept sensor outliers", "[data-widgets][trend][performance]") {
    auto* object=DataWidgets::Create("liveTrend");REQUIRE(object);DataWidgets::Apply(object,{{"capacity",16},{"min",0},{"max",100}});
    const auto bytes=ui_data_owned_bytes(object);
    for(unsigned index=0;index<80;++index)REQUIRE(ui_data_trend_append(object,index*0.25,uint64_t(index)*1000));
    const auto record=DataWidgets::ToJSON(object).at("liveTrend");REQUIRE(record.at("samples").size()==16);
    CHECK(record.at("samples").front().at("timestamp")==64000);CHECK(record.at("samples").back().at("timestamp")==79000);
    CHECK(ui_data_owned_bytes(object)==bytes);CHECK(DataWidgets::GetValue(object)==19.75);
    CHECK_FALSE(ui_data_trend_append(object,1,100));CHECK(DataWidgets::GetValue(object)==19.75);
    CHECK(DataWidgets::SetValue(object,5000000000.25));CHECK(DataWidgets::GetValue(object)==5000000000.25);
    CHECK(DataWidgets::SetValue(object,900,"historySeconds"));CHECK(DataWidgets::GetValue(object,"historySeconds")==900);
    CHECK_FALSE(DataWidgets::SetValue(object,17,"historySeconds"));
    CHECK_THROWS(DataWidgets::Normalize("liveTrend",{{"min",5},{"max",5}}));
    CHECK_THROWS(DataWidgets::Normalize("liveTrend",{{"samples",json::array({{{"timestamp",2},{"value",1}},{{"timestamp",1},{"value",2}}})}}));
    lv_obj_delete(object);
}

TEST_CASE("Alarm histories evict old entries retain stable IDs and acknowledge selected events", "[data-widgets][alarms]") {
    auto* object=DataWidgets::Create("alarmList");REQUIRE(object);DataWidgets::Apply(object,{{"capacity",2}});
    const ui_data_alarm_event_t first{10,1000,1,"Low tank",true,false},second{11,2000,2,"Pump fault",true,false},third{12,3000,0,"Recovered",false,true};
    REQUIRE(ui_data_alarm_append(object,&first));REQUIRE(ui_data_alarm_append(object,&second));REQUIRE(DataWidgets::SetValue(object,10,"selected"));REQUIRE(ui_data_alarm_append(object,&third));
    CHECK(DataWidgets::GetValue(object,"selected")==0);CHECK_FALSE(DataWidgets::SetValue(object,10,"selected"));REQUIRE(DataWidgets::SetValue(object,11,"selected"));
    unsigned ready=0;lv_obj_add_event_cb(object,[](lv_event_t* event){++*static_cast<unsigned*>(lv_event_get_user_data(event));},LV_EVENT_READY,&ready);
    lv_obj_send_event(DataWidgets::Part(object,"Acknowledge"),LV_EVENT_CLICKED,nullptr);
    CHECK(ready==1);const auto events=DataWidgets::ToJSON(object).at("alarmList").at("events");REQUIRE(events.size()==2);CHECK(events[0].at("id")==11);CHECK(events[0].at("acknowledged")==true);
    CHECK(ui_data_alarm_set_filter(object,1));CHECK(ui_data_alarm_get_filter(object)==1);CHECK_FALSE(ui_data_alarm_set_filter(object,3));
    CHECK_THROWS(DataWidgets::Normalize("alarmList",{{"events",json::array({{{"id",1}},{{"id",1}}})}}));
    lv_obj_delete(object);
}

TEST_CASE("Searchable lists recycle a bounded row pool and keep selection stable across filtering", "[data-widgets][list][performance]") {
    auto options=json::array();for(unsigned id=1;id<=4096;++id)options.push_back({{"id",id},{"text","Item "+std::to_string(id)},{"description","Description"},{"disabled",id==10}});
    auto* object=DataWidgets::Create("searchableList");REQUIRE(object);DataWidgets::Apply(object,{{"multiple",true},{"options",options},{"visibleRows",5}});
    auto* view=DataWidgets::Part(object,"List");REQUIRE(view);CHECK(lv_obj_get_child_count(view)==14);
    CHECK(DataWidgets::SetValue(object,std::string("[2,4096]"),"selected"));CHECK(DataWidgets::GetValue(object,"selected")=="[2,4096]");
    CHECK(DataWidgets::SetValue(object,"Item 4096","query"));CHECK(lv_obj_get_child_count(view)==14);CHECK(std::string(lv_label_get_text(DataWidgets::Part(object,"Status"))).find("1 of 4096")!=std::string::npos);
    CHECK(DataWidgets::GetValue(object,"selectedId")==2);CHECK_FALSE(DataWidgets::SetValue(object,10,"selectedId"));CHECK_FALSE(DataWidgets::SetValue(object,std::string("[2,2]"),"selected"));CHECK_FALSE(DataWidgets::SetValue(object,std::string("[9999]"),"selected"));
    CHECK(DataWidgets::SetValue(object,"Item","query"));auto* query=DataWidgets::Part(object,"Search");lv_textarea_set_cursor_pos(query,2);CHECK(DataWidgets::SetValue(object,"Item","query"));CHECK(lv_textarea_get_cursor_pos(query)==2);
    DataWidgets::SetInteractive(object,false);lv_obj_send_event(ui_data_list_state(object)->rows[0].button,LV_EVENT_CLICKED,nullptr);CHECK(DataWidgets::GetValue(object,"selectedId")==2);
    const auto saved=DataWidgets::ToJSON(object);CHECK(saved.at("searchableList").at("selected")==json::array({2,4096}));
    CHECK_THROWS(DataWidgets::Normalize("searchableList",{{"multiple",false},{"options",options},{"selected",json::array({1,2})}}));
    lv_obj_delete(object);
}
TEST_CASE("Search queries enforce a UTF-8 byte limit without cutting off existing text", "[data-widgets][list][utf8]") {
    auto* object=DataWidgets::Create("searchableList");REQUIRE(object);auto* field=DataWidgets::Part(object,"Search");
    std::string full;for(unsigned index=0;index<64;++index)full+=u8"\u00e9";REQUIRE(full.size()==128);REQUIRE(ui_data_list_set_query(object,full.c_str()));
    unsigned changes=0;lv_obj_add_event_cb(object,CountDataEvents,LV_EVENT_VALUE_CHANGED,&changes);lv_textarea_set_cursor_pos(field,17);lv_textarea_add_char(field,'x');
    CHECK(std::string(ui_data_list_get_query(object))==full);CHECK(std::string(lv_textarea_get_text(field))==full);CHECK(lv_textarea_get_cursor_pos(field)==17);CHECK(changes==0);
    lv_textarea_delete_char(field);CHECK(std::strlen(ui_data_list_get_query(object))==126);CHECK(lv_textarea_get_cursor_pos(field)==16);CHECK(changes==1);
    lv_textarea_add_char(field,'x');const auto accepted=std::string(ui_data_list_get_query(object));REQUIRE(accepted.size()==127);REQUIRE(accepted.substr(33)==full.substr(34));
    const auto caret=lv_textarea_get_cursor_pos(field);lv_textarea_add_text(field,u8"\U0001f33f");CHECK(std::string(ui_data_list_get_query(object))==accepted);CHECK(lv_textarea_get_cursor_pos(field)==caret);
    CHECK_FALSE(ui_data_list_set_query(object,(full+"x").c_str()));const char invalid[]={char(0xc0),char(0xaf),0};CHECK_FALSE(ui_data_list_set_query(object,invalid));CHECK(std::string(ui_data_list_get_query(object))==accepted);
    CHECK_THROWS(DataWidgets::Normalize("searchableList",{{"query",std::string(invalid)}}));
    lv_label_set_text(lv_textarea_get_label(field),invalid);lv_obj_send_event(field,LV_EVENT_VALUE_CHANGED,nullptr);CHECK(std::string(lv_textarea_get_text(field))==accepted);CHECK(lv_textarea_get_cursor_pos(field)==caret);CHECK(ui_data_query_valid(ui_data_list_get_query(object)));
    lv_obj_delete(object);
}
TEST_CASE("Expanded virtual data views keep every logical row reachable", "[data-widgets][layout][virtualization]") {
    auto options=json::array(),events=json::array();for(unsigned index=1;index<=20;++index){options.push_back({{"id",index},{"text","Item "+std::to_string(index)}});events.push_back({{"id",index},{"text","Event "+std::to_string(index)}});}
    auto* list=DataWidgets::Create("searchableList");REQUIRE(list);DataWidgets::Apply(list,{{"visibleRows",4},{"options",options}});lv_obj_set_size(list,350,1000);lv_obj_update_layout(list);
    auto* view=DataWidgets::Part(list,"List");CHECK(lv_obj_get_content_height(view)<=4*ui_data_row_height(list));lv_obj_scroll_to_y(view,2000,LV_ANIM_OFF);lv_obj_update_layout(list);lv_obj_t* last=nullptr;for(auto& row:ui_data_list_state(list)->rows)if(row.item==19)last=row.button;REQUIRE(last);lv_obj_send_event(last,LV_EVENT_CLICKED,nullptr);CHECK(ui_data_list_get_value(list)==20);lv_obj_delete(list);
    auto* alarm=DataWidgets::Create("alarmList");REQUIRE(alarm);DataWidgets::Apply(alarm,{{"events",events}});lv_obj_set_size(alarm,350,1000);lv_obj_update_layout(alarm);view=DataWidgets::Part(alarm,"List");CHECK(lv_obj_get_content_height(view)<=8*ui_data_row_height(alarm));lv_obj_scroll_to_y(view,2000,LV_ANIM_OFF);lv_obj_update_layout(alarm);last=nullptr;for(auto& row:ui_data_alarm_state(alarm)->rows)if(row.item==0)last=row.button;REQUIRE(last);lv_obj_send_event(last,LV_EVENT_CLICKED,nullptr);CHECK(ui_data_alarm_get_selected(alarm)==1);lv_obj_delete(alarm);
}
#endif
