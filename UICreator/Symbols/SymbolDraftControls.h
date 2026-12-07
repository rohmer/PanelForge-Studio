#pragma once
#include <lvgl/lvgl.h>
#include <set>

namespace SymbolDraftControls {
inline std::set<const void*> controls;
inline bool Contains(const void* control){return controls.count(control)!=0;}
inline void Track(lv_obj_t* control)
{
    if(!control||!controls.insert(control).second)return;
    lv_obj_add_event_cb(control,[](lv_event_t* event){
        if(lv_event_get_target_obj(event)==lv_event_get_current_target_obj(event))
            controls.erase(lv_event_get_current_target_obj(event));
    },LV_EVENT_DELETE,nullptr);
}
}
