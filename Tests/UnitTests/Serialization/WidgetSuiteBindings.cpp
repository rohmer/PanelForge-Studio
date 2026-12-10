#include "catch.hpp"
#include <Serialization/PersistentSettings.h>
#include <Serialization/ControlWidgets.h>
#include <Serialization/DataWidgets.h>
#include <algorithm>
namespace {
using namespace Serialization;
using json=nlohmann::json;
VariableData Make(const json& widget,const std::string& path,const std::string& type="string")
{return PersistentSettings::MakeVariable(widget,0,1,path,{{"key","fixture"},{"type",type}},VariableBindingDirection::ToWidget,"fixture");}
PersistentSettings::PropertyChoice Choice(const json& widget,const char* path)
{const auto choices=PersistentSettings::Properties(widget);const auto found=std::find_if(choices.begin(),choices.end(),[&](const auto& choice){return choice.path==path;});REQUIRE(found!=choices.end());return *found;}
}
TEST_CASE("Native widget settings derive canonical defaults without creating LVGL objects", "[widget-suite][persistent-settings]")
{
    const json weekly={{"weeklySchedule",{{"periods",json::array({{{"days",127},{"start","20:00"},{"end","06:00"},{"enabled",false}}})}}}};
    CHECK(Make(weekly,"/weeklySchedule/schedule").defaultValue=="127,1200,360,0");
    CHECK(Make({{"weeklySchedule",json::object()}},"/weeklySchedule/enabled","bool").defaultValue==true);
    const json list={{"searchableList",{{"multiple",true},{"options",json::array({{{"id",30},{"text","First"}},{{"id",10},{"text","Second"}}})},{"selected",json::array({10,30})}}}};
    CHECK(Make(list,"/searchableList/selected").defaultValue=="[30,10]");
    auto single=list;single["searchableList"]["multiple"]=false;single["searchableList"]["selected"]=json::array({30});
    CHECK(Make(single,"/searchableList/selectedId","int64").defaultValue==30);
    CHECK_THROWS(Make(list,"/searchableList/selectedId","int64"));CHECK_THROWS(Make(single,"/searchableList/selected"));
    const json empty={{"searchableList",json::object()}};
    CHECK(Make({{"searchableList",{{"multiple",true}}}},"/searchableList/selected").defaultValue=="[]");
    CHECK(Make(empty,"/searchableList/selectedId","int64").defaultValue==0);
    const json rich={{"richText",{{"spans",json::array({{{"text","Temperature: "}},{{"text","normal"},{"underline",true}}})}}}};
    CHECK(Make(rich,"/richText/text").defaultValue=="Temperature: normal");
    CHECK(Make({{"countdownTimer",json::object()}},"/countdownTimer/duration","int64").defaultValue==300);
    CHECK(Make({{"colorPicker",{{"color",0x00123456}}}},"/colorPicker/color","uint64").defaultValue==UINT32_C(0xff123456));
}
TEST_CASE("Native widget persistence offers semantic setting types and excludes changing telemetry", "[widget-suite][persistent-settings]")
{
    for(const auto& item:std::vector<std::pair<json,std::string>>{
        {{{"weeklySchedule",json::object()}},"/weeklySchedule/schedule"},
        {{{"richText",json::object()}},"/richText/text"},
        {{{"searchableList",{{"multiple",true}}}},"/searchableList/selected"}}) {
        CHECK(Choice(item.first,item.second.c_str()).types==std::vector<std::string>{"string"});
        CHECK_THROWS(Make(item.first,item.second,"date"));CHECK_THROWS(Make(item.first,item.second,"time"));
    }
    for(const auto& item:std::vector<std::pair<json,std::string>>{
        {{{"colorPicker",json::object()}},"/colorPicker/color"},
        {{{"searchableList",json::object()}},"/searchableList/selectedId"}}) {
        const auto choice=Choice(item.first,item.second.c_str());
        CHECK(choice.types==std::vector<std::string>{"int64","uint64"});
        CHECK_THROWS(Make(item.first,item.second,"timestamp"));CHECK_THROWS(Make(item.first,item.second,"duration"));
    }
    CHECK(Choice({{"countdownTimer",json::object()}},"/countdownTimer/duration").types==std::vector<std::string>{"int64","uint64"});
    CHECK_THROWS(Make({{"countdownTimer",json::object()}},"/countdownTimer/duration","duration"));
    for(const char* kind:{"telemetryCard","liveTrend"}) {
        const json widget={{kind,json::object()}};
        const auto settings=PersistentSettings::Properties(widget);
        CHECK(std::none_of(settings.begin(),settings.end(),[&](const auto& property){return property.path==std::string("/")+kind+"/value";}));
        const auto properties=LVVariable::BindingProperties(widget,VariableType::Float);
        const auto found=std::find_if(properties.begin(),properties.end(),[&](const auto& property){return property.path==std::string("/")+kind+"/value";});
        REQUIRE(found!=properties.end());CHECK_FALSE(found->readable);
    }
}
