#pragma once
#include "LVObject.h"
#include "WidgetRecords.h"
#include "RuntimeFeatures.h"
#include "LVFont.h"
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

#define UI_CONTROL_USE_WEEKLY_SCHEDULE LVSERIAL_USE_WEEKLY_SCHEDULE
#define UI_CONTROL_USE_COUNTDOWN_TIMER LVSERIAL_USE_COUNTDOWN_TIMER
#define UI_CONTROL_USE_COLOR_PICKER LVSERIAL_USE_COLOR_PICKER
#define UI_CONTROL_USE_RICH_TEXT LVSERIAL_USE_RICH_TEXT
#include "ControlWidgetsRuntime.h"

namespace Serialization {
class ControlWidgets {
    static int64_t Integer(const json& value,const char* key,int64_t fallback,int64_t minimum,int64_t maximum)
    {
        const auto found=value.find(key);if(found==value.end())return fallback;
        if(!found->is_number_integer() || (found->is_number_unsigned() && found->get<uint64_t>()>uint64_t(maximum)))
            throw std::invalid_argument(std::string(key)+" must be a whole number in its supported range");
        const auto number=found->get<int64_t>();if(number<minimum||number>maximum)throw std::invalid_argument(std::string(key)+" is outside its supported range");return number;
    }
    static bool Boolean(const json& value,const char* key,bool fallback)
    {const auto found=value.find(key);if(found==value.end())return fallback;if(!found->is_boolean())throw std::invalid_argument(std::string(key)+" must be a checkbox value");return found->get<bool>();}
    static std::string Text(const json& value,const char* key,const std::string& fallback,size_t maximum)
    {const auto result=value.value(key,fallback);if(result.size()>maximum||result.find('\0')!=std::string::npos)throw std::invalid_argument(std::string(key)+" is too long or contains NUL");return result;}
    static std::string Key(const std::string& property){return property.substr(property.find_last_of('/')+1);}
    static void Event(lv_event_t* event)
    {
        if(lv_event_get_code(event)!=LV_EVENT_VALUE_CHANGED&&lv_event_get_code(event)!=LV_EVENT_READY)return;
        auto* root=lv_event_get_current_target_obj(event);if(root!=lv_event_get_target_obj(event))return;
        if(const auto* type=Type(root))PreserveSection(root,type,ToJSON(root).at(type));
    }
public:
    static unsigned Minutes(const std::string& time)
    {
        if(time.size()!=5||time[2]!=':'||time[0]<'0'||time[0]>'2'||time[1]<'0'||time[1]>'9'||time[3]<'0'||time[3]>'5'||time[4]<'0'||time[4]>'9')throw std::invalid_argument("Use a valid 24-hour time in HH:MM format");
        const auto result=unsigned(time[0]-'0')*600+unsigned(time[1]-'0')*60+unsigned(time[3]-'0')*10+unsigned(time[4]-'0');if(result>=1440)throw std::invalid_argument("Use a time between 00:00 and 23:59");return result;
    }
    static std::string Time(unsigned minutes)
    {char text[6];std::snprintf(text,sizeof text,"%02u:%02u",minutes/60,minutes%60);return text;}
    static json Normalize(const std::string& type,const json& input)
    {
        if(!input.is_object())throw std::invalid_argument("Control widget properties must be an object");
        auto record=input;
        if(type=="weeklySchedule"){
            record["title"]=Text(input,"title","Weekly schedule",128);record["enabled"]=Boolean(input,"enabled",true);
            const auto maximum=Integer(input,"maxPeriods",8,1,UI_CONTROL_MAX_PERIODS);record["maxPeriods"]=maximum;
            auto periods=input.value("periods",json::array({{{"days",31},{"start","08:00"},{"end","18:00"},{"enabled",true}}}));
            if(!periods.is_array()||periods.size()>size_t(maximum))throw std::invalid_argument("Schedule periods must fit the configured row limit (maximum 16)");
            for(auto& period:periods){
                if(!period.is_object())throw std::invalid_argument("Each schedule period must be an object");
                period["days"]=Integer(period,"days",31,1,127);
                const auto start=Text(period,"start","08:00",5),end=Text(period,"end","18:00",5);
                if(Minutes(start)==Minutes(end))throw std::invalid_argument("Schedule start and end must differ; overnight periods are allowed");
                period["start"]=start;period["end"]=end;period["enabled"]=Boolean(period,"enabled",true);
            }
            record["periods"]=periods;
        }else if(type=="countdownTimer"){
            record["title"]=Text(input,"title","Countdown",128);
            const auto duration=Integer(input,"duration",300,1,UI_CONTROL_MAX_SECONDS),remaining=Integer(input,"remaining",duration,0,duration);
            const bool running=Boolean(input,"running",false);if(running&&!remaining)throw std::invalid_argument("A running countdown needs a positive remaining duration");
            record["duration"]=duration;record["remaining"]=remaining;record["running"]=running;record["showHours"]=Boolean(input,"showHours",true);record["disabled"]=Boolean(input,"disabled",false);
        }else if(type=="colorPicker"){
            const bool alpha=Boolean(input,"showAlpha",false);record["showAlpha"]=alpha;
            auto color=uint32_t(Integer(input,"color",0xff4caf50u,0,UINT32_MAX));if(!alpha)color|=0xff000000u;record["color"]=color;
            const auto format=Text(input,"format","rgb",3);if(format!="rgb"&&format!="hsv")throw std::invalid_argument("Color picker format must be rgb or hsv");record["format"]=format;
            auto presets=input.value("presets",json::array({0xff4caf50u,0xff2196f3u,0xffffb300u,0xffe91e63u,0xffffffffu,0xff000000u}));
            if(!presets.is_array()||presets.size()>16)throw std::invalid_argument("Color picker accepts at most 16 presets");
            for(auto& preset:presets){if(!preset.is_number_integer()||(preset.is_number_integer()&&!preset.is_number_unsigned()&&preset.get<int64_t>()<0)||preset.get<uint64_t>()>UINT32_MAX)throw std::invalid_argument("Color presets must be unsigned 32-bit ARGB values");if(!alpha)preset=preset.get<uint32_t>()|0xff000000u;}
            record["presets"]=presets;record["disabled"]=Boolean(input,"disabled",false);
        }else if(type=="richText"){
            auto spans=input.value("spans",json::array({{{"text","PanelForge "},{"color",0xffeaf3efu},{"size",0},{"underline",false},{"font",nullptr}},{{"text","rich text"},{"color",0xff78d9b0u},{"size",0},{"underline",false},{"font",nullptr}}}));
            if(!spans.is_array()||spans.size()>UI_CONTROL_MAX_SPANS)throw std::invalid_argument("Rich text accepts at most 64 spans");
            size_t total=0;
            for(auto& span:spans){
                if(!span.is_object())throw std::invalid_argument("Each rich text span must be an object");
                const auto text=Text(span,"text","",UI_CONTROL_MAX_TEXT);if(total+text.size()>UI_CONTROL_MAX_TEXT)throw std::invalid_argument("Rich text is limited to 16384 UTF-8 bytes");total+=text.size();span["text"]=text;
                span["color"]=uint32_t(Integer(span,"color",0xffeaf3efu,0,UINT32_MAX));
                const auto size=unsigned(Integer(span,"size",0,0,32));if(!ui_control_rich_valid_size(size))throw std::invalid_argument("Choose inherited size or 14, 18, 24, or 32 pixels");span["size"]=size;span["underline"]=Boolean(span,"underline",false);
                const auto font=span.value("font",json());
                if(!font.is_null()&&!font.is_object())throw std::invalid_argument("Span font must be a project font, an embedded font, or inherited");
                if(font.is_object()){
                    if(font.contains("projectFont")){if(font.size()!=1||!font["projectFont"].is_string()||font["projectFont"].get<std::string>().empty())throw std::invalid_argument("Span project font reference is invalid");}
                    else if(!font.contains("dsc")||!font["dsc"].is_object()||!font.contains("lineHeight")||!font["lineHeight"].is_number_integer()||font["lineHeight"].get<int64_t>()<1)throw std::invalid_argument("Span font is missing its bitmap font metrics");
                }
                span["font"]=font;
            }
            record["spans"]=spans;const auto align=Text(input,"align","left",8);if(align!="left"&&align!="center"&&align!="right")throw std::invalid_argument("Rich text alignment must be left, center, or right");record["align"]=align;record["wrap"]=Boolean(input,"wrap",true);
        }else throw std::invalid_argument("Unknown control widget type: "+type);
        return record;
    }
    static const char* Type(lv_obj_t* object)
    {
        switch(ui_control_kind(object)){
#if LVSERIAL_USE_WEEKLY_SCHEDULE
        case UI_CONTROL_SCHEDULE:return "weeklySchedule";
#endif
#if LVSERIAL_USE_COUNTDOWN_TIMER
        case UI_CONTROL_COUNTDOWN:return "countdownTimer";
#endif
#if LVSERIAL_USE_COLOR_PICKER
        case UI_CONTROL_COLOR:return "colorPicker";
#endif
#if LVSERIAL_USE_RICH_TEXT
        case UI_CONTROL_RICH:return "richText";
#endif
        default:return nullptr;
        }
    }
    static void SetInteractive(lv_obj_t* object,bool interactive){ui_control_set_interactive(object,interactive);}
    static lv_obj_t* Part(lv_obj_t* object,const std::string& part){return ui_control_part(object,part.c_str());}
    static void Apply(lv_obj_t* object,const json& input)
    {
        const auto* type=Type(object);if(!type)throw std::invalid_argument("Control widget is disabled or unavailable in this LVGL runtime");
        const auto record=Normalize(type,input);bool result=false;
#if LVSERIAL_USE_WEEKLY_SCHEDULE
        if(std::string(type)=="weeklySchedule"){
            std::vector<ui_control_period_t> periods;
            for(const auto& p:record.at("periods"))periods.push_back({p.at("days").get<uint8_t>(),uint16_t(Minutes(p.at("start"))),uint16_t(Minutes(p.at("end"))),p.at("enabled").get<bool>()});
            result=ui_control_schedule_configure(object,record.at("title").get_ref<const std::string&>().c_str(),record.at("enabled").get<bool>(),periods.data(),periods.size(),record.at("maxPeriods").get<size_t>());
        }
#endif
#if LVSERIAL_USE_COUNTDOWN_TIMER
        if(std::string(type)=="countdownTimer")result=ui_control_countdown_configure(object,record.at("title").get_ref<const std::string&>().c_str(),record.at("duration").get<uint32_t>(),record.at("remaining").get<uint32_t>(),record.at("running").get<bool>(),record.at("showHours").get<bool>(),record.at("disabled").get<bool>());
#endif
#if LVSERIAL_USE_COLOR_PICKER
        if(std::string(type)=="colorPicker"){
            const auto presets=record.at("presets").get<std::vector<uint32_t>>();result=ui_control_color_configure(object,record.at("color").get<uint32_t>(),record.at("showAlpha").get<bool>(),record.at("format")=="hsv",presets.data(),presets.size(),record.at("disabled").get<bool>());
        }
#endif
#if LVSERIAL_USE_RICH_TEXT
        if(std::string(type)=="richText"){
            std::vector<ui_control_span_t> spans;
            for(const auto& p:record.at("spans")){
                const lv_font_t* font=nullptr;if(p.at("font").is_object()){
                    if(p.at("font").contains("projectFont"))throw std::invalid_argument("Resolve project span fonts through the project font library before loading the screen");
                    font=&LVFont::FromJSON(p.at("font"));
                }
                spans.push_back({p.at("text").get_ref<const std::string&>().c_str(),p.at("color").get<uint32_t>(),p.at("size").get<unsigned>(),p.at("underline").get<bool>(),font});
            }
            const auto align=record.at("align").get<std::string>();result=ui_control_rich_configure(object,spans.data(),spans.size(),align=="left"?0:align=="center"?1:2,record.at("wrap").get<bool>());
        }
#endif
        if(!result)throw std::invalid_argument("Control configuration was rejected; check the limits and enabled font sizes");
        ui_control_refresh_layout(object);PreserveSection(object,type,record);
    }
    static json ToJSON(lv_obj_t* object)
    {
        const auto* type=Type(object);if(!type)throw std::invalid_argument("Expected a control widget");
        auto record=ReadSection(object,type);
#if LVSERIAL_USE_WEEKLY_SCHEDULE
        if(std::string(type)=="weeklySchedule"){
            auto* state=ui_control_schedule_state(object);record["title"]=lv_label_get_text(state->title);record["enabled"]=state->enabled_value;record["maxPeriods"]=state->maximum;auto periods=json::array();
            for(size_t i=0;i<state->count;++i){auto p=i<record.value("periods",json::array()).size()?record["periods"][i]:json::object();const auto& value=state->periods[i];p["days"]=value.days;p["start"]=Time(value.start);p["end"]=Time(value.end);p["enabled"]=value.enabled;periods.push_back(p);}record["periods"]=periods;
        }
#endif
#if LVSERIAL_USE_COUNTDOWN_TIMER
        if(std::string(type)=="countdownTimer"){
            auto* state=ui_control_countdown_state(object);record["title"]=lv_label_get_text(state->title);record["duration"]=state->duration;record["remaining"]=state->remaining;record["running"]=state->running;record["showHours"]=state->show_hours;record["disabled"]=state->disabled;
        }
#endif
#if LVSERIAL_USE_COLOR_PICKER
        if(std::string(type)=="colorPicker"){
            auto* state=ui_control_color_state(object);record["color"]=state->color;record["showAlpha"]=state->show_alpha;record["format"]=state->hsv?"hsv":"rgb";record["disabled"]=state->disabled;auto presets=json::array();for(size_t i=0;i<state->preset_count;++i)presets.push_back(state->presets[i]);record["presets"]=presets;
        }
#endif
#if LVSERIAL_USE_RICH_TEXT
        if(std::string(type)=="richText"){
            auto* state=ui_control_rich_state(object);auto spans=json::array();
            for(size_t i=0;i<state->count;++i){auto span=i<record.value("spans",json::array()).size()?record["spans"][i]:json::object();const auto& value=state->spans[i];span["text"]=value.text;span["color"]=value.color;span["size"]=value.size;span["underline"]=value.underline;if(!value.font)span["font"]=nullptr;else if(!span.contains("font")||span["font"].is_null())span["font"]=LVFont::ToJSON(*value.font);spans.push_back(span);}record["spans"]=spans;record["align"]=state->align==0?"left":state->align==1?"center":"right";record["wrap"]=state->wrap;
        }
#endif
        return {{"base",LVObject::ToJSON(object)},{type,Normalize(type,record)}};
    }
    static lv_obj_t* Create(const std::string& type,lv_obj_t* parent=nullptr,bool applyDefaults=true)
    {
        lv_obj_t* object=nullptr;if(!parent)parent=lv_screen_active();
#if LVSERIAL_USE_WEEKLY_SCHEDULE
        if(type=="weeklySchedule")object=ui_control_schedule_create(parent);
#endif
#if LVSERIAL_USE_COUNTDOWN_TIMER
        if(type=="countdownTimer")object=ui_control_countdown_create(parent);
#endif
#if LVSERIAL_USE_COLOR_PICKER
        if(type=="colorPicker")object=ui_control_color_create(parent);
#endif
#if LVSERIAL_USE_RICH_TEXT
        if(type=="richText")object=ui_control_rich_create(parent);
#endif
        if(!object)return nullptr;
        try{LVObject::FromJSON(json::object(),object);if(applyDefaults)Apply(object,json::object());lv_obj_add_event_cb(object,Event,LV_EVENT_VALUE_CHANGED,nullptr);lv_obj_add_event_cb(object,Event,LV_EVENT_READY,nullptr);return object;}
        catch(...){lv_obj_delete(object);throw;}
    }
    static lv_obj_t* FromJSON(const json& record)
    {
        for(const auto* type:{"weeklySchedule","countdownTimer","colorPicker","richText"})if(record.contains(type)){
            const auto properties=Normalize(type,record.at(type));auto* object=Create(type,nullptr,false);if(!object)throw std::invalid_argument(std::string(type)+" requires the native LVGL 9.6 backend");
            try{LVObject::FromJSON(record.at("base"),object);Apply(object,properties);LVObject::FromJSON(record.at("base"),object);ui_control_refresh_layout(object);}catch(...){lv_obj_delete(object);throw;}return object;
        }
        return nullptr;
    }
    static json Get(lv_obj_t* object,const std::string& property)
    {
        const auto* type=Type(object);if(!type)throw std::invalid_argument("Expected a control widget");const auto key=Key(property);
#if LVSERIAL_USE_WEEKLY_SCHEDULE
        if(std::string(type)=="weeklySchedule"){if(key=="enabled")return ui_control_schedule_get_enabled(object);if(key=="schedule")return ui_control_schedule_get_schedule(object);}
#endif
#if LVSERIAL_USE_COUNTDOWN_TIMER
        if(std::string(type)=="countdownTimer"){if(key=="duration")return ui_control_countdown_get_duration(object);if(key=="remaining")return ui_control_countdown_get_remaining(object);if(key=="running")return ui_control_countdown_get_running(object);}
#endif
#if LVSERIAL_USE_COLOR_PICKER
        if(std::string(type)=="colorPicker"&&key=="color")return ui_control_color_get_value(object);
#endif
#if LVSERIAL_USE_RICH_TEXT
        if(std::string(type)=="richText"&&key=="text")return ui_control_rich_get_text(object);
#endif
        throw std::invalid_argument("Unsupported control data property");
    }
    static json GetValue(lv_obj_t* object,const std::string& property){return Get(object,property);}
    static bool Set(lv_obj_t* object,const std::string& property,const json& value)
    {
        const auto* type=Type(object);if(!type)return false;const auto key=Key(property);
#if LVSERIAL_USE_WEEKLY_SCHEDULE
        if(std::string(type)=="weeklySchedule"){if(key=="enabled"&&value.is_boolean())return ui_control_schedule_set_enabled(object,value.get<bool>());if(key=="schedule"&&value.is_string()){const auto text=value.get<std::string>();return text.find('\0')==std::string::npos&&ui_control_schedule_set_schedule(object,text.c_str());}}
#endif
#if LVSERIAL_USE_COUNTDOWN_TIMER
        if(std::string(type)=="countdownTimer"){
            if(key=="running"&&value.is_boolean())return ui_control_countdown_set_running(object,value.get<bool>());
            if((key=="duration"||key=="remaining")&&value.is_number_integer()&&!(value.is_number_unsigned()&&value.get<uint64_t>()>UI_CONTROL_MAX_SECONDS)){
                const auto number=value.get<int64_t>();if(number<0||number>UI_CONTROL_MAX_SECONDS)return false;return key=="duration"?ui_control_countdown_set_duration(object,uint32_t(number)):ui_control_countdown_set_remaining(object,uint32_t(number));}
        }
#endif
#if LVSERIAL_USE_COLOR_PICKER
        if(std::string(type)=="colorPicker"&&key=="color"&&value.is_number_integer()){
            if((value.is_number_unsigned()&&value.get<uint64_t>()>UINT32_MAX)||(!value.is_number_unsigned()&&value.get<int64_t>()<0))return false;
            const auto number=value.get<uint32_t>();
            if(!ui_control_color_get_show_alpha(object)&&(number>>24)!=255)return false;
            return ui_control_color_set_value(object,number);
        }
#endif
#if LVSERIAL_USE_RICH_TEXT
        if(std::string(type)=="richText"&&key=="text"&&value.is_string()){const auto text=value.get<std::string>();return text.find('\0')==std::string::npos&&ui_control_rich_set_text(object,text.c_str());}
#endif
        return false;
    }
    static bool SetValue(lv_obj_t* object,const std::string& property,const json& value){return Set(object,property,value);}
};
}
