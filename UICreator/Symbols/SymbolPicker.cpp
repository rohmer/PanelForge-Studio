#include "SymbolPicker.h"
#include "SymbolAssets.h"
#include "SymbolDraftControls.h"
#include "../Windows/PropertyWindow.h"
#include "../ProjectThemes/AuthoringControls.h"
#include "../Utils/EditorEdit.h"
#include <Serialization/LVImage.h>
#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

namespace SymbolPicker {
namespace {
constexpr size_t PageSize=28;
struct Window {
    PropertyWindow* properties=nullptr;
    lv_obj_t *overlay=nullptr,*root=nullptr,*target=nullptr,*search=nullptr,*styles=nullptr,*grid=nullptr,
        *pageLabel=nullptr,*selection=nullptr,*status=nullptr,*apply=nullptr,*previous=nullptr,*next=nullptr;
    std::string chosen;uint32_t color=0xffffff;size_t page=0;
    std::vector<const json*> matches;
};
Window* active=nullptr;
void TargetDeleted(lv_event_t* event){
    auto* w=static_cast<Window*>(lv_event_get_user_data(event));w->target=nullptr;
    lv_label_set_text(w->status,"The symbol was removed. Close this picker and select another widget.");
    lv_obj_set_disabled(w->apply,true);
}
std::string Lower(std::string value){for(auto& c:value)c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));return value;}
void Escape(lv_event_t* event){if(lv_event_get_key(event)==LV_KEY_ESC)Close();}
void Key(lv_obj_t* object,lv_group_t* group){BindEditorControl(group,object);lv_obj_add_event_cb(object,Escape,LV_EVENT_KEY,nullptr);}
void Fill(Window* w){
    const auto pages=(std::max)(size_t(1),(w->matches.size()+PageSize-1)/PageSize);w->page=(std::min)(w->page,pages-1);
    EditorWindow::ReleaseFocus(w->grid);lv_obj_clean(w->grid);lv_obj_scroll_to_y(w->grid,0,LV_ANIM_OFF);
    lv_obj_set_disabled(w->previous,w->page==0);lv_obj_set_disabled(w->next,w->page+1==pages);
    const auto caption=std::to_string(w->matches.size())+" symbols  |  Page "+std::to_string(w->page+1)+" of "+std::to_string(pages);
    lv_label_set_text(w->pageLabel,caption.c_str());
    for(size_t index=w->page*PageSize;index<(std::min)(w->matches.size(),(w->page+1)*PageSize);++index){
        const auto& symbol=*w->matches[index];const auto id=symbol.at("id").get<std::string>();
        auto* tile=lv_button_create(w->grid);EditorStyle::Button(tile);lv_obj_set_size(tile,LV_PCT(23),95);
        lv_obj_set_style_pad_all(tile,5,0);lv_obj_set_style_border_width(tile,id==w->chosen?2:1,0);
        lv_obj_set_style_border_color(tile,lv_color_hex(id==w->chosen?EditorStyle::Accent:EditorStyle::Border),0);
        lv_obj_set_scrollable(tile,false);
        try{auto* thumbnail=SymbolAssets::CreateImage(tile,id,36,0xe4eaf2);lv_obj_set_clickable(thumbnail,false);lv_obj_set_click_focusable(thumbnail,false);lv_obj_align(thumbnail,LV_ALIGN_TOP_MID,0,0);}
        catch(const std::exception& error){lv_label_set_text(w->status,error.what());}
        auto* title=lv_label_create(tile);lv_label_set_text(title,symbol.at("name").get_ref<const std::string&>().c_str());
        lv_obj_set_width(title,LV_PCT(100));lv_label_set_long_mode(title,LV_LABEL_LONG_MODE_DOTS);lv_obj_set_style_text_align(title,LV_TEXT_ALIGN_CENTER,0);lv_obj_align(title,LV_ALIGN_BOTTOM_MID,0,0);
        struct Choice{Window* window;std::string id;};
        lv_obj_add_event_cb(tile,[](lv_event_t* event){auto* choice=static_cast<Choice*>(lv_event_get_user_data(event));
            if(lv_event_get_code(event)==LV_EVENT_DELETE){delete choice;return;}
            if(lv_event_get_code(event)!=LV_EVENT_CLICKED)return;
            auto* w=choice->window;w->chosen=choice->id;const auto& record=SymbolAssets::Find(w->chosen);
            const auto caption=record.at("name").get<std::string>()+"  ("+record.at("style").get<std::string>()+")";lv_label_set_text(w->selection,caption.c_str());
            // Keep the clicked control alive until LVGL finishes delivering its event.
            for(uint32_t i=0;i<lv_obj_get_child_count(w->grid);++i){auto* row=lv_obj_get_child(w->grid,i);lv_obj_set_style_border_width(row,row==lv_event_get_current_target_obj(event)?2:1,0);lv_obj_set_style_border_color(row,lv_color_hex(row==lv_event_get_current_target_obj(event)?EditorStyle::Accent:EditorStyle::Border),0);}
        },LV_EVENT_ALL,new Choice{w,id});Key(tile,w->properties->GetKBGroup());
    }
    if(w->matches.empty()){auto* empty=EditorStyle::Help(w->grid,"No symbols match. Try another name or change the style filter.");lv_obj_set_width(empty,LV_PCT(100));}
}
void Filter(Window* w){
    const auto query=Lower(lv_textarea_get_text(w->search));const auto style=lv_dropdown_get_selected(w->styles);
    w->matches.clear();
    for(const auto& symbol:SymbolAssets::Catalog()){
        const auto variant=symbol.at("style").get<std::string>();
        if(style && variant!=(style==1?"solid":style==2?"regular":"brands"))continue;
        const auto haystack=Lower(symbol.value("search",std::string{})+" "+symbol.at("name").get<std::string>()+" "+symbol.at("id").get<std::string>());
        bool match=true;size_t begin=0;
        while(begin<query.size()){const auto end=query.find(' ',begin);const auto word=query.substr(begin,end==std::string::npos?end:end-begin);if(!word.empty()&&haystack.find(word)==std::string::npos){match=false;break;}if(end==std::string::npos)break;begin=end+1;}
        if(match)w->matches.push_back(&symbol);
    }
    w->page=0;Fill(w);
}
void Apply(Window* w){
    if(!w->target||w->chosen.empty())return;
    try{
        auto* properties=w->properties;auto* selected=properties->GetSelectedObject();auto* image=w->target;
        {EditorEdit::Scope edit(image);SymbolAssets::Apply(image,w->chosen,w->color);}
        Close();
        if(selected&&lv_obj_is_valid(selected))properties->SetSelectedObject(selected);
    }catch(const std::exception& error){if(active==w)lv_label_set_text(w->status,error.what());}
}
}
bool IsOpen(){return active!=nullptr;}
bool IsDraftControl(const void* control){return SymbolDraftControls::Contains(control);}
void Close(){
    if(!active)return;auto* w=active;active=nullptr;
    if(w->target)lv_obj_remove_event_cb_with_user_data(w->target,TargetDeleted,w);
    EditorWindow::ReleaseFocus(w->overlay);lv_obj_delete(w->overlay);
}
void Open(PropertyWindow* properties,lv_obj_t* image){
    Close();if(!properties||!image||!SymbolAssets::IsSymbol(image))return;
    auto* w=new Window;w->properties=properties;w->target=image;
    const auto symbol=Serialization::LVImage::ToJSON(image).at("img").at("symbol");w->chosen=symbol.at("id").get<std::string>();w->color=symbol.value("color",0xffffffu);
    w->overlay=lv_obj_create(lv_layer_top());lv_obj_remove_style_all(w->overlay);lv_obj_set_size(w->overlay,LV_PCT(100),LV_PCT(100));
    lv_obj_set_style_bg_color(w->overlay,lv_color_black(),0);lv_obj_set_style_bg_opa(w->overlay,LV_OPA_40,0);lv_obj_set_scrollable(w->overlay,false);
    w->root=EditorWindow::Create(w->overlay);EditorWindow::SetTitle(w->root,"Choose symbol");
    lv_obj_set_size(w->root,(std::min)(960,lv_display_get_horizontal_resolution(nullptr)-24),(std::min)(740,lv_display_get_vertical_resolution(nullptr)-24));lv_obj_center(w->root);
    active=w;lv_obj_add_event_cb(image,TargetDeleted,LV_EVENT_DELETE,w);
    lv_obj_add_event_cb(w->overlay,[](lv_event_t* event){auto* w=static_cast<Window*>(lv_event_get_user_data(event));if(w->target)lv_obj_remove_event_cb_with_user_data(w->target,TargetDeleted,w);if(active==w)active=nullptr;delete w;},LV_EVENT_DELETE,w);
    EditorWindow::SetCloseHandler(w->root,[]{Close();});
    auto* content=EditorWindow::Content(w->root);ProjectAuthoring::Column(content);lv_obj_set_scrollable(content,false);
    auto* intro=EditorStyle::Help(content,"Font Awesome Free. Symbols are saved as LVGL images; exported screens do not need an icon font.");lv_obj_set_width(intro,LV_PCT(100));
    auto* filters=ProjectAuthoring::Row(content);lv_obj_set_width(filters,LV_PCT(100));lv_obj_set_flex_flow(filters,LV_FLEX_FLOW_ROW);
    w->search=ProjectAuthoring::Field(filters,"Search symbols...",properties->GetKBGroup());lv_obj_set_width(w->search,LV_PCT(65));
    SymbolDraftControls::Track(w->search);
    w->styles=lv_dropdown_create(filters);lv_obj_set_flex_grow(w->styles,1);EditorStyle::Control(w->styles);lv_dropdown_set_options(w->styles,"All styles\nSolid\nRegular\nBrands");
    Key(w->search,properties->GetKBGroup());Key(w->styles,properties->GetKBGroup());
    lv_obj_add_event_cb(w->search,[](lv_event_t* event){Filter(static_cast<Window*>(lv_event_get_user_data(event)));},LV_EVENT_VALUE_CHANGED,w);
    lv_obj_add_event_cb(w->styles,[](lv_event_t* event){Filter(static_cast<Window*>(lv_event_get_user_data(event)));},LV_EVENT_VALUE_CHANGED,w);
    w->grid=lv_obj_create(content);lv_obj_set_width(w->grid,LV_PCT(100));lv_obj_set_flex_grow(w->grid,1);lv_obj_set_flex_flow(w->grid,LV_FLEX_FLOW_ROW_WRAP);lv_obj_set_style_pad_all(w->grid,8,0);lv_obj_set_style_pad_column(w->grid,10,0);lv_obj_set_style_pad_row(w->grid,10,0);lv_obj_set_scroll_dir(w->grid,LV_DIR_VER);lv_obj_set_style_bg_color(w->grid,lv_color_hex(EditorStyle::Input),0);
    auto* navigation=ProjectAuthoring::Row(content);lv_obj_set_width(navigation,LV_PCT(100));lv_obj_set_flex_flow(navigation,LV_FLEX_FLOW_ROW);
    w->previous=ProjectAuthoring::Button(navigation,"Previous",[w]{if(w->page){--w->page;Fill(w);}},105,properties->GetKBGroup());
    w->pageLabel=lv_label_create(navigation);lv_obj_set_flex_grow(w->pageLabel,1);lv_obj_set_style_text_align(w->pageLabel,LV_TEXT_ALIGN_CENTER,0);
    w->next=ProjectAuthoring::Button(navigation,"Next",[w]{++w->page;Fill(w);},105,properties->GetKBGroup());
    w->selection=lv_label_create(content);lv_obj_set_width(w->selection,LV_PCT(100));
    try{const auto& selected=SymbolAssets::Find(w->chosen);const auto caption=selected.at("name").get<std::string>()+"  ("+selected.at("style").get<std::string>()+")";lv_label_set_text(w->selection,caption.c_str());}
    catch(const std::exception&){lv_label_set_text(w->selection,w->chosen.c_str());}
    w->status=EditorStyle::Help(content,"Choose a symbol, then Apply symbol. Cancel keeps your existing symbol.");lv_obj_set_width(w->status,LV_PCT(100));
    auto* actions=ProjectAuthoring::Row(content);w->apply=ProjectAuthoring::Button(actions,"Apply symbol",[w]{Apply(w);},160,properties->GetKBGroup());
    ProjectAuthoring::Button(actions,"Cancel",[]{Close();},120,properties->GetKBGroup());
    Filter(w);FocusEditorControl(properties->GetKBGroup(),w->search);
}
}
