#include "TimePicker.h"
#include "EditorInputTest.h"
#include "NativeProjectDialogTest.h"
#include "../../../UICreator/Windows/UI.h"
#include "../../../UICreator/Utils/EditorWindow.h"
#include "../../../UICreator/Utils/SdlSimulator.h"
#include "../../../UICreator/Utils/ObjectIcons.h"
#include <Serialization/AdvancedControls.h>
#include <Serialization/Protobuf.h>
#include <Serialization/Xml.h>
#include <fstream>
#include <iostream>

namespace {
namespace Input=EditorInputTest;
PropertyWindow* Properties(){
    auto* frame=Input::WindowFromTitle("Simulator [Size:480x320]");Input::Require(frame,"Time picker canvas is missing");
    auto* surface=lv_obj_get_child(EditorWindow::Content(frame),0);auto* object=lv_obj_get_child(surface,0);
    auto* data=static_cast<ObjectUserData*>(lv_obj_get_user_data(object));Input::Require(data&&data->toolTray,"Time picker metadata is missing");return data->toolTray->GetPropertyWindow();
}
lv_obj_t* Object(){return Properties()->GetObjectTree()->GetObjects().at(0);}
lv_obj_t* Checkbox(lv_obj_t* root,const char* caption){
    if(lv_obj_has_class(root,&lv_checkbox_class)&&std::string(lv_checkbox_get_text(root))==caption)return root;
    for(uint32_t i=0;i<lv_obj_get_child_count(root);++i)if(auto* found=Checkbox(lv_obj_get_child(root,i),caption))return found;
    return nullptr;
}
void Toggle(const char* caption,SdlSimulator& simulator){auto* field=Checkbox(Properties()->ObjectPropWin()->GetWindow(),caption);Input::Require(field,std::string("Time picker option is missing: ")+caption);Input::Click(field,simulator);Input::Drain(simulator);}
void TypeTime(const char* value,SdlSimulator& simulator){auto* field=Input::FindField(Properties()->ObjectPropWin()->GetWindow(),"Time (HH:mm)");Input::Require(field,"Time picker time field is missing");Input::Replace(field,value,simulator);Input::Drain(simulator);}
json Settings(UI& editor){return editor.ProjectDocument().at("obj").at(0).at("timePicker");}
void Wheel(lv_obj_t* root,const char* part,unsigned selected){auto* wheel=Serialization::AdvancedControls::Part(root,part);Input::Require(wheel,std::string("Time picker wheel is missing: ")+part);lv_roller_set_selected(wheel,selected,LV_ANIM_OFF);lv_obj_send_event(wheel,LV_EVENT_VALUE_CHANGED,nullptr);}
void Capture(SdlSimulator& simulator,const std::filesystem::path& path){Input::Drain(simulator);auto* renderer=static_cast<SDL_Renderer*>(lv_sdl_window_get_renderer(lv_display_get_default()));auto* frame=SDL_RenderReadPixels(renderer,nullptr);Input::Require(frame,"Cannot capture time picker");const bool saved=SDL_SaveBMP(frame,path.u8string().c_str());SDL_DestroySurface(frame);Input::Require(saved,"Cannot save time picker preview");}
std::string Display(lv_obj_t* root){auto* label=Serialization::AdvancedControls::Part(root,"Display");Input::Require(label&&lv_obj_has_class(label,&lv_label_class),"Time picker display label is missing");return lv_label_get_text(label);}
void RuntimeClickPoint(UI& editor,int x,int y,SdlSimulator& simulator){
    auto* image=editor.RunImage();Input::Require(image,"F6 image is missing");lv_obj_update_layout(lv_screen_active());lv_area_t area{};lv_obj_get_coords(image,&area);
    const float px=static_cast<float>(area.x1)+x*static_cast<float>(lv_obj_get_width(image))/480.0f;
    const float py=static_cast<float>(area.y1)+y*static_cast<float>(lv_obj_get_height(image))/320.0f;
    const auto window=SDL_GetWindowID(lv_sdl_window_get_window(lv_display_get_default()));
    SDL_Event motion{};motion.type=SDL_EVENT_MOUSE_MOTION;motion.motion.windowID=window;motion.motion.x=px;motion.motion.y=py;SDL_PushEvent(&motion);
    SDL_Event button{};button.type=SDL_EVENT_MOUSE_BUTTON_DOWN;button.button.windowID=window;button.button.button=SDL_BUTTON_LEFT;button.button.down=true;button.button.x=px;button.button.y=py;SDL_PushEvent(&button);Input::Drain(simulator);
    button.type=SDL_EVENT_MOUSE_BUTTON_UP;button.button.down=false;SDL_PushEvent(&button);Input::Drain(simulator);
}
void RuntimeClick(UI& editor,lv_obj_t* target,SdlSimulator& simulator){Input::Require(target,"Runtime time picker click target is missing");lv_obj_update_layout(target);lv_area_t area{};lv_obj_get_coords(target,&area);RuntimeClickPoint(editor,(area.x1+area.x2)/2,(area.y1+area.y2)/2,simulator);}
}

