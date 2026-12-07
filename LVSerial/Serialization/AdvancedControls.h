#pragma once
#include "LVObject.h"
#include "WidgetRecords.h"
#include "RuntimeFeatures.h"
#include <algorithm>
#include <set>
#include <map>
#include <stdexcept>
#include <cmath>

#define UI_ADV_USE_RADIO_GROUP LVSERIAL_USE_RADIO_GROUP
#define UI_ADV_USE_CHECKBOX_BUTTON LVSERIAL_USE_CHECKBOX_BUTTON
#define UI_ADV_USE_LABELED_CHECKBOX LVSERIAL_USE_LABELED_CHECKBOX
#define UI_ADV_USE_DATE_PICKER LVSERIAL_USE_DATE_PICKER
#define UI_ADV_USE_MENU LVSERIAL_USE_MENU
#define UI_ADV_USE_CLOCK LVSERIAL_USE_CLOCK
#define UI_ADV_USE_TIME_PICKER LVSERIAL_USE_TIME_PICKER
#define UI_ADV_USE_ADVANCED_SLIDER LVSERIAL_USE_ADVANCED_SLIDER
#define UI_ADV_CLOCK_COMPACT_FONT LVSERIAL_USE_CLOCK_COMPACT_FONT
#include "AdvancedControlsRuntime.h"

