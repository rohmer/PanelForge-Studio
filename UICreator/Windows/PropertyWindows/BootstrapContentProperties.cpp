#include "BootstrapContentProperties.h"
#include "../PropertyWindow.h"
#include "../../Utils/EditorControls.h"
#include "../../Utils/EditorEdit.h"
#include "../../Utils/EditorStyle.h"
#include <Serialization/ObjectSerializer.h>
#include <array>
#include <memory>
#include <string>
#include <vector>

#if LVGL_VERSION_MAJOR >= 9
namespace {
using json=nlohmann::json;
struct Field {const char* role;const char* caption;bool multiline;};
const std::array<Field,2> toast{{{"title","Title",false},{"message","Message",true}}};
const std::array<Field,3> statistic{{{"title","Title",false},{"value","Value",false},{"detail","Detail",true}}};
const std::array<Field,3> card{{{"title","Title",false},{"body","Body",true},{"action","Button text",false}}};

const json& Member(const json& object,const char* key)
{
    static const json empty=json::object();
    if(!object.is_object())return empty;
    const auto member=object.find(key);return member!=object.end()&&member->is_object()?*member:empty;
}
const json& Design(lv_obj_t* object)
{
    static const json empty=json::object();
    const auto* data=object?static_cast<const ObjectUserData*>(lv_obj_get_user_data(object)):nullptr;
    return data?Member(Member(data->objectJson,"base"),"design"):empty;
}
std::string String(const json& object,const char* key)
{
    const auto member=object.find(key);return member!=object.end()&&member->is_string()?member->get<std::string>():std::string{};
}
std::vector<lv_obj_t*> Labels(lv_obj_t* root);
lv_obj_t* ActionLabel(lv_obj_t* root);
bool LegacyShape(lv_obj_t* root,const std::string& kind)
{
    const auto labels=Labels(root);const auto children=lv_obj_get_child_count(root);
    if(kind=="statistic-card")return labels.size()==3&&children==3;
    if(labels.size()<2||children!=labels.size()+1||!ActionLabel(root))return false;
    if(kind=="card")return true;
    if(labels.size()!=2)return false;
    for(uint32_t i=0;i<children;++i){
        auto* child=lv_obj_get_child(root,i);if(!lv_obj_has_class(child,&lv_button_class))continue;
        auto* data=static_cast<const ObjectUserData*>(lv_obj_get_user_data(child));
        return data&&String(Member(data->objectJson,"base"),"bootstrapAction")=="dismiss";
    }
    return false;
}
std::string Kind(lv_obj_t* object)
{
    if(!object||lv_obj_get_class(object)!=&lv_obj_class)return {};
    const auto& design=Design(object);const auto tagged=String(design,"bootstrapContent");
    if(tagged=="toast"||tagged=="statistic-card"||tagged=="card")return tagged;
    const auto preset=String(design,"paletteIcon");
    if(preset=="bootstrap.toast")return "toast";
    if(preset=="bootstrap.statistic_card")return "statistic-card";
    if(preset=="bootstrap.card")return "card";
    if(!preset.empty())return {};
    // Older starter layouts marked only their outer template. Restrict the
    // read-only compatibility path to known recipe names and native shapes.
    const auto* data=static_cast<const ObjectUserData*>(lv_obj_get_user_data(object));if(!data)return {};
    const auto& name=data->objectName;
    if(name=="Toast"&&LegacyShape(object,"toast"))return "toast";
    if(name=="Card"&&LegacyShape(object,"card"))return "card";
    if(name=="Statistic card"&&LegacyShape(object,"statistic-card"))return "statistic-card";
    if((name=="Orders"||name=="Active users")&&LegacyShape(object,"statistic-card")){
        auto* parent=lv_obj_get_parent(object);const auto* parentData=parent?static_cast<const ObjectUserData*>(lv_obj_get_user_data(parent)):nullptr;
        if(parentData&&parentData->objectName=="Key metrics")return "statistic-card";
    }
    return {};
}
std::vector<lv_obj_t*> Labels(lv_obj_t* root)
{
    std::vector<lv_obj_t*> result;
    for(uint32_t i=0;i<lv_obj_get_child_count(root);++i){auto* child=lv_obj_get_child(root,i);if(lv_obj_has_class(child,&lv_label_class))result.push_back(child);}
    return result;
}
lv_obj_t* ActionLabel(lv_obj_t* root)
{
    for(uint32_t i=0;i<lv_obj_get_child_count(root);++i){
        auto* button=lv_obj_get_child(root,i);if(!lv_obj_has_class(button,&lv_button_class))continue;
        for(uint32_t j=0;j<lv_obj_get_child_count(button);++j){auto* child=lv_obj_get_child(button,j);if(lv_obj_has_class(child,&lv_label_class))return child;}
    }
    return nullptr;
}
lv_obj_t* Part(lv_obj_t* root,const std::string& kind,const char* role)
{
    auto labels=Labels(root);if(kind=="card")if(auto* action=ActionLabel(root))labels.push_back(action);
    for(auto* label:labels)if(String(Design(label),"bootstrapContentRole")==role)return label;
    // An annotated component can have a removed/reparented text part. Do not
    // silently retarget its field to a different label after such an edit.
    if(!String(Design(root),"bootstrapContent").empty())return nullptr;
    if(kind=="toast")for(size_t i=0;i<toast.size();++i)if(role==std::string(toast[i].role))return i<labels.size()?labels[i]:nullptr;
    if(kind=="statistic-card")for(size_t i=0;i<statistic.size();++i)if(role==std::string(statistic[i].role))return i<labels.size()?labels[i]:nullptr;
    if(kind=="card"){
        if(std::string(role)=="action")return ActionLabel(root);
        const auto direct=Labels(root);const size_t index=std::string(role)=="title"?0:1;return index<direct.size()?direct[index]:nullptr;
    }
    return nullptr;
}
void PanelMarker(lv_event_t*){}
char panelIdentity;
struct Binding {
    PropertyWindow* window;
    std::weak_ptr<void> lifetime;
    lv_obj_t *root,*target,*control;
    bool multiline;
    bool focused=false;
};
void TargetDeleted(lv_event_t* event)
{
    if(lv_event_get_target_obj(event)!=lv_event_get_current_target_obj(event))return;
    auto* binding=static_cast<Binding*>(lv_event_get_user_data(event));
    const auto* object=lv_event_get_current_target_obj(event);
    if(object==binding->root)binding->root=nullptr;
    if(object==binding->target)binding->target=nullptr;
    lv_obj_set_disabled(binding->control,true);
}
bool Inside(lv_obj_t* root,lv_obj_t* part)
{
    for(auto* parent=part;parent;parent=lv_obj_get_parent(parent))if(parent==root)return true;
    return false;
}
void Changed(lv_event_t* event)
{
    if(lv_event_get_target_obj(event)!=lv_event_get_current_target_obj(event))return;
    auto* binding=static_cast<Binding*>(lv_event_get_user_data(event));
    const auto code=lv_event_get_code(event);
    if(code==LV_EVENT_DELETE){
        if(binding->root)lv_obj_remove_event_cb_with_user_data(binding->root,TargetDeleted,binding);
        if(binding->target)lv_obj_remove_event_cb_with_user_data(binding->target,TargetDeleted,binding);
        delete binding;return;
    }
    if(code==LV_EVENT_DEFOCUSED){binding->focused=false;return;}
    if(binding->lifetime.expired()||!binding->root||!binding->target||
       binding->window->Drawing()||binding->window->GetSelectedObject()!=binding->root||!Inside(binding->root,binding->target))return;
    if(code==LV_EVENT_FOCUSED||code==LV_EVENT_CLICKED){
        if(!binding->focused){
            binding->focused=true;
            // Rebuilt inspector controls can reuse a previous field's address.
            // Start a new typing group on entry so Title and Value (or another
            // component) can never merge into the same undo transaction.
            EditorEdit::Scope boundary(binding->control,false);
        }
        return;
    }
    if(code!=LV_EVENT_VALUE_CHANGED)return;
    const std::string text=lv_textarea_get_text(binding->control);
    if(text==lv_label_get_text(binding->target))return;
    EditorEdit::Scope edit(binding->control,true);
    // Parent content fields grow their text part to fit wrapped/multiline
    // content. Persist an explicit content height so reload cannot turn the
    // previously measured single-line height into a clipping override.
    if(binding->multiline)lv_obj_set_height(binding->target,LV_SIZE_CONTENT);
    lv_label_set_text(binding->target,text.c_str());
    if(auto* data=static_cast<ObjectUserData*>(lv_obj_get_user_data(binding->target)))
        data->objectJson=Serialization::ObjectSerializer::SerializeObject(binding->target);
    lv_obj_update_layout(binding->root);
}
void AddField(PropertyWindow* window,lv_obj_t* panel,lv_obj_t* root,lv_obj_t* target,const Field& field)
{
    auto* row=lv_obj_create(panel);lv_obj_remove_style_all(row);lv_obj_set_width(row,LV_PCT(100));lv_obj_set_height(row,LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row,LV_FLEX_FLOW_COLUMN);lv_obj_set_style_pad_row(row,5,0);lv_obj_set_scrollable(row,false);
    auto* title=lv_label_create(row);lv_label_set_text(title,field.caption);
    auto* control=lv_textarea_create(row);lv_textarea_set_one_line(control,!field.multiline);
    lv_obj_set_size(control,LV_PCT(100),field.multiline?90:38);EditorStyle::Control(control);
    lv_textarea_set_placeholder_text(control,field.caption);lv_textarea_set_text(control,target?lv_label_get_text(target):"");
    lv_obj_set_disabled(control,target==nullptr);
    auto* binding=new Binding{window,window->InspectorLifetime(),root,target,control,field.multiline};
    lv_obj_add_event_cb(control,Changed,LV_EVENT_ALL,binding);
    lv_obj_add_event_cb(root,TargetDeleted,LV_EVENT_DELETE,binding);
    if(target)lv_obj_add_event_cb(target,TargetDeleted,LV_EVENT_DELETE,binding);
    BindEditorControl(window->GetKBGroup(),control);
}
}

