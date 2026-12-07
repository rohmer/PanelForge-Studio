#pragma once
#include "FontPicker.h"

class PropertyWindow;
namespace FontSources {
// Recover a source recipe without guessing a face for bitmap-only fonts.
nlohmann::json Resolve(PropertyWindow* properties, const FontPicker::Selection& selection,
    const lv_font_t* font);
// Validate all source files and refresh portable internal IDs to deployed paths.
// The remaining conversion settings are retained without alteration.
nlohmann::json ResolveSettings(const nlohmann::json& settings);
// Retain the full notices for default font sources in generated project assets.
void AttachLicenses(nlohmann::json& font, const nlohmann::json& settings);
}