namespace Serialization {
class AdvancedControls {
    static int Integer(const json& record,const char* key,int fallback,int minimum,int maximum)
    {
        const auto found=record.find(key);
        if(found==record.end()) return fallback;
        if(!found->is_number_integer() || (found->is_number_unsigned() && found->get<uint64_t>()>uint64_t(maximum)))
            throw std::invalid_argument(std::string(key)+" must be an integer in its supported range");
        const auto value=found->get<int64_t>();
        if(value<minimum || value>maximum) throw std::invalid_argument(std::string(key)+" is outside its supported range");
        return static_cast<int>(value);
    }
    static std::string Text(const json& record,const char* key,const char* fallback,size_t limit=4096)
    {
        const auto value=record.value(key,std::string(fallback));
        if(value.size()>limit || value.find('\0')!=std::string::npos)
            throw std::invalid_argument(std::string(key)+" is too long or contains a NUL byte");
        return value;
    }
    static bool Date(const std::string& text)
    {
        if(text.size()!=10 || text[4]!='-' || text[7]!='-') return false;
        for(size_t i=0;i<text.size();++i) if(i!=4 && i!=7 && (text[i]<'0'||text[i]>'9')) return false;
        const auto year=std::stoi(text.substr(0,4)),month=std::stoi(text.substr(5,2)),day=std::stoi(text.substr(8,2));
        static const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
        if(year<1 || month<1 || month>12) return false;
        const auto count=days[month-1]+(month==2 && year%4==0 && (year%100!=0 || year%400==0));
        return day>=1 && day<=count;
    }
    static void Event(lv_event_t* event)
    {
        auto* object=lv_event_get_current_target_obj(event);
        const auto* type=Type(object);
        if(!type || lv_event_get_target_obj(event)!=object) return;
        auto record=ReadSection(object,type);
#if LVSERIAL_USE_RADIO_GROUP
        if(std::string(type)=="radioGroup") record["selected"]=ui_adv_radio_get_selected(object);
#endif
#if LVSERIAL_USE_CHECKBOX_BUTTON || LVSERIAL_USE_LABELED_CHECKBOX
        if(std::string(type)=="checkboxButton" || std::string(type)=="labeledCheckbox") record["checked"]=ui_adv_checkbox_get_checked(object);
#endif
#if LVSERIAL_USE_DATE_PICKER
        if(std::string(type)=="datePicker") record["date"]=ui_adv_date_get_date(object);
#endif
#if LVSERIAL_USE_TIME_PICKER
        if(std::string(type)=="timePicker") record["time"]=ui_adv_time_get_time(object);
#endif
#if LVSERIAL_USE_ADVANCED_SLIDER
        if(std::string(type)=="advancedSlider"){
            record["numberType"]=ui_adv_slider_is_float(object)?"float":"integer";
            record["decimalPlaces"]=ui_adv_slider_get_decimal_places(object);
            record["value"]=ui_adv_slider_is_float(object)?json(ui_adv_slider_get_value(object)):json(int64_t(ui_adv_slider_get_value(object)));
        }
#endif
#if LVSERIAL_USE_MENU
        if(std::string(type)=="menu") record["selected"]=ui_adv_menu_get_selected(object);
#endif
        PreserveSection(object,type,record);
    }
public:
    static json Normalize(const std::string& type,const json& input)
    {
        if(!input.is_object()) throw std::invalid_argument("Advanced control properties must be an object");
        auto record=input;
        if(type=="advancedSlider") {
            const auto numberType=Text(input,"numberType","integer",16);
            if(numberType!="integer" && numberType!="float")throw std::invalid_argument("Slider number type must be integer or float");
            const bool floating=numberType=="float";
            const unsigned places=(unsigned)Integer(input,"decimalPlaces",floating?2:0,0,6);
            const unsigned precision=floating?places:0;
            const auto number=[&](const char* key,double fallback){
                const auto found=input.find(key);if(found==input.end())return fallback;
                if(!found->is_number() || !std::isfinite(found->get<double>()))throw std::invalid_argument(std::string("Slider ")+key+" must be a finite number");
                return found->get<double>();
            };
            const double minimum=number("min",0),maximum=number("max",100),tick=number("tick",1),value=number("value",50);
            int32_t low,high,step,current;
            if(!ui_adv_slider_number_grid(minimum,maximum,tick,precision,&low,&high,&step))
                throw std::invalid_argument("Slider needs increasing bounds, a positive tick, and values that fit its decimal precision and 32-bit scaled range");
            if(!floating && !ui_adv_slider_to_units(value,0,&current))throw std::invalid_argument("Integer slider values must be whole 32-bit numbers");
            const auto scale=ui_adv_slider_scale(precision);
            const auto snapped=ui_adv_slider_snap_number(value,minimum,maximum,tick,precision);
            if(!ui_adv_slider_to_units(snapped,precision,&current))throw std::invalid_argument("Slider value is outside its supported range");
            record["numberType"]=numberType;record["decimalPlaces"]=precision;
            record["min"]=floating?json(double(low)/scale):json(low);
            record["max"]=floating?json(double(high)/scale):json(high);
            record["tick"]=floating?json(double(step)/scale):json(step);
            record["value"]=floating?json(double(current)/scale):json(current);
            for(const auto* key:{"disabled","showTicks"}) {
                if(input.contains(key)&&!input.at(key).is_boolean())throw std::invalid_argument(std::string("Advanced slider ")+key+" must be a checkbox value");
                record[key]=input.value(key,std::string(key)=="showTicks");
            }
        } else if(type=="timePicker") {
            record["time"]=Text(input,"time","09:30",5);
            for(const auto* key:{"use24Hour","disabled"}){
                if(input.contains(key) && !input.at(key).is_boolean())
                    throw std::invalid_argument(std::string("Time picker ")+key+" must be a checkbox value");
                record[key]=input.value(key,false);
            }
            const auto step=Integer(input,"minuteStep",1,1,30);record["minuteStep"]=step;
            if(step!=1 && step!=5 && step!=10 && step!=15 && step!=20 && step!=30)
                throw std::invalid_argument("Minute interval must be 1, 5, 10, 15, 20 or 30");
            const auto time=record.at("time").get<std::string>();
            if(time.size()!=5 || time[2]!=':' || time[0]<'0' || time[0]>'9' || time[1]<'0' || time[1]>'9' ||
               time[3]<'0' || time[3]>'9' || time[4]<'0' || time[4]>'9' ||
               ((time[0]-'0')*10+time[1]-'0')>23 || ((time[3]-'0')*10+time[4]-'0')>59)
                throw std::invalid_argument("Time must be a valid 24-hour HH:mm value (00:00 to 23:59)");
            if(((time[3]-'0')*10+time[4]-'0')%step)
                throw std::invalid_argument("Selected minutes must match the minute interval");
        } else if(type=="clock") {
            for(const auto* key:{"use24Hour","showDate","useCompactFont"}) {
                if(input.contains(key) && !input.at(key).is_boolean())
                    throw std::invalid_argument(std::string("Clock ")+key+" must be a checkbox value");
                record[key]=input.value(key,false);
            }
        } else if(type=="radioGroup") {
            record["title"]=Text(input,"title","Location",256);
            record["horizontal"]=input.value("horizontal",true);
            if(!record.contains("options")) record["options"]=json::array({{{"text","New York"},{"disabled",false}},{{"text","Paris"},{"disabled",false}},{{"text","London"},{"disabled",false}}});
            if(!record["options"].is_array() || record["options"].empty() || record["options"].size()>128)
                throw std::invalid_argument("Radio group needs between 1 and 128 options");
            for(auto& option:record["options"]) {
                if(!option.is_object()) throw std::invalid_argument("Each radio option must be an object");
                option["text"]=Text(option,"text","Option",1024);
                option["disabled"]=option.value("disabled",false);
            }
            auto selected=Integer(input,"selected",0,-1,127);
            if(selected>=static_cast<int>(record["options"].size()) || (selected>=0 && record["options"][selected].value("disabled",false))) selected=-1;
            record["selected"]=selected;
        } else if(type=="checkboxButton" || type=="labeledCheckbox") {
            record["text"]=Text(input,"text",type=="checkboxButton" ? "Option" : "Send me updates",1024);
            record["checked"]=input.value("checked",false);
            record["disabled"]=input.value("disabled",false);
            if(type=="labeledCheckbox") record["description"]=Text(input,"description","Click anywhere in this label to select.");
        } else if(type=="datePicker") {
            record["date"]=Text(input,"date","2026-01-01",10);
            record["minDate"]=Text(input,"minDate","",10);
            record["maxDate"]=Text(input,"maxDate","",10);
            record["format"]=Text(input,"format","yyyy-mm-dd",10);
            record["placeholder"]=Text(input,"placeholder","Select date",1024);
            record["firstDay"]=Integer(input,"firstDay",0,0,6);
            record["disabled"]=input.value("disabled",false);
            for(const auto* key:{"date","minDate","maxDate"})
                if(!record.at(key).get_ref<const std::string&>().empty() && !Date(record.at(key)))
                    throw std::invalid_argument(std::string(key)+" must be a valid yyyy-mm-dd date");
            const auto date=record.at("date").get<std::string>(),minimum=record.at("minDate").get<std::string>(),maximum=record.at("maxDate").get<std::string>();
            if(!minimum.empty() && !maximum.empty() && minimum>maximum) throw std::invalid_argument("Minimum date must not exceed maximum date");
            if(!date.empty() && ((!minimum.empty() && date<minimum) || (!maximum.empty() && date>maximum)))
                throw std::invalid_argument("Selected date must be within the permitted range");
            const auto format=record.at("format").get<std::string>();
            if(format!="yyyy-mm-dd" && format!="dd/mm/yyyy" && format!="mm/dd/yyyy")
                throw std::invalid_argument("Date format must be yyyy-mm-dd, dd/mm/yyyy or mm/dd/yyyy");
        } else if(type=="menu") {
            record["title"]=Text(input,"title","Menu",256);
            if(!record.contains("items")) record["items"]=json::array({{{"id",1},{"parent",0},{"text","Books"},{"disabled",false}},{{"id",2},{"parent",0},{"text","Electronics"},{"disabled",false}},{{"id",3},{"parent",2},{"text","Accessories"},{"disabled",false}}});
            if(!record["items"].is_array() || record["items"].size()>256) throw std::invalid_argument("Menu supports at most 256 items");
            std::map<int,int> parents;
            std::map<int,bool> disabled;
            int next=1;
            for(const auto& item:record["items"])
                if(item.is_object() && item.contains("id")) next=(std::max)(next,Integer(item,"id",1,1,INT32_MAX-1)+1);
            for(auto& item:record["items"]) {
                if(!item.is_object()) throw std::invalid_argument("Each menu item must be an object");
                const auto id=Integer(item,"id",next,1,INT32_MAX-1),parent=Integer(item,"parent",0,0,INT32_MAX-1);
                next=(std::max)(next,id+1);
                if(!parents.emplace(id,parent).second) throw std::invalid_argument("Menu item IDs must be unique");
                item["id"]=id; item["parent"]=parent;
                item["text"]=Text(item,"text","Item",1024); item["disabled"]=item.value("disabled",false);
                disabled[id]=item.at("disabled").get<bool>();
            }
            for(const auto& item:parents) {
                std::set<int> visited{item.first};
                for(auto parent=item.second;parent;) {
                    if(!parents.count(parent)) throw std::invalid_argument("Menu parent must reference another item or 0");
                    if(!visited.insert(parent).second) throw std::invalid_argument("Menu hierarchy must not contain cycles");
                    parent=parents.at(parent);
                }
            }
            auto selected=Integer(input,"selected",0,0,INT32_MAX-1);
            if(!parents.count(selected)) selected=0;
            for(const auto& item:record["items"])
                if((item.at("id")==selected && item.value("disabled",false)) || item.at("parent")==selected) selected=0;
            for(auto ancestor=selected;ancestor;ancestor=parents.at(ancestor))
                if(disabled.at(ancestor)) { selected=0;break; }
            record["selected"]=selected;
        } else throw std::invalid_argument("Unknown advanced control: "+type);
        return record;
    }

