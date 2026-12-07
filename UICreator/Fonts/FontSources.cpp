#include "FontSources.h"
#include "BuiltinFonts.h"
#include "FontLibrary.h"
#include "../Utils/ApplicationPaths.h"
#include "../Windows/PropertyWindow.h"
#include <Serialization/LVFont.h>
#include <algorithm>
#include <fstream>
#include <iterator>
#include <set>
#include <stdexcept>
#include <vector>

namespace FontSources {
namespace {
using json=nlohmann::json;
constexpr auto montserratId="lvgl-montserrat-medium";
constexpr auto iconsId="lvgl-fontawesome5";
struct CompiledFont {const lv_font_t* font;int pixels;bool compressed;};
const std::vector<CompiledFont>& CompiledFonts(){
    static const std::vector<CompiledFont> fonts={
#if LV_FONT_MONTSERRAT_8
        {&lv_font_montserrat_8,8,false},
#endif
#if LV_FONT_MONTSERRAT_10
        {&lv_font_montserrat_10,10,false},
#endif
#if LV_FONT_MONTSERRAT_12
        {&lv_font_montserrat_12,12,false},
#endif
#if LV_FONT_MONTSERRAT_14
        {&lv_font_montserrat_14,14,false},
#endif
#if LV_FONT_MONTSERRAT_16
        {&lv_font_montserrat_16,16,false},
#endif
#if LV_FONT_MONTSERRAT_18
        {&lv_font_montserrat_18,18,false},
#endif
#if LV_FONT_MONTSERRAT_20
        {&lv_font_montserrat_20,20,false},
#endif
#if LV_FONT_MONTSERRAT_22
        {&lv_font_montserrat_22,22,false},
#endif
#if LV_FONT_MONTSERRAT_24
        {&lv_font_montserrat_24,24,false},
#endif
#if LV_FONT_MONTSERRAT_26
        {&lv_font_montserrat_26,26,false},
#endif
#if LV_FONT_MONTSERRAT_28
        {&lv_font_montserrat_28,28,false},
#endif
#if LV_FONT_MONTSERRAT_30
        {&lv_font_montserrat_30,30,false},
#endif
#if LV_FONT_MONTSERRAT_32
        {&lv_font_montserrat_32,32,false},
#endif
#if LV_FONT_MONTSERRAT_34
        {&lv_font_montserrat_34,34,false},
#endif
#if LV_FONT_MONTSERRAT_36
        {&lv_font_montserrat_36,36,false},
#endif
#if LV_FONT_MONTSERRAT_38
        {&lv_font_montserrat_38,38,false},
#endif
#if LV_FONT_MONTSERRAT_40
        {&lv_font_montserrat_40,40,false},
#endif
#if LV_FONT_MONTSERRAT_42
        {&lv_font_montserrat_42,42,false},
#endif
#if LV_FONT_MONTSERRAT_44
        {&lv_font_montserrat_44,44,false},
#endif
#if LV_FONT_MONTSERRAT_46
        {&lv_font_montserrat_46,46,false},
#endif
#if LV_FONT_MONTSERRAT_48
        {&lv_font_montserrat_48,48,false},
#endif
#if LV_FONT_MONTSERRAT_28_COMPRESSED
        {&lv_font_montserrat_28_compressed,28,true},
#endif
    };
    return fonts;
}
std::filesystem::path InternalPath(const std::string& id){
    const auto directory=ApplicationPaths::ResourceDirectory()/"fonts"/"default-source";
    if(id==montserratId)return directory/"Montserrat-Medium.ttf";
    if(id==iconsId)return directory/"FontAwesome5-Solid+Brands+Regular.woff";
    return {};
}
json DefaultSettings(const CompiledFont& font){
    // These are the source faces, codepoints and nominal pixel sizes recorded
    // by LVGL's built-in Montserrat generator. The icon source includes its
    // custom NEW_LINE glyph, which is absent from ordinary Font Awesome files.
    constexpr auto icons="61441,61448,61451,61452,61453,61457,61459,61461,61465,61468,61473,61478,61479,61480,61502,61507,61512,61515,61516,61517,61521,61522,61523,61524,61543,61544,61550,61552,61553,61556,61559,61560,61561,61563,61587,61589,61636,61637,61639,61641,61664,61671,61674,61683,61724,61732,61787,61931,62016,62017,62018,62019,62020,62087,62099,62212,62189,62810,63426,63650";
    return {{"sources",json::array({
        {{"internalId",montserratId},{"path",InternalPath(montserratId).u8string()},{"ranges","0x20-0x7F,0xB0,0x2022"},{"symbols",""},{"hinting",0}},
        {{"internalId",iconsId},{"path",InternalPath(iconsId).u8string()},{"ranges",icons},{"symbols",""},{"hinting",0}}
    })},{"size",font.pixels},{"bpp",4},{"smoothing",0},{"compress",font.compressed},
        {"prefilter",font.compressed},{"kerning",true},{"fastKerning",true},
        {"stride",0},{"align",1},{"colorInfo",false}};
}
json FontIdentity(json font){
    // Notices do not change the raster identity. All metrics, glyph maps,
    // bitmaps and kerning remain part of this exact comparison.
    if(font.is_object())font.erase("licenses");
    return font;
}
std::string Read(const std::filesystem::path& path){
    std::ifstream input(path,std::ios::binary);
    if(!input)throw std::runtime_error("Cannot read default font notice: "+path.u8string());
    return {std::istreambuf_iterator<char>(input),{}};
}
}
json ResolveSettings(const json& settings){
    try{
        if(!settings.is_object()||!settings.contains("sources")||!settings.at("sources").is_array()||settings.at("sources").empty())return json::object();
        auto result=settings;
        for(auto& source:result.at("sources")){
            if(!source.is_object())return json::object();
            std::filesystem::path path;
            const auto internal=source.value("internalId",std::string{});
            const auto builtin=source.value("builtinId",std::string{});
            if(!internal.empty()){
                if(!builtin.empty())return json::object();
                path=InternalPath(internal);if(path.empty())return json::object();
                source["path"]=path.u8string();
            }else if(!builtin.empty()){
                const auto* entry=BuiltinFonts::Find(builtin);if(!entry)return json::object();
                path=entry->path;
                if(source.contains("path"))source["path"]=path.u8string();
            }else path=std::filesystem::u8path(source.value("path",std::string{}));
            std::error_code error;
            if(path.empty()||!std::filesystem::is_regular_file(path,error)||error)return json::object();
        }
        return result;
    }catch(const std::exception&){return json::object();}
}
json Resolve(PropertyWindow* properties,const FontPicker::Selection& selection,const lv_font_t* font){
    if(selection.conversion.is_object()&&!selection.conversion.empty())return ResolveSettings(selection.conversion);
    if(properties&&!selection.id.empty()&&selection.kind=="project"){
        try{return ResolveSettings(properties->Fonts().Record(selection.id).value("conversion",json::object()));}
        catch(const std::exception&){return json::object();}
    }
    if(!font)return json::object();
    if(properties){
        // Match a current project resource before a built-in. It may carry a
        // deliberately different character set or rendering configuration.
        for(const auto& record:properties->Fonts().ToJSON()){
            if(properties->Fonts().Get(record.at("id"))==font)return ResolveSettings(record.value("conversion",json::object()));
        }
    }
    for(const auto& candidate:CompiledFonts())if(candidate.font==font)return ResolveSettings(DefaultSettings(candidate));
    const auto identity=FontIdentity(Serialization::LVFont::ToJSON(*font));
    if(properties)for(const auto& record:properties->Fonts().ToJSON())
        if(FontIdentity(record.at("font"))==identity)return ResolveSettings(record.value("conversion",json::object()));
    for(const auto& candidate:CompiledFonts())
        if(FontIdentity(Serialization::LVFont::ToJSON(*candidate.font))==identity)return ResolveSettings(DefaultSettings(candidate));
    return json::object();
}
void AttachLicenses(json& font,const json& settings){
    if(!settings.is_object()||!settings.contains("sources")||!settings.at("sources").is_array())return;
    json notices=font.value("licenses",json::array());if(!notices.is_array())notices=json::array();
    std::set<std::string> seen;
    for(const auto& source:settings.at("sources")){
        const auto id=source.value("internalId",std::string{});
        if((id!=montserratId&&id!=iconsId)||!seen.insert(id).second)continue;
        const auto path=InternalPath(id);
        const auto name=id==montserratId?"Montserrat Medium":"Font Awesome 5 (LVGL symbol source)";
        const auto license=id==montserratId?"Montserrat-OFL.txt":"FontAwesome5-LICENSE.txt";
        json notice={{"family",name},{"source",std::string("https://github.com/lvgl/lvgl/blob/c033a98afddd65aaafeebea625382a94020fe4a7/scripts/built_in_font/")+path.filename().u8string()},
            {"license","https://openfontlicense.org/"},{"text",Read(path.parent_path()/license)}};
        if(std::find(notices.begin(),notices.end(),notice)==notices.end())notices.push_back(std::move(notice));
    }
    if(!notices.empty())font["licenses"]=std::move(notices);
}
}
