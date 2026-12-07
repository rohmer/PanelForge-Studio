#pragma once
#include <lvgl/lvgl.h>
#include <string>

class PropertyWindow;

class BootstrapContentProperties
{
public:
    static bool Supports(lv_obj_t* object);
    static void Clear(PropertyWindow* window);
    static void Append(PropertyWindow* window);
    // Called only during recipe creation, after all native parts are adopted.
    // Saved role markers keep fields tied to their original text objects.
    static void Annotate(lv_obj_t* object,const std::string& kind);
};