    static const char* Type(lv_obj_t* object)
    {
#if LVGL_VERSION_MAJOR >= 9 && LVSERIAL_USE_ADVANCED_SLIDER
        if(ui_adv_slider_state(object))return "advancedSlider";
#endif
#if LVGL_VERSION_MAJOR >= 9 && LVSERIAL_USE_TIME_PICKER
        if(ui_adv_time_state(object))return "timePicker";
#endif
#if LVGL_VERSION_MAJOR >= 9 && LVSERIAL_USE_CLOCK
        if(ui_adv_clock_state(object))return "clock";
#endif
#if LVGL_VERSION_MAJOR >= 9 && (LVSERIAL_USE_RADIO_GROUP || LVSERIAL_USE_CHECKBOX_BUTTON || LVSERIAL_USE_LABELED_CHECKBOX || LVSERIAL_USE_DATE_PICKER || LVSERIAL_USE_MENU)
        const auto* state=ui_adv_state(object);
        if(!state) return nullptr;
        switch(state->kind) {
#if LVSERIAL_USE_RADIO_GROUP
        case UI_ADV_RADIO:return "radioGroup";
#endif
#if LVSERIAL_USE_CHECKBOX_BUTTON
        case UI_ADV_CHECKBOX:return "checkboxButton";
#endif
#if LVSERIAL_USE_LABELED_CHECKBOX
        case UI_ADV_LABELED:return "labeledCheckbox";
#endif
#if LVSERIAL_USE_DATE_PICKER
        case UI_ADV_DATE:return "datePicker";
#endif
#if LVSERIAL_USE_MENU
        case UI_ADV_MENU:return "menu";
#endif
        }
#else
        (void)object;
#endif
        return nullptr;
    }