void CheckTimePickerEditor(UI& editor,SdlSimulator& simulator,const std::filesystem::path& outputDirectory){
    std::filesystem::create_directories(outputDirectory);
    editor.ApplyDocument({{"formatVersion",2},{"canvas",{{"width",480},{"height",320}}},{"obj",json::array()},{"variables",json::array()}});
    auto* tray=Input::WindowFromTitle("Tool Tray");Input::Require(tray,"Time picker palette is missing");auto* palette=EditorWindow::Content(tray);
    auto* tab=Input::FindLabel(palette,"Advanced\nWidgets");Input::Require(tab,"Advanced Widgets tab is missing");lv_obj_send_event(lv_obj_get_parent(tab),LV_EVENT_CLICKED,nullptr);
    auto* caption=Input::FindLabel(palette,"Time picker");Input::Require(caption,"Time picker palette entry is missing");Input::Click(Input::ParentButton(caption),simulator);Input::Drain(simulator);
    auto document=editor.ProjectDocument();Input::Require(document.at("obj").size()==1&&document.at("obj")[0].contains("timePicker"),"Time picker palette created the wrong object");
    const auto oid=document.at("obj")[0].at("oid").get<int>();
    Input::Require(ObjectIcons::ForObject(Object())==ObjectIcons::Widget(43),"Time picker hierarchy and palette icons differ");
    Input::Require(Settings(editor).at("time")=="09:30"&&Settings(editor).at("use24Hour")==false,"Time picker defaults are incorrect");
    Input::Require(Properties()->GetObjectTree()->GetObjects().size()==1,"Time picker internal wheels leaked into the hierarchy");
    const auto* inherited=lv_obj_get_style_text_font(Object(),LV_PART_MAIN);
    Input::Require(!Serialization::AdvancedControls::Part(Object(),"Popup")&&!Serialization::AdvancedControls::Part(Object(),"Hours"),"Compact time picker eagerly created its popup or wheels");
    Input::Require(Display(Object())=="9:30 AM"&&lv_obj_get_style_text_font(Serialization::AdvancedControls::Part(Object(),"Display"),LV_PART_MAIN)==inherited,"Compact time picker did not display its initial time with the current font");
    Input::Require(Input::FindField(Properties()->ObjectPropWin()->GetWindow(),"Font",&lv_dropdown_class),"Time picker has no shared font selector");
    const auto beforeDesignClick=editor.ProjectDocument();Input::Click(Object(),simulator);Input::Drain(simulator);Input::Require(editor.ProjectDocument()==beforeDesignClick&&!Serialization::AdvancedControls::Part(Object(),"Popup"),"A design-mode click opened the time popup instead of selecting the widget");
    TypeTime("21:47",simulator);Input::Require(Settings(editor).at("time")=="21:47"&&std::string(ui_adv_time_get_time(Object()))=="21:47","Typing the time did not update the wheels");
    TypeTime("25:00",simulator);Input::Require(Settings(editor).at("time")=="21:47","Invalid time input changed the selected time");
    TypeTime("21:47",simulator);Toggle("24-hour time",simulator);
    Input::Require(Settings(editor).at("use24Hour")==true&&std::string(ui_adv_time_get_time(Object()))=="21:47"&&Display(Object())=="21:47","24-hour mode changed the selected time or failed to update its display");
    auto* period=Serialization::AdvancedControls::Part(Object(),"Period");Input::Require(!period||lv_obj_is_hidden(period),"24-hour time still shows an AM/PM wheel");
    Input::Require(editor.Undo(),"Time picker format cannot be undone");Input::Drain(simulator);Input::Require(Settings(editor).at("use24Hour")==false,"Undo did not restore AM/PM format");
    Input::Require(editor.Redo(),"Time picker format cannot be redone");Input::Drain(simulator);Toggle("24-hour time",simulator);
    auto* interval=Input::FindField(Properties()->ObjectPropWin()->GetWindow(),"Minute interval",&lv_dropdown_class);Input::Require(interval,"Minute interval is missing");const auto selected=lv_dropdown_get_option_index(interval,"15 minutes");Input::Require(selected>=0,"15-minute interval is missing");lv_dropdown_set_selected(interval,selected);lv_obj_send_event(interval,LV_EVENT_VALUE_CHANGED,nullptr);Input::Drain(simulator);
    Input::Require(Settings(editor).at("minuteStep")==15&&Settings(editor).at("time")=="21:45","Changing the interval did not snap the selected minute");
    Input::Require(editor.Undo(),"Minute interval cannot be undone");Input::Drain(simulator);Input::Require(Settings(editor).at("time")=="21:47"&&Settings(editor).at("minuteStep")==1,"Interval and time did not undo together");Input::Require(editor.Redo(),"Minute interval cannot be redone");Input::Drain(simulator);
    Toggle("Disabled",simulator);Input::Require(ui_adv_time_get_disabled(Object())&&!ui_adv_time_open(Object())&&!Serialization::AdvancedControls::Part(Object(),"Popup"),"Disabled time picker opened its popup");Toggle("Disabled",simulator);
    NativeProjectDialogTest::Picker picker;const auto path=std::filesystem::absolute(outputDirectory/"time-picker.json");picker.Select(path);editor.MenuAction("save-as");picker.Check();const auto saved=editor.ProjectDocument();editor.MenuAction("new");picker.Select(path);editor.MenuAction("open");picker.Check();Input::Drain(simulator);editor.SelectObjectIds({oid});Input::Drain(simulator);
    Input::Require(editor.ProjectDocument()==saved&&std::string(ui_adv_time_get_time(Object()))=="21:45","Save/open lost time picker options");
    auto protobuf=Serialization::Protobuf::Encode(Serialization::EntityKind::Project,"project",saved);Input::Require(Serialization::Protobuf::Decode(protobuf).data==saved,"Time picker did not round-trip through protobuf");
#if LVSERIAL_USE_XML
    Input::Require(Serialization::Xml::Decode(Serialization::Xml::Encode(Serialization::EntityKind::Project,"project",saved)).data==saved,"Time picker did not round-trip through XML");
#endif
    Capture(simulator,outputDirectory/"time-picker-compact.bmp");
    Input::Require(editor.HandleShortcut(SDLK_F6,false)&&editor.Running(),"F6 did not start time picker preview");Input::Drain(simulator);auto* live=lvgl_runtime_object(editor.RunRuntime(),0,oid);Input::Require(live,"Time picker is absent from runtime preview");
    unsigned changes=0;lv_obj_add_event_cb(live,[](lv_event_t* event){++*static_cast<unsigned*>(lv_event_get_user_data(event));},LV_EVENT_VALUE_CHANGED,&changes);
    RuntimeClick(editor,live,simulator);auto* popup=Serialization::AdvancedControls::Part(live,"Popup");Input::Require(popup&&lv_obj_get_display(popup)==lv_obj_get_display(live),"Clicking the displayed time did not open its popup inside F6");
    Capture(simulator,outputDirectory/"time-picker-popup.bmp");
    Wheel(live,"Hours",11);Input::Require(std::string(ui_adv_time_get_time(live))=="21:45"&&changes==0,"Draft wheel scrolling changed the committed value before Done");
    RuntimeClick(editor,Serialization::AdvancedControls::Part(live,"Done"),simulator);Input::Require(std::string(ui_adv_time_get_time(live))=="12:45"&&Display(live)=="12:45 PM"&&changes==1&&!Serialization::AdvancedControls::Part(live,"Popup"),"Done did not close the popup and commit the selected time once");
    RuntimeClick(editor,live,simulator);Wheel(live,"Period",0);Wheel(live,"Minutes",0);Input::Key(SDLK_ESCAPE,SDL_SCANCODE_ESCAPE,simulator);Input::Drain(simulator);
    Input::Require(editor.Running()&&!Serialization::AdvancedControls::Part(live,"Popup")&&std::string(ui_adv_time_get_time(live))=="12:45"&&changes==1,"Escape failed to discard the draft while keeping F6 running");
    RuntimeClick(editor,live,simulator);Wheel(live,"Minutes",0);RuntimeClick(editor,Serialization::AdvancedControls::Part(live,"Cancel"),simulator);Input::Require(std::string(ui_adv_time_get_time(live))=="12:45"&&changes==1&&!Serialization::AdvancedControls::Part(live,"Popup"),"Cancel changed the selected time");
    RuntimeClick(editor,live,simulator);Wheel(live,"Minutes",0);RuntimeClickPoint(editor,1,1,simulator);Input::Require(std::string(ui_adv_time_get_time(live))=="12:45"&&changes==1&&!Serialization::AdvancedControls::Part(live,"Popup"),"Clicking outside did not discard the draft");
    RuntimeClick(editor,live,simulator);Wheel(live,"Period",0);Wheel(live,"Minutes",0);RuntimeClick(editor,Serialization::AdvancedControls::Part(live,"Done"),simulator);Input::Require(std::string(ui_adv_time_get_time(live))=="00:00"&&Display(live)=="12:00 AM"&&changes==2,"Popup did not confirm midnight");
    Input::Require(editor.ProjectDocument()==saved,"Runtime time picking changed authored defaults");RuntimeClick(editor,live,simulator);Input::Require(Serialization::AdvancedControls::Part(live,"Popup"),"Cannot reopen popup for preview cleanup");editor.MenuAction("run-stop");Input::Drain(simulator);Input::Require(editor.ProjectDocument()==saved,"Stopping preview with an open popup changed the saved time");
    std::cout<<"Compact time picker: formatted display, physical F6 popup/Done/Cancel/outside/Escape, staged values and exact events, 12/24-hour options, interval snapping, inherited fonts, Undo/Redo and save/load passed\n";
}
