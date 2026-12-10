#pragma once
#include "../../Utils/EditorStyle.h"
#ifndef _WIN32
#include "../../Utils/NativeFileDialogUI.h"
#endif

#include "../PropertyWindow.h"
#include "../../Utils/EditorControls.h"
#include "TextInputModeControl.h"
#include "CommonProperties.h"
#include "../../KeyboardModels/BundledTries.h"
#include <Serialization/ExtendedWidgets.h>
#include <Serialization/CustomWidgets.h>
#include <Serialization/LVCanvas.h>
#include <Serialization/LVCalendar.h>
#include <Serialization/CodeWidgets.h>
#include <Serialization/AdvancedKeyboard.h>
#include <Serialization/AdvancedControls.h>
#include <Serialization/NumericTextBox.h>
#include <Serialization/ControlWidgets.h>
#include <Serialization/DataWidgets.h>
#include "../../Fonts/FontPicker.h"
#include <set>
#include <map>
#include <cmath>
#include <sstream>
#include <iomanip>
#include <cstdio>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commdlg.h>
#endif

#if LVGL_VERSION_MAJOR >= 9
class AdvancedProperties
{
    enum class Kind { Value, Numbers, Source, Width, Flag, Add, Remove, CalendarHeader };
    struct EditorState { std::set<std::string> expanded; std::map<std::string,size_t> pages; bool dashboardDefaults=false; };
    struct Binding
    {
        PropertyWindow* window;
        lv_obj_t* object;
        std::string path;
        Kind kind;
        json original;
        uint32_t mask = 0;
        std::vector<int> choices;
        std::vector<std::string> strings;
        bool pending=false,committing=false;
    };
    struct Rebuild { PropertyWindow* window; lv_obj_t* object; };

    static void Refresh(PropertyWindow* window, lv_obj_t* object)
    {
        lv_async_call([](void* data) {
            auto* request = static_cast<Rebuild*>(data);
            if (request->window->GetSelectedObject() == request->object)
                request->window->SetSelectedObject(request->object);
            delete request;
        }, new Rebuild{window, object});
    }

    static void Apply(PropertyWindow* window,lv_obj_t* object, const json& record)
    {
        using namespace Serialization;
        if(const auto* type=ControlWidgets::Type(object)){
            auto settings=record.at(type);ProjectFonts::References(settings,window->Fonts().ToJSON(),true);
            ControlWidgets::Apply(object,settings);ControlWidgets::SetInteractive(object,false);
        }
        else if(const auto* type=DataWidgets::Type(object)){DataWidgets::Apply(object,record.at(type));DataWidgets::SetInteractive(object,false);}
        else if (NumericTextBox::Type(object)) NumericTextBox::Apply(object, record.at("numericTextBox"));
        else if (const auto* type = AdvancedControls::Type(object)) AdvancedControls::Apply(object, record.at(type));
        else if (const auto* type = AdvancedKeyboard::Type(object)) window->Tries().ApplySettings(object,record.at(type));
        else if (const auto* type = CodeWidgets::Type(object)) CodeWidgets::Apply(object, record.at(type));
        else if (const auto* type = CustomWidgets::Type(object)) CustomWidgets::Apply(object, record.at(type));
        else if (const auto* type = ExtendedWidgets::Type(object))
        {
            const auto width = lv_obj_get_style_width(object, LV_PART_MAIN);
            const auto height = lv_obj_get_style_height(object, LV_PART_MAIN);
            ExtendedWidgets::Apply(object, record.at(type));
            if (std::string(type) == "imagebutton") lv_obj_set_size(object, width, height);
        }
        else if (record.contains("cal")) LVCalendar::Apply(object, record.at("cal"));
        else if (record.contains("canvas")) LVCanvas::Apply(object, record.at("canvas"));
        else if (record.contains("btnm")) LVButtonMatrix::Apply(object, record.at("btnm"));
    }

