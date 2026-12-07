#include "FontSelection.h"
#include "BuiltinFonts.h"
#include "FontLibrary.h"
#include "FontSources.h"
#include "../Windows/PropertyWindow.h"
#include "../Windows/ProductWindows.h"
#include "../Utils/EditorEdit.h"
#include "../Utils/EditorFocus.h"
#include <Serialization/ObjectSerializer.h>
#include <fstream>
#include <algorithm>
#include <map>
#include <memory>
#include <set>

namespace FontSelection {
namespace {
using json=nlohmann::json;
std::map<lv_obj_t*,std::function<void()>> triggers;
void TriggerDeleted(lv_event_t* event){
    if(lv_event_get_target_obj(event)==lv_event_get_current_target_obj(event))triggers.erase(lv_event_get_current_target_obj(event));
}
struct Target {
    lv_obj_t* object;
    explicit Target(lv_obj_t* value):object(value){lv_obj_add_event_cb(object,Deleted,LV_EVENT_DELETE,this);}
    ~Target(){if(object)lv_obj_remove_event_cb_with_user_data(object,Deleted,this);}
    static void Deleted(lv_event_t* event){if(lv_event_get_target_obj(event)==lv_event_get_current_target_obj(event))static_cast<Target*>(lv_event_get_user_data(event))->object=nullptr;}
};
std::string Read(const std::filesystem::path& path){
    std::ifstream file(path,std::ios::binary);if(!file)throw std::runtime_error("Cannot read font notice: "+path.u8string());
    return {std::istreambuf_iterator<char>(file),{}};
}
bool OpenFor(lv_obj_t* object){
    for(auto* current=object;current;current=lv_obj_get_parent(current)){
        const auto found=triggers.find(current);if(found==triggers.end())continue;
        auto open=found->second;open();return true;
    }
    return false;
}
}
void Bind(lv_obj_t* control,std::function<void()> open){
    if(!control)return;
    if(!triggers.count(control))lv_obj_add_event_cb(control,TriggerDeleted,LV_EVENT_DELETE,nullptr);
    triggers[control]=std::move(open);
}
bool HandleEvent(const SDL_Event& event){
    if(FontPicker::IsOpen()||event.type!=SDL_EVENT_MOUSE_BUTTON_DOWN||event.button.button!=SDL_BUTTON_LEFT)return false;
    lv_point_t point{static_cast<int>(event.button.x),static_cast<int>(event.button.y)};
    auto* hit=lv_indev_search_obj(lv_layer_sys(),&point);
    if(!hit)hit=lv_indev_search_obj(lv_layer_top(),&point);
    if(!hit)hit=lv_indev_search_obj(lv_screen_active(),&point);
    return hit&&OpenFor(hit);
}
bool HandleKey(int key,bool control,bool,bool alt){
    if(FontPicker::IsOpen()||control||alt||(key!=SDLK_RETURN&&key!=SDLK_KP_ENTER&&key!=SDLK_SPACE&&key!=SDLK_DOWN))return false;
    auto* group=EditorKeyboardGroup();return group&&OpenFor(lv_group_get_focused(group));
}
std::string RequiredSymbols(lv_obj_t* target){
    std::string result;
    const auto walk=[&](const auto& self,lv_obj_t* object)->void{
        const auto record=Serialization::ObjectSerializer::SerializeObject(object);
        const auto strings=[&](const auto& visit,const json& value)->void{
            if(value.is_object())for(const auto& item:value.items()){
                if(item.value().is_string()&&(item.key()=="text"||item.key()=="placeholder"||item.key()=="options"||item.key()=="title"))result+=item.value().get<std::string>();
                else if(item.value().is_object()||item.value().is_array())visit(visit,item.value());
            }else if(value.is_array())for(const auto& item:value)visit(visit,item);
        };
        strings(strings,record);
        for(uint32_t i=0;i<lv_obj_get_child_count(object);++i)self(self,lv_obj_get_child(object,i));
    };
    if(target)walk(walk,target);return result;
}
const lv_font_t* InheritedFont(lv_obj_t* target,uint32_t removedSelector){
    // Resolve the font without the override that choosing Default removes.
    // Reading the style stack avoids mutating the widget during browsing.
    auto part=lv_obj_style_get_selector_part(removedSelector);auto* object=target;
    while(object){
        const auto state=lv_obj_get_state(object);int weight=-1;const lv_font_t* font=nullptr;
        for(uint32_t i=0;i<object->style_cnt;++i){
            const auto& style=object->styles[i];
            if(style.is_disabled||style.is_trans||lv_obj_style_get_selector_part(style.selector)!=part)continue;
            if(object==target&&style.is_local&&style.selector==removedSelector)continue;
            const auto candidate=lv_obj_style_get_selector_state(style.selector);
            if((candidate&~state)||static_cast<int>(candidate)<=weight)continue;
            lv_style_value_t value{};
            if(lv_style_get_prop(style.style,LV_STYLE_TEXT_FONT,&value)==LV_STYLE_RES_FOUND&&value.ptr){
                font=static_cast<const lv_font_t*>(value.ptr);weight=static_cast<int>(candidate);
            }
        }
        if(font)return font;
        if(part!=LV_PART_MAIN)part=LV_PART_MAIN;else object=lv_obj_get_parent(object);
    }
    return LV_FONT_DEFAULT;
}
void AttachLicenses(json& font,const json& settings){
    if(!settings.contains("sources")||!settings["sources"].is_array())return;
    json licenses=font.value("licenses",json::array());if(!licenses.is_array())licenses=json::array();std::set<std::string> seen;
    for(const auto& source:settings["sources"]){
        const auto id=source.value("builtinId",std::string{});const auto* builtin=BuiltinFonts::Find(id);
        if(!builtin||!seen.insert(id).second)continue;
        const auto catalog=json::parse(Read(builtin->path.parent_path()/"catalog.json"));
        for(const auto& entry:catalog.at("fonts"))if(entry.at("id")==id&&entry.contains("licenseFile")){
            const auto filename=std::filesystem::u8path(entry.at("licenseFile").get<std::string>());
            if(filename.filename()!=filename||filename.extension()!=".txt")throw std::runtime_error("Invalid bundled font notice path");
            json notice={{"family",builtin->name},{"source",entry.value("sourceUrl",std::string{})},
                {"license",entry.value("licenseUrl",std::string{})},{"text",Read(builtin->path.parent_path()/filename)}};
            if(std::find(licenses.begin(),licenses.end(),notice)==licenses.end())licenses.push_back(std::move(notice));
        }
    }
    if(!licenses.empty())font["licenses"]=std::move(licenses);
}
std::string EnsureFont(PropertyWindow* properties,const FontPicker::Selection& selection){
    if(selection.kind=="project"){properties->Fonts().Record(selection.id);return selection.id;}
    if(selection.kind!="builtin"&&selection.kind!="file"&&selection.kind!="prepared")return {};
    if(!selection.font.is_object()||selection.font.empty())throw std::runtime_error("Preview this font before applying it.");
    auto font=selection.font;
    if(selection.kind=="prepared"&&!selection.id.empty()){
        const auto& original=properties->Fonts().Record(selection.id).at("font");
        if(original.contains("licenses"))font["licenses"]=original.at("licenses");
    }
    AttachLicenses(font,selection.conversion);FontSources::AttachLicenses(font,selection.conversion);
    return properties->Fonts().Add(selection.name.empty()?"Project font":selection.name,font,selection.conversion);
}
void Widget(PropertyWindow* properties,lv_obj_t* target){
    if(!target)target=properties->GetSelectedObject();if(!target)return;
    const auto lifetime=properties->InspectorLifetime();auto tracked=std::make_shared<Target>(target);
    FontPicker::Options options;options.properties=properties;options.target=target;options.owner=properties->GetWindow();
    options.resolveSource=[properties](const FontPicker::Selection& choice,const lv_font_t* font){return FontSources::Resolve(properties,choice,font);};
    options.defaultFont=InheritedFont(target);options.currentProjectId=FontLibrary::Selection(target);
    const auto* current=lv_obj_get_style_text_font(target,LV_PART_MAIN);
    options.currentFont=current;
    options.size=current?current->line_height:24;options.requiredSymbols=RequiredSymbols(target);
    if(!options.currentProjectId.empty()){
        const auto& record=properties->Fonts().Record(options.currentProjectId);const auto settings=record.value("conversion",json::object());
        options.size=settings.value("size",options.size);
    }
    options.apply=[properties,lifetime,tracked](const FontPicker::Selection& selection){
        if(lifetime.expired()||!tracked->object)return;
        try{
            if(selection.kind=="custom")return;
            {
                EditorEdit::Scope edit(tracked->object);
                const auto id=EnsureFont(properties,selection);properties->Fonts().Apply(tracked->object,id);
            }
            if(properties->GetSelectedObject()==tracked->object)properties->SetSelectedObject(tracked->object);
        }catch(const std::exception& error){ProductWindows::Message("Apply font failed",error.what());}
    };
    FontPicker::Open(std::move(options));
}
}
