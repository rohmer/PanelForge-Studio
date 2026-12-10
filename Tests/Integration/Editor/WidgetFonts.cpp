#include "WidgetFonts.h"
#include "EditorInputTest.h"
#include "../../../UICreator/Windows/UI.h"
#include "../../../UICreator/Windows/ToolBar.h"
#include "../../../UICreator/Utils/SdlSimulator.h"
#include "../../../UICreator/Utils/EditorWindow.h"
#include <Serialization/CustomWidgets.h>
#include <Serialization/AdvancedControls.h>
#include <Serialization/LVFont.h>
#include <Serialization/Xml.h>
#include <algorithm>
#include <iostream>
#include <set>

namespace {
namespace Input=EditorInputTest;
using json=nlohmann::json;
struct AppliedFontStyle {
    lv_obj_t* object;
    lv_style_t style{};
    AppliedFontStyle(lv_obj_t* owner,const lv_font_t* font):object(owner) {
        lv_style_init(&style);lv_style_set_text_font(&style,font);lv_obj_add_style(object,&style,LV_PART_MAIN);
    }
    void Detach(){if(object&&lv_obj_is_valid(object))lv_obj_remove_style(object,&style,LV_PART_MAIN);object=nullptr;}
    ~AppliedFontStyle(){Detach();lv_style_reset(&style);}
};
void Choose(lv_obj_t* field,unsigned index,SdlSimulator& simulator) {
    Input::Require(field&&lv_obj_is_valid(field),"Widget font selection was recreated before its update");
    for(auto* parent=field;parent;parent=lv_obj_get_parent(parent))
        Input::Require(!lv_obj_is_hidden(parent),"Widget font selection has a hidden ancestor");
    // This matrix exercises every widget's font binding. Physical chooser
    // interaction is covered separately by FontPickerEditor.
    lv_dropdown_set_selected(field,index);lv_obj_send_event(field,LV_EVENT_VALUE_CHANGED,nullptr);Input::Drain(simulator);
    Input::Require(lv_dropdown_get_selected(field)==index,"The widget font selection did not update");
}
lv_obj_t* FontSelector(PropertyWindow* properties) {
    auto* field=Input::FindField(properties->ObjectPropWin()->GetWindow(),"Font",&lv_dropdown_class);
    Input::Require(field,"Selected widget has no Font property");return field;
}
void CaptionFonts(lv_obj_t* object,const lv_font_t* font,const std::string& type) {
    if(lv_obj_has_class(object,&lv_label_class))
        Input::Require(lv_obj_get_style_text_font(object,LV_PART_MAIN)==font,type+": rendered label does not follow the selected font");
    if(lv_obj_has_class(object,&lv_textarea_class))
        Input::Require(lv_obj_get_style_text_font(lv_textarea_get_label(object),LV_PART_MAIN)==font,type+": entry text does not follow the selected font");
    for(uint32_t index=0;index<lv_obj_get_child_count(object);++index)CaptionFonts(lv_obj_get_child(object,index),font,type);
}
bool ThemeSuppliesFont(lv_obj_t* object,const lv_font_t* font) {
    for(uint32_t index=0;index<object->style_cnt;++index) {
        const auto& entry=object->styles[index];lv_style_value_t value{};
        if(!entry.is_theme||entry.is_disabled||entry.is_trans||entry.selector!=LV_PART_MAIN)continue;
        if(lv_style_get_prop(entry.style,LV_STYLE_TEXT_FONT,&value)==LV_STYLE_RES_FOUND&&value.ptr==font)return true;
    }
    return false;
}
void PopupFonts(lv_obj_t* object,const lv_font_t* font) {
    auto* state=ui_adv_state(object);Input::Require(state,"Date picker state is missing");
    const auto interactive=state->interactive;ui_adv_set_interactive(object,true);ui_adv_date_open(object);
    auto* popup=Serialization::AdvancedControls::Part(object,"Popup");auto* calendar=Serialization::AdvancedControls::Part(object,"Calendar");
    Input::Require(popup&&calendar,"Date picker font test did not open its popup");
    Input::Require(lv_obj_get_style_text_font(popup,LV_PART_MAIN)==font,"Date picker popup did not inherit its owner's font");
    Input::Require(lv_obj_get_style_text_font(calendar,LV_PART_MAIN)==font,"Date picker calendar did not inherit its owner's font");
    Input::Require(lv_obj_get_style_text_font(lv_calendar_get_btnmatrix(calendar),LV_PART_ITEMS)==font,"Date picker day grid did not inherit its owner's font");
    CaptionFonts(calendar,font,"date picker popup");
    lv_style_value_t previous{};const bool local=lv_obj_get_local_style_prop(object,LV_STYLE_TEXT_FONT,&previous,LV_PART_MAIN)==LV_STYLE_RES_FOUND;
    lv_obj_set_style_text_font(object,LV_FONT_DEFAULT,LV_PART_MAIN);
    Input::Require(lv_obj_get_style_text_font(popup,LV_PART_MAIN)==LV_FONT_DEFAULT,"Open date picker popup did not immediately follow an owner font change");
    CaptionFonts(calendar,LV_FONT_DEFAULT,"open date picker popup");
    if(local)lv_obj_set_style_text_font(object,static_cast<const lv_font_t*>(previous.ptr),LV_PART_MAIN);
    else lv_obj_remove_local_style_prop(object,LV_STYLE_TEXT_FONT,LV_PART_MAIN);
    Input::Require(lv_obj_get_style_text_font(popup,LV_PART_MAIN)==font,"Open date picker popup did not restore its inherited font");
    ui_adv_date_close(object);ui_adv_set_interactive(object,interactive);
}
void TimePopupFonts(lv_obj_t* object,const lv_font_t* font) {
    auto* display=Serialization::AdvancedControls::Part(object,"Display");
    Input::Require(display&&lv_obj_has_class(display,&lv_label_class),"Compact time picker display is missing");
    Input::Require(lv_obj_get_style_text_font(display,LV_PART_MAIN)==font,"Compact time picker display does not inherit its owner font");
    Input::Require(!Serialization::AdvancedControls::Part(object,"Hours")&&!Serialization::AdvancedControls::Part(object,"Popup"),"A closed time picker allocated popup wheels");
    ui_adv_set_interactive(object,true);Input::Require(ui_adv_time_open(object),"Time picker font test did not open its popup");
    auto* popup=Serialization::AdvancedControls::Part(object,"Popup");auto* hours=Serialization::AdvancedControls::Part(object,"Hours");
    Input::Require(popup&&hours,"Time picker font test did not create popup wheels");
    Input::Require(lv_obj_get_style_text_font(popup,LV_PART_MAIN)==font&&lv_obj_get_style_text_font(hours,LV_PART_MAIN)==font&&
        lv_obj_get_style_text_font(hours,LV_PART_SELECTED)==font,"The detached time picker popup did not inherit its owner font");
    CaptionFonts(popup,font,"time picker popup");
    lv_style_value_t previous{};const bool local=lv_obj_get_local_style_prop(object,LV_STYLE_TEXT_FONT,&previous,LV_PART_MAIN)==LV_STYLE_RES_FOUND;
    lv_obj_set_style_text_font(object,LV_FONT_DEFAULT,LV_PART_MAIN);
    Input::Require(lv_obj_get_style_text_font(display,LV_PART_MAIN)==LV_FONT_DEFAULT&&lv_obj_get_style_text_font(popup,LV_PART_MAIN)==LV_FONT_DEFAULT,
        "An open time picker did not immediately follow an owner font change");
    CaptionFonts(popup,LV_FONT_DEFAULT,"open time picker popup");
    if(local)lv_obj_set_style_text_font(object,static_cast<const lv_font_t*>(previous.ptr),LV_PART_MAIN);
    else lv_obj_remove_local_style_prop(object,LV_STYLE_TEXT_FONT,LV_PART_MAIN);
    Input::Require(lv_obj_get_style_text_font(display,LV_PART_MAIN)==font&&lv_obj_get_style_text_font(popup,LV_PART_MAIN)==font,
        "An open time picker did not restore its inherited font");
    ui_adv_time_close(object);ui_adv_set_interactive(object,false);
    Input::Require(!Serialization::AdvancedControls::Part(object,"Popup")&&!Serialization::AdvancedControls::Part(object,"Hours"),"Closing the time picker font preview retained popup resources");
}
json Fixture(const std::string& type,const json& screenFont,const json& overrideFont) {
    auto* object=Serialization::ObjectSerializer::Create(type);
    Input::Require(object!=nullptr,"Could not create font test widget: "+type);
    auto record=Serialization::ObjectSerializer::SerializeObject(object);lv_obj_delete(object);
    record["oid"]=0;record["par"]=-1;record["base"]["name"]="Font test "+type;
    record["base"]["coords"]={{"x",10},{"y",10},{"width",320},{"height",180}};
    return {{"formatVersion",2},{"canvas",{{"width",480},{"height",320},{"base",{{"nativeStyles",json::array({{{"selector",0},{"values",{{"text_font",screenFont}}}}})}}}}},
        {"fonts",json::array({{{"id","screen_font"},{"name","Screen typography"},{"font",screenFont}},{{"id","widget_font"},{"name","Widget typography"},{"font",overrideFont}}})},
        {"variables",json::array()},{"obj",json::array({record})}};
}
}

