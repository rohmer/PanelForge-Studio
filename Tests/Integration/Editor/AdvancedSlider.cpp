#include "AdvancedSlider.h"
#include "EditorInputTest.h"
#include "NativeProjectDialogTest.h"
#include "../../../UICreator/Windows/UI.h"
#include "../../../UICreator/Utils/EditorWindow.h"
#include "../../../UICreator/Utils/EditorEdit.h"
#include "../../../UICreator/Utils/SdlSimulator.h"
#include "../../../UICreator/Utils/ObjectIcons.h"
#include <Serialization/AdvancedControls.h>
#include <Serialization/Protobuf.h>
#include <Serialization/Xml.h>
#include <cmath>
#include <iostream>

namespace {
namespace Input=EditorInputTest;
PropertyWindow* Properties(){
    auto* frame=Input::WindowFromTitle("Simulator [Size:480x320]");Input::Require(frame,"Advanced Slider canvas is missing");
    auto* surface=lv_obj_get_child(EditorWindow::Content(frame),0);auto* object=lv_obj_get_child(surface,0);
    auto* data=static_cast<ObjectUserData*>(lv_obj_get_user_data(object));Input::Require(data&&data->toolTray,"Advanced Slider metadata is missing");return data->toolTray->GetPropertyWindow();
}
lv_obj_t* Object(){return Properties()->GetObjectTree()->GetObjects().at(0);}
json Settings(UI& editor){return editor.ProjectDocument().at("obj").at(0).at("advancedSlider");}
std::string Display(lv_obj_t* object){auto* value=Serialization::AdvancedControls::Part(object,"Value");Input::Require(value&&lv_obj_has_class(value,&lv_label_class),"Advanced Slider value label is missing");return lv_label_get_text(value);}
void Type(const char* caption,const char* text,SdlSimulator& simulator){
    auto* field=Input::FindField(Properties()->ObjectPropWin()->GetWindow(),caption);Input::Require(field,std::string("Advanced Slider property is missing: ")+caption);
    Input::Replace(field,text,simulator);Input::Key(SDLK_RETURN,SDL_SCANCODE_RETURN,simulator);Input::Drain(simulator);
}
lv_obj_t* Checkbox(lv_obj_t* object,const char* caption){
    if(lv_obj_has_class(object,&lv_checkbox_class)&&std::string(lv_checkbox_get_text(object))==caption)return object;
    for(uint32_t i=0;i<lv_obj_get_child_count(object);++i)if(auto* found=Checkbox(lv_obj_get_child(object,i),caption))return found;return nullptr;
}
void Toggle(const char* caption,SdlSimulator& simulator){auto* field=Checkbox(Properties()->ObjectPropWin()->GetWindow(),caption);Input::Require(field,std::string("Advanced Slider option is missing: ")+caption);Input::Click(field,simulator);Input::Drain(simulator);}
void Centered(lv_obj_t* object){
    lv_obj_update_layout(object);auto* value=Serialization::AdvancedControls::Part(object,"Value");auto* slider=Serialization::AdvancedControls::Part(object,"Slider");
    Input::Require(value&&slider,"Advanced Slider parts are missing");lv_area_t label{},track{};lv_obj_get_coords(value,&label);lv_obj_get_coords(slider,&track);
    Input::Require(std::abs((label.x1+label.x2)-(track.x1+track.x2))<=2&&label.y2<track.y1,"The value label is not centered above its slider");
}
void Capture(SdlSimulator& simulator,const std::filesystem::path& path){
    Input::Drain(simulator);auto* renderer=static_cast<SDL_Renderer*>(lv_sdl_window_get_renderer(lv_display_get_default()));auto* frame=SDL_RenderReadPixels(renderer,nullptr);Input::Require(frame,"Cannot capture Advanced Slider");const bool saved=SDL_SaveBMP(frame,path.u8string().c_str());SDL_DestroySurface(frame);Input::Require(saved,"Cannot save Advanced Slider preview");
}
void RuntimeDrag(UI& editor,lv_obj_t* slider,SdlSimulator& simulator){
    auto* image=editor.RunImage();Input::Require(image&&slider,"F6 slider image or track is missing");lv_obj_update_layout(slider);lv_obj_update_layout(image);lv_area_t track{},area{};lv_obj_get_coords(slider,&track);lv_obj_get_coords(image,&area);
    const auto window=SDL_GetWindowID(lv_sdl_window_get_window(lv_display_get_default()));
    struct PointerPoint {float x,y;};
    const auto point=[&](float fraction){const float x=track.x1+fraction*(track.x2-track.x1);const float y=(track.y1+track.y2)/2.0f;return PointerPoint{area.x1+x*lv_obj_get_width(image)/480.0f,area.y1+y*lv_obj_get_height(image)/320.0f};};
    auto position=point(.2f);SDL_Event motion{};motion.type=SDL_EVENT_MOUSE_MOTION;motion.motion.windowID=window;motion.motion.x=position.x;motion.motion.y=position.y;SDL_PushEvent(&motion);
    SDL_Event button{};button.type=SDL_EVENT_MOUSE_BUTTON_DOWN;button.button.windowID=window;button.button.button=SDL_BUTTON_LEFT;button.button.down=true;button.button.x=position.x;button.button.y=position.y;SDL_PushEvent(&button);Input::Drain(simulator);
    for(float fraction:{.35f,.5f,.65f}){position=point(fraction);motion.motion.x=position.x;motion.motion.y=position.y;SDL_PushEvent(&motion);Input::Drain(simulator);}
    button.type=SDL_EVENT_MOUSE_BUTTON_UP;button.button.down=false;button.button.x=position.x;button.button.y=position.y;SDL_PushEvent(&button);Input::Drain(simulator);
}
void Choose(const char* caption,const char* option,SdlSimulator& simulator){
    auto* field=Input::FindField(Properties()->ObjectPropWin()->GetWindow(),caption,&lv_dropdown_class);Input::Require(field,std::string("Advanced Slider choice is missing: ")+caption);
    const int index=lv_dropdown_get_option_index(field,option);Input::Require(index>=0,std::string("Advanced Slider choice is missing: ")+option);
    lv_dropdown_set_selected(field,index);lv_obj_send_event(field,LV_EVENT_VALUE_CHANGED,nullptr);Input::Drain(simulator);
}
void FloatModes(UI& editor,SdlSimulator& simulator,const std::filesystem::path& outputDirectory){
    auto document=editor.ProjectDocument();document["variables"]=json::array();
    document["obj"][0]["advancedSlider"]={{"min",0},{"max",10},{"tick",1},{"value",5},{"disabled",false},{"showTicks",true}};
    const int oid=document.at("obj")[0].at("oid");editor.ApplyDocument(document);editor.SelectObjectIds({oid});Input::Drain(simulator);
    Input::Require(!Input::FindField(Properties()->ObjectPropWin()->GetWindow(),"Decimal places",&lv_dropdown_class),"Integer sliders show a decimal precision setting");
    const auto original=editor.ProjectDocument();Choose("Value type","Float",simulator);const auto floating=editor.ProjectDocument();
    Input::Require(Settings(editor).at("numberType")=="float"&&Settings(editor).at("decimalPlaces")==2&&Display(Object())=="5.00","Float mode did not show a fixed-precision value");
    Input::Require(editor.Undo(),"Changing numeric mode cannot be undone");Input::Drain(simulator);Input::Require(editor.ProjectDocument()==original&&Display(Object())=="5","Numeric mode did not undo in one edit");
    Input::Require(editor.Redo(),"Changing numeric mode cannot be redone");Input::Drain(simulator);Input::Require(editor.ProjectDocument()==floating&&Display(Object())=="5.00","Numeric mode redo lost its precision or value");
    Type("Minimum","-1.5",simulator);Type("Maximum","2.35",simulator);Type("Tick value",".1",simulator);Type("Value",".34",simulator);
    Input::Require(std::abs(Settings(editor).at("min").get<double>()+1.5)<1e-9&&std::abs(Settings(editor).at("tick").get<double>()-.1)<1e-9&&Display(Object())=="0.30","Decimal fields did not preserve values and snap a 0.1 tick");
    Choose("Decimal places","3",simulator);Input::Require(Display(Object())=="0.300","Decimal precision did not update the centered readout");
    Type("Tick value","0.25",simulator);Type("Value","1.375",simulator);Input::Require(Display(Object())=="1.500","Fractional ties did not snap upward to the nearest tick");
    Type("Value","2.35",simulator);Input::Require(Display(Object())=="2.350","A float maximum endpoint between ticks was rejected");Choose("Decimal places","2",simulator);
    Input::Require(Display(Object())=="2.35"&&Settings(editor).at("decimalPlaces")==2,"Reducing precision lost a representable value");
    const auto valid=Settings(editor);Type("Maximum","-1.5",simulator);Input::Require(Settings(editor)==valid,"An invalid decimal range partially mutated the control");Type("Maximum","2.35",simulator);
    Type("Tick value","0",simulator);Input::Require(Settings(editor)==valid,"A zero decimal tick mutated the control");Type("Tick value","0.25",simulator);
    auto* maximum=Input::FindField(Properties()->ObjectPropWin()->GetWindow(),"Maximum");Input::Replace(maximum,"3.35",simulator);Input::Require(Settings(editor).at("max")==2.35,"A decimal range draft was committed before Enter or defocus");
    const auto path=std::filesystem::absolute(outputDirectory/"advanced-slider-float-draft.json");NativeProjectDialogTest::Picker picker;picker.Select(path);editor.MenuAction("save-as");picker.Check();
    Input::Require(Settings(editor).at("max")==3.35,"Saving did not commit a decimal range draft");Type("Maximum","2.35",simulator);Type("Value","2.35",simulator);
    const json binding={{"screen",0},{"oid",oid},{"property","/advancedSlider/value"},{"direction","two-way"}};
    const json variable={{"name","floatLevel"},{"dataType",3},{"default",2.35},{"history",4},{"code",{{"cType","double"}}},{"bindings",json::array({binding})}};
    document=editor.ProjectDocument();document["variables"]=json::array({json{{"var",variable}}});editor.ApplyDocument(document);editor.SelectObjectIds({oid});Input::Drain(simulator);
    const auto savedPath=std::filesystem::absolute(outputDirectory/"advanced-slider-float.json");picker.Select(savedPath);editor.MenuAction("save-as");picker.Check();const auto saved=editor.ProjectDocument();
    editor.MenuAction("new");picker.Select(savedPath);editor.MenuAction("open");picker.Check();Input::Drain(simulator);editor.SelectObjectIds({oid});Input::Drain(simulator);
    Input::Require(editor.ProjectDocument()==saved&&Settings(editor).at("numberType")=="float"&&Display(Object())=="2.35","Save/open lost decimal settings or precision");
    const auto bytes=Serialization::Protobuf::Encode(Serialization::EntityKind::Project,"project",saved);Input::Require(Serialization::Protobuf::Decode(bytes).data==saved,"Float slider protobuf roundtrip changed its values");
#if LVSERIAL_USE_XML
    Input::Require(Serialization::Xml::Decode(Serialization::Xml::Encode(Serialization::EntityKind::Project,"project",saved)).data==saved,"Float slider XML roundtrip changed its values");
#endif
    Capture(simulator,outputDirectory/"advanced-slider-float-editor.bmp");Input::Require(editor.HandleShortcut(SDLK_F6,false)&&editor.Running(),"F6 did not start a Float slider");Input::Drain(simulator);
    auto* live=lvgl_runtime_object(editor.RunRuntime(),0,oid);Input::Require(live&&ui_adv_slider_is_float(live),"F6 lost Float mode");Centered(live);RuntimeDrag(editor,Serialization::AdvancedControls::Part(live,"Slider"),simulator);
    const double actual=ui_adv_slider_get_value(live);lvgl_runtime_value_t bound{};Input::Require(lvgl_runtime_get_variable(editor.RunRuntime(),"floatLevel",&bound)&&bound.type==LVGL_RUNTIME_FLOAT&&std::abs(bound.real_value-actual)<1e-9,"Float dragging did not preserve its bound fractional value");
    lvgl_runtime_value_t next{};next.type=LVGL_RUNTIME_FLOAT;next.real_value=.5;Input::Require(lvgl_runtime_set_variable(editor.RunRuntime(),"floatLevel",&next)&&Display(live)=="0.50","A floating application value did not reach the formatted readout");
    next.real_value=.6;Input::Require(!lvgl_runtime_set_variable(editor.RunRuntime(),"floatLevel",&next)&&std::abs(ui_adv_slider_get_value(live)-.5)<1e-9,"An off-tick float changed the widget");
    Capture(simulator,outputDirectory/"advanced-slider-float-runtime.bmp");editor.MenuAction("run-stop");Input::Drain(simulator);Input::Require(editor.ProjectDocument()==saved,"Float simulation changed authored settings");
    document=editor.ProjectDocument();document["variables"]=json::array();editor.ApplyDocument(document);editor.SelectObjectIds({oid});Input::Drain(simulator);const auto beforeInteger=editor.ProjectDocument();Choose("Value type","Integer",simulator);const auto integer=editor.ProjectDocument();
    Input::Require(Settings(editor).at("numberType")=="integer"&&Settings(editor).at("decimalPlaces")==0&&Settings(editor).at("min")==-2&&Settings(editor).at("max")==2&&Settings(editor).at("tick")==1&&Display(Object())=="2","Switching to Integer did not round its range, tick and value consistently");
    Input::Require(!Input::FindField(Properties()->ObjectPropWin()->GetWindow(),"Decimal places",&lv_dropdown_class),"Integer mode retained decimal controls");
    Input::Require(editor.Undo(),"Float-to-Integer mode cannot be undone");Input::Drain(simulator);Input::Require(editor.ProjectDocument()==beforeInteger&&Display(Object())=="2.35","Mode Undo lost the fractional value");
    Input::Require(editor.Redo(),"Float-to-Integer mode cannot be redone");Input::Drain(simulator);Input::Require(editor.ProjectDocument()==integer&&Display(Object())=="2","Mode Redo lost the integer value");
    document=editor.ProjectDocument();document["obj"][0]["advancedSlider"]={{"min",0},{"max",INT32_MAX},{"tick",1},{"value",1}};editor.ApplyDocument(document);editor.SelectObjectIds({oid});Input::Drain(simulator);Choose("Value type","Float",simulator);
    Input::Require(Settings(editor).at("numberType")=="float"&&Settings(editor).at("decimalPlaces")==0&&Settings(editor).at("max")==INT32_MAX&&Display(Object())=="1","Converting a wide integer range did not choose a safe Float precision");
}
}