    static lv_obj_t* Part(lv_obj_t* object,const std::string& name)
    {
#if LVGL_VERSION_MAJOR >= 9 && LVSERIAL_USE_ADVANCED_SLIDER
        if(ui_adv_slider_state(object))return ui_adv_slider_part(object,name.c_str());
#endif
#if LVGL_VERSION_MAJOR >= 9 && LVSERIAL_USE_TIME_PICKER
        if(ui_adv_time_state(object))return ui_adv_time_part(object,name.c_str());
#endif
#if LVGL_VERSION_MAJOR >= 9 && LVSERIAL_USE_CLOCK
        if(ui_adv_clock_state(object))return ui_adv_clock_part(object,name.c_str());
#endif
#if LVGL_VERSION_MAJOR >= 9 && (LVSERIAL_USE_RADIO_GROUP || LVSERIAL_USE_CHECKBOX_BUTTON || LVSERIAL_USE_LABELED_CHECKBOX || LVSERIAL_USE_DATE_PICKER || LVSERIAL_USE_MENU)
        return ui_adv_part(object,name.c_str());
#else
        (void)object;(void)name;return nullptr;
#endif
    }
    static void Apply(lv_obj_t* object,const json& incoming)
    {
        const auto* type=Type(object);
        if(!type) throw std::invalid_argument("Advanced control disabled or unavailable in this runtime");
        auto previous=ReadSection(object,type),merged=previous;
#if LVGL_VERSION_MAJOR >= 9 && LVSERIAL_USE_ADVANCED_SLIDER
        if(std::string(type)=="advancedSlider"){
            merged["min"]=ui_adv_slider_get_minimum(object);merged["max"]=ui_adv_slider_get_maximum(object);
            merged["tick"]=ui_adv_slider_get_tick(object);merged["value"]=ui_adv_slider_get_value(object);
            merged["disabled"]=ui_adv_slider_get_disabled(object);merged["showTicks"]=ui_adv_slider_get_show_ticks(object);
            merged["numberType"]=ui_adv_slider_is_float(object)?"float":"integer";merged["decimalPlaces"]=ui_adv_slider_get_decimal_places(object);
        }
#endif
#if LVGL_VERSION_MAJOR >= 9 && LVSERIAL_USE_TIME_PICKER
        if(std::string(type)=="timePicker"){
            merged["time"]=ui_adv_time_get_time(object);merged["use24Hour"]=ui_adv_time_get_use_24_hour(object);
            merged["minuteStep"]=ui_adv_time_get_minute_step(object);merged["disabled"]=ui_adv_time_get_disabled(object);
        }
#endif
        merged.update(incoming);
        const auto record=Normalize(type,merged);
#if LVGL_VERSION_MAJOR >= 9 && LVSERIAL_USE_ADVANCED_SLIDER
        if(std::string(type)=="advancedSlider"){
            const bool floating=record.at("numberType")=="float";
            const bool applied=floating?ui_adv_slider_configure_number(object,record.at("min").get<double>(),record.at("max").get<double>(),
                record.at("tick").get<double>(),record.at("value").get<double>(),record.at("decimalPlaces").get<unsigned>(),record.at("disabled").get<bool>(),record.at("showTicks").get<bool>()):
                ui_adv_slider_configure(object,record.at("min").get<int32_t>(),record.at("max").get<int32_t>(),record.at("tick").get<int32_t>(),
                record.at("value").get<int32_t>(),record.at("disabled").get<bool>(),record.at("showTicks").get<bool>());
            if(!applied)
                throw std::runtime_error("Advanced slider was deleted or unavailable while applying its settings");
            PreserveSection(object,type,record);return;
        }
#endif
#if LVGL_VERSION_MAJOR >= 9 && LVSERIAL_USE_TIME_PICKER
        if(std::string(type)=="timePicker"){
            if(!ui_adv_time_configure(object,record.at("time").get_ref<const std::string&>().c_str(),
                record.at("use24Hour").get<bool>(),record.at("minuteStep").get<unsigned>(),record.at("disabled").get<bool>()))
                throw std::runtime_error("Time picker was deleted or unavailable while applying its settings");
            PreserveSection(object,type,record);return;
        }
#endif
#if LVGL_VERSION_MAJOR >= 9 && LVSERIAL_USE_CLOCK
        if(std::string(type)=="clock") {
#if !LVSERIAL_USE_CLOCK_COMPACT_FONT
            if(record.at("useCompactFont").get<bool>())
                throw std::invalid_argument("The compact Clock font was not included in this runtime; regenerate the project bundle with this option enabled");
#endif
            if(!ui_adv_clock_set_compact_font(object,record.at("useCompactFont").get<bool>()))
                throw std::runtime_error("Clock was deleted or busy while applying its font");
            if(!ui_adv_clock_set_format(object,record.at("use24Hour").get<bool>(),record.at("showDate").get<bool>()))
                throw std::runtime_error("Clock was deleted or busy while applying its settings");
            PreserveSection(object,type,record);
            return;
        }
#endif
        if(previous==record) return;
#if LVGL_VERSION_MAJOR >= 9 && (LVSERIAL_USE_RADIO_GROUP || LVSERIAL_USE_CHECKBOX_BUTTON || LVSERIAL_USE_LABELED_CHECKBOX || LVSERIAL_USE_DATE_PICKER || LVSERIAL_USE_MENU)
        auto* state=ui_adv_state(object);
#if LVSERIAL_USE_RADIO_GROUP
        if(std::string(type)=="radioGroup") {
            lv_label_set_text(state->title,record.at("title").get_ref<const std::string&>().c_str());
            lv_obj_set_flex_flow(state->content,record.value("horizontal",true) ? LV_FLEX_FLOW_ROW_WRAP : LV_FLEX_FLOW_COLUMN);
            if(!previous.contains("options") || previous.at("options")!=record.at("options")) {
                ui_adv_clear(object);
                for(const auto& option:record.at("options"))
                    if(!ui_adv_radio_add(object,option.at("text").get_ref<const std::string&>().c_str(),option.value("disabled",false))) throw std::bad_alloc();
            }
            ui_adv_radio_set_selected(object,record.at("selected").get<int32_t>());
        }
#endif
#if LVSERIAL_USE_CHECKBOX_BUTTON || LVSERIAL_USE_LABELED_CHECKBOX
        if(std::string(type)=="checkboxButton" || std::string(type)=="labeledCheckbox") {
            lv_checkbox_set_text(state->label,record.at("text").get_ref<const std::string&>().c_str());
            if(state->description) lv_label_set_text(state->description,record.at("description").get_ref<const std::string&>().c_str());
            ui_adv_checkbox_set_checked(object,record.value("checked",false));
            lv_obj_set_state(object,LV_STATE_DISABLED,record.value("disabled",false));
            lv_obj_set_state(state->label,LV_STATE_DISABLED,record.value("disabled",false));
        }
#endif
#if LVSERIAL_USE_DATE_PICKER
        if(std::string(type)=="datePicker") {
            auto* placeholder=ui_adv_copy(record.at("placeholder").get_ref<const std::string&>().c_str());
            if(!placeholder) throw std::bad_alloc();
            lv_free(state->placeholder); state->placeholder=placeholder;
            std::memcpy(state->format,record.at("format").get_ref<const std::string&>().c_str(),11);
            std::strcpy(state->minimum,record.at("minDate").get_ref<const std::string&>().c_str());
            std::strcpy(state->maximum,record.at("maxDate").get_ref<const std::string&>().c_str());
            state->first_day=record.at("firstDay").get<uint8_t>();
            ui_adv_date_set_date(object,record.at("date").get_ref<const std::string&>().c_str());
            lv_obj_set_state(object,LV_STATE_DISABLED,record.value("disabled",false));
            lv_obj_set_state(state->label,LV_STATE_DISABLED,record.value("disabled",false));
            ui_adv_date_close(object);
        }
#endif
#if LVSERIAL_USE_MENU
        if(std::string(type)=="menu") {
            auto* caption=ui_adv_copy(record.at("title").get_ref<const std::string&>().c_str());
            if(!caption) throw std::bad_alloc();
            lv_free(state->caption); state->caption=caption;
            if(!previous.contains("items") || previous.at("items")!=record.at("items")) {
                ui_adv_clear(object);
                for(const auto& item:record.at("items"))
                    if(!ui_adv_menu_add(object,item.at("id").get<uint32_t>(),item.at("parent").get<uint32_t>(),item.at("text").get_ref<const std::string&>().c_str(),item.value("disabled",false))) throw std::bad_alloc();
            }
            ui_adv_menu_set_selected(object,record.at("selected").get<uint32_t>());
            ui_adv_menu_show(object,state->page);
        }
#endif
#endif
        PreserveSection(object,type,record);
    }

