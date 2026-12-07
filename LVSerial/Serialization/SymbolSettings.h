#pragma once
#include "../../3rdParty/JSON/json.hpp"
#include <set>

namespace Serialization::SymbolSettings {
// In the editor an authored symbol remains individually selectable. On a
// device the button owns pointer input across its complete face, including
// its decorative image. This uses ordinary LVGL flags, with no font/widget
// implementation in the device library.
inline void ForDevice(nlohmann::json& page)
{
    const auto objects=page.find("obj");
    if(objects==page.end()||!objects->is_array())return;
    std::set<int> buttons;
    for(const auto& object:*objects) {
        const auto button=object.find("button");
        if(button!=object.end()&&button->is_object()&&button->value("symbolButton",false))
            buttons.insert(object.value("oid",-1));
    }
    if(buttons.empty())return;
    for(auto& object:*objects) {
        if(!buttons.count(object.value("par",-1)))continue;
        const auto image=object.find("img");
        if(image==object.end()||!image->is_object()||!image->contains("symbol")||!(*image)["symbol"].is_object())continue;
        auto& base=object["base"];
        base["click"]=false;base["parevent"]=false;
        base["flags"]["clickable"]=false;base["flags"]["event_bubble"]=false;
        base["flags"]["click_focusable"]=false;
    }
}
}
