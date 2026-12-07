#pragma once
#include "BasicProperties.h"
#include "../../Symbols/SymbolAssets.h"
#include "../../Symbols/SymbolPicker.h"
#include "../../Symbols/SymbolDraftControls.h"
#include "../../ProjectThemes/AuthoringControls.h"
#include <Serialization/LVImage.h>
#include <algorithm>
#include <cctype>
#include <iomanip>
#include <sstream>

class SymbolProperties {
    static void PanelMarker(lv_event_t*){}
    inline static char panelIdentity;
public:
    static void Clear(PropertyWindow* window){
        auto* root=window->ObjectPropWin()->GetWindow();if(!lv_obj_get_child_count(root))return;
        auto* content=lv_obj_get_child(root,0);
        for(int32_t i=static_cast<int32_t>(lv_obj_get_child_count(content))-1;i>=0;--i){
            auto* child=lv_obj_get_child(content,i);bool ours=false;
            for(uint32_t e=0;e<lv_obj_get_event_count(child);++e)if(lv_event_dsc_get_user_data(lv_obj_get_event_dsc(child,e))==&panelIdentity){ours=true;break;}
            if(ours)lv_obj_delete(child);
        }
    }
    static void Append(PropertyWindow* window){
        Clear(window);
        auto* selected=window->GetSelectedObject();auto* image=SymbolAssets::IsButton(selected)?SymbolAssets::ButtonSymbol(selected):selected;
        if(!image||!SymbolAssets::IsSymbol(image))return;
        auto* content=lv_obj_get_child(window->ObjectPropWin()->GetWindow(),0);
        auto* panel=lv_obj_create(content);lv_obj_set_size(panel,LV_PCT(100),LV_SIZE_CONTENT);ProjectAuthoring::Column(panel);lv_obj_set_style_pad_all(panel,8,0);
        lv_obj_add_event_cb(panel,PanelMarker,LV_EVENT_DELETE,&panelIdentity);
        auto* title=lv_label_create(panel);lv_label_set_text(title,"Symbol");
        const auto settings=Serialization::LVImage::ToJSON(image).at("img").at("symbol");const auto id=settings.at("id").get<std::string>();
        auto* caption=EditorStyle::Help(panel,id.c_str());lv_obj_set_width(caption,LV_PCT(100));
        auto* pickerStatus=EditorStyle::Help(panel,"");lv_obj_set_width(pickerStatus,LV_PCT(100));
        ProjectAuthoring::Button(panel,"Choose symbol...",[window,pickerStatus]{try{auto* selected=window->GetSelectedObject();SymbolPicker::Open(window,SymbolAssets::IsButton(selected)?SymbolAssets::ButtonSymbol(selected):selected);}catch(const std::exception& error){SymbolPicker::Close();lv_label_set_text(pickerStatus,error.what());}},200,window->GetKBGroup());
        if(SymbolAssets::IsButton(selected)){
            ProjectAuthoring::Button(panel,"Select symbol to edit",[window]{if(auto* image=SymbolAssets::ButtonSymbol(window->GetSelectedObject()))window->SetSelectedObject(image);},210,window->GetKBGroup());
            auto* hint=EditorStyle::Help(panel,"Resize the button to scale its symbol with it. Select the symbol to move or resize it independently.");lv_obj_set_width(hint,LV_PCT(100));
        }
        auto* label=lv_label_create(panel);lv_label_set_text(label,"Symbol color");
        auto* color=ProjectAuthoring::Field(panel,"#RRGGBB",window->GetKBGroup());SymbolDraftControls::Track(color);std::ostringstream value;value<<'#'<<std::hex<<std::uppercase<<std::setw(6)<<std::setfill('0')<<(settings.value("color",0xffffffu)&0xffffffu);lv_textarea_set_text(color,value.str().c_str());lv_textarea_set_max_length(color,7);
        auto* status=EditorStyle::Help(panel,"The symbol uses an embedded alpha image and this color.");lv_obj_set_width(status,LV_PCT(100));
        ProjectAuthoring::Button(panel,"Apply color",[window,color,status]{try{
            const std::string text=lv_textarea_get_text(color);if(text.size()!=7||text[0]!='#'||!std::all_of(text.begin()+1,text.end(),[](unsigned char c){return std::isxdigit(c)!=0;}))throw std::invalid_argument("Enter a color as #RRGGBB.");
            auto* selected=window->GetSelectedObject();auto* image=SymbolAssets::IsButton(selected)?SymbolAssets::ButtonSymbol(selected):selected;if(!image||!SymbolAssets::IsSymbol(image))return;
            const auto settings=Serialization::LVImage::ToJSON(image).at("img").at("symbol");
            {EditorEdit::Scope edit(image);SymbolAssets::Apply(image,settings.at("id").get<std::string>(),static_cast<uint32_t>(std::stoul(text.substr(1),nullptr,16)));}
            lv_label_set_text(status,"Symbol color updated. Undo is available.");
        }catch(const std::exception& error){lv_label_set_text(status,error.what());}},160,window->GetKBGroup());
        lv_obj_move_to_index(panel,0);
    }
    static void Update(PropertyWindow* window,const json& record){BasicProperties::Update(window,record);Append(window);}
};