void CheckWidgetFonts(UI& editor,SdlSimulator& simulator) {
    using namespace Serialization;
    auto screenFont=LVFont::ToJSON(*LV_FONT_DEFAULT),overrideFont=screenFont;
    screenFont["lineHeight"]=(LV_FONT_DEFAULT)->line_height+1;
    overrideFont["lineHeight"]=(LV_FONT_DEFAULT)->line_height+3;
    PropertyWindow* properties=nullptr;
    const std::set<std::string> captions={"button","label","textarea","numericTextBox","textBox","layerView","radioGroup","checkboxButton","labeledCheckbox","datePicker","menu","clock","timePicker","advancedSlider","weeklySchedule","telemetryCard","liveTrend","alarmList","countdownTimer","searchableList","colorPicker","richText"};
    unsigned tested=0;
    for(const auto& type:ObjectSerializer::SupportedTypes()) {
        // Advanced Keyboard is authored at project level. Its script fonts are
        // managed by the canonical keyboard dependency rather than a proxy.
        if(type=="advancedKeyboard")continue;
        std::cout<<"Widget fonts: "<<type<<std::endl;
        editor.ApplyDocument(Fixture(type,screenFont,overrideFont));editor.SelectObjectIds({0});Input::Drain(simulator);
        if(!properties) {
            auto* frame=Input::WindowFromTitle("Properties");Input::Require(frame,"Properties window is missing");
            auto* x=Input::FindField(frame,"X");Input::Require(x,"Coordinate property is missing");
            properties=static_cast<sPropChange*>(lv_obj_get_user_data(x))->pw;
        }
        auto* object=properties->GetSelectedObject();Input::Require(object&&ObjectSerializer::TypeName(object)==type,"Font test selected the wrong widget: "+type);
        EditorWindow::Show(properties->GetWindow());lv_obj_move_foreground(properties->GetWindow());
        auto* dropdown=FontSelector(properties);
        Input::Require(lv_dropdown_get_option_index(dropdown,"Default / theme font")==0,"Font selector does not expose a default choice: "+type);
        Input::Require(lv_dropdown_get_selected(dropdown)==0&&FontLibrary::Selection(object).empty(),"New widget invented a per-widget font override: "+type);
        const auto* inherited=properties->Fonts().Get("screen_font");
        const auto* baseline=lv_obj_get_style_text_font(object,LV_PART_MAIN);
        // LVGL's native keyboard applies the screen theme style directly.
        // Its themed font is a valid default, rather than an authored override.
        Input::Require(baseline==inherited||ThemeSuppliesFont(object,baseline),"Widget does not inherit its screen/theme font: "+type);
        if(captions.count(type))CaptionFonts(object,baseline,type);
        if(type=="datePicker")PopupFonts(object,baseline);
        if(type=="timePicker")TimePopupFonts(object,baseline);
        const bool items=type=="table"||type=="scale"||type=="keyboard"||type=="buttonMatrix";
        if(items)Input::Require(lv_obj_get_style_text_font(object,LV_PART_ITEMS)==baseline,"Widget ITEMS font does not inherit: "+type);
        const auto overrideIndex=lv_dropdown_get_option_index(dropdown,"Widget typography");
        Input::Require(overrideIndex>0,"Project font is missing from properties: "+type);
        std::cout<<"  choose override"<<std::endl;Choose(dropdown,unsigned(overrideIndex),simulator);Input::Drain(simulator);
        const auto* selected=properties->Fonts().Get("widget_font");
        Input::Require(FontLibrary::Selection(object)=="widget_font"&&lv_obj_get_style_text_font(object,LV_PART_MAIN)==selected,"Font property did not apply its override: "+type);
        if(captions.count(type))CaptionFonts(object,selected,type);
        if(items)Input::Require(lv_obj_get_style_text_font(object,LV_PART_ITEMS)==selected,"Widget ITEMS did not use the font override: "+type);
        if(type=="datePicker")PopupFonts(object,selected);
        if(type=="timePicker")TimePopupFonts(object,selected);
        const auto authored=editor.ProjectDocument();
        Input::Require(authored.at("obj")[0].at("base").at("fontId")=="widget_font","Selected font ID was not saved: "+type);
        const auto bytes=Protobuf::Encode(EntityKind::Project,"project",authored);
        Input::Require(Protobuf::Decode(bytes).data==authored,"Font selection was lost in Protobuf: "+type);
        Input::Require(Xml::Decode(Xml::Encode(EntityKind::Project,"project",authored)).data==authored,"Font selection was lost in XML: "+type);
        editor.ApplyDocument(json::parse(authored.dump()));editor.SelectObjectIds({0});Input::Drain(simulator);object=properties->GetSelectedObject();
        EditorWindow::Show(properties->GetWindow());lv_obj_move_foreground(properties->GetWindow());
        dropdown=FontSelector(properties);
        Input::Require(FontLibrary::Selection(object)=="widget_font"&&lv_dropdown_get_selected(dropdown)>0,"Reload discarded an explicit widget font: "+type);
        if(captions.count(type))CaptionFonts(object,properties->Fonts().Get("widget_font"),type);
        if(type=="datePicker")PopupFonts(object,properties->Fonts().Get("widget_font"));
        if(type=="timePicker")TimePopupFonts(object,properties->Fonts().Get("widget_font"));
        std::cout<<"  choose default after reload"<<std::endl;Choose(dropdown,0,simulator);Input::Drain(simulator);
        Input::Require(FontLibrary::Selection(object).empty()&&lv_obj_get_style_text_font(object,LV_PART_MAIN)==baseline,"Default did not restore screen/theme font inheritance: "+type);
        if(captions.count(type))CaptionFonts(object,baseline,type);
        if(items)Input::Require(lv_obj_get_style_text_font(object,LV_PART_ITEMS)==baseline,"Widget ITEMS did not restore the default font: "+type);
        if(type=="datePicker")PopupFonts(object,baseline);
        if(type=="timePicker")TimePopupFonts(object,baseline);
        if(type=="button") {
            const auto reset=editor.ProjectDocument();
            Input::Require(editor.Undo(),"Widget font reset cannot be undone");Input::Drain(simulator);object=properties->GetSelectedObject();
            Input::Require(FontLibrary::Selection(object)=="widget_font","Font reset Undo lost the previous override");
            CaptionFonts(object,properties->Fonts().Get("widget_font"),type);
            Input::Require(editor.Redo(),"Widget font reset cannot be redone");Input::Drain(simulator);
            Input::Require(editor.ProjectDocument()==reset,"Font reset Redo changed authored data");
        }
        ++tested;
    }
    // An applied/shared style supplies the widget's baseline. Default must
    // restore that baseline without mutating the shared style or state fonts.
    editor.ApplyDocument(Fixture("label",screenFont,overrideFont));editor.SelectObjectIds({0});Input::Drain(simulator);
    auto* object=properties->GetSelectedObject();AppliedFontStyle shared(object,properties->Fonts().Get("widget_font"));
    properties->SetSelectedObject(object);Input::Drain(simulator);auto* dropdown=FontSelector(properties);
    Input::Require(lv_dropdown_get_option_index(dropdown,"Default / applied style font")==0&&lv_dropdown_get_selected(dropdown)==0,"Applied style font was presented as a per-widget override");
    Choose(dropdown,1,simulator);Input::Drain(simulator);
    Choose(dropdown,0,simulator);Input::Drain(simulator);
    Input::Require(lv_obj_get_style_text_font(object,LV_PART_MAIN)==properties->Fonts().Get("widget_font"),"Default did not restore the applied shared-style font");
    lv_style_value_t value{};Input::Require(lv_style_get_prop(&shared.style,LV_STYLE_TEXT_FONT,&value)==LV_STYLE_RES_FOUND&&value.ptr==properties->Fonts().Get("widget_font"),"Font selection mutated a shared style");
    shared.Detach();
    const auto* inherited=properties->Fonts().Get("screen_font");const auto* custom=properties->Fonts().Get("widget_font");
    lv_obj_set_style_text_font(object,custom,LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_font(object,custom,LV_PART_MAIN);properties->SetSelectedObject(object);Input::Drain(simulator);dropdown=FontSelector(properties);
    Input::Require(std::string(lv_dropdown_get_options(dropdown)).find("Custom style font")!=std::string::npos&&lv_dropdown_get_selected(dropdown)>0,"An explicit non-catalog style override was mislabeled as inherited");
    Choose(dropdown,0,simulator);Input::Drain(simulator);
    Input::Require(lv_obj_get_style_text_font(object,LV_PART_MAIN)==inherited,"Default did not restore inheritance after an explicit style-font override");
    Input::Require(lv_obj_get_local_style_prop(object,LV_STYLE_TEXT_FONT,&value,LV_PART_MAIN|LV_STATE_PRESSED)==LV_STYLE_RES_FOUND&&value.ptr==custom,"Default selection removed a separate state font");

    // Span fonts are resources held by Spangroup, rather than child object
    // styles. Editing a project font must rebind those resources while keeping
    // inherited and explicitly sized spans independent.
    auto richFixture=Fixture("richText",screenFont,overrideFont);
    richFixture["obj"][0]["richText"]["spans"]=json::array({
        {{"text","Custom "},{"color",0xff287ddau},{"size",0},{"underline",true},{"font",{{"projectFont","widget_font"}}}},
        {{"text","Inherited "},{"color",0xffeaf3efu},{"size",0},{"underline",false},{"font",nullptr}},
        {{"text","Sized"},{"color",0xff78d9b0u},{"size",24},{"underline",false},{"font",nullptr}}
    });
    editor.ApplyDocument(richFixture);editor.SelectObjectIds({0});Input::Drain(simulator);
    object=properties->GetSelectedObject();ui_control_span_t span{};
    const auto* previousSpanFont=properties->Fonts().Get("widget_font");
    Input::Require(ui_control_rich_get_span(object,0,&span)&&span.font==previousSpanFont,"Rich Text did not resolve its initial project span font");
    auto updatedFont=overrideFont;updatedFont["lineHeight"]=overrideFont.at("lineHeight").get<int>()+2;
    properties->Fonts().Update("widget_font","Updated typography",updatedFont,json::object(),object);
    Input::Drain(simulator);
    const auto* updatedSpanFont=properties->Fonts().Get("widget_font");
    Input::Require(updatedSpanFont!=previousSpanFont&&ui_control_rich_get_span(object,0,&span)&&span.font==updatedSpanFont&&span.underline,
        "Editing a project font did not refresh its Rich Text span resource");
    Input::Require(ui_control_rich_get_span(object,1,&span)&&span.font==lv_obj_get_style_text_font(object,LV_PART_MAIN),
        "Editing a project span font replaced an inherited Rich Text font");
    Input::Require(ui_control_rich_get_span(object,2,&span)&&span.font==ui_control_font(24),
        "Editing a project span font replaced a built-in Rich Text size");
    properties->Fonts().Rebind(object);
    Input::Require(ControlWidgets::Set(object,"text","Custom Inherited Sized")&&ui_control_rich_count(object)==3,
        "Refreshing an unchanged text binding flattened Rich Text span styles");
    const auto richSaved=editor.ProjectDocument();
    Input::Require(richSaved.at("obj")[0].at("richText").at("spans")[0].at("font")==json{{"projectFont","widget_font"}},
        "Editing a project font lost the stable Rich Text span font reference");
    Input::Require(Protobuf::Decode(Protobuf::Encode(EntityKind::Project,"project",richSaved)).data==richSaved&&
        Xml::Decode(Xml::Encode(EntityKind::Project,"project",richSaved)).data==richSaved,"Rich Text font updates changed during Protobuf/XML persistence");
    editor.ApplyDocument(richSaved);editor.SelectObjectIds({0});Input::Drain(simulator);object=properties->GetSelectedObject();
    Input::Require(ui_control_rich_get_span(object,0,&span)&&span.font==properties->Fonts().Get("widget_font"),
        "Reload discarded an updated Rich Text project span font");
    std::cout<<"PASS: "<<tested<<" widget Font properties, inherited defaults, rendered parts, overrides/reset and JSON/Protobuf/XML persistence\n";
}
