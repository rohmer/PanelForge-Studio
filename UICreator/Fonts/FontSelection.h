#pragma once
#include "FontPicker.h"
#include <SDL3/SDL.h>
#include <functional>

class PropertyWindow;
namespace FontSelection {
// Physical dropdown interactions use the visual browser. Existing value-change
// handlers remain the common path for programmatic selections and reloads.
void Bind(lv_obj_t* control,std::function<void()> open);
bool HandleEvent(const SDL_Event& event);
bool HandleKey(int key,bool control,bool shift,bool alt);
void Widget(PropertyWindow* properties,lv_obj_t* target=nullptr);
std::string EnsureFont(PropertyWindow* properties,const FontPicker::Selection& selection);
std::string RequiredSymbols(lv_obj_t* target);
const lv_font_t* InheritedFont(lv_obj_t* target,uint32_t removedSelector=LV_PART_MAIN);
void AttachLicenses(nlohmann::json& font,const nlohmann::json& settings);
}
