#include "SymbolAssets.h"
#include "../Utils/ApplicationPaths.h"
#include <Serialization/ImageRecords.h>
#include <Serialization/LVImage.h>
#include <Serialization/WidgetRecords.h>
#include <src/misc/cache/instance/lv_image_cache.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <algorithm>
#include <cmath>
#include <fstream>
#include <limits>
#include <map>
#include <memory>
#include <stdexcept>
#include <vector>

namespace SymbolAssets {
namespace {
constexpr const char* Version = "7.3.1";
struct Definition { const char *id, *name, *style; uint32_t codepoint; const char* search; };
constexpr Definition definitions[] = {
#include "../Assets/FontAwesome/FontAwesomeData.inc"
};

class Fonts {
    struct Face {
        std::vector<unsigned char> bytes;
        FT_Face value = nullptr;
        ~Face() { if(value) FT_Done_Face(value); }
    };
    FT_Library library = nullptr;
    std::map<std::string,std::unique_ptr<Face>> faces;
public:
    Fonts() { if(FT_Init_FreeType(&library))throw std::runtime_error("Cannot initialize the symbol image renderer."); }
    ~Fonts() { faces.clear();FT_Done_FreeType(library); }
    FT_Face Get(const std::string& style) {
        const auto found=faces.find(style);if(found!=faces.end())return found->second->value;
        const auto filename=style=="solid"?"Font Awesome 7 Free-Solid-900.otf":
            style=="regular"?"Font Awesome 7 Free-Regular-400.otf":"Font Awesome 7 Brands-Regular-400.otf";
        const auto path=ApplicationPaths::ResourceDirectory()/"fonts"/"fontawesome"/filename;
        std::ifstream file(path,std::ios::binary);
        if(!file)throw std::runtime_error("The Font Awesome symbol font is missing: "+path.u8string());
        auto face=std::make_unique<Face>();
        face->bytes.assign(std::istreambuf_iterator<char>(file),{});
        if(face->bytes.empty()||face->bytes.size()>size_t((std::numeric_limits<FT_Long>::max)())||
           FT_New_Memory_Face(library,face->bytes.data(),static_cast<FT_Long>(face->bytes.size()),0,&face->value))
            throw std::runtime_error("Cannot read the Font Awesome symbol font: "+path.u8string());
        const auto value=face->value;faces.emplace(style,std::move(face));return value;
    }
};

json Pixels(const json& symbol,int resolution) {
    // FreeType exists only in the desktop editor. The target receives an A8
    // image, so rendering does not require a glyph font or a font engine.
    static thread_local Fonts fonts;
    auto* face=fonts.Get(symbol.at("style").get<std::string>());
    const auto glyph=FT_Get_Char_Index(face,symbol.at("codepoint").get<FT_ULong>());
    if(!glyph||FT_Load_Glyph(face,glyph,FT_LOAD_NO_SCALE|FT_LOAD_NO_HINTING))
        throw std::runtime_error("The selected Font Awesome symbol has no glyph.");
    const auto extent=(std::max)(face->glyph->metrics.width,face->glyph->metrics.height);
    if(extent<=0)throw std::runtime_error("The selected Font Awesome symbol is empty.");
    const int available=(std::max)(1,resolution-2);
    FT_F26Dot6 em=static_cast<FT_F26Dot6>((int64_t(available)*face->units_per_EM*64)/extent);
    for(int attempt=0;attempt<4;++attempt) {
        if(FT_Set_Char_Size(face,0,(std::max)(FT_F26Dot6(64),em),72,72)||
           FT_Load_Glyph(face,glyph,FT_LOAD_RENDER|FT_LOAD_NO_HINTING))
            throw std::runtime_error("Cannot rasterize the selected Font Awesome symbol.");
        const auto longest=(std::max)(face->glyph->bitmap.width,face->glyph->bitmap.rows);
        if(longest<=static_cast<unsigned>(resolution))break;
        em=static_cast<FT_F26Dot6>((int64_t(em)*available)/longest);
    }
    const auto& bitmap=face->glyph->bitmap;
    if(!bitmap.buffer||!bitmap.width||!bitmap.rows||bitmap.width>static_cast<unsigned>(resolution)||
       bitmap.rows>static_cast<unsigned>(resolution)||
       (bitmap.pixel_mode!=FT_PIXEL_MODE_GRAY&&bitmap.pixel_mode!=FT_PIXEL_MODE_MONO))
        throw std::runtime_error("The Font Awesome symbol could not be rendered at this size.");
    const auto stride=lv_draw_buf_width_to_stride(resolution,LV_COLOR_FORMAT_A8);
    std::vector<uint8_t> data(size_t(stride)*resolution,0);
    const int left=(resolution-static_cast<int>(bitmap.width))/2;
    const int top=(resolution-static_cast<int>(bitmap.rows))/2;
    for(unsigned row=0;row<bitmap.rows;++row) {
        const auto* source=bitmap.buffer+(bitmap.pitch>=0?row:bitmap.rows-row-1)*std::abs(bitmap.pitch);
        auto* target=data.data()+size_t(top+row)*stride+left;
        for(unsigned column=0;column<bitmap.width;++column)
            target[column]=bitmap.pixel_mode==FT_PIXEL_MODE_MONO?
                ((source[column/8]&(0x80u>>(column%8)))?255:0):
                static_cast<uint8_t>(bitmap.num_grays>1?unsigned(source[column])*255/(bitmap.num_grays-1):0);
    }
    return {{"srcType",0},{"formatVersion",9},{"cf",static_cast<uint32_t>(LV_COLOR_FORMAT_A8)},
        {"w",resolution},{"h",resolution},{"stride",stride},{"data",base64_encode(data.data(),static_cast<unsigned>(data.size()))},
        {"imageFit","contain"},{"innerAlign",int(LV_IMAGE_ALIGN_CONTAIN)},{"antialias",true}};
}
json Provenance(const std::string& id,uint32_t color) {
    return {{"id",id},{"color",color&0xffffffu},{"source","Font Awesome Free"},{"version",Version},
        {"license","https://fontawesome.com/license/free"}};
}
}

const json& Catalog() {
    static const auto catalog=[] {
        auto result=json::array();
        for(const auto& entry:definitions)result.push_back({{"id",entry.id},{"name",entry.name},{"style",entry.style},
            {"codepoint",entry.codepoint},{"search",entry.search}});
        return result;
    }();
    return catalog;
}
const json& Find(const std::string& id) {
    static const auto indices=[] {
        std::map<std::string,size_t> result;const auto& catalog=Catalog();
        for(size_t i=0;i<catalog.size();++i)result.emplace(catalog[i].at("id").get<std::string>(),i);
        return result;
    }();
    const auto found=indices.find(id);
    if(found==indices.end())throw std::invalid_argument("Unknown Font Awesome symbol: "+id);
    return Catalog().at(found->second);
}
bool IsSymbol(lv_obj_t* object) {
    if(!object||!lv_obj_has_class(object,&lv_image_class))return false;
    const auto record=Serialization::ReadSection(object,"img");
    return record.contains("symbol")&&record.at("symbol").is_object()&&record.at("symbol").contains("id");
}
bool IsButton(lv_obj_t* object) {
    return object&&lv_obj_has_class(object,&lv_button_class)&&Serialization::ReadSection(object,"button").value("symbolButton",false);
}
lv_obj_t* ButtonSymbol(lv_obj_t* button) {
    if(!IsButton(button))return nullptr;
    for(uint32_t i=0;i<lv_obj_get_child_count(button);++i) {
        auto* child=lv_obj_get_child(button,i);if(IsSymbol(child))return child;
    }
    return nullptr;
}
json ImageRecord(const std::string& id,int size,uint32_t color) {
    if(size<1||size>32767)throw std::invalid_argument("Symbol size must be between 1 and 32767 pixels.");
    auto image=Pixels(Find(id),std::clamp(size,8,512));image["symbol"]=Provenance(id,color);
    return {{"base",{{"name","Symbol"},{"drag",true},{"coords",{{"x",0},{"y",0},{"width",size},{"height",size}}},
        {"nativeStyles",json::array({{{"selector",0},{"values",{{"image_recolor",0xff000000u|(color&0xffffffu)},{"image_recolor_opa",255}}}}})}}},
        {"img",std::move(image)}};
}
lv_obj_t* CreateImage(lv_obj_t* parent,const std::string& id,int size,uint32_t color) {
    const auto record=ImageRecord(id,size,color);
    auto* image=Serialization::LVImage::FromJSON(record);
    if(!image)throw std::runtime_error("Cannot create the selected symbol image.");
    if(parent)lv_obj_set_parent(image,parent);
    return image;
}
void Apply(lv_obj_t* image,const std::string& id,uint32_t color) {
    if(!image||!lv_obj_has_class(image,&lv_image_class))throw std::invalid_argument("Select a symbol image first.");
    lv_obj_update_layout(image);
    auto replacement=Pixels(Find(id),std::clamp((std::max)(lv_obj_get_width(image),lv_obj_get_height(image)),8,512));
    replacement["symbol"]=Provenance(id,color);
    auto record=Serialization::LVImage::ToJSON(image).at("img");
    const auto fit=lv_image_get_inner_align(image);
    const auto oldWidth=record.value("w",0),oldHeight=record.value("h",0);
    lv_point_t pivot{};lv_image_get_pivot(image,&pivot);
    const auto resizedPivot=[](int value,int original,int resized){
        if(original<=0)return value;
        if(value==original/2)return resized/2;
        // LVGL's default percentage pivot resolves against width/height - 1.
        if(value==(original-1)/2)return (resized-1)/2;
        return static_cast<int>(std::clamp(std::round(double(value)*resized/original),-32767.0,32767.0));
    };
    const lv_point_t newPivot{resizedPivot(pivot.x,oldWidth,replacement.at("w").get<int>()),
        resizedPivot(pivot.y,oldHeight,replacement.at("h").get<int>())};
    // An image's fit mode owns its internal scale in LVGL. Preserve it, offsets,
    // rotation and authored geometry when replacing the source resolution.
    // Ordinary symbols use contain; explicit image transforms stay explicit.
    replacement.erase("imageFit");replacement.erase("innerAlign");
    for(const auto* key:{"asset","fileName","sym","encodedSource"})record.erase(key);
    record.update(replacement);
    auto* buffer=Serialization::RestorePixels(record,"w","h");
    if(!buffer)throw std::runtime_error("Cannot allocate the selected symbol image.");
    auto destroy=[](lv_draw_buf_t* value){lv_draw_buf_destroy(value);};
    std::unique_ptr<lv_draw_buf_t,decltype(destroy)> pending(buffer,destroy);
    const auto* oldSource=lv_image_get_src(image);
    auto& owned=Serialization::WidgetData<Serialization::SerializedBuffer>(image);
    if(oldSource)lv_image_cache_drop(oldSource);
    lv_image_set_src(image,buffer);
    if(lv_image_get_src(image)!=buffer) {
        lv_image_set_src(image,oldSource);
        throw std::runtime_error("Cannot display the selected symbol image.");
    }
    auto* previous=owned.buffer;owned.buffer=pending.release();
    if(previous)lv_draw_buf_destroy(previous);
    if(fit<=_LV_IMAGE_ALIGN_AUTO_TRANSFORM)lv_image_set_pivot(image,newPivot.x,newPivot.y);
    lv_image_get_pivot(image,&pivot);record["pivot"]={{"x",pivot.x},{"y",pivot.y}};
    lv_obj_set_style_image_recolor(image,lv_color_hex(color),LV_PART_MAIN);
    lv_obj_set_style_image_recolor_opa(image,LV_OPA_COVER,LV_PART_MAIN);
    Serialization::PreserveSection(image,"img",record);
    if(auto* data=static_cast<ObjectUserData*>(lv_obj_get_user_data(image)))data->objectJson["base"].erase("imageId");
    lv_obj_invalidate(image);
}
}