bool BootstrapContentProperties::Supports(lv_obj_t* object){return !Kind(object).empty();}
void BootstrapContentProperties::Clear(PropertyWindow* window)
{
    auto* root=window->ObjectPropWin()->GetWindow();if(!lv_obj_get_child_count(root))return;
    auto* content=lv_obj_get_child(root,0);
    for(int32_t i=static_cast<int32_t>(lv_obj_get_child_count(content))-1;i>=0;--i){
        auto* child=lv_obj_get_child(content,i);
        for(uint32_t e=0;e<lv_obj_get_event_count(child);++e)if(lv_event_dsc_get_user_data(lv_obj_get_event_dsc(child,e))==&panelIdentity){lv_obj_delete(child);break;}
    }
}
void BootstrapContentProperties::Append(PropertyWindow* window)
{
    Clear(window);auto* root=window->GetSelectedObject();const auto kind=Kind(root);if(kind.empty())return;
    auto* content=lv_obj_get_child(window->ObjectPropWin()->GetWindow(),0);
    auto* panel=lv_obj_create(content);lv_obj_set_size(panel,LV_PCT(100),LV_SIZE_CONTENT);lv_obj_set_flex_flow(panel,LV_FLEX_FLOW_COLUMN);
    lv_obj_set_scrollable(panel,false);lv_obj_set_style_pad_all(panel,8,0);lv_obj_set_style_pad_row(panel,12,0);
    lv_obj_set_style_border_width(panel,0,0);lv_obj_set_style_bg_opa(panel,LV_OPA_TRANSP,0);
    lv_obj_add_event_cb(panel,PanelMarker,LV_EVENT_DELETE,&panelIdentity);
    auto* title=lv_label_create(panel);lv_label_set_text(title,"Content");
    auto add=[&](const auto& fields){for(const auto& field:fields)AddField(window,panel,root,Part(root,kind,field.role),field);};
    if(kind=="toast")add(toast);else if(kind=="statistic-card")add(statistic);else add(card);
    auto* hint=EditorStyle::Help(panel,"Changes appear immediately. You can also select individual content in the Hierarchy.");lv_obj_set_width(hint,LV_PCT(100));
    lv_obj_move_to_index(panel,0);
}
void BootstrapContentProperties::Annotate(lv_obj_t* root,const std::string& kind)
{
    if(kind!="toast"&&kind!="statistic-card"&&kind!="card")return;
    auto* data=static_cast<ObjectUserData*>(lv_obj_get_user_data(root));if(!data)return;
    auto labels=Labels(root);
    auto mark=[](lv_obj_t* label,const char* role){if(label)if(auto* data=static_cast<ObjectUserData*>(lv_obj_get_user_data(label)))data->objectJson["base"]["design"]["bootstrapContentRole"]=role;};
    if(kind=="toast"){for(size_t i=0;i<toast.size()&&i<labels.size();++i)mark(labels[i],toast[i].role);}
    else if(kind=="statistic-card"){for(size_t i=0;i<statistic.size()&&i<labels.size();++i)mark(labels[i],statistic[i].role);}
    else {if(!labels.empty())mark(labels[0],"title");if(labels.size()>1)mark(labels[1],"body");mark(ActionLabel(root),"action");}
    data->objectJson["base"]["design"]["bootstrapContent"]=kind;
}
#endif
