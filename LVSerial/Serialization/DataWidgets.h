#pragma once
#include "LVObject.h"
#include "WidgetRecords.h"
#include "RuntimeFeatures.h"
#include <algorithm>
#include <cmath>
#include <set>
#include <stdexcept>
#include <vector>
#include <limits>
#define UI_DATA_USE_TELEMETRY_CARD LVSERIAL_USE_TELEMETRY_CARD
#define UI_DATA_USE_LIVE_TREND LVSERIAL_USE_LIVE_TREND
#define UI_DATA_USE_ALARM_LIST LVSERIAL_USE_ALARM_LIST
#define UI_DATA_USE_SEARCHABLE_LIST LVSERIAL_USE_SEARCHABLE_LIST
#include "DataWidgetsRuntime.h"

namespace Serialization {
class DataWidgets {
    static std::string Text(const json& record,const char* key,const char* fallback,size_t maximum) {
        const auto found=record.find(key);if(found!=record.end()&&!found->is_string())throw std::invalid_argument(std::string(key)+" must be text");
        const auto text=record.value(key,std::string(fallback));if(text.size()>maximum||text.find('\0')!=std::string::npos)throw std::invalid_argument(std::string(key)+" exceeds its text limit or contains NUL");return text;
    }
    static bool Flag(const json& record,const char* key,bool fallback) {
        const auto found=record.find(key);if(found!=record.end()&&!found->is_boolean())throw std::invalid_argument(std::string(key)+" must be a checkbox value");return record.value(key,fallback);
    }
    static double Number(const json& record,const char* key,double fallback) {
        const auto found=record.find(key);if(found==record.end())return fallback;if(!found->is_number()||!std::isfinite(found->get<double>()))throw std::invalid_argument(std::string(key)+" must be finite");return found->get<double>();
    }
    static uint64_t Integer(const json& record,const char* key,uint64_t fallback,uint64_t low,uint64_t high) {
        const auto found=record.find(key);if(found==record.end())return fallback;if(!found->is_number_integer()||(found->is_number_integer()&&!found->is_number_unsigned()&&found->get<int64_t>()<0))throw std::invalid_argument(std::string(key)+" must be a nonnegative integer");const auto value=found->get<uint64_t>();if(value<low||value>high)throw std::invalid_argument(std::string(key)+" is outside its supported range");return value;
    }
    static const json& Array(const json& record,const char* key) {
        static const json empty=json::array();const auto found=record.find(key);if(found==record.end())return empty;if(!found->is_array())throw std::invalid_argument(std::string(key)+" must be a list");return *found;
    }
    static void Event(lv_event_t* event) {
        if(lv_event_get_target_obj(event)!=lv_event_get_current_target_obj(event))return;
        if(lv_event_get_code(event)!=LV_EVENT_VALUE_CHANGED&&lv_event_get_code(event)!=LV_EVENT_READY)return;
        auto* object=lv_event_get_current_target_obj(event);const auto* type=Type(object);if(type)PreserveSection(object,type,Current(object));
    }
    static json Current(lv_obj_t* object) {
        const auto* type=Type(object);if(!type)throw std::invalid_argument("Expected a native data widget");auto record=ReadSection(object,type);
#if LVSERIAL_USE_TELEMETRY_CARD
        if(std::string(type)=="telemetryCard") {auto* state=ui_data_telemetry_state(object);record["value"]=state->value;record["hasSample"]=state->has_sample;}
#endif
#if LVSERIAL_USE_LIVE_TREND
        if(std::string(type)=="liveTrend") {auto* state=ui_data_trend_state(object);record["value"]=state->value;record["historySeconds"]=state->history_seconds;auto samples=json::array();for(size_t i=0;i<state->count;++i){const auto sample=ui_data_trend_sample_at(state,i);samples.push_back({{"timestamp",sample.timestamp},{"value",sample.value}});}record["samples"]=std::move(samples);}
#endif
#if LVSERIAL_USE_ALARM_LIST
        if(std::string(type)=="alarmList") {auto* state=ui_data_alarm_state(object);record["selected"]=state->selected;record["filter"]=state->filter_value==1?"active":state->filter_value==2?"unacknowledged":"all";auto events=json::array();for(size_t i=0;i<state->count;++i){const auto& item=state->events[i];events.push_back({{"id",item.id},{"timestamp",item.timestamp},{"severity",item.severity==2?"critical":item.severity==1?"warning":"info"},{"text",item.text},{"active",item.active},{"acknowledged",item.acknowledged}});}record["events"]=std::move(events);}
#endif
#if LVSERIAL_USE_SEARCHABLE_LIST
        if(std::string(type)=="searchableList") {auto* state=ui_data_list_state(object);record["query"]=ui_data_list_get_query(object);auto selected=json::array();for(size_t i=0;i<state->count;++i)if(state->selected[i])selected.push_back(state->options[i].id);record["selected"]=std::move(selected);}
#endif
        return Normalize(type,record);
    }
public:
    static json Normalize(const std::string& type,const json& input) {
        if(!input.is_object())throw std::invalid_argument("Data widget properties must be an object");
        auto record=input;
        record["title"]=Text(input,"title",type=="telemetryCard"?"Sensor value":type=="liveTrend"?"Live trend":type=="alarmList"?"Events":"Select an item",256);
        if(type=="telemetryCard") {
            record["unit"]=Text(input,"unit","",32);record["value"]=Number(input,"value",0);record["precision"]=Integer(input,"precision",1,0,6);
            record["criticalLow"]=Number(input,"criticalLow",-10);record["warningLow"]=Number(input,"warningLow",0);record["warningHigh"]=Number(input,"warningHigh",100);record["criticalHigh"]=Number(input,"criticalHigh",110);
            if(record["criticalLow"].get<double>()>record["warningLow"].get<double>()||record["warningLow"].get<double>()>record["warningHigh"].get<double>()||record["warningHigh"].get<double>()>record["criticalHigh"].get<double>())throw std::invalid_argument("Thresholds must increase: Critical low, Warning low, Warning high, Critical high");
            record["staleAfterMs"]=Integer(input,"staleAfterMs",10000,0,86400000);record["showStatus"]=Flag(input,"showStatus",true);record["hasSample"]=Flag(input,"hasSample",false);
        } else if(type=="liveTrend") {
            record["unit"]=Text(input,"unit","",32);record["min"]=Number(input,"min",0);record["max"]=Number(input,"max",100);
            if(record["min"].get<double>()>=record["max"].get<double>()||!std::isfinite(record["max"].get<double>()-record["min"].get<double>()))throw std::invalid_argument("Trend minimum must be below its maximum with a finite span");
            const auto capacity=Integer(input,"capacity",128,16,1024);record["capacity"]=capacity;const auto seconds=Integer(input,"historySeconds",300,60,3600);if(seconds!=60&&seconds!=300&&seconds!=900&&seconds!=3600)throw std::invalid_argument("Trend history must be 60, 300, 900, or 3600 seconds");record["historySeconds"]=seconds;
            record["thresholdLow"]=Number(input,"thresholdLow",record["min"].get<double>());record["thresholdHigh"]=Number(input,"thresholdHigh",record["max"].get<double>());if(record["thresholdLow"].get<double>()>record["thresholdHigh"].get<double>())throw std::invalid_argument("Trend threshold low must not exceed threshold high");record["showThresholds"]=Flag(input,"showThresholds",false);
            const auto& samples=Array(input,"samples");if(samples.size()>capacity)throw std::invalid_argument("Trend samples exceed its bounded capacity");auto normalized=json::array();uint64_t previous=0;for(const auto& sample:samples){if(!sample.is_object())throw std::invalid_argument("Trend sample must be an object");const auto timestamp=Integer(sample,"timestamp",0,0,9007199254740991ull);if(!normalized.empty()&&timestamp<previous)throw std::invalid_argument("Trend timestamps must be monotonic milliseconds");const auto value=Number(sample,"value",0);normalized.push_back({{"timestamp",timestamp},{"value",value}});previous=timestamp;}record["samples"]=std::move(normalized);record["value"]=record["samples"].empty()?Number(input,"value",0):record["samples"].back().at("value").get<double>();
        } else if(type=="alarmList") {
            const auto capacity=Integer(input,"capacity",100,1,1024);record["capacity"]=capacity;const auto filter=Text(input,"filter","all",32);if(filter!="all"&&filter!="active"&&filter!="unacknowledged")throw std::invalid_argument("Alarm filter must be all, active, or unacknowledged");record["filter"]=filter;const auto selected=Integer(input,"selected",0,0,UINT32_MAX);record["selected"]=selected;
            const auto& events=Array(input,"events");if(events.size()>capacity)throw std::invalid_argument("Events exceed the bounded history capacity");std::set<uint64_t> ids;auto normalized=json::array();for(const auto& event:events){if(!event.is_object())throw std::invalid_argument("Each event must be an object");const auto id=Integer(event,"id",0,1,UINT32_MAX);if(!ids.insert(id).second)throw std::invalid_argument("Event IDs must be unique and positive");const auto severity=Text(event,"severity","info",16);if(severity!="info"&&severity!="warning"&&severity!="critical")throw std::invalid_argument("Severity must be info, warning, or critical");normalized.push_back({{"id",id},{"timestamp",Integer(event,"timestamp",0,0,9007199254740991ull)},{"severity",severity},{"text",Text(event,"text","Event",512)},{"active",Flag(event,"active",true)},{"acknowledged",Flag(event,"acknowledged",false)}});}if(selected&&!ids.count(selected))throw std::invalid_argument("Selected event ID is missing");record["events"]=std::move(normalized);
        } else if(type=="searchableList") {
            record["query"]=Text(input,"query","",128);if(!ui_data_query_valid(record["query"].get_ref<const std::string&>().c_str()))throw std::invalid_argument("Search text must contain valid UTF-8 within 128 bytes");record["multiple"]=Flag(input,"multiple",false);record["visibleRows"]=Integer(input,"visibleRows",5,3,12);const auto& options=Array(input,"options");if(options.size()>4096)throw std::invalid_argument("Searchable list supports at most 4096 data items");std::set<uint64_t> ids,enabled;auto normalized=json::array();for(const auto& option:options){if(!option.is_object())throw std::invalid_argument("List option must be an object");const auto id=Integer(option,"id",0,1,UINT32_MAX);if(!ids.insert(id).second)throw std::invalid_argument("Option IDs must be unique and positive");const auto disabled=Flag(option,"disabled",false);if(!disabled)enabled.insert(id);normalized.push_back({{"id",id},{"text",Text(option,"text","Item",256)},{"description",Text(option,"description","",256)},{"icon",Text(option,"icon","",32)},{"disabled",disabled}});}record["options"]=std::move(normalized);const auto& selected=Array(input,"selected");if(!record["multiple"].get<bool>()&&selected.size()>1)throw std::invalid_argument("Single selection accepts at most one item");std::set<uint64_t> chosen;for(const auto& id:selected){if(!id.is_number_integer()||(!id.is_number_unsigned()&&id.get<int64_t>()<0))throw std::invalid_argument("Selected IDs must be positive integers");const auto number=id.get<uint64_t>();if(!enabled.count(number)||!chosen.insert(number).second)throw std::invalid_argument("Selected ID is missing, disabled, or duplicated");}auto canonical=json::array();for(const auto& option:record["options"])if(chosen.count(option["id"].get<uint64_t>()))canonical.push_back(option["id"]);record["selected"]=std::move(canonical);
        } else throw std::invalid_argument("Unknown data widget: "+type);
        return record;
    }
    static const char* Type(lv_obj_t* object) {
#if LVSERIAL_USE_TELEMETRY_CARD
        if(ui_data_telemetry_is(object))return "telemetryCard";
#endif
#if LVSERIAL_USE_LIVE_TREND
        if(ui_data_trend_is(object))return "liveTrend";
#endif
#if LVSERIAL_USE_ALARM_LIST
        if(ui_data_alarm_is(object))return "alarmList";
#endif
#if LVSERIAL_USE_SEARCHABLE_LIST
        if(ui_data_list_is(object))return "searchableList";
#endif
        (void)object;return nullptr;
    }
    static void SetInteractive(lv_obj_t* object,bool enabled) {
#if LVSERIAL_USE_TELEMETRY_CARD || LVSERIAL_USE_LIVE_TREND || LVSERIAL_USE_ALARM_LIST || LVSERIAL_USE_SEARCHABLE_LIST
        ui_data_set_interactive(object,enabled);
#else
        (void)object;(void)enabled;
#endif
    }
    static lv_obj_t* Part(lv_obj_t* object,const std::string& name) {
#if LVSERIAL_USE_TELEMETRY_CARD
        if(ui_data_telemetry_is(object))return ui_data_telemetry_part(object,name.c_str());
#endif
#if LVSERIAL_USE_LIVE_TREND
        if(ui_data_trend_is(object))return ui_data_trend_part(object,name.c_str());
#endif
#if LVSERIAL_USE_ALARM_LIST
        if(ui_data_alarm_is(object))return ui_data_alarm_part(object,name.c_str());
#endif
#if LVSERIAL_USE_SEARCHABLE_LIST
        if(ui_data_list_is(object))return ui_data_list_part(object,name.c_str());
#endif
        (void)object;(void)name;return nullptr;
    }
    static json GetValue(lv_obj_t* object,const std::string& propertyPath="value") {
        const auto property=propertyPath.substr(propertyPath.find_last_of('/')+1);
        const auto* type=Type(object);if(!type)throw std::invalid_argument("Expected a data widget");const std::string kind=type;
#if LVSERIAL_USE_TELEMETRY_CARD
        if(kind=="telemetryCard"&&property=="value")return ui_data_telemetry_get_value(object);
#endif
#if LVSERIAL_USE_LIVE_TREND
        if(kind=="liveTrend"){if(property=="value")return ui_data_trend_get_value(object);if(property=="historySeconds")return ui_data_trend_get_history_seconds(object);}
#endif
#if LVSERIAL_USE_ALARM_LIST
        if(kind=="alarmList"&&property=="selected")return ui_data_alarm_get_selected(object);
#endif
#if LVSERIAL_USE_SEARCHABLE_LIST
        if(kind=="searchableList"){if(property=="selectedId"||property=="value")return ui_data_list_get_value(object);if(property=="query")return ui_data_list_get_query(object);if(property=="selected"){const auto bytes=ui_data_list_get_selection(object,nullptr,0);std::vector<char> text(bytes);ui_data_list_get_selection(object,text.data(),text.size());return std::string(text.data());}}
#endif
        throw std::invalid_argument("Unsupported data widget value property: "+property);
    }
    static bool SetValue(lv_obj_t* object,const json& value,const std::string& propertyPath="value") {
        const auto property=propertyPath.substr(propertyPath.find_last_of('/')+1);
        const auto* type=Type(object);if(!type)return false;const std::string kind=type;
#if LVSERIAL_USE_TELEMETRY_CARD
        if(kind=="telemetryCard"&&property=="value")return value.is_number()&&ui_data_telemetry_set_value(object,value.get<double>());
#endif
#if LVSERIAL_USE_LIVE_TREND
        if(kind=="liveTrend"){if(property=="value")return value.is_number()&&ui_data_trend_set_value(object,value.get<double>());if(property=="historySeconds")return value.is_number_integer()&&value.get<int64_t>()>=0&&value.get<uint64_t>()<=UINT32_MAX&&ui_data_trend_set_history_seconds(object,value.get<uint32_t>());}
#endif
#if LVSERIAL_USE_ALARM_LIST
        if(kind=="alarmList"&&property=="selected")return value.is_number_integer()&&value.get<int64_t>()>=0&&value.get<uint64_t>()<=UINT32_MAX&&ui_data_alarm_set_selected(object,value.get<uint32_t>());
#endif
#if LVSERIAL_USE_SEARCHABLE_LIST
        if(kind=="searchableList"){if(property=="selectedId"||property=="value")return value.is_number_integer()&&value.get<int64_t>()>=0&&value.get<uint64_t>()<=UINT32_MAX&&ui_data_list_set_value(object,value.get<uint32_t>());if(property=="query")return value.is_string()&&ui_data_list_set_query(object,value.get_ref<const std::string&>().c_str());if(property=="selected")return value.is_string()&&ui_data_list_set_selection(object,value.get_ref<const std::string&>().c_str());}
#endif
        return false;
    }
    static json Get(lv_obj_t* object,const std::string& property) {return GetValue(object,property);}
    static bool Set(lv_obj_t* object,const std::string& property,const json& value) {return SetValue(object,value,property);}
    static void Apply(lv_obj_t* object,const json& input) {
        const auto* type=Type(object);if(!type)throw std::invalid_argument("Native data widget is unavailable");const auto record=Normalize(type,input);bool applied=false;
#if LVSERIAL_USE_TELEMETRY_CARD
        if(std::string(type)=="telemetryCard") {const ui_data_telemetry_config_t config{record.at("title").get_ref<const std::string&>().c_str(),record.at("unit").get_ref<const std::string&>().c_str(),record.at("value").get<double>(),record.at("precision").get<unsigned>(),record.at("warningLow").get<double>(),record.at("warningHigh").get<double>(),record.at("criticalLow").get<double>(),record.at("criticalHigh").get<double>(),record.at("staleAfterMs").get<uint32_t>(),record.at("showStatus").get<bool>(),record.at("hasSample").get<bool>()};applied=ui_data_telemetry_configure(object,&config);}
#endif
#if LVSERIAL_USE_LIVE_TREND
        if(std::string(type)=="liveTrend") {std::vector<ui_data_trend_sample_t> samples;for(const auto& item:record.at("samples"))samples.push_back({item.at("timestamp").get<uint64_t>(),item.at("value").get<double>()});const ui_data_trend_config_t config{record.at("title").get_ref<const std::string&>().c_str(),record.at("unit").get_ref<const std::string&>().c_str(),record.at("min").get<double>(),record.at("max").get<double>(),record.at("capacity").get<unsigned>(),record.at("historySeconds").get<uint32_t>(),record.at("thresholdLow").get<double>(),record.at("thresholdHigh").get<double>(),record.at("showThresholds").get<bool>(),samples.data(),samples.size(),record.at("value").get<double>()};applied=ui_data_trend_configure(object,&config);}
#endif
#if LVSERIAL_USE_ALARM_LIST
        if(std::string(type)=="alarmList") {std::vector<ui_data_alarm_event_t> events;for(const auto& item:record.at("events"))events.push_back({item.at("id").get<uint32_t>(),item.at("timestamp").get<uint64_t>(),item.at("severity")=="critical"?2u:item.at("severity")=="warning"?1u:0u,item.at("text").get_ref<const std::string&>().c_str(),item.at("active").get<bool>(),item.at("acknowledged").get<bool>()});const ui_data_alarm_config_t config{record.at("title").get_ref<const std::string&>().c_str(),record.at("capacity").get<unsigned>(),record.at("filter")=="active"?1u:record.at("filter")=="unacknowledged"?2u:0u,record.at("selected").get<uint32_t>(),events.data(),events.size()};applied=ui_data_alarm_configure(object,&config);}
#endif
#if LVSERIAL_USE_SEARCHABLE_LIST
        if(std::string(type)=="searchableList") {std::vector<ui_data_list_option_t> options;for(const auto& item:record.at("options"))options.push_back({item.at("id").get<uint32_t>(),item.at("text").get_ref<const std::string&>().c_str(),item.at("description").get_ref<const std::string&>().c_str(),item.at("icon").get_ref<const std::string&>().c_str(),item.at("disabled").get<bool>()});const auto selected=record.at("selected").get<std::vector<uint32_t>>();const ui_data_list_config_t config{record.at("title").get_ref<const std::string&>().c_str(),record.at("query").get_ref<const std::string&>().c_str(),record.at("multiple").get<bool>(),record.at("visibleRows").get<unsigned>(),options.data(),options.size(),selected.data(),selected.size()};applied=ui_data_list_configure(object,&config);}
#endif
        if(!applied)throw std::invalid_argument("Could not apply validated data widget configuration");
        ui_data_refresh_layout(object);PreserveSection(object,type,record);
    }
    static lv_obj_t* Create(const std::string& type,lv_obj_t* parent=nullptr) {
        if(!parent)parent=lv_screen_active();
        lv_obj_t* object=nullptr;
#if LVSERIAL_USE_TELEMETRY_CARD
        if(type=="telemetryCard")object=ui_data_telemetry_create(parent);
#endif
#if LVSERIAL_USE_LIVE_TREND
        if(type=="liveTrend")object=ui_data_trend_create(parent);
#endif
#if LVSERIAL_USE_ALARM_LIST
        if(type=="alarmList")object=ui_data_alarm_create(parent);
#endif
#if LVSERIAL_USE_SEARCHABLE_LIST
        if(type=="searchableList")object=ui_data_list_create(parent);
#endif
        if(!object)return nullptr;
        try{LVObject::FromJSON(json::object(),object);Apply(object,json::object());return object;}catch(...){lv_obj_delete(object);throw;}
    }
    static json ToJSON(lv_obj_t* object) {const auto* type=Type(object);if(!type)throw std::invalid_argument("Expected a data widget");return {{"base",LVObject::ToJSON(object)},{type,Current(object)}};}
    static lv_obj_t* FromJSON(const json& record) {for(const auto* type:{"telemetryCard","liveTrend","alarmList","searchableList"})if(record.contains(type)){const auto settings=Normalize(type,record.at(type));auto* object=Create(type);if(!object)throw std::invalid_argument(std::string("Data widget unavailable: ")+type);try{LVObject::FromJSON(record.value("base",json::object()),object);Apply(object,settings);LVObject::FromJSON(record.value("base",json::object()),object);ui_data_refresh_layout(object);return object;}catch(...){lv_obj_delete(object);throw;}}return nullptr;}
};
}