void CheckAdvancedSliderEditor(UI& editor,SdlSimulator& simulator,const std::filesystem::path& outputDirectory){
    std::filesystem::create_directories(outputDirectory);
    editor.ApplyDocument({{"formatVersion",2},{"canvas",{{"width",480},{"height",320}}},{"obj",json::array()},{"variables",json::array()}});
    auto* tray=Input::WindowFromTitle("Tool Tray");Input::Require(tray,"Advanced Slider palette is missing");auto* palette=EditorWindow::Content(tray);auto* tab=Input::FindLabel(palette,"Advanced\nWidgets");Input::Require(tab,"Advanced Widgets tab is missing");lv_obj_send_event(lv_obj_get_parent(tab),LV_EVENT_CLICKED,nullptr);
    auto* caption=Input::FindLabel(palette,"Advanced Slider");Input::Require(caption,"Advanced Slider palette entry is missing");Input::Click(Input::ParentButton(caption),simulator);Input::Drain(simulator);
    auto document=editor.ProjectDocument();Input::Require(document.at("obj").size()==1&&document.at("obj")[0].contains("advancedSlider"),"Advanced Slider palette created the wrong widget");const int oid=document.at("obj")[0].at("oid");
    Input::Require(ObjectIcons::ForObject(Object())==ObjectIcons::Widget(44),"Advanced Slider hierarchy and palette icons differ");
    Input::Require(Settings(editor).at("min")==0&&Settings(editor).at("max")==100&&Settings(editor).at("tick")==1&&Settings(editor).at("value")==50&&Display(Object())=="50","Advanced Slider defaults are incorrect");
    Input::Require(Properties()->GetObjectTree()->GetObjects().size()==1,"Managed slider parts leaked into the hierarchy");
    const auto* font=lv_obj_get_style_text_font(Object(),LV_PART_MAIN);for(const auto* part:{"Value","Minimum","Maximum"})Input::Require(lv_obj_get_style_text_font(Serialization::AdvancedControls::Part(Object(),part),LV_PART_MAIN)==font,"Advanced Slider captions do not inherit the current font");Centered(Object());
    Input::Require(Input::FindField(Properties()->ObjectPropWin()->GetWindow(),"Font",&lv_dropdown_class),"Advanced Slider has no font picker");
    const auto beforeClick=editor.ProjectDocument();Input::Click(Serialization::AdvancedControls::Part(Object(),"Slider"),simulator);Input::Require(editor.ProjectDocument()==beforeClick,"A design-mode click changed the slider value");
    auto* maximum=Input::FindField(Properties()->ObjectPropWin()->GetWindow(),"Maximum");Input::Require(maximum,"Maximum is not editable");
    Input::Replace(maximum,"1",simulator);Input::Require(Settings(editor).at("max")==100&&Settings(editor).at("value")==50,"An incomplete range prefix clamped the saved value");
    Input::Text("0",simulator);Input::Drain(simulator);Input::Require(Settings(editor).at("max")==100&&Settings(editor).at("value")==50,"An intermediate two-digit range clamped the saved value");
    Input::Text("0",simulator);Input::Key(SDLK_RETURN,SDL_SCANCODE_RETURN,simulator);Input::Drain(simulator);Input::Require(Settings(editor).at("max")==100&&Settings(editor).at("value")==50,"Committing a range reset the original in-range value");
    Type("Minimum","-20",simulator);Type("Maximum","83",simulator);Type("Tick value","7",simulator);Type("Value","33",simulator);
    Input::Require(Settings(editor).at("value")==36&&Display(Object())=="36","Typed value did not snap to the nearest tick");
    Type("Value","83",simulator);Input::Require(Settings(editor).at("value")==83&&Display(Object())=="83","The maximum endpoint is not selectable between ticks");
    const auto valid=Settings(editor);Type("Maximum","-30",simulator);Input::Require(Settings(editor)==valid,"An invalid range partially changed the slider");Type("Maximum","83",simulator);Type("Tick value","0",simulator);Input::Require(Settings(editor)==valid,"A zero tick changed the slider");Type("Tick value","7",simulator);
    maximum=Input::FindField(Properties()->ObjectPropWin()->GetWindow(),"Maximum");Input::Replace(maximum,"100",simulator);Input::Require(Settings(editor).at("max")==83,"A range draft was applied before it was committed");
    editor.MenuAction("select-screen");editor.SelectObjectIds({oid});Input::Drain(simulator);Input::Require(Settings(editor).at("max")==100&&Settings(editor).at("value")==85,"Changing selection lost the range draft or applied its numeric prefixes");Type("Maximum","83",simulator);
    const auto beforeTicks=editor.ProjectDocument();Toggle("Show tick marks",simulator);const auto withoutTicks=editor.ProjectDocument();Input::Require(Settings(editor).at("showTicks")==false,"Tick visibility was not saved");
    Input::Require(editor.Undo(),"Tick visibility cannot be undone");Input::Drain(simulator);Input::Require(editor.ProjectDocument()==beforeTicks,"Tick visibility Undo changed other authored data");Input::Require(editor.Redo(),"Tick visibility cannot be redone");Input::Drain(simulator);Input::Require(editor.ProjectDocument()==withoutTicks,"Tick visibility Redo lost its setting");Toggle("Show tick marks",simulator);
    {EditorEdit::Scope edit(Object());lv_obj_set_size(Object(),320,120);}Input::Drain(simulator);Centered(Object());
    Toggle("Disabled",simulator);Input::Require(lv_obj_is_disabled(Object())&&lv_obj_is_disabled(Serialization::AdvancedControls::Part(Object(),"Slider")),"Disabled state did not reach the slider");Toggle("Disabled",simulator);
    const json binding={{"screen",0},{"oid",oid},{"property","/advancedSlider/value"},{"direction","two-way"}};
    const json variable={{"name","sliderValue"},{"dataType",1},{"default",83},{"history",4},{"bindings",json::array({binding})}};
    document=editor.ProjectDocument();document["variables"]=json::array({json{{"var",variable}}});editor.ApplyDocument(document);editor.SelectObjectIds({oid});Input::Drain(simulator);
    NativeProjectDialogTest::Picker picker;const auto path=std::filesystem::absolute(outputDirectory/"advanced-slider.json");picker.Select(path);editor.MenuAction("save-as");picker.Check();const auto saved=editor.ProjectDocument();editor.MenuAction("new");picker.Select(path);editor.MenuAction("open");picker.Check();Input::Drain(simulator);editor.SelectObjectIds({oid});Input::Drain(simulator);
    Input::Require(editor.ProjectDocument()==saved&&Display(Object())=="83","Save/open lost Advanced Slider settings or value");
    const auto bytes=Serialization::Protobuf::Encode(Serialization::EntityKind::Project,"project",saved);Input::Require(Serialization::Protobuf::Decode(bytes).data==saved,"Advanced Slider did not round-trip through protobuf");
#if LVSERIAL_USE_XML
    Input::Require(Serialization::Xml::Decode(Serialization::Xml::Encode(Serialization::EntityKind::Project,"project",saved)).data==saved,"Advanced Slider did not round-trip through XML");
#endif
    Capture(simulator,outputDirectory/"advanced-slider-editor.bmp");Input::Require(editor.HandleShortcut(SDLK_F6,false)&&editor.Running(),"F6 did not start Advanced Slider preview");Input::Drain(simulator);
    auto* live=lvgl_runtime_object(editor.RunRuntime(),0,oid);Input::Require(live,"Advanced Slider is missing from F6");auto* slider=Serialization::AdvancedControls::Part(live,"Slider");Centered(live);RuntimeDrag(editor,slider,simulator);
    const auto value=ui_adv_slider_get_value(live);Input::Require(value!=83&&ui_adv_slider_valid_value(static_cast<int64_t>(value),-20,83,7)&&Display(live)==std::to_string(static_cast<int64_t>(value)),"Dragging did not update and snap the centered value label");lvgl_runtime_value_t bound{};Input::Require(lvgl_runtime_get_variable(editor.RunRuntime(),"sliderValue",&bound)&&bound.integer_value==value,"Dragging did not update the bound project variable");
    Serialization::AdvancedControls::Apply(live,{{"disabled",true}});RuntimeDrag(editor,slider,simulator);Input::Require(ui_adv_slider_get_value(live)==value,"A disabled Advanced Slider still accepted dragging");Capture(simulator,outputDirectory/"advanced-slider-runtime.bmp");
    Input::Require(editor.ProjectDocument()==saved,"Runtime dragging mutated authored settings");editor.MenuAction("run-stop");Input::Drain(simulator);Input::Require(editor.ProjectDocument()==saved,"Stopping F6 changed the saved slider");
    FloatModes(editor,simulator,outputDirectory);
    std::cout<<"Advanced Slider: palette/hierarchy, typed min/max/tick/value, snapping/max endpoint, inherited font, centered resize, Undo/Redo, JSON/PB/XML, physical F6 dragging, disabled state and two-way variable binding passed\n";
}