    static std::string Name(std::string key)
    {
        if (key == "inputMode") return "Input mode";
        if (key == "numeric") return "Number stepper";
        if (key == "rightToLeft") return "Right-to-left display";
        if (key == "spellcheck") return "Highlight misspelled words";
        if (key == "autocorrectThreshold") return "Autocorrect confidence (%)";
        if (key == "hlDates") return "Highlighted dates";
        if (key == "dayN") return "Day names";
        if (key == "monthN") return "Month names";
        if (key == "btnMap") return "Button map";
        if (key == "nativeCtrl") return "Button controls";
        if (key == "oneToggle") return "One checked button";
        if (key == "children" || key == "contentChildren") return "Content";
        if (key == "headerButtons") return "Header buttons";
        if (key == "footer") return "Footer buttons";
        if (key == "date") return "Date (YYYY-MM-DD)";
        if (key == "minDate") return "Earliest date (YYYY-MM-DD)";
        if (key == "maxDate") return "Latest date (YYYY-MM-DD)";
        if (key == "firstDay") return "First day of week";
        if (key == "horizontal") return "Arrange options horizontally";
        if (key == "description") return "Supporting label";
        if (key == "yearList") return "Years (descending YYYY; blank uses defaults)";
        if (key == "postDraw") return "Draw scale after children";
        if (key == "ticksOnTop") return "Draw ticks above the scale";
        std::string result;
        for (char ch : key)
        {
            if (!result.empty() && std::isupper(static_cast<unsigned char>(ch))) result += ' ';
            result += ch == '_' || ch == '.' ? ' ' : ch;
        }
        if (!result.empty()) result[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(result[0])));
        return result;
    }

    static bool Color(const std::string& key)
    {
        return key == "color" || key == "keyBackground" || key == "keyForeground" || key.find("Color") != std::string::npos || key.find("_color") != std::string::npos;
    }

    static bool DashboardPath(const std::string& path)
    {
        for(const auto* key:{"weeklySchedule","telemetryCard","liveTrend","alarmList","countdownTimer","searchableList","colorPicker","richText"})
            if(path.rfind("/"+std::string(key)+"/",0)==0)return true;
        return false;
    }
    static std::vector<std::pair<std::string,std::string>> DashboardOptions(const std::string& path)
    {
        if(path=="/alarmList/filter")return {{"all","All events"},{"active","Active events"},{"unacknowledged","Unacknowledged"}};
        if(path.rfind("/alarmList/events/",0)==0 && path.size()>=9 && path.substr(path.size()-9)=="/severity")
            return {{"info","Information"},{"warning","Warning"},{"critical","Critical"}};
        if(path=="/colorPicker/format")return {{"rgb","RGB"},{"hsv","HSV"}};
        if(path=="/richText/align")return {{"left","Left"},{"center","Center"},{"right","Right"}};
        return {};
    }

    static void Event(lv_event_t* event)
    {
        auto* binding = static_cast<Binding*>(lv_event_get_user_data(event));
        if (lv_event_get_code(event) == LV_EVENT_DELETE) { delete binding; return; }
        auto* field = lv_event_get_target_obj(event);
        if (binding->window->Drawing() || binding->window->GetSelectedObject() != binding->object) return;
        if (lv_event_get_code(event) == LV_EVENT_CLICKED && binding->kind != Kind::Add && binding->kind != Kind::Remove)
        {
            FocusEditorControl(binding->window->GetKBGroup(), field);
            return;
        }
        if(lv_event_get_code(event)==LV_EVENT_DEFOCUSED && binding->path=="/advancedSlider/value") {
            SyncSliderValue(binding->window,binding->object,nullptr);
            return;
        }
        const bool action = binding->kind == Kind::Add || binding->kind == Kind::Remove;
        if(action&&lv_event_get_code(event)==LV_EVENT_CLICKED&&DashboardPath(binding->path)&&!CommitPendingSliderEdit(binding->window))return;
        const bool numericEdit=binding->path=="/numericTextBox/min" || binding->path=="/numericTextBox/max" || binding->path=="/numericTextBox/value";
        const bool dashboardDraft=DashboardPath(binding->path)&&lv_obj_has_class(field,&lv_textarea_class);
        const bool sliderRange=dashboardDraft || numericEdit || binding->path=="/advancedSlider/min" || binding->path=="/advancedSlider/max" || binding->path=="/advancedSlider/tick";
        if(sliderRange) {
            // A range such as 100 must not temporarily clamp the saved value
            // while the user is still typing its prefixes 1 and 10.
            if(lv_event_get_code(event)==LV_EVENT_VALUE_CHANGED){binding->pending=true;return;}
            if((lv_event_get_code(event)!=LV_EVENT_READY && lv_event_get_code(event)!=LV_EVENT_DEFOCUSED) || !binding->pending || binding->committing)return;
            binding->committing=true;
        }else if (lv_event_get_code(event) != (action ? LV_EVENT_CLICKED : LV_EVENT_VALUE_CHANGED)) return;
        EditorEdit::Scope edit(lv_event_get_target_obj(event),lv_obj_get_class(lv_event_get_target_obj(event))==&lv_textarea_class);
        try
        {
            auto record = Serialization::ObjectSerializer::SerializeObject(binding->object);
            auto pointer = json::json_pointer(binding->path);
            auto& destination = record[pointer];
            if (binding->kind == Kind::Add) destination.push_back(binding->original);
            else if (binding->kind == Kind::Remove)
            {
                const auto separator = binding->path.rfind('/');
                auto& array = record[json::json_pointer(binding->path.substr(0, separator))];
                const auto index = std::stoi(binding->path.substr(separator + 1));
                if (binding->path.rfind("/layerView/nodes/", 0) == 0 || binding->path.rfind("/menu/items/", 0) == 0)
                {
                    std::set<uint32_t> removed{array.at(index).at("id").get<uint32_t>()};
                    bool changed;
                    do {
                        changed = false;
                        for (const auto& node : array)
                            if (removed.count(node.value("parent", 0u)) && removed.insert(node.at("id").get<uint32_t>()).second) changed = true;
                    } while (changed);
                    auto retained = json::array();
                    for (const auto& node : array) if (!removed.count(node.at("id").get<uint32_t>())) retained.push_back(node);
                    array = std::move(retained);
                }
                else
                {
                    array.erase(array.begin() + index);
                    if (binding->path.rfind("/radioGroup/options/", 0) == 0)
                    {
                        const auto selected = record["radioGroup"].value("selected", 0);
                        if (selected > index) record["radioGroup"]["selected"] = selected - 1;
                    }
                }
            }
            else
            {
                json value;
                if (binding->kind == Kind::CalendarHeader)
                    value = lv_dropdown_get_selected(field) == 0 ? "arrow" : "dropdown";
                else if (binding->path == "/textBox/inputMode")
                    value = Serialization::TextInputMode::Name(static_cast<lv_advanced_keyboard_input_mode_t>(lv_dropdown_get_selected(field)));
                else if (binding->path == "/scale/needleType") {
                    static const char* types[] = {"none", "line", "image"};
                    value = types[lv_dropdown_get_selected(field)];
                }
                else if (binding->path == "/datePicker/format")
                {
                    static const char* formats[] = {"yyyy-mm-dd", "dd/mm/yyyy", "mm/dd/yyyy"};
                    value = formats[lv_dropdown_get_selected(field)];
                }
                else if (binding->path == "/clock/showDate") value = lv_dropdown_get_selected(field) == 1;
                else if (binding->path == "/advancedSlider/numberType" || binding->path == "/numericTextBox/numberType") value = lv_dropdown_get_selected(field) == 1 ? "float" : "integer";
                else if (!binding->strings.empty()) value=binding->strings.at(lv_dropdown_get_selected(field));
                else if (!binding->choices.empty()) value = binding->choices.at(lv_dropdown_get_selected(field));
                else if (lv_obj_get_class(field) == &lv_checkbox_class) value = lv_obj_has_state(field, LV_STATE_CHECKED);
                else
                {
                    const std::string text = lv_textarea_get_text(field);
                    const auto key = binding->path.substr(binding->path.rfind('/') + 1);
                    if (binding->kind == Kind::Numbers)
                    {
                        value = json::parse("[" + text + "]");
                        for (const auto& number : value)
                            if (!number.is_number()) throw std::invalid_argument("Enter comma-separated numbers");
                    }
                    else if (binding->kind == Kind::Source)
                        value = text.empty() ? json(nullptr) : json{{"kind", "text"}, {"source", text}};
                    else if (binding->original.is_string()) value = text;
                    else if (Color(key) || binding->path.rfind("/colorPicker/presets/",0)==0)
                    {
                        if ((text.size()!=7 && !(DashboardPath(binding->path)&&text.size()==9)) || text[0] != '#') throw std::invalid_argument("Use #RRGGBB or #AARRGGBB for a color");
                        size_t used = 0;
                        value = (text.size()==7?0xff000000u:0u) | static_cast<uint32_t>(std::stoul(text.substr(1), &used, 16));
                        if (used != text.size()-1) throw std::invalid_argument("Use hexadecimal digits for a color");
                    }
                    else
                    {
                        if(numericEdit || (dashboardDraft&&binding->original.is_number())) {
                            double number=0;
                            if(!lv_advanced_keyboard_parse_numeric_value(text.c_str(),&number))
                                throw std::invalid_argument("Enter a finite decimal number");
                            if(dashboardDraft&&binding->original.is_number_integer()) {
                                if(std::trunc(number)!=number || std::abs(number)>9007199254740991.0)throw std::invalid_argument("Enter a whole number in the supported range");
                                value=static_cast<int64_t>(number);
                            }else value=number;
                        }else if(binding->path.rfind("/advancedSlider/",0)==0 && record["advancedSlider"].value("numberType",std::string("integer"))=="float") {
                            size_t used=0;const double number=std::stod(text,&used);
                            if(used!=text.size() || !std::isfinite(number))throw std::invalid_argument("Enter a finite decimal number");
                            value=number;
                        }else value = json::parse(text);
                        if (!value.is_number()) throw std::invalid_argument("Enter a number");
                        if (binding->path == "/advancedKeyboard/autocorrectThreshold")
                        {
                            const auto percent = value.get<double>();
                            if (!std::isfinite(percent) || percent < 0 || percent > 100)
                                throw std::invalid_argument("Enter a confidence from 0 to 100 percent");
                            value = percent / 100.0;
                        }
                    }
                }
                if (binding->kind == Kind::Flag)
                    destination = value.get<bool>() ? destination.get<uint32_t>() | binding->mask : destination.get<uint32_t>() & ~binding->mask;
                else if (binding->kind == Kind::Width)
                    destination = (destination.get<uint32_t>() & ~0xfu) | std::clamp(value.get<uint32_t>(), 1u, 15u);
                else destination = value;
            }
            // A deliberate integer value edit uses the stepper value. Saved
            // text remains authoritative for every other edit and on reload.
            if (binding->path == "/textBox/value") record["textBox"].erase("text");
            if(binding->path=="/advancedSlider/numberType" || binding->path=="/advancedSlider/decimalPlaces") {
                auto& slider=record["advancedSlider"];
                const bool floating=slider.value("numberType",std::string("integer"))=="float";
                if(binding->path=="/advancedSlider/numberType") {
                    int places=floating?2:0;
                    // A valid wide integer range may need fewer than two
                    // decimal places to stay inside LVGL's scaled storage.
                    const auto fits=[&](int precision){
                        const double scale=std::pow(10.0,precision);
                        for(const auto* key:{"min","max","tick","value"}) {
                            const double number=slider.at(key).get<double>()*scale;
                            if(!std::isfinite(number)||number<INT32_MIN||number>INT32_MAX)return false;
                        }
                        return (slider.at("max").get<double>()-slider.at("min").get<double>())*scale<=INT32_MAX;
                    };
                    while(places>0&&!fits(places))--places;
                    slider["decimalPlaces"]=places;
                }
                const int places=floating?slider.value("decimalPlaces",2):0;
                const double scale=std::pow(10.0,places);
                for(const auto* key:{"min","max","tick","value"}) {
                    const double original=slider.at(key).get<double>();
                    if(!std::isfinite(original))throw std::invalid_argument("Enter a finite slider number");
                    double converted=std::round(original*scale)/scale;
                    if(std::string(key)=="tick")converted=(std::max)(1.0/scale,converted);
                    if(!floating) {
                        if(converted<INT32_MIN || converted>INT32_MAX)throw std::invalid_argument("Integer slider numbers must fit signed 32-bit storage");
                        slider[key]=static_cast<int64_t>(converted);
                    }else slider[key]=converted==0?0.0:converted;
                }
            }
            if(binding->path.rfind("/advancedSlider/",0)==0)
                record["advancedSlider"]=Serialization::AdvancedControls::Normalize("advancedSlider",record.at("advancedSlider"));
            if(binding->path.rfind("/numericTextBox/",0)==0)
                record["numericTextBox"]=Serialization::NumericTextBox::Normalize(record.at("numericTextBox"));
            if(binding->path=="/countdownTimer/duration") {
                record["countdownTimer"]["remaining"]=record["countdownTimer"].at("duration");
                record["countdownTimer"]["running"]=false;
            }
            if(record.contains("searchableList")) {
                auto& list=record["searchableList"];std::set<uint32_t> allowed;
                for(const auto& item:list.at("options"))if(!item.value("disabled",false))allowed.insert(item.at("id").get<uint32_t>());
                auto chosen=json::array();for(const auto& id:list.at("selected"))if(allowed.count(id.get<uint32_t>()))chosen.push_back(id);
                if(!list.value("multiple",false)&&chosen.size()>1)chosen.erase(chosen.begin()+1,chosen.end());
                list["selected"]=std::move(chosen);
            }
            if(record.contains("alarmList")) {
                auto& alarms=record["alarmList"];const auto selected=alarms.value("selected",0u);
                bool exists=selected==0;for(const auto& item:alarms.at("events"))if(item.at("id")==selected)exists=true;
                if(!exists)alarms["selected"]=0;
            }
            if (binding->path == "/timePicker/minuteStep") {
                auto& settings = record["timePicker"];
                const auto time = settings.at("time").get<std::string>();
                const int step = settings.at("minuteStep").get<int>();
                const int minute = std::stoi(time.substr(3,2));
                char adjusted[6];
                std::snprintf(adjusted,sizeof(adjusted),"%s:%02d",time.substr(0,2).c_str(),minute-minute%step);
                settings["time"] = adjusted;
            }
            if (binding->path == "/chart/type") record["chart"].erase("chartType");
            if (binding->path == "/scale/needleType" && record["scale"].at("needleType") != "none") {
                const int mode = record["scale"].value("mode", int(LV_SCALE_MODE_HORIZONTAL_BOTTOM));
                if (mode != LV_SCALE_MODE_ROUND_INNER && mode != LV_SCALE_MODE_ROUND_OUTER)
                    record["scale"]["mode"] = LV_SCALE_MODE_ROUND_INNER;
            }
            Apply(binding->window,binding->object, record);
            auto* data = static_cast<ObjectUserData*>(lv_obj_get_user_data(binding->object));
            data->objectJson = Serialization::ObjectSerializer::SerializeObject(binding->object);
            if(binding->path.rfind("/advancedSlider/",0)==0)SyncSliderValue(binding->window,binding->object,field);
            lv_obj_set_style_border_color(field, lv_color_hex(EditorStyle::Border), LV_PART_MAIN);
            const bool radioAvailability = binding->path.rfind("/radioGroup/options/", 0) == 0 &&
                binding->path.size() >= 9 && binding->path.substr(binding->path.size() - 9) == "/disabled";
            const bool menuStructure = binding->path.rfind("/menu/items/", 0) == 0 &&
                ((binding->path.size() >= 9 && binding->path.substr(binding->path.size() - 9) == "/disabled") ||
                 (binding->path.size() >= 7 && binding->path.substr(binding->path.size() - 7) == "/parent"));
            if (action || radioAvailability || menuStructure || binding->path == "/textBox/inputMode" || binding->path == "/scale/needleType" || binding->path == "/timePicker/minuteStep" || binding->path == "/timePicker/use24Hour" || binding->path=="/advancedSlider/numberType" || binding->path=="/advancedSlider/decimalPlaces" || binding->path=="/numericTextBox/numberType" || (DashboardPath(binding->path)&&!dashboardDraft)) Refresh(binding->window, binding->object);
            if(sliderRange){
                binding->pending=false;binding->committing=false;
                auto* content=lv_obj_get_child(binding->window->ObjectPropWin()->GetWindow(),0);
                auto* status=content?lv_obj_get_child(content,-1):nullptr;
                if(status&&lv_obj_has_class(status,&lv_label_class))lv_label_set_text(status,"");
            }
        }
        catch (const std::exception& error)
        {
            if(sliderRange)binding->committing=false;
            if(DashboardPath(binding->path)&&(lv_obj_has_class(field,&lv_checkbox_class)||lv_obj_has_class(field,&lv_dropdown_class))) {
                const auto current=Serialization::ObjectSerializer::SerializeObject(binding->object);
                const auto value=current.at(json::json_pointer(binding->path));
                const bool drawing=binding->window->Drawing();binding->window->Drawing(true);
                if(lv_obj_has_class(field,&lv_checkbox_class))lv_obj_set_state(field,LV_STATE_CHECKED,binding->kind==Kind::Flag?(value.get<uint32_t>()&binding->mask)!=0:value.get<bool>());
                else if(!binding->strings.empty()) {
                    const auto choice=std::find(binding->strings.begin(),binding->strings.end(),value.get<std::string>());
                    if(choice!=binding->strings.end())lv_dropdown_set_selected(field,static_cast<uint32_t>(choice-binding->strings.begin()));
                }
                binding->window->Drawing(drawing);
            }
            if(binding->path=="/numericTextBox/numberType") {
                const bool drawing=binding->window->Drawing();binding->window->Drawing(true);
                lv_dropdown_set_selected(field,Serialization::NumericTextBox::IsFloat(binding->object)?1:0);
                binding->window->Drawing(drawing);
            }
            if(binding->path=="/advancedSlider/numberType" || binding->path=="/advancedSlider/decimalPlaces") {
                const auto current=Serialization::AdvancedControls::ToJSON(binding->object).at("advancedSlider");
                const bool drawing=binding->window->Drawing();binding->window->Drawing(true);
                lv_dropdown_set_selected(field,binding->path=="/advancedSlider/numberType"?current.value("numberType",std::string("integer"))=="float":current.value("decimalPlaces",0));
                binding->window->Drawing(drawing);
            }
            lv_obj_set_style_border_color(field, lv_color_hex(EditorStyle::Error), LV_PART_MAIN);
            auto* content = lv_obj_get_child(binding->window->ObjectPropWin()->GetWindow(), 0);
            auto* label = content ? lv_obj_get_child(content, -1) : nullptr;
            if (label && lv_obj_get_class(label) == &lv_label_class) lv_label_set_text(label, error.what());
        }
    }

    static void SyncSliderValue(PropertyWindow* window,lv_obj_t* object,lv_obj_t* edited)
    {
        if(!object || !Serialization::AdvancedControls::Type(object) ||
            std::string(Serialization::AdvancedControls::Type(object))!="advancedSlider")return;
        auto* caption=Serialization::AdvancedControls::Part(object,"Value");
        const std::string text=caption?lv_label_get_text(caption):std::string{};
        const bool drawing=window->Drawing();window->Drawing(true);
        const auto visit=[&](const auto& self,lv_obj_t* current)->void {
            if(current!=edited && lv_obj_has_class(current,&lv_textarea_class))
                for(uint32_t index=0;index<lv_obj_get_event_count(current);++index){
                    auto* descriptor=lv_obj_get_event_dsc(current,index);
                    if(lv_event_dsc_get_cb(descriptor)!=Event)continue;
                    auto* binding=static_cast<Binding*>(lv_event_dsc_get_user_data(descriptor));
                    if(binding->object==object&&binding->path=="/advancedSlider/value")lv_textarea_set_text(current,text.c_str());
                }
            for(uint32_t index=0;index<lv_obj_get_child_count(current);++index)self(self,lv_obj_get_child(current,index));
        };
        visit(visit,window->ObjectPropWin()->GetWindow());window->Drawing(drawing);
    }

    static void Bind(lv_obj_t* control, PropertyWindow* window, const std::string& path, Kind kind,
                     const json& original, uint32_t mask = 0, std::vector<int> choices = {},std::vector<std::string> strings={})
    {
        lv_obj_add_event_cb(control, Event, LV_EVENT_ALL,
            new Binding{window, window->GetSelectedObject(), path, kind, original, mask, std::move(choices),std::move(strings)});
    }

    static lv_obj_t* Column(lv_obj_t* parent)
    {
        auto* column = lv_cont_create(parent, nullptr);
        lv_obj_set_size(column, LV_PCT(100), LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(column, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_bg_opa(column, LV_OPA_TRANSP, LV_PART_MAIN);
        return column;
    }

    static lv_obj_t* Group(PropertyWindow* window, lv_obj_t* parent, const std::string& path, const std::string& title)
    {
        auto* wrapper = Column(parent);
        auto* button = lv_button_create(wrapper);
        lv_obj_set_size(button, LV_PCT(100), 30);
        lv_obj_set_style_shadow_width(button, 0, LV_PART_MAIN);
        lv_obj_set_style_bg_color(button, lv_color_hex(0x414141), LV_PART_MAIN);
        lv_obj_set_style_pad_all(button, 6, LV_PART_MAIN);
        auto* label = lv_label_create(button);
        lv_label_set_text(label, title.c_str());
        auto* content = Column(wrapper);
        auto& state = Serialization::WidgetData<EditorState>(window->GetSelectedObject());
        lv_obj_set_hidden(content, !state.expanded.count(path));
        struct Toggle { PropertyWindow* window; lv_obj_t* object; lv_obj_t* content; std::string path; };
        lv_obj_add_event_cb(button, [](lv_event_t* event) {
            auto* toggle = static_cast<Toggle*>(lv_event_get_user_data(event));
            if (lv_event_get_code(event) == LV_EVENT_DELETE) { delete toggle; return; }
            if (lv_event_get_code(event) != LV_EVENT_CLICKED) return;
            auto& expanded = Serialization::WidgetData<EditorState>(toggle->object).expanded;
            const bool open = !expanded.count(toggle->path);
            if (open) expanded.insert(toggle->path); else expanded.erase(toggle->path);
            lv_obj_set_hidden(toggle->content, !open);
            toggle->window->GetCWM()->Update();
        }, LV_EVENT_ALL, new Toggle{window, window->GetSelectedObject(), content, path});
        return content;
    }

    static void Action(PropertyWindow* window, lv_obj_t* parent, const char* title, const std::string& path, Kind kind, json value = nullptr)
    {
        auto* button = lv_button_create(parent);
        lv_obj_set_size(button, LV_PCT(100), 32);
        lv_obj_set_style_shadow_width(button, 0, LV_PART_MAIN);
        auto* label = lv_label_create(button);
        lv_label_set_text(label, title);
        lv_obj_center(label);
        Bind(button, window, path, kind, value);
    }

    static void Field(PropertyWindow* window, lv_obj_t* parent, const std::string& path, const std::string& title,
                      const json& value, Kind kind = Kind::Value, uint32_t mask = 0)
    {
        lv_obj_t* control;
        std::vector<int> choices;
        std::vector<std::string> strings;
        std::string options;
        const auto namedOptions=DashboardOptions(path);
        if(!namedOptions.empty()) {
            for(const auto& option:namedOptions){if(!options.empty())options+='\n';options+=option.second;strings.push_back(option.first);}
        }
        else if(path=="/liveTrend/historySeconds"){options="1 minute\n5 minutes\n15 minutes\n1 hour";choices={60,300,900,3600};}
        else if(path=="/telemetryCard/precision"){options="0\n1\n2\n3\n4\n5\n6";choices={0,1,2,3,4,5,6};}
        else if(path.rfind("/richText/spans/",0)==0&&path.size()>=5&&path.substr(path.size()-5)=="/size"){options="Inherited\n14 px\n18 px\n24 px\n32 px";choices={0,14,18,24,32};}
        else if (path == "/cal/header") { options = "Arrow buttons\nDropdown month and year"; kind = Kind::CalendarHeader; }
        else if (path == "/textBox/inputMode") options = TextInputModeControl::Options;
        else if (path == "/scale/needleType") options = "None\nLine\nImage";
        else if (path == "/datePicker/format") options = "YYYY-MM-DD\nDD/MM/YYYY\nMM/DD/YYYY";
        else if (path == "/clock/showDate") options = "Time only\nTime and date";
        else if (path == "/timePicker/minuteStep") { options = "1 minute\n5 minutes\n10 minutes\n15 minutes\n20 minutes\n30 minutes"; choices = {1,5,10,15,20,30}; }
        else if (path == "/advancedSlider/numberType" || path == "/numericTextBox/numberType") options="Integer\nFloat";
        else if (path == "/advancedSlider/decimalPlaces") { options="0\n1\n2\n3\n4\n5\n6";choices={0,1,2,3,4,5,6}; }
        else if (path == "/datePicker/firstDay")
        { options = "Sunday\nMonday\nTuesday\nWednesday\nThursday\nFriday\nSaturday"; choices = {0, 1, 2, 3, 4, 5, 6}; }
        else if (path == "/radioGroup/selected")
        {
            const auto settings = Serialization::AdvancedControls::ToJSON(window->GetSelectedObject()).at("radioGroup");
            options = "None"; choices.push_back(-1);
            for (size_t index = 0; index < settings.at("options").size(); ++index)
            {
                const auto& item = settings.at("options")[index];
                if (item.value("disabled", false)) continue;
                auto text = item.value("text", std::string("Option"));
                std::replace(text.begin(), text.end(), '\n', ' ');
                options += '\n'; options += std::to_string(index + 1) + ". " + text;
                choices.push_back(static_cast<int>(index));
            }
        }
        else if (path == "/menu/selected" || (path.rfind("/menu/items/", 0) == 0 && path.size() >= 7 && path.substr(path.size() - 7) == "/parent"))
        {
            const auto settings = Serialization::AdvancedControls::ToJSON(window->GetSelectedObject()).at("menu");
            const bool parentChoice = path != "/menu/selected";
            options = parentChoice ? "Top level" : "None"; choices.push_back(0);
            std::set<int> excluded;
            if (parentChoice)
            {
                const auto index = static_cast<size_t>(std::stoul(path.substr(12)));
                excluded.insert(settings.at("items").at(index).at("id").get<int>());
                bool changed;
                do {
                    changed = false;
                    for (const auto& item : settings.at("items"))
                        if (excluded.count(item.value("parent", 0)) && excluded.insert(item.at("id").get<int>()).second) changed = true;
                } while (changed);
            }
            for (const auto& item : settings.at("items"))
            {
                const auto id = item.at("id").get<int>();
                if (excluded.count(id)) continue;
                if (!parentChoice)
                {
                    const bool branch = std::any_of(settings.at("items").begin(), settings.at("items").end(),
                        [&](const json& child) { return child.value("parent", 0) == id; });
                    if (branch || item.value("disabled", false)) continue;
                    bool disabledAncestor = false;
                    for (int ancestorId = item.value("parent", 0); ancestorId;)
                    {
                        const auto ancestor = std::find_if(settings.at("items").begin(), settings.at("items").end(),
                            [&](const json& candidate) { return candidate.at("id").get<int>() == ancestorId; });
                        if (ancestor == settings.at("items").end()) break;
                        if (ancestor->value("disabled", false)) { disabledAncestor = true; break; }
                        ancestorId = ancestor->value("parent", 0);
                    }
                    if (disabledAncestor) continue;
                }
                auto text = item.value("text", std::string("Item"));
                std::replace(text.begin(), text.end(), '\n', ' ');
                options += '\n'; options += text + " (#" + std::to_string(id) + ")"; choices.push_back(id);
            }
        }
        else if (path == "/chart/type") {
            options = "None\nLine\nCurve\nBar\nStacked\nScatter";
            choices = {LV_CHART_TYPE_NONE, LV_CHART_TYPE_LINE, LV_CHART_TYPE_CURVE, LV_CHART_TYPE_BAR, LV_CHART_TYPE_STACKED, LV_CHART_TYPE_SCATTER};
        }
        else if (path.rfind("/chart/axes/", 0) == 0 && path.size() >= 5 && path.substr(path.size() - 5) == "/axis") {
            options = "Primary Y\nSecondary Y\nPrimary X\nSecondary X";
            choices = {LV_CHART_AXIS_PRIMARY_Y, LV_CHART_AXIS_SECONDARY_Y, LV_CHART_AXIS_PRIMARY_X, LV_CHART_AXIS_SECONDARY_X};
        }
        else if (path.rfind("/chart/series/", 0) == 0 && path.size() >= 5 && path.substr(path.size() - 5) == "/axis") {
            options = "Primary X / Primary Y\nPrimary X / Secondary Y\nSecondary X / Primary Y\nSecondary X / Secondary Y";
            choices = {LV_CHART_AXIS_PRIMARY_Y, LV_CHART_AXIS_SECONDARY_Y, LV_CHART_AXIS_SECONDARY_X,
                LV_CHART_AXIS_SECONDARY_X | LV_CHART_AXIS_SECONDARY_Y};
        }
        else if (path == "/chart/updateMode") { options = "Shift\nCircular"; choices = {0, 1}; }
        else if (path == "/scale/mode") { options = "Horizontal top\nHorizontal bottom\nVertical left\nVertical right\nRound inner\nRound outer"; choices = {LV_SCALE_MODE_HORIZONTAL_TOP, LV_SCALE_MODE_HORIZONTAL_BOTTOM, LV_SCALE_MODE_VERTICAL_LEFT, LV_SCALE_MODE_VERTICAL_RIGHT, LV_SCALE_MODE_ROUND_INNER, LV_SCALE_MODE_ROUND_OUTER}; }
        else if (path == "/tabview/position") { options = "Top\nBottom\nLeft\nRight"; choices = {LV_DIR_TOP, LV_DIR_BOTTOM, LV_DIR_LEFT, LV_DIR_RIGHT}; }
        else if (path == "/page/scrollDirection" || path.find("/directions") != std::string::npos)
        { options = "None\nHorizontal\nVertical\nAll\nLeft\nRight\nTop\nBottom"; choices = {LV_DIR_NONE, LV_DIR_HOR, LV_DIR_VER, LV_DIR_ALL, LV_DIR_LEFT, LV_DIR_RIGHT, LV_DIR_TOP, LV_DIR_BOTTOM}; }
        else if (path == "/page/scrollbarMode") { options = "Off\nOn\nActive\nAutomatic"; choices = {0, 1, 2, 3}; }
        else if (path == "/canvas/format") { options = "RGB565\nRGB888\nXRGB8888\nARGB8888"; choices = {LV_COLOR_FORMAT_RGB565, LV_COLOR_FORMAT_RGB888, LV_COLOR_FORMAT_XRGB8888, LV_COLOR_FORMAT_ARGB8888}; }
        else if (path == "/keyboard/mode") { options = "Lowercase\nUppercase\nSpecial\nNumbers\nUser 1\nUser 2\nUser 3\nUser 4"; choices = {0, 1, 2, 3, 4, 5, 6, 7}; }
        else if (path == "/barcode/encoding") { options = "Code 128 GS1\nCode 128 raw"; choices = {0, 1}; }
        else if (path == "/barcode/direction") { options = "Horizontal\nVertical"; choices = {LV_DIR_HOR, LV_DIR_VER}; }
        if (value.is_boolean() && options.empty())
        {
            control = lv_checkbox_create(parent);
            lv_checkbox_set_text(control, title.c_str());
            lv_obj_set_state(control, LV_STATE_CHECKED, value.get<bool>());
        }
        else
        {
            auto* field = Column(parent);
            auto* label = lv_label_create(field);
            lv_label_set_text(label, title.c_str());
            if (path == "/textBox/inputMode") TextInputModeControl::AddHint(label);
            if (path == "/scale/needleType") EditorStyle::Help(field, "Needles use a round scale. Selecting a needle switches a flat scale to Round inner.");
            if (path == "/cal/yearList") EditorStyle::Help(field, "Use consecutive four-digit years, one per line: 2030, 2029, 2028. Leave blank for the default range.");
            if (!options.empty())
            {
                control = lv_dropdown_create(field);
                lv_dropdown_set_options(control, options.c_str());
                if(!strings.empty()) {
                    const auto selected=std::find(strings.begin(),strings.end(),value.get<std::string>());
                    if(selected!=strings.end())lv_dropdown_set_selected(control,static_cast<uint32_t>(selected-strings.begin()));
                }
                else if (kind == Kind::CalendarHeader) lv_dropdown_set_selected(control, value == "dropdown" ? 1 : 0);
                else if (path == "/textBox/inputMode") lv_dropdown_set_selected(control, Serialization::TextInputMode::Parse(value.get<std::string>()));
                else if (path == "/scale/needleType") lv_dropdown_set_selected(control, value == "line" ? 1 : value == "image" ? 2 : 0);
                else if (path == "/datePicker/format")
                {
                    const auto format = value.get<std::string>();
                    lv_dropdown_set_selected(control, format == "dd/mm/yyyy" ? 1 : format == "mm/dd/yyyy" ? 2 : 0);
                }
                else if (path == "/clock/showDate") lv_dropdown_set_selected(control, value.get<bool>() ? 1 : 0);
                else if (path == "/advancedSlider/numberType" || path == "/numericTextBox/numberType") lv_dropdown_set_selected(control,value=="float"?1:0);
                else
                {
                    const auto selected = std::find(choices.begin(), choices.end(), value.get<int>());
                    if (selected != choices.end()) lv_dropdown_set_selected(control, static_cast<uint32_t>(selected - choices.begin()));
                }
            }
            else
            {
                control = lv_textarea_create(field);
                if(path=="/timePicker/time") {lv_textarea_set_accepted_chars(control,"0123456789:");lv_textarea_set_max_length(control,5);}
                const bool sliderNumber=path=="/advancedSlider/min"||path=="/advancedSlider/max"||path=="/advancedSlider/tick"||path=="/advancedSlider/value";
                if(sliderNumber) {lv_textarea_set_accepted_chars(control,ui_adv_slider_is_float(window->GetSelectedObject())?"-.0123456789":"-0123456789");lv_textarea_set_max_length(control,24);}
                const bool numericNumber=path=="/numericTextBox/min"||path=="/numericTextBox/max"||path=="/numericTextBox/value";
                if(numericNumber) {lv_textarea_set_accepted_chars(control,Serialization::NumericTextBox::IsFloat(window->GetSelectedObject())?"-.0123456789":"-0123456789");lv_textarea_set_max_length(control,383);}
                std::string text;
                if (kind == Kind::Numbers)
                {
                    for (const auto& number : value) { if (!text.empty()) text += ", "; text += number.dump(); }
                }
                else if (value.is_string()) text = value.get<std::string>();
                else if (Color(path.substr(path.rfind('/') + 1)) || path.rfind("/colorPicker/presets/",0)==0)
                {
                    std::ostringstream stream;
                    const bool alpha=DashboardPath(path)&&(value.get<uint32_t>()>>24)!=255;
                    stream << '#' << std::hex << std::setfill('0') << std::setw(alpha?8:6) << (value.get<uint32_t>() & (alpha?0xffffffffu:0xffffffu));
                    text = stream.str();
                }
                else if (path == "/advancedKeyboard/autocorrectThreshold")
                {
                    std::ostringstream display;
                    display << std::setprecision(12) << value.get<double>() * 100.0;
                    text = display.str();
                }
                else text = value.dump();
                if(DashboardPath(path)&&value.is_number()&&!Color(path.substr(path.rfind('/')+1))&&path.rfind("/colorPicker/presets/",0)!=0) {
                    char formatted[384];
                    if(lv_advanced_keyboard_format_numeric_value(value.get<double>(),formatted,sizeof formatted))text=formatted;
                }
                if(numericNumber) {
                    char decimal[384];
                    if(!lv_advanced_keyboard_format_numeric_value(value.get<double>(),decimal,sizeof decimal))
                        throw std::invalid_argument("Could not display the numeric text box property");
                    text=decimal;
                }
                const bool multiline = kind == Kind::Numbers || path == "/cal/yearList" ||
                    value.is_string() && (path.size() >= 5 && path.substr(path.size() - 5) == "/text") || text.find('\n') != std::string::npos;
                if(sliderNumber && ui_adv_slider_is_float(window->GetSelectedObject())) {
                    std::ostringstream formatted;formatted<<std::fixed<<std::setprecision(ui_adv_slider_get_decimal_places(window->GetSelectedObject()))<<value.get<double>();text=formatted.str();
                }
                lv_textarea_set_one_line(control, !multiline);
                lv_textarea_set_text(control, text.c_str());
                lv_obj_set_height(control, multiline ? 76 : 36);
                lv_obj_set_style_pad_all(control, 8, LV_PART_MAIN);
            }
            lv_obj_set_width(control, LV_PCT(100));
            lv_obj_set_style_bg_color(control, lv_color_hex(EditorStyle::Input), LV_PART_MAIN);
            lv_obj_set_style_border_color(control, lv_color_hex(EditorStyle::Border), LV_PART_MAIN);
        }
        Bind(control, window, path, kind, value, mask, std::move(choices),std::move(strings));
    }

    static json NewItem(const json& record, const std::string& key)
    {
        if(key=="periods"&&record.contains("weeklySchedule"))return {{"days",31},{"start","08:00"},{"end","18:00"},{"enabled",true}};
        if(key=="spans"&&record.contains("richText"))return {{"text","New text"},{"color",0xffe5e7ebu},{"size",0},{"underline",false},{"font",nullptr}};
        if(key=="presets"&&record.contains("colorPicker"))return 0xff4caf50u;
        if(key=="samples"&&record.contains("liveTrend")) {
            const auto& samples=record.at("liveTrend").at("samples");
            return {{"timestamp",samples.empty()?0ull:samples.back().at("timestamp").get<uint64_t>()+1000ull},{"value",record.at("liveTrend").value("value",0.0)}};
        }
        if((key=="events"&&record.contains("alarmList"))||(key=="options"&&record.contains("searchableList"))) {
            const auto& values=record.at(key=="events"?"alarmList":"searchableList").at(key);
            uint64_t id=1;for(const auto& value:values)id=(std::max<uint64_t>)(id,value.value("id",uint64_t(0))+1);
            if(key=="events")return {{"id",id},{"timestamp",0},{"severity","info"},{"text","New event"},{"active",true},{"acknowledged",false}};
            return {{"id",id},{"text","New item"},{"description",""},{"icon",""},{"disabled",false}};
        }
        if (key == "labels" && record.contains("scale")) return "Label";
        if (key == "sections" && record.contains("scale")) return {{"min", 0}, {"max", 100}, {"styles", {
            {"Main", {{"arc_color", 0xffef4444u}, {"arc_width", 6}, {"line_color", 0xffef4444u}, {"line_width", 4}}},
            {"Indicator", {{"line_color", 0xffef4444u}, {"line_width", 4}, {"text_color", 0xffef4444u}}},
            {"Items", {{"line_color", 0xffef4444u}, {"line_width", 2}}}}}};
        if (key == "options" && record.contains("radioGroup")) return {{"text", "New option"}, {"disabled", false}};
        if (key == "items" && record.contains("menu"))
        {
            uint32_t id = 1;
            for (const auto& item : record.at("menu").at("items")) id = std::max(id, item.value("id", 0u) + 1);
            return {{"id", id}, {"parent", 0}, {"text", "New item"}, {"disabled", false}};
        }
        if (key == "cursors") return {{"color", 0xffeeeeeeu}, {"directions", LV_DIR_ALL}, {"positionSet", true}, {"x", 0}, {"y", 0}, {"series", -1}, {"point", 0}};
        if (key == "hlDates") return record.at("cal").at("today");
        if (key == "series") return {{"color", 0xff4488ccu}, {"axis", 0}, {"hidden", false}, {"start", 0},
            {"y", std::vector<int>(record.at("chart").value("pointCount", 5u), 0)}};
        if (key == "tabs" || key == "tiles")
        {
            const auto& entries = record.at(key == "tabs" ? "tabview" : "tileview").at(key);
            uint32_t id = 1;
            for (const auto& entry : entries) id = std::max(id, entry.value("id", 0u) + 1);
            if (key == "tabs") return {{"id", id}, {"name", "Tab " + std::to_string(id)}, {"children", json::array()}};
            return {{"id", id}, {"column", entries.size()}, {"row", 0}, {"directions", LV_DIR_ALL}, {"children", json::array()}};
        }
        if (key == "nodes" && record.contains("layerView"))
        {
            uint32_t id = 1;
            for (const auto& node : record.at("layerView").at("nodes")) id = std::max(id, node.value("id", 0u) + 1);
            return {{"id", id}, {"parent", 0}, {"text", "Layer " + std::to_string(id)}, {"expanded", true}, {"disabled", false}};
        }
        if (key == "rows")
        {
            auto row = json::array();
            for (size_t i = 0; i < record.at("table").at("columns").size(); ++i) row.push_back({{"text", ""}, {"flags", 0}});
            return row;
        }
        if (key == "btnMap") return "Button";
        const json label{{"base", {{"coords", {{"width", LV_SIZE_CONTENT}, {"height", LV_SIZE_CONTENT}}}}}, {"text", "Text"}, {"longmode", 0}, {"textalign", 0}};
        if (key == "headerButtons") return {{"base", {{"coords", {{"width", 36}, {"height", 36}}}}},
            {"contentClass", "messageboxHeaderButton"}, {"close", false}, {"contentChildren", json::array({label})}};
        if (key == "footer") return {{"base", {{"coords", {{"width", 80}, {"height", 36}}}}},
            {"contentClass", "messageboxFooterButton"}, {"contentChildren", json::array({label})}};
        return label;
    }

    struct ImageChoice {PropertyWindow* window;lv_obj_t* object;size_t state,side;};
    static void ImageDropdown(PropertyWindow* window,lv_obj_t* parent,lv_obj_t* object,size_t state,size_t side,const char* sideName,const json& source){
        auto* row=Column(parent);auto* label=lv_label_create(row);lv_label_set_text(label,(std::string(sideName)+" project image").c_str());
        auto* choice=lv_dropdown_create(row);lv_obj_set_width(choice,LV_PCT(100));std::string options="Custom / current image\nNone";uint32_t selected=source.is_null()?1:0,index=2;
        auto id=source.is_object()?source.value("imageId",std::string{}):std::string{};
        for(const auto& entry:window->Images().ToJSON()){options+='\n';options+=entry.at("name").get<std::string>();if(entry.at("id")==id)selected=index;++index;}
        lv_dropdown_set_options(choice,options.c_str());lv_dropdown_set_selected(choice,selected);
        lv_obj_add_event_cb(choice,[](lv_event_t* e){auto* b=static_cast<ImageChoice*>(lv_event_get_user_data(e));auto code=lv_event_get_code(e);if(code==LV_EVENT_DELETE){delete b;return;}
            if(code==LV_EVENT_CLICKED){FocusEditorControl(b->window->GetKBGroup(),lv_event_get_target_obj(e));return;}
            if(code!=LV_EVENT_VALUE_CHANGED||b->window->GetSelectedObject()!=b->object)return;
            try{auto index=lv_dropdown_get_selected(lv_event_get_target_obj(e));auto id=index<2?std::string{}:b->window->Images().ToJSON().at(index-2).at("id").get<std::string>();
                b->window->Images().ApplyButton(b->object,b->state,b->side,id,index==0);Refresh(b->window,b->object);
            }catch(const std::exception& error){spdlog::error("Image button selection: {}",error.what());}
        },LV_EVENT_ALL,new ImageChoice{window,object,state,side});
    }

    struct NestedBase
    {
        PropertyWindow* window;
        lv_obj_t* owner;
        lv_obj_t* content;
        std::string path;
        bool built = false;
        bool stylesOnly = false;
    };

    static void PopulateBase(NestedBase* context)
    {
        if (context->built || context->window->GetSelectedObject() != context->owner) return;
        context->built = true;
        auto* window = context->window;
        auto* owner = context->owner;
        const auto path = context->path;
        const bool stylesOnly = context->stylesOnly;
        CommonProperties::Build(window, context->content,
            [window, owner, path, stylesOnly] {
                if (window->GetSelectedObject() != owner) return json::object();
                const auto record = Serialization::ObjectSerializer::SerializeObject(owner);
                const auto pointer = json::json_pointer(path);
                auto values = record.contains(pointer) && record.at(pointer).is_object() ? record.at(pointer) : json::object();
                if(stylesOnly)for(const auto* kind:{"textBox","layerView"}) {
                    const std::string prefix=std::string("/")+kind+"/styles/";
                    if(path.compare(0,prefix.size(),prefix)!=0)continue;
                    const auto part=path.substr(prefix.size());
                    const auto partPointer=json::json_pointer(std::string("/")+kind+"/partBases/"+part);
                    if(!record.contains(partPointer))continue;
                    const auto& saved=record.at(partPointer);
                    if(!Serialization::HasNativeStyleSnapshot(saved))continue;
                    values=json::object();
                    for(const auto& style:saved.at("nativeStyles"))
                        if(style.value("selector",0u)==0)values=style.value("values",json::object());
                }
                return stylesOnly ? json{{"nativeStyles", json::array({{{"selector", 0}, {"values", values}}})}} : values;
            },
            [window, owner, path, stylesOnly](const json& base) {
                if (window->GetSelectedObject() != owner) return;
                auto record = Serialization::ObjectSerializer::SerializeObject(owner);
                if (stylesOnly)
                {
                    auto values = json::object();
                    for (const auto& style : base.value("nativeStyles", json::array()))
                        if (style.value("selector", 0u) == 0) values = style.value("values", json::object());
                    record[json::json_pointer(path)] = values;
                    // Composite widgets expose legacy main-style controls as
                    // well as complete part bases. Keep their explicit main
                    // selector in sync; other state/part selectors stay intact.
                    for(const auto* kind:{"textBox","layerView"}) {
                        const std::string prefix=std::string("/")+kind+"/styles/";
                        if(path.compare(0,prefix.size(),prefix)!=0)continue;
                        const auto part=path.substr(prefix.size());
                        if(part.empty() || part.find('/')!=std::string::npos)continue;
                        auto& section=record.at(kind);
                        if(!section.contains("partBases") || !section["partBases"].contains(part))continue;
                        auto& snapshot=section["partBases"][part]["nativeStyles"];
                        if(!snapshot.is_array())snapshot=json::array();
                        bool found=false;
                        for(auto& style:snapshot)if(style.value("selector",0u)==0) {style["values"]=values;found=true;break;}
                        if(!found)snapshot.push_back({{"selector",0},{"values",values}});
                    }
                }
                else record[json::json_pointer(path)] = base;
                Apply(window, owner, record);
                static_cast<ObjectUserData*>(lv_obj_get_user_data(owner))->objectJson = Serialization::ObjectSerializer::SerializeObject(owner);
            }, nullptr, stylesOnly);
        window->GetCWM()->Update();
    }

    static void BaseGroup(PropertyWindow* window, lv_obj_t* parent, const std::string& path, const std::string& title, bool stylesOnly = false)
    {
        auto* content = Group(window, parent, path, title);
        auto* toggle = lv_obj_get_child(lv_obj_get_parent(content), 0);
        auto* context = new NestedBase{window, window->GetSelectedObject(), content, path};
        context->stylesOnly = stylesOnly;
        lv_obj_add_event_cb(toggle, [](lv_event_t* event) {
            auto* nested = static_cast<NestedBase*>(lv_event_get_user_data(event));
            if (lv_event_get_code(event) == LV_EVENT_DELETE) { delete nested; return; }
            if (lv_event_get_code(event) == LV_EVENT_CLICKED && !lv_obj_is_hidden(nested->content)) PopulateBase(nested);
        }, LV_EVENT_ALL, context);
        if (!lv_obj_is_hidden(content)) PopulateBase(context);
    }

    static void NeedleImageDropdown(PropertyWindow* window, lv_obj_t* parent)
    {
        auto* field = Column(parent);
        auto* caption = lv_label_create(field); lv_label_set_text(caption, "Needle image");
        auto* dropdown = lv_dropdown_create(field); lv_obj_set_width(dropdown, LV_PCT(100));
        auto* status = lv_label_create(field); lv_label_set_text(status, ""); lv_obj_set_width(status, LV_PCT(100));
        lv_label_set_long_mode(status, LV_LABEL_LONG_MODE_WRAP);
        struct Choice { std::string id; bool keep = false; };
        struct Binding { PropertyWindow* window; lv_obj_t* object; lv_obj_t* status; std::vector<Choice> choices; };
        auto* state = new Binding{window, window->GetSelectedObject(), status, {{"", false}}};
        std::string options = "None / placeholder"; uint32_t selected = 0;
        const auto settings = Serialization::ExtendedWidgets::ToJSON(state->object).at("scale");
        const auto id = ImageLibrary::ScaleNeedleSelection(state->object);
        if (settings.contains("needleImage") && settings["needleImage"].is_object()) {
            options += "\nCurrent embedded image"; state->choices.push_back({"", true}); selected = 1;
        }
        for (const auto& image : window->Images().ToJSON()) {
            options += '\n'; options += image.at("name").get<std::string>();
            state->choices.push_back({image.at("id").get<std::string>(), false});
            if (image.at("id") == id) selected = static_cast<uint32_t>(state->choices.size() - 1);
        }
        lv_dropdown_set_options(dropdown, options.c_str()); lv_dropdown_set_selected(dropdown, selected);
        lv_obj_add_event_cb(dropdown, [](lv_event_t* event) {
            auto* state = static_cast<Binding*>(lv_event_get_user_data(event));
            const auto code = lv_event_get_code(event);
            if (code == LV_EVENT_DELETE) { delete state; return; }
            if (code == LV_EVENT_CLICKED) { FocusEditorControl(state->window->GetKBGroup(), lv_event_get_target_obj(event)); return; }
            if (code != LV_EVENT_VALUE_CHANGED || state->window->Drawing()) return;
            const auto selected = lv_dropdown_get_selected(lv_event_get_target_obj(event));
            if (selected >= state->choices.size()) return;
            try {
                EditorEdit::Scope edit;
                const auto choice = state->choices[selected];
                state->window->Images().ApplyScaleNeedle(state->object, choice.id, choice.keep);
                Refresh(state->window, state->object);
            } catch (const std::exception& error) { lv_label_set_text(state->status, error.what()); }
        }, LV_EVENT_ALL, state);
    }

    static void RichFont(PropertyWindow* window,lv_obj_t* parent,const std::string& path,const json& value)
    {
        auto* column=Column(parent);auto* caption=lv_label_create(column);lv_label_set_text(caption,"Span font");
        auto* button=lv_button_create(column);lv_obj_set_width(button,LV_PCT(100));
        auto* title=lv_label_create(button);std::string name="Inherited font";
        std::string projectId;
        for(const auto& entry:window->Fonts().ToJSON())
            if(value==entry.at("font") || (value.is_object()&&value.value("projectFont",std::string{})==entry.at("id"))){name=entry.at("name");projectId=entry.at("id");break;}
        lv_label_set_text(title,("Choose font: "+name).c_str());lv_obj_set_width(title,LV_PCT(100));lv_label_set_long_mode(title,LV_LABEL_LONG_MODE_WRAP);
        struct Choice {PropertyWindow* window;lv_obj_t* object;std::string path,id;};
        auto* choice=new Choice{window,window->GetSelectedObject(),path,projectId};
        lv_obj_add_event_cb(button,[](lv_event_t* event){
            auto* choice=static_cast<Choice*>(lv_event_get_user_data(event));
            if(lv_event_get_code(event)==LV_EVENT_DELETE){delete choice;return;}
            if(lv_event_get_code(event)!=LV_EVENT_CLICKED)return;
            auto* window=choice->window;auto* object=choice->object;const auto path=choice->path;
            if(!CommitPendingSliderEdit(window))return;
            FontPicker::Options options;options.properties=window;options.target=object;options.owner=lv_event_get_target_obj(event);
            options.currentProjectId=choice->id;options.defaultFont=lv_obj_get_style_text_font(object,LV_PART_MAIN);
            options.currentFont=options.defaultFont;options.size=24;
            if(!choice->id.empty()) {options.currentFont=window->Fonts().Get(choice->id);const auto& record=window->Fonts().Record(choice->id);options.size=record.value("conversion",json::object()).value("size",24);}
            options.resolveSource=[window](const FontPicker::Selection& selection,const lv_font_t* font){return FontSources::Resolve(window,selection,font);};
            options.apply=[window,object,path](const FontPicker::Selection& selection){
                if(!lv_obj_is_valid(object)||window->GetSelectedObject()!=object)return;
                EditorEdit::Scope edit;auto record=Serialization::ObjectSerializer::SerializeObject(object);
                auto& span=record.at(json::json_pointer(path.substr(0,path.rfind('/'))));
                if(selection.kind=="default"){span["font"]=nullptr;span["size"]=0;}
                else {
                    const auto id=window->Fonts().Add(selection.name,selection.font,selection.conversion);
                    span["font"]={{"projectFont",id}};span["size"]=0;
                }
                Apply(window,object,record);
                static_cast<ObjectUserData*>(lv_obj_get_user_data(object))->objectJson=Serialization::ObjectSerializer::SerializeObject(object);
                Refresh(window,object);
            };
            FontPicker::Open(std::move(options));
        },LV_EVENT_ALL,choice);
    }

    static void DashboardArray(PropertyWindow* window,lv_obj_t* parent,const std::string& path,const std::string& key,const json& value,const json& record)
    {
        const std::string title=key=="periods"?"Time periods":key=="options"?"Items":key=="events"?"Event history":key=="samples"?"Initial samples":key=="spans"?"Text spans":Name(key);
        auto* group=Group(window,parent,path,title);
        constexpr size_t pageSize=8;
        auto& state=Serialization::WidgetData<EditorState>(window->GetSelectedObject());
        const size_t pages=(std::max)(size_t(1),(value.size()+pageSize-1)/pageSize);
        auto& page=state.pages[path];page=(std::min)(page,pages-1);
        if(pages>1) {
            auto* navigation=lv_obj_create(group);lv_obj_set_size(navigation,LV_PCT(100),40);lv_obj_set_flex_flow(navigation,LV_FLEX_FLOW_ROW);lv_obj_set_style_pad_all(navigation,2,0);
            struct Page {PropertyWindow* window;lv_obj_t* object;std::string path;int delta;size_t pages;};
            const auto control=[&](const char* text,int delta){
                auto* button=lv_button_create(navigation);lv_obj_set_size(button,74,32);auto* label=lv_label_create(button);lv_label_set_text(label,text);lv_obj_center(label);
                lv_obj_set_state(button,LV_STATE_DISABLED,(delta<0&&page==0)||(delta>0&&page+1>=pages));
                lv_obj_add_event_cb(button,[](lv_event_t* event){auto* page=static_cast<Page*>(lv_event_get_user_data(event));if(lv_event_get_code(event)==LV_EVENT_DELETE){delete page;return;}if(lv_event_get_code(event)!=LV_EVENT_CLICKED)return;
                    if(!CommitPendingSliderEdit(page->window))return;
                    auto& current=Serialization::WidgetData<EditorState>(page->object).pages[page->path];
                    if(page->delta<0&&current)--current;else if(page->delta>0&&current+1<page->pages)++current;
                    Refresh(page->window,page->object);
                },LV_EVENT_ALL,new Page{window,window->GetSelectedObject(),path,delta,pages});
            };
            control("Previous",-1);control("Next",1);
            auto* count=lv_label_create(group);lv_label_set_text_fmt(count,"Page %u of %u (%u entries)",unsigned(page+1),unsigned(pages),unsigned(value.size()));
        }
        const auto end=(std::min)(value.size(),(page+1)*pageSize);
        for(size_t index=page*pageSize;index<end;++index){
            const auto itemPath=path+"/"+std::to_string(index);
            const auto itemTitle=value[index].is_object()?value[index].value("text",key=="periods"?"Period "+std::to_string(index+1):"Entry "+std::to_string(index+1)):"Preset "+std::to_string(index+1);
            auto* item=Group(window,group,itemPath,itemTitle.substr(0,48));
            if(value[index].is_object()) {
                for(const auto& field:value[index].items()) {
                    const auto fieldPath=itemPath+"/"+field.key();
                    if(field.key()=="font"&&key=="spans")RichFont(window,item,fieldPath,field.value());
                    else if(field.key()=="days"&&key=="periods") {
                        auto* days=Group(window,item,fieldPath,"Days of week");
                        static const char* names[]={"Monday","Tuesday","Wednesday","Thursday","Friday","Saturday","Sunday"};
                        for(unsigned day=0;day<7;++day)Field(window,days,fieldPath,names[day],(field.value().get<unsigned>()&(1u<<day))!=0,Kind::Flag,1u<<day);
                    }
                    else if(field.key()=="size"&&key=="spans") {
                        if(!value[index].value("font",json{}).is_null())EditorStyle::Help(item,"Use Choose font to set the selected font's pixel size.");
                        else Field(window,item,fieldPath,"Font size (px)",field.value());
                    }
                    else {
                        std::string caption=field.key()=="id"?"Item ID":field.key()=="timestamp"?"Timestamp (ms)":field.key()=="start"?"Start time (HH:mm)":field.key()=="end"?"End time (HH:mm)":Name(field.key());
                        Field(window,item,fieldPath,caption,field.value());
                    }
                }
            }else Field(window,item,itemPath,"Color",value[index]);
            Action(window,item,key=="periods"?"Remove period":key=="spans"?"Remove span":"Remove entry",itemPath,Kind::Remove);
        }
        Action(window,group,key=="periods"?"Add period":key=="spans"?"Add text span":key=="events"?"Add event":key=="samples"?"Add sample":key=="presets"?"Add preset":"Add item",path,Kind::Add,NewItem(record,key));
    }

    static bool DashboardControls(PropertyWindow* window,lv_obj_t* parent,const std::string& type,const json& value,const json& record)
    {
        std::vector<std::pair<const char*,const char*>> fields;
        std::vector<const char*> arrays;
        const char* help=nullptr;
        if(type=="weeklySchedule") {
            help="Choose the enabled days and a start/end time for each period. Overnight periods end on the following day. Add or remove periods here or in F6. Firmware uses the stored schedule to control your device.";
            fields={{"title","Title"},{"enabled","Schedule enabled"},{"maxPeriods","Maximum periods"}};arrays={"periods"};
        }else if(type=="telemetryCard") {
            help="Bind a Float variable to Value. A new value marks the reading as received; Stale after controls when its status changes. Disable Has sample to preview the no-data state.";
            fields={{"title","Title"},{"unit","Unit"},{"precision","Decimal places"},{"value","Value"},{"hasSample","Has sample"},{"showStatus","Show status"},{"staleAfterMs","Stale after (ms; 0 disables)"},{"criticalLow","Critical low"},{"warningLow","Warning low"},{"warningHigh","Warning high"},{"criticalHigh","Critical high"}};
        }else if(type=="liveTrend") {
            help="Timestamped samples use monotonic milliseconds. Bind a Float value to append readings. Capacity bounds storage; choose a history window in F6. Initial samples are optional preview data.";
            fields={{"title","Title"},{"unit","Unit"},{"min","Minimum"},{"max","Maximum"},{"capacity","Sample capacity"},{"historySeconds","History window"},{"value","Latest value"},{"showThresholds","Show threshold bands"},{"thresholdLow","Low threshold"},{"thresholdHigh","High threshold"}};arrays={"samples"};
        }else if(type=="alarmList") {
            help="Events have stable IDs, timestamps and severity. Select a row and acknowledge it in F6. Filters retain the underlying history. Capacity limits the retained events.";
            fields={{"title","Title"},{"capacity","History capacity"},{"filter","Show events"},{"selected","Selected event ID"}};arrays={"events"};
        }else if(type=="countdownTimer") {
            help="Set the initial duration in seconds. In F6, use the hour/minute/second wheels and Start, Pause or Reset. Completion emits Ready. Timers are paused while editing the design.";
            fields={{"title","Title"},{"duration","Duration (seconds)"},{"remaining","Time remaining (seconds)"},{"running","Running on start"},{"showHours","Show hours"},{"disabled","Disabled"}};
        }else if(type=="searchableList") {
            help="Add items with unique IDs. Search matches captions and descriptions. Multiple selection retains stable IDs even when filtered. Only the visible rows are allocated; the inspector pages large item lists.";
            fields={{"title","Title"},{"query","Search text"},{"multiple","Allow multiple selection"},{"visibleRows","Visible rows"}};arrays={"options"};
        }else if(type=="colorPicker") {
            help="Use RGB or HSV sliders, hex input, or presets in F6. Properties use #RRGGBB or #AARRGGBB; the live picker's alpha hex input uses #RRGGBBAA. Bind Color as an integer ARGB value.";
            fields={{"color","Color"},{"format","Color model"},{"showAlpha","Allow transparency"},{"disabled","Disabled"}};arrays={"presets"};
        }else if(type=="richText") {
            help="Each text span can have its own font, size, color and underline. Choose font opens the preview picker. Inherited spans follow the widget font. Color fields use #RRGGBB or #AARRGGBB. Add line breaks directly in span text.";
            fields={{"align","Text alignment"},{"wrap","Wrap text"}};arrays={"spans"};
        }else return false;
        auto& state=Serialization::WidgetData<EditorState>(window->GetSelectedObject());
        if(!state.dashboardDefaults){for(const auto* key:arrays){state.expanded.insert("/"+type+"/"+key);state.expanded.insert("/"+type+"/"+key+"/0");}state.dashboardDefaults=true;}
        EditorStyle::Help(parent,help);
        for(const auto& field:fields)if(value.contains(field.first))Field(window,parent,"/"+type+"/"+field.first,field.second,value.at(field.first));
        if(type=="searchableList")Field(window,parent,"/searchableList/selected","Selected item IDs (comma-separated)",value.at("selected"),Kind::Numbers);
        for(const auto* key:arrays)if(value.contains(key))DashboardArray(window,parent,"/"+type+"/"+key,key,value.at(key),record);
        return true;
    }

    static void Build(PropertyWindow* window, lv_obj_t* parent, const std::string& path, const std::string& key,
                      const json& value, const json& record)
    {
        // Encoded image/canvas bytes stay hidden; code payload text is editable.
        if (path == "/scale/needleImage") { NeedleImageDropdown(window, parent); return; }
        if (path == "/chart/chartType") return;
        if (path.rfind("/table/rows/", 0) == 0 && key == "flags" && value.is_number_integer()) {
            const auto flags = value.get<uint32_t>();
            Field(window, parent, path, "Merge with next cell", (flags & LV_TABLE_CELL_CTRL_MERGE_RIGHT) != 0, Kind::Flag, LV_TABLE_CELL_CTRL_MERGE_RIGHT);
            Field(window, parent, path, "Crop text", (flags & LV_TABLE_CELL_CTRL_TEXT_CROP) != 0, Kind::Flag, LV_TABLE_CELL_CTRL_TEXT_CROP);
            for (unsigned index = 0; index < 4; ++index) {
                const uint32_t mask = LV_TABLE_CELL_CTRL_CUSTOM_1 << index;
                Field(window, parent, path, "Custom flag " + std::to_string(index + 1), (flags & mask) != 0, Kind::Flag, mask);
            }
            return;
        }
        if (key == "data" && path != "/barcode/data" && path != "/qrcode/data") return;
        for(const auto* kind:{"textBox","layerView"}) {
            const std::string prefix=std::string("/")+kind+"/styles/";
            if(path.compare(0,prefix.size(),prefix)==0 && path.find('/',prefix.size())==std::string::npos && value.is_object()) {
                BaseGroup(window,parent,path,Name(key),true);return;
            }
        }
        if (path.rfind("/scale/sections/", 0) == 0 && (key == "Main" || key == "Indicator" || key == "Items"))
        {
            BaseGroup(window, parent, path, Name(key), true);
            return;
        }
        if (key == "toggleBase" || key == "captionBase" || key == "base" || key == "barBase" || key == "buttonBase" || key == "headerBase" || key == "contentBase" || key == "footerBase" ||
            (path.find("/partBases/") != std::string::npos && value.is_object()))
        {
            BaseGroup(window, parent, path, Name(key));
            return;
        }
        if (key == "nativeStyles" ||
            key == "id" || key == "contentClass" || key == "variant" || key == "ctrl" || key == "formatVersion" ||
            key == "cf" || key == "stride" || key == "header.w" || key == "header.h" || key == "img.w" || key == "img.h") return;
        if (value.is_object())
        {
            auto* group = Group(window, parent, path, Name(key));
            for (const auto& child : value.items()) Build(window, group, path + "/" + child.key(), child.key(), child.value(), record);
        }
        else if (value.is_array())
        {
            auto* group = Group(window, parent, path, Name(key));
            if (key == "states")
            {
                const char* states[] = {"Released", "Pressed", "Disabled", "Checked", "Checked pressed", "Checked disabled"};
                const char* sides[] = {"Left", "Middle", "Right"};
                for (size_t state = 0; state < value.size() && state < 6; ++state)
                {
                    auto* stateGroup = Group(window, group, path + "/" + std::to_string(state), states[state]);
                    for (size_t side = 0; side < value[state].size() && side < 3; ++side)
                    {
                        const auto& source = value[state][side];
                        ImageDropdown(window,stateGroup,window->GetSelectedObject(),state,side,sides[side],source);
                        const auto text = source.is_object() && source.value("kind", std::string{}) == "text" ? source.value("source", std::string{}) : "";
                        if (source.is_object() && source.value("kind", std::string{}) != "text")
                        {
                            auto* status = lv_label_create(stateGroup);
                            lv_label_set_text_fmt(status, "%s: embedded image", sides[side]);
                        }
                        Field(window, stateGroup, path + "/" + std::to_string(state) + "/" + std::to_string(side),
                            std::string(sides[side]) + " source (LVGL file path)", text, Kind::Source);
                    }
                }
                return;
            }
            if (key == "nativeCtrl")
            {
                const std::pair<const char*, uint32_t> flags[] = {{"Hidden", 0x10}, {"No repeat", 0x20}, {"Disabled", 0x40},
                    {"Checkable", 0x80}, {"Checked", 0x100}, {"Click trigger", 0x200}, {"Popover", 0x400}, {"Recolor", 0x800},
                    {"Custom 1", 0x4000}, {"Custom 2", 0x8000}};
                for (size_t i = 0; i < value.size(); ++i)
                {
                    const auto itemPath = path + "/" + std::to_string(i);
                    auto* item = Group(window, group, itemPath, "Button " + std::to_string(i + 1));
                    const auto mask = value[i].get<uint32_t>();
                    Field(window, item, itemPath, "Relative width", mask & 0xf, Kind::Width);
                    for (const auto& flag : flags) Field(window, item, itemPath, flag.first, (mask & flag.second) != 0, Kind::Flag, flag.second);
                }
                return;
            }
            if ((!value.empty() && value.front().is_number()) || key == "columns" || key == "x" || key == "y")
            {
                Field(window, group, path, "Values (comma-separated)", value, Kind::Numbers);
                return;
            }
            const bool fixed = key == "dayN" || key == "monthN" || key == "axes" || key == "btnStyles" || key == "Cells";
            for (size_t index = 0; index < value.size(); ++index)
            {
                const auto itemPath = path + "/" + std::to_string(index);
                auto* item = Group(window, group, itemPath, (key == "nodes" || key == "items") && value[index].is_object() ?
                    value[index].value("text", std::string("Layer")) + " (#" + std::to_string(value[index].value("id", 0u)) + ")" :
                    "Item " + std::to_string(index + 1));
                if (value[index].is_object())
                    for (const auto& field : value[index].items()) Build(window, item, itemPath + "/" + field.key(), field.key(), field.value(), record);
                else if (value[index].is_array()) Build(window, item, itemPath, "Cells", value[index], record);
                else if (value[index] == "\n")
                {
                    auto* label = lv_label_create(item);
                    lv_label_set_text(label, "Row break");
                }
                else Field(window, item, itemPath, "Text", value[index]);
                if (!fixed) Action(window, item, "Remove", itemPath, Kind::Remove);
            }
            if (!fixed)
            {
                Action(window, group, "Add", path, Kind::Add, NewItem(record, key));
                if (key == "btnMap") Action(window, group, "Add row break", path, Kind::Add, "\n");
            }
        }
        else if (!value.is_null()) Field(window, parent, path, Name(key), value);
    }

public:
    // Flush numeric property drafts before selection, save, export or F6.
    static bool CommitPendingSliderEdit(PropertyWindow* window)
    {
        if(!window || window->Drawing())return true;
        auto* selected=window->GetSelectedObject();
        if(!selected || !lv_obj_is_valid(selected))return true;
        const auto* kind=Serialization::AdvancedControls::Type(selected);
        if((!kind || std::string(kind)!="advancedSlider") && !Serialization::NumericTextBox::Type(selected)&&
            !Serialization::ControlWidgets::Type(selected)&&!Serialization::DataWidgets::Type(selected))return true;
        std::vector<lv_obj_t*> pending;
        const auto visit=[&](const auto& self,lv_obj_t* current)->void {
            if(lv_obj_has_class(current,&lv_textarea_class))
                for(uint32_t index=0;index<lv_obj_get_event_count(current);++index){
                    auto* descriptor=lv_obj_get_event_dsc(current,index);
                    if(lv_event_dsc_get_cb(descriptor)!=Event)continue;
                    auto* binding=static_cast<Binding*>(lv_event_dsc_get_user_data(descriptor));
                    if(binding->object==selected && binding->pending && !binding->committing &&
                        (binding->path=="/advancedSlider/min"||binding->path=="/advancedSlider/max"||binding->path=="/advancedSlider/tick"||binding->path=="/numericTextBox/min"||binding->path=="/numericTextBox/max"||binding->path=="/numericTextBox/value"||DashboardPath(binding->path)))pending.push_back(current);
                }
            for(uint32_t index=0;index<lv_obj_get_child_count(current);++index)self(self,lv_obj_get_child(current,index));
        };
        visit(visit,window->ObjectPropWin()->GetWindow());
        for(auto* field:pending){
            lv_obj_send_event(field,LV_EVENT_READY,nullptr);
            for(uint32_t index=0;index<lv_obj_get_event_count(field);++index){
                auto* descriptor=lv_obj_get_event_dsc(field,index);if(lv_event_dsc_get_cb(descriptor)!=Event)continue;
                auto* binding=static_cast<Binding*>(lv_event_dsc_get_user_data(descriptor));
                if(binding->object==selected && binding->pending){lv_obj_scroll_to_view_recursive(field,LV_ANIM_OFF);FocusEditorControl(window->GetKBGroup(),field);return false;}
            }
        }
        return true;
    }

    static void LoadTrie(PropertyWindow* window,const std::filesystem::path& path) {
        auto* object=window->GetSelectedObject();
        if(!Serialization::AdvancedKeyboard::Type(object))throw std::invalid_argument("Select Advanced Keyboard first");
        EditorEdit::Scope edit;
        const auto id=window->Tries().Import(path);window->Tries().Apply(object,id);
        window->SetSelectedObject(object);
    }

    static void KeyboardControls(PropertyWindow* window,lv_obj_t* parent,const json& settings) {
#if LVSERIAL_USE_ADVANCED_KEYBOARD
        auto* languageField=Column(parent);
        auto* languageTitle=lv_label_create(languageField);lv_label_set_text(languageTitle,"Language");
        auto* language=lv_dropdown_create(languageField);lv_obj_set_width(language,LV_PCT(100));
        std::string languageNames;uint32_t languageIndex=0;
        for(size_t index=0;index<lv_advanced_keyboard_language_count();++index) {
            if(index)languageNames+='\n';
            languageNames+=lv_advanced_keyboard_language_name(index);
            if(settings.value("language",std::string("en-US"))==lv_advanced_keyboard_language_id(index))languageIndex=static_cast<uint32_t>(index);
        }
        lv_dropdown_set_options(language,languageNames.c_str());lv_dropdown_set_selected(language,languageIndex);
        struct Language {PropertyWindow* window;lv_obj_t* object;uint32_t selected;lv_obj_t* status=nullptr;};
        auto* languageBinding=new Language{window,window->GetSelectedObject(),languageIndex};
        lv_obj_add_event_cb(language,[](lv_event_t* event) {
            auto* state=static_cast<Language*>(lv_event_get_user_data(event));
            const auto code=lv_event_get_code(event);
            if(code==LV_EVENT_DELETE){delete state;return;}
            auto* field=lv_event_get_target_obj(event);
            if(code==LV_EVENT_CLICKED){FocusEditorControl(state->window->GetKBGroup(),field);return;}
            if(code!=LV_EVENT_VALUE_CHANGED || state->window->Drawing() || state->window->GetSelectedObject()!=state->object)return;
            const auto* id=lv_advanced_keyboard_language_id(lv_dropdown_get_selected(field));if(!id)return;
            try {
                EditorEdit::Scope edit;
                state->window->Tries().ApplyLanguage(state->object,id);
                lv_obj_set_style_border_color(field,lv_color_hex(EditorStyle::Border),LV_PART_MAIN);
                Refresh(state->window,state->object);
            }catch(const std::exception& error){lv_dropdown_set_selected(field,state->selected);lv_obj_set_style_border_color(field,lv_color_hex(EditorStyle::Error),LV_PART_MAIN);if(state->status)lv_label_set_text(state->status,error.what());}
        },LV_EVENT_ALL,languageBinding);
#endif

        auto* sizeField=Column(parent);
        auto* sizeTitle=lv_label_create(sizeField);lv_label_set_text(sizeTitle,"Trie size");
        auto* sizeSelector=lv_dropdown_create(sizeField);lv_obj_set_width(sizeSelector,LV_PCT(100));
        struct SizeChoice {uint32_t sizeKiB;std::string id;};
        struct SizeSelection {PropertyWindow* window;lv_obj_t* object;std::vector<SizeChoice> choices;uint32_t selected=0;lv_obj_t* status=nullptr;};
        auto* sizes=new SizeSelection{window,window->GetSelectedObject(),{{0,""}}};
        const auto languageId=settings.value("language",std::string("en-US"));
        const auto trieId=settings.value("trieId",std::string("builtin-en-us"));
        const auto tier=settings.value("trieSizeKiB",0u);
        std::string sizeNames="None";
        if(languageId=="en-US" || trieId=="builtin-en-us") {
            sizes->choices.push_back({0,"builtin-en-us"});sizeNames+="\nBuilt-in English";
            if(trieId=="builtin-en-us")sizes->selected=static_cast<uint32_t>(sizes->choices.size()-1);
        }
        for(const auto& model:BundledTries::Models())if(model.language==languageId) {
            sizes->choices.push_back({model.sizeKiB,{}});
            sizeNames+='\n';sizeNames+=TrieLibrary::SizeLabel(model.sizeKiB);
            if(tier==model.sizeKiB && !trieId.empty())sizes->selected=static_cast<uint32_t>(sizes->choices.size()-1);
        }
        if(tier && !trieId.empty() && sizes->selected==0) {
            // Saved projects keep their embedded model even if the local catalog
            // is unavailable; merely inspecting them must not replace assets.
            sizes->choices.push_back({tier,trieId});sizeNames+='\n';sizeNames+=std::to_string(tier)+" KiB (embedded)";
            sizes->selected=static_cast<uint32_t>(sizes->choices.size()-1);
        } else if(!tier && !trieId.empty() && trieId!="builtin-en-us") {
            sizes->choices.push_back({0,trieId});sizeNames+="\nCustom / project trie";
            sizes->selected=static_cast<uint32_t>(sizes->choices.size()-1);
        }
        lv_dropdown_set_options(sizeSelector,sizeNames.c_str());lv_dropdown_set_selected(sizeSelector,sizes->selected);
        lv_obj_add_event_cb(sizeSelector,[](lv_event_t* event) {
            auto* state=static_cast<SizeSelection*>(lv_event_get_user_data(event));
            const auto code=lv_event_get_code(event);
            if(code==LV_EVENT_DELETE){delete state;return;}
            auto* field=lv_event_get_target_obj(event);
            if(code==LV_EVENT_CLICKED){FocusEditorControl(state->window->GetKBGroup(),field);return;}
            if(code!=LV_EVENT_VALUE_CHANGED || state->window->Drawing() || state->window->GetSelectedObject()!=state->object)return;
            const auto index=lv_dropdown_get_selected(field);if(index>=state->choices.size())return;
            try {
                EditorEdit::Scope edit;
                const auto choice=state->choices[index];
                if(choice.sizeKiB && choice.id.empty()) {
                    const auto language=Serialization::AdvancedKeyboard::ToJSON(state->object).at("advancedKeyboard").at("language").get<std::string>();
                    state->window->Tries().ApplyBundled(state->object,language,choice.sizeKiB);
                } else if(index!=state->selected)state->window->Tries().Apply(state->object,choice.id);
                lv_obj_set_style_border_color(field,lv_color_hex(EditorStyle::Border),LV_PART_MAIN);
                Refresh(state->window,state->object);
            }catch(const std::exception& error){lv_dropdown_set_selected(field,state->selected);lv_obj_set_style_border_color(field,lv_color_hex(EditorStyle::Error),LV_PART_MAIN);if(state->status)lv_label_set_text(state->status,error.what());}
        },LV_EVENT_ALL,sizes);

        Build(window,parent,"/advancedKeyboard/rightToLeft","rightToLeft",
            settings.value("rightToLeft",settings.value("language",std::string{})=="ar-SA" || settings.value("language",std::string{})=="ur-PK"),
            {{"advancedKeyboard",settings}});
        auto* trieField=Column(parent);
        auto* trieTitle=lv_label_create(trieField);lv_label_set_text(trieTitle,"Prediction trie");
        auto* selector=lv_dropdown_create(trieField);lv_obj_set_width(selector,LV_PCT(100));
        struct Selection {PropertyWindow* window;lv_obj_t* object;std::vector<std::string> ids;};
        auto* selection=new Selection{window,window->GetSelectedObject(),{"","builtin-en-us"}};
        std::string names="None\nEnglish (built-in)";uint32_t selected=0;
        const auto id=settings.value("trieId",std::string("builtin-en-us"));
        for(const auto& entry:window->Tries().ToJSON()) {
            selection->ids.push_back(entry.at("id"));names+='\n';names+=entry.at("name").get<std::string>();
        }
        for(size_t i=0;i<selection->ids.size();++i)if(selection->ids[i]==id)selected=static_cast<uint32_t>(i);
        lv_dropdown_set_options(selector,names.c_str());lv_dropdown_set_selected(selector,selected);
        lv_obj_add_event_cb(selector,[](lv_event_t* event) {
            auto* state=static_cast<Selection*>(lv_event_get_user_data(event));
            if(lv_event_get_code(event)==LV_EVENT_DELETE){delete state;return;}
            if(lv_event_get_code(event)==LV_EVENT_CLICKED){FocusEditorControl(state->window->GetKBGroup(),lv_event_get_target_obj(event));return;}
            if(lv_event_get_code(event)!=LV_EVENT_VALUE_CHANGED || state->window->Drawing() || state->window->GetSelectedObject()!=state->object)return;
            auto* field=lv_event_get_target_obj(event);
            try {
                const auto choice=lv_dropdown_get_selected(field);
                if(choice<state->ids.size()) {
                    state->window->Tries().Apply(state->object,state->ids[choice]);
                    Refresh(state->window,state->object);
                }
            } catch(const std::exception& error) {lv_obj_set_style_border_color(field,lv_color_hex(EditorStyle::Error),LV_PART_MAIN);}
        },LV_EVENT_ALL,selection);
        auto* button=lv_button_create(parent);lv_obj_set_size(button,LV_PCT(100),36);
        auto* caption=lv_label_create(button);lv_label_set_text(caption,"Load trie...");lv_obj_center(caption);
        auto* status=lv_label_create(parent);lv_obj_set_width(status,LV_PCT(100));lv_label_set_long_mode(status,LV_LABEL_LONG_MODE_WRAP);
        std::string modelStatus;
        if(trieId.empty()) {
            modelStatus="Suggestions are off. Choose a bundled size or load a custom trie.";
            if(!TrieLibrary::SmallestBundle(languageId))modelStatus+=" No bundled model is available for this language yet.";
        } else if(trieId=="builtin-en-us")modelStatus="Using the built-in English dictionary. Choose a corpus size to embed its model in this project.";
        else {
            auto decodedSize=[](const json& record,const char* name)->size_t {
                const auto entry=record.find(name);if(entry==record.end() || !entry->is_string())return 0;
                const auto& encoded=entry->get_ref<const std::string&>();if(encoded.empty())return 0;
                return encoded.size()/4*3-(encoded.back()=='='?1:0)-(encoded.size()>1 && encoded[encoded.size()-2]=='='?1:0);
            };
            for(const auto& record:window->Tries().ToJSON())if(record.at("id")==trieId) {
                std::ostringstream text;text<<"Embedded model: "<<record.at("name").get<std::string>()<<". Model "<<std::fixed<<std::setprecision(1)<<double(decodedSize(record,"data"))/1024.0<<" KiB; index "<<double(decodedSize(record,"indexData"))/1024.0<<" KiB.";
                if(tier)text<<" Corpus size tier: "<<tier<<" KiB.";
                modelStatus=text.str();break;
            }
            if(modelStatus.empty())modelStatus="The selected project trie is unavailable. Load it again before exporting.";
        }
        lv_label_set_text(status,modelStatus.c_str());sizes->status=status;
#if LVSERIAL_USE_ADVANCED_KEYBOARD
        languageBinding->status=status;
#endif
        struct Picker {PropertyWindow* window;lv_obj_t* status;};
        lv_obj_add_event_cb(button,[](lv_event_t* event) {
            auto* picker=static_cast<Picker*>(lv_event_get_user_data(event));
            if(lv_event_get_code(event)==LV_EVENT_DELETE){delete picker;return;}
            if(lv_event_get_code(event)!=LV_EVENT_CLICKED)return;
#ifdef _WIN32
            wchar_t path[32768]{};OPENFILENAMEW dialog{};dialog.lStructSize=sizeof dialog;
            dialog.hwndOwner=GetActiveWindow();dialog.lpstrFilter=L"NGTR trie (*.ngtr;*.trie;*.bin)\0*.ngtr;*.trie;*.bin\0All files\0*.*\0\0";
            dialog.lpstrFile=path;dialog.nMaxFile=_countof(path);dialog.lpstrTitle=L"Load prediction and autocorrect trie";
            dialog.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_EXPLORER;
            if(!GetOpenFileNameW(&dialog))return;
            try {LoadTrie(picker->window,std::filesystem::path(path));}
            catch(const std::exception& error){lv_label_set_text(picker->status,error.what());}
#else
            const auto path=NativeFileDialogUI::PickOne(false,false,L"Load prediction and autocorrect trie",L"NGTR trie\0*.ngtr;*.trie;*.bin\0All files\0*.*\0\0");
            if(path.empty())return;
            try{LoadTrie(picker->window,path);}catch(const std::exception& error){lv_label_set_text(picker->status,error.what());}
#endif
        },LV_EVENT_ALL,new Picker{window,status});

        auto* targetField=Column(parent);
        auto* targetTitle=lv_label_create(targetField);lv_label_set_text(targetTitle,"Target text box");
        auto* target=lv_dropdown_create(targetField);lv_obj_set_width(target,LV_PCT(100));
        struct Target {PropertyWindow* window;lv_obj_t* object;std::vector<int> ids;};
        auto* binding=new Target{window,window->GetSelectedObject(),{-1}};
        std::string options="Automatic (focused text box)";uint32_t targetIndex=0;
        const auto objects=window->GetObjectTree()->GetObjects();
        for(size_t ordinal=0;ordinal<objects.size();++ordinal) {
            auto* object=objects[ordinal];
            const std::string type=Serialization::ObjectSerializer::TypeName(object);
            if(type!="textarea" && type!="textBox")continue;
            bool inside=false;for(auto* ancestor=object;ancestor;ancestor=lv_obj_get_parent(ancestor))if(ancestor==binding->object){inside=true;break;}
            if(inside)continue;
            const auto* metadata=static_cast<const ObjectUserData*>(lv_obj_get_user_data(object));if(!metadata)continue;
            binding->ids.push_back(static_cast<int>(ordinal));options+='\n';options+=metadata->objectName;
            if(settings.value("targetOid",-1)==static_cast<int>(ordinal))targetIndex=static_cast<uint32_t>(binding->ids.size()-1);
        }
        lv_dropdown_set_options(target,options.c_str());lv_dropdown_set_selected(target,targetIndex);
        lv_obj_add_event_cb(target,[](lv_event_t* event) {
            auto* state=static_cast<Target*>(lv_event_get_user_data(event));
            if(lv_event_get_code(event)==LV_EVENT_DELETE){delete state;return;}
            if(lv_event_get_code(event)==LV_EVENT_CLICKED){FocusEditorControl(state->window->GetKBGroup(),lv_event_get_target_obj(event));return;}
            if(lv_event_get_code(event)!=LV_EVENT_VALUE_CHANGED || state->window->Drawing())return;
            const auto choice=lv_dropdown_get_selected(lv_event_get_target_obj(event));if(choice>=state->ids.size())return;
            const auto previous=Serialization::AdvancedKeyboard::ToJSON(state->object).at("advancedKeyboard");
            try {
                EditorEdit::Scope edit;
                state->window->Tries().ApplySettings(state->object,{{"targetOid",state->ids[choice]},{"autoFocus",true}});
                Serialization::AdvancedKeyboard::BindTargets(state->window->ProjectScreen(),state->window->GetObjectTree()->GetObjects());
            } catch(const std::exception&) {
                state->window->Tries().ApplySettings(state->object,previous);
                lv_obj_set_style_border_color(lv_event_get_target_obj(event),lv_color_hex(EditorStyle::Error),LV_PART_MAIN);
            }
        },LV_EVENT_ALL,binding);
    }

    static bool Supports(lv_obj_t* object)
    {
        const auto* type = lv_obj_get_class(object);
        return Serialization::ControlWidgets::Type(object)||Serialization::DataWidgets::Type(object)||Serialization::NumericTextBox::Type(object) || Serialization::AdvancedControls::Type(object) || Serialization::AdvancedKeyboard::Type(object) || Serialization::CodeWidgets::Type(object) || Serialization::ExtendedWidgets::Type(object) || type == &lv_calendar_class || type == &lv_canvas_class || type == &lv_buttonmatrix_class;
    }

    static void Update(PropertyWindow* window, const json& record)
    {
        window->Drawing(true);
        auto* panel = window->ObjectPropWin();
        panel->DeleteChildren();
        panel->SetVisible(true);
        panel->UpdateHeight(LV_SIZE_CONTENT);
        auto* content = Column(panel->GetWindow());
        panel->AddObjectToWindow(content);
        if(record.contains("advancedKeyboard"))KeyboardControls(window,content,record.at("advancedKeyboard"));
        if(record.contains("clock"))EditorStyle::Help(content,"Updates every 30 seconds using the device's local clock. Uses the current font by default. Enable the compact clock font to use a small built-in font containing only clock characters. Dates use YYYY-MM-DD.");
        if(record.contains("timePicker"))EditorStyle::Help(content,"Click the compact time field in F6 to open the wheel picker. Choose a time and press Done to apply it; Cancel or Escape keeps the previous value. Enter the saved time as HH:mm (00:00 to 23:59). Changing the minute interval rounds down to the nearest available minute.");
        if(record.contains("advancedSlider"))EditorStyle::Help(content,"Choose Integer for whole numbers or Float for decimal ranges and increments. Decimal places controls the readout and available precision. Values snap to ticks starting at Minimum; Maximum is always selectable. Press Enter or leave a range/tick field to apply it.");
        if(record.contains("numericTextBox"))EditorStyle::Help(content,"Opens the numeric Advanced Keyboard when edited in F6 or on the device. Integer accepts whole numbers; Float also accepts a decimal point. Negative values are allowed when Minimum is below zero. Enter or leaving the field commits a value within the inclusive limits; invalid entries restore the previous value. Press Enter to apply numeric properties. Set whole-number limits and value before switching to Integer.");
        if (record.contains("datePicker"))
        {
            auto* hint = lv_label_create(content);
            lv_obj_set_width(hint, LV_PCT(100));
            lv_label_set_long_mode(hint, LV_LABEL_LONG_MODE_WRAP);
            lv_label_set_text(hint, "Store dates as YYYY-MM-DD. Leave range limits empty for no limit. Click the date field in F6 to open its calendar.");
        }
        for (const auto& section : record.items())
        {
            if (section.key() == "base" || !section.value().is_object()) continue;
            if(DashboardControls(window,content,section.key(),section.value(),record))continue;
            if(section.key()=="numericTextBox") {
                Field(window,content,"/numericTextBox/numberType","Value type",section.value().value("numberType",std::string("integer")));
                for(const auto& option:std::vector<std::pair<const char*,const char*>>{{"min","Minimum"},{"max","Maximum"},{"value","Value"},{"placeholder","Placeholder"},{"disabled","Disabled"}})
                    if(section.value().contains(option.first))Field(window,content,"/numericTextBox/"+std::string(option.first),option.second,section.value().at(option.first));
                continue;
            }
            if(section.key()=="advancedSlider") {
                const bool floating=section.value().value("numberType",std::string("integer"))=="float";
                Field(window,content,"/advancedSlider/numberType","Value type",section.value().value("numberType",std::string("integer")));
                if(floating)Field(window,content,"/advancedSlider/decimalPlaces","Decimal places",section.value().value("decimalPlaces",2));
                for(const auto& option:std::vector<std::pair<const char*,const char*>>{{"min","Minimum"},{"max","Maximum"},{"tick","Tick value"},{"value","Value"},{"showTicks","Show tick marks"},{"disabled","Disabled"}})
                    if(section.value().contains(option.first))Field(window,content,"/advancedSlider/"+std::string(option.first),option.second,section.value().at(option.first));
                for(const auto& field:section.value().items())
                    if(field.key()!="min"&&field.key()!="max"&&field.key()!="tick"&&field.key()!="value"&&field.key()!="showTicks"&&field.key()!="disabled"&&field.key()!="numberType"&&field.key()!="decimalPlaces")
                        Build(window,content,"/advancedSlider/"+field.key(),field.key(),field.value(),record);
                continue;
            }
            for (const auto& field : section.value().items()) {
                if (section.key() == "scale") {
                    const auto needle = section.value().value("needleType", section.value().value("variant", std::string{}) == "gauge" ? "line" : "none");
                    if ((field.key() == "needleImage" || field.key() == "needlePivot") && needle != "image") continue;
                    if ((field.key() == "needleLength" || field.key() == "needleColor" || field.key() == "needleWidth") && needle != "line") continue;
                    if (field.key() == "value" && needle == "none") continue;
                }
                if(section.key()=="advancedKeyboard" && (field.key()=="language" || field.key()=="rightToLeft" || field.key()=="trieId" || field.key()=="trieSizeKiB" || field.key()=="targetOid" || field.key()=="hideOnDefocus" || field.key()=="multiLanguage" || field.key()=="languages"))continue;
                const auto path = "/" + section.key() + "/" + field.key();
                if (section.key() == "datePicker" && field.key() == "format") Field(window, content, path, "Date format", field.value());
                else if (section.key() == "clock" && field.key() == "use24Hour") Field(window, content, path, "24-hour time", field.value());
                else if (section.key() == "clock" && field.key() == "showDate") Field(window, content, path, "Display", field.value());
                else if (section.key() == "clock" && field.key() == "useCompactFont") Field(window, content, path, "Use compact clock font", field.value());
                else if (section.key() == "timePicker" && field.key() == "time") Field(window, content, path, "Time (HH:mm)", field.value());
                else if (section.key() == "timePicker" && field.key() == "use24Hour") Field(window, content, path, "24-hour time", field.value());
                else if (section.key() == "timePicker" && field.key() == "minuteStep") Field(window, content, path, "Minute interval", field.value());
                else if (section.key() == "radioGroup" && field.key() == "selected") Field(window, content, path, "Selected option", field.value());
                else if (section.key() == "menu" && field.key() == "selected") Field(window, content, path, "Selected item", field.value());
                else Build(window, content, path, field.key(), field.value(), record);
            }
        }
        auto* status = lv_label_create(panel->GetWindow());
        lv_obj_set_width(status, LV_PCT(100));
        lv_label_set_text(status, "");
        // Keep status in the managed content so switching selection frees it.
        lv_obj_set_parent(status, content);
        window->CurrentlyLoadedProp = PropertyWindow::NONE;
        window->Drawing(false);
    }
};
#endif
