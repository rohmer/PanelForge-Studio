#pragma once
#include <lvgl/lvgl.h>
class PropertyWindow;
namespace SymbolPicker {
bool IsDraftControl(const void* control);
void Open(PropertyWindow* properties, lv_obj_t* image);
void Close();
bool IsOpen();
}
