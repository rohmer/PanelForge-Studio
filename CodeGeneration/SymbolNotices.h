#pragma once
#include "../3rdParty/JSON/json.hpp"
#include <string>

namespace CGeneration {
inline bool HasFontAwesomeSymbols(const nlohmann::json& value)
{
    if(value.is_array()) {
        for(const auto& item:value)if(HasFontAwesomeSymbols(item))return true;
    } else if(value.is_object()) {
        const auto image=value.find("img");
        if(image!=value.end()&&image->is_object()) {
            const auto symbol=image->find("symbol");
            if(symbol!=image->end()&&symbol->is_object()&&symbol->contains("id"))return true;
        }
        for(const auto& item:value.items())if(HasFontAwesomeSymbols(item.value()))return true;
    }
    return false;
}
inline const char* FontAwesomeNotice()
{
    return
        "Font Awesome Free symbols by Fonticons, Inc.\n"
        "Source: https://github.com/FortAwesome/Font-Awesome\n"
        "License: https://fontawesome.com/license/free\n"
        "Icons: Creative Commons Attribution 4.0 International (CC BY 4.0).\n"
        "https://creativecommons.org/licenses/by/4.0/\n"
        "Changes: symbols were rendered as alpha bitmap images by PanelForge Studio.\n"
        "Only selected symbol images are included; no Font Awesome fonts are required.\n";
}
template<class Files> inline void AddSymbolNotice(Files& files,const nlohmann::json& project)
{
    if(HasFontAwesomeSymbols(project))files["Font-Awesome-NOTICE.txt"]=FontAwesomeNotice();
}
}
