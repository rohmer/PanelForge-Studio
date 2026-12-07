#include "SymbolResize.h"
#include "SymbolAssets.h"
#include <Serialization/WidgetRecords.h>
#include <algorithm>
#include <cmath>
#include <iostream>

namespace SymbolResize {
namespace {
struct Geometry {
    int x=0,y=0,width=0,height=0;
    bool operator==(const Geometry& other) const {
        return x==other.x&&y==other.y&&width==other.width&&height==other.height;
    }
};
struct Binding {
    lv_obj_t* button=nullptr;
    lv_obj_t* symbol=nullptr;
    Geometry original,applied;
    double width=1,height=1;
    bool suspended=false;
};
struct ImageBinding {lv_obj_t* image=nullptr;bool updating=false;};
void ImageChanged(lv_event_t* event) {
    auto* binding=static_cast<ImageBinding*>(lv_event_get_user_data(event));
    if(lv_event_get_target_obj(event)!=binding->image)return;
    if(lv_event_get_code(event)==LV_EVENT_DELETE){delete binding;return;}
    if(lv_event_get_code(event)!=LV_EVENT_SIZE_CHANGED||binding->updating||!SymbolAssets::IsSymbol(binding->image))return;
    auto* image=binding->image;
    const auto record=Serialization::ReadSection(image,"img");
    const auto source=record.at("symbol");
    if(!source.contains("id")||!source.at("id").is_string())return;
    const auto id=source.at("id").get<std::string>();
    // Keep older/custom saved pixels usable when their catalog entry is absent.
    try{SymbolAssets::Find(id);}catch(const std::invalid_argument&){return;}
    const int resolution=std::clamp((std::max)(lv_obj_get_width(image),lv_obj_get_height(image)),8,512);
    if(record.value("w",0)==resolution&&record.value("h",0)==resolution)return;
    binding->updating=true;
    try{SymbolAssets::Apply(image,id,source.value("color",0xffffffu));}
    catch(const std::exception& error){std::cerr<<"Symbol image resize: "<<error.what()<<'\n';}
    binding->updating=false;
}
Geometry Read(lv_obj_t* object) {
    return {lv_obj_get_x(object),lv_obj_get_y(object),lv_obj_get_width(object),lv_obj_get_height(object)};
}
void Capture(Binding& binding,lv_obj_t* symbol,int width,int height) {
    binding.symbol=symbol;binding.original=binding.applied=Read(symbol);
    binding.width=(std::max)(1,width);binding.height=(std::max)(1,height);
}
void Changed(lv_event_t* event) {
    auto* binding=static_cast<Binding*>(lv_event_get_user_data(event));
    if(lv_event_get_target_obj(event)!=binding->button)return;
    if(lv_event_get_code(event)==LV_EVENT_DELETE){delete binding;return;}
    if(lv_event_get_code(event)!=LV_EVENT_SIZE_CHANGED)return;
    if(binding->suspended)return;
    auto* button=binding->button;
    auto* symbol=SymbolAssets::ButtonSymbol(button);
    if(!symbol)return;
    const auto* previous=static_cast<const lv_area_t*>(lv_event_get_param(event));
    const int width=(std::max)(1,lv_obj_get_content_width(button));
    const int height=(std::max)(1,lv_obj_get_content_height(button));
    const int horizontalSpace=lv_obj_get_width(button)-lv_obj_get_content_width(button);
    const int verticalSpace=lv_obj_get_height(button)-lv_obj_get_content_height(button);
    const int oldWidth=previous?lv_area_get_width(previous)-horizontalSpace:width;
    const int oldHeight=previous?lv_area_get_height(previous)-verticalSpace:height;
    // Rebase after an independent image move/resize. Otherwise retain the same
    // fractional baseline throughout a gesture, avoiding one-pixel drift.
    if(symbol!=binding->symbol||!(Read(symbol)==binding->applied))Capture(*binding,symbol,oldWidth,oldHeight);
    const auto& original=binding->original;
    const double scale=(std::min)(width/binding->width,height/binding->height);
    const int imageWidth=std::clamp(static_cast<int>(std::lround(original.width*scale)),1,32767);
    const int imageHeight=std::clamp(static_cast<int>(std::lround(original.height*scale)),1,32767);
    const auto position=[](double value){return static_cast<int>(std::clamp(std::round(value),-32767.0,32767.0));};
    const int x=position((original.x+original.width/2.0)*width/binding->width-imageWidth/2.0);
    const int y=position((original.y+original.height/2.0)*height/binding->height-imageHeight/2.0);
    binding->applied={x,y,imageWidth,imageHeight};
    lv_obj_set_align(symbol,LV_ALIGN_TOP_LEFT);
    lv_obj_set_size(symbol,imageWidth,imageHeight);
    lv_obj_set_pos(symbol,x,y);
}
Binding* Find(lv_obj_t* button) {
    for(uint32_t i=0;i<lv_obj_get_event_count(button);++i){
        auto* event=lv_obj_get_event_dsc(button,i);
        if(lv_event_dsc_get_cb(event)==Changed)return static_cast<Binding*>(lv_event_dsc_get_user_data(event));
    }
    return nullptr;
}
}
void Rebase(lv_obj_t* button) {
    if(!button||!SymbolAssets::IsButton(button))return;
    auto* binding=Find(button);auto* symbol=SymbolAssets::ButtonSymbol(button);
    if(!binding||!symbol)return;
    const bool previous=binding->suspended;binding->suspended=true;
    lv_obj_update_layout(button);
    Capture(*binding,symbol,lv_obj_get_content_width(button),lv_obj_get_content_height(button));
    binding->suspended=previous;
}
void Bind(lv_obj_t* button) {
    if(!button||!SymbolAssets::IsButton(button))return;
    if(!Find(button)){
        auto* binding=new Binding;binding->button=button;
        lv_obj_add_event_cb(button,Changed,LV_EVENT_ALL,binding);
    }
    Rebase(button);
}
void BindImage(lv_obj_t* image) {
    if(!image||!SymbolAssets::IsSymbol(image))return;
    for(uint32_t i=0;i<lv_obj_get_event_count(image);++i)
        if(lv_event_dsc_get_cb(lv_obj_get_event_dsc(image,i))==ImageChanged)return;
    auto* binding=new ImageBinding;binding->image=image;
    // Attaching to an imported object leaves its saved bitmap untouched.
    // Rasterization runs only when the authored frame actually changes size.
    lv_obj_add_event_cb(image,ImageChanged,LV_EVENT_ALL,binding);
}
void Suspend(lv_obj_t* button,bool suspended) {
    if(button)if(auto* binding=Find(button))binding->suspended=suspended;
}
}