    static lv_obj_t* Create(const std::string& type,lv_obj_t* parent=nullptr)
    {
        if(!parent) parent=lv_screen_active();
        lv_obj_t* object=nullptr;
#if LVGL_VERSION_MAJOR >= 9
#if LVSERIAL_USE_ADVANCED_SLIDER
        if(type=="advancedSlider")object=ui_adv_slider_create(parent);
#endif
#if LVSERIAL_USE_TIME_PICKER
        if(type=="timePicker")object=ui_adv_time_create(parent,"09:30",false,1,false);
#endif
#if LVSERIAL_USE_CLOCK
        if(type=="clock")object=ui_adv_clock_create(parent);
#endif
#if LVSERIAL_USE_RADIO_GROUP
        if(type=="radioGroup") object=ui_adv_radio_create(parent,"",true);
#endif
#if LVSERIAL_USE_CHECKBOX_BUTTON
        if(type=="checkboxButton") object=ui_adv_checkbox_create(parent,"","",false);
#endif
#if LVSERIAL_USE_LABELED_CHECKBOX
        if(type=="labeledCheckbox") object=ui_adv_checkbox_create(parent,"","",true);
#endif
#if LVSERIAL_USE_DATE_PICKER
        if(type=="datePicker") object=ui_adv_date_create(parent,"","yyyy-mm-dd","","","Select date",0,false);
#endif
#if LVSERIAL_USE_MENU
        if(type=="menu") object=ui_adv_menu_create(parent,"Menu");
#endif
#endif
        if(!object) return nullptr;
        try {
            LVObject::FromJSON(json::object(),object);
            lv_obj_add_event_cb(object,Event,LV_EVENT_VALUE_CHANGED,nullptr);
            Apply(object,json::object());
            return object;
        } catch(...) { lv_obj_delete(object);throw; }
    }
    static json ToJSON(lv_obj_t* object)
    {
        const auto* type=Type(object);
        if(!type) throw std::invalid_argument("Object is not an advanced control");
        auto record=ReadSection(object,type);
#if LVSERIAL_USE_ADVANCED_SLIDER
        if(std::string(type)=="advancedSlider"){
            record["min"]=ui_adv_slider_get_minimum(object);record["max"]=ui_adv_slider_get_maximum(object);
            record["tick"]=ui_adv_slider_get_tick(object);record["value"]=ui_adv_slider_get_value(object);
            record["disabled"]=ui_adv_slider_get_disabled(object);record["showTicks"]=ui_adv_slider_get_show_ticks(object);
            record["numberType"]=ui_adv_slider_is_float(object)?"float":"integer";record["decimalPlaces"]=ui_adv_slider_get_decimal_places(object);
        }
#endif
#if LVSERIAL_USE_TIME_PICKER
        if(std::string(type)=="timePicker"){
            record["time"]=ui_adv_time_get_time(object);record["use24Hour"]=ui_adv_time_get_use_24_hour(object);
            record["minuteStep"]=ui_adv_time_get_minute_step(object);record["disabled"]=ui_adv_time_get_disabled(object);
        }
#endif
#if LVSERIAL_USE_CLOCK
        if(std::string(type)=="clock") {
            record["use24Hour"]=ui_adv_clock_get_use_24_hour(object);
            record["showDate"]=ui_adv_clock_get_show_date(object);
            record["useCompactFont"]=ui_adv_clock_get_use_compact_font(object);
        }
#endif
#if LVSERIAL_USE_RADIO_GROUP
        if(std::string(type)=="radioGroup") record["selected"]=ui_adv_radio_get_selected(object);
#endif
#if LVSERIAL_USE_CHECKBOX_BUTTON || LVSERIAL_USE_LABELED_CHECKBOX
        if(std::string(type)=="checkboxButton" || std::string(type)=="labeledCheckbox") record["checked"]=ui_adv_checkbox_get_checked(object);
#endif
#if LVSERIAL_USE_DATE_PICKER
        if(std::string(type)=="datePicker") record["date"]=ui_adv_date_get_date(object);
#endif
#if LVSERIAL_USE_MENU
        if(std::string(type)=="menu") record["selected"]=ui_adv_menu_get_selected(object);
#endif
        return {{"base",LVObject::ToJSON(object)},{type,Normalize(type,record)}};
    }
    static lv_obj_t* FromJSON(const json& record)
    {
        for(const auto* type:{"radioGroup","checkboxButton","labeledCheckbox","datePicker","menu","clock","timePicker","advancedSlider"}) {
            if(!record.contains(type)) continue;
            const auto normalized=Normalize(type,record.at(type));
            auto* object=Create(type);
            if(!object) throw std::invalid_argument(std::string("Advanced control unavailable in this runtime: ")+type);
            try {
                LVObject::FromJSON(record.at("base"),object);
                Apply(object,normalized);
                LVObject::FromJSON(record.at("base"),object);
                return object;
            } catch(...) { lv_obj_delete(object);throw; }
        }
        return nullptr;
    }
};
}
