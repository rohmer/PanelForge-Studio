#pragma once
#include <lvgl/lvgl.h>
#include "../../3rdParty/JSON/json.hpp"
#include <filesystem>
#include <functional>
#include <string>

class PropertyWindow;
namespace FontPicker {
struct Selection {
    std::string kind, id, name;
    std::filesystem::path path;
    int size=24;
    std::string ranges="0x20-0x7E";
    nlohmann::json font, conversion;
};
struct Options {
    PropertyWindow* properties=nullptr;
    lv_obj_t* target=nullptr;
    lv_obj_t* owner=nullptr;
    bool includeDefault=true,includeProject=true,includeBuiltin=true,includeFiles=true;
    std::string currentProjectId,currentBuiltinId;
    std::filesystem::path currentPath;
    const lv_font_t* defaultFont=nullptr;
    const lv_font_t* currentFont=nullptr;
    int size=24;
    std::string requiredSymbols;
    // Return original source/quality settings for a borrowed font, or an empty
    // object when its raster asset cannot be rebuilt at another pixel size.
    std::function<nlohmann::json(const Selection&,const lv_font_t*)> resolveSource;
    std::function<void(const Selection&)> apply;
};
void Open(Options options);
void Close();
bool IsOpen();
bool IsDraftControl(const void* control);
}
