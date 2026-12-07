#pragma once
#include <lvgl/lvgl.h>

// Editor sizing glue. Saved projects use ordinary image and button geometry;
// devices do not need this helper or a Font Awesome font.
namespace SymbolResize {
void Bind(lv_obj_t* button);
void BindImage(lv_obj_t* image);
void Rebase(lv_obj_t* button);
void Suspend(lv_obj_t* button,bool suspended);
}
