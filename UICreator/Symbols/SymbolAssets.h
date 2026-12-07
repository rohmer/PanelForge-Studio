#pragma once

#include "../../3rdParty/JSON/json.hpp"
#include <lvgl/lvgl.h>
#include <cstdint>
#include <string>

namespace SymbolAssets {
using json = nlohmann::json;

// IDs are stable style/name pairs, for example solid/star or regular/heart.
const json& Catalog();
const json& Find(const std::string& id);
bool IsSymbol(lv_obj_t* object);
bool IsButton(lv_obj_t* object);
lv_obj_t* ButtonSymbol(lv_obj_t* button);

// The result is an ordinary image record, with embedded A8 pixels. Metadata
// inside img.symbol is authoring provenance, not a runtime widget dependency.
json ImageRecord(const std::string& id, int size = 64, uint32_t color = 0xffffff);
lv_obj_t* CreateImage(lv_obj_t* parent, const std::string& id = "solid/star", int size = 48,
                      uint32_t color = 0xffffff);
void Apply(lv_obj_t* image, const std::string& id, uint32_t color);
}
