#include "NumericTextBox.h"
#include "EditorInputTest.h"
#include "NativeProjectDialogTest.h"
#include "../../../UICreator/Windows/UI.h"
#include "../../../UICreator/Utils/EditorWindow.h"
#include "../../../UICreator/Utils/ObjectIcons.h"
#include "../../../UICreator/Utils/SdlSimulator.h"
#include <Serialization/NumericTextBox.h>
#include <Serialization/Protobuf.h>
#include <Serialization/Xml.h>
#include <lv_advanced_keyboard.h>
#include <cmath>
#include <iostream>

namespace {
namespace Input=EditorInputTest;
PropertyWindow* Properties() {
    auto* frame=Input::WindowFromTitle("Simulator [Size:480x320]");
    Input::Require(frame,"Numeric Text Box canvas is missing");
    auto* surface=lv_obj_get_child(EditorWindow::Content(frame),0);
    auto* data=static_cast<ObjectUserData*>(lv_obj_get_user_data(lv_obj_get_child(surface,0)));
    Input::Require(data&&data->toolTray,"Numeric Text Box metadata is missing");
    return data->toolTray->GetPropertyWindow();
}
json Settings(UI& editor) {return editor.ProjectDocument().at("obj").at(0).at("numericTextBox");}
void Type(const char* caption,const char* value,SdlSimulator& simulator) {
    auto* field=Input::FindField(Properties()->ObjectPropWin()->GetWindow(),caption);
    Input::Require(field,std::string("Missing numeric property: ")+caption);
    Input::Replace(field,value,simulator);Input::Key(SDLK_RETURN,SDL_SCANCODE_RETURN,simulator);Input::Drain(simulator);
}
lv_obj_t* Keyboard(lv_obj_t* root) {
    if(lv_advanced_keyboard_is_instance(root))return root;
    for(uint32_t i=0;i<lv_obj_get_child_count(root);++i)if(auto* found=Keyboard(lv_obj_get_child(root,i)))return found;
    return nullptr;
}
lv_obj_t* VisibleKey(lv_obj_t* root,const char* text) {
    if(lv_obj_is_hidden(root))return nullptr;
    if(lv_obj_has_class(root,&lv_label_class) && std::string(lv_label_get_text(root))==text)return root;
    for(uint32_t i=0;i<lv_obj_get_child_count(root);++i)
        if(auto* found=VisibleKey(lv_obj_get_child(root,i),text))return found;
    return nullptr;
}
void Key(lv_obj_t* keyboard,const char* text) {
    auto* caption=VisibleKey(lv_advanced_keyboard_get_keyboard(keyboard),text);
    Input::Require(caption,std::string("Missing numeric key: ")+text);
    lv_obj_send_event(lv_obj_get_parent(caption),LV_EVENT_CLICKED,nullptr);
}
void Pointer(UI& editor,lv_obj_t* target,SdlSimulator& simulator) {
    lv_obj_update_layout(lv_obj_get_screen(target));lv_obj_update_layout(editor.RunImage());
    lv_area_t box{},image{};lv_obj_get_coords(target,&box);lv_obj_get_coords(editor.RunImage(),&image);
    const float x=image.x1+(box.x1+box.x2)*.5f*lv_obj_get_width(editor.RunImage())/480.0f;
    const float y=image.y1+(box.y1+box.y2)*.5f*lv_obj_get_height(editor.RunImage())/320.0f;
    const auto window=SDL_GetWindowID(lv_sdl_window_get_window(lv_display_get_default()));
    SDL_Event motion{};motion.type=SDL_EVENT_MOUSE_MOTION;motion.motion.windowID=window;motion.motion.x=x;motion.motion.y=y;SDL_PushEvent(&motion);
    SDL_Event button{};button.type=SDL_EVENT_MOUSE_BUTTON_DOWN;button.button.windowID=window;
    button.button.button=SDL_BUTTON_LEFT;button.button.down=true;button.button.x=x;button.button.y=y;SDL_PushEvent(&button);Input::Drain(simulator);
    button.type=SDL_EVENT_MOUSE_BUTTON_UP;button.button.down=false;SDL_PushEvent(&button);Input::Drain(simulator);
}
void Capture(SdlSimulator& simulator,const std::filesystem::path& path) {
    Input::Drain(simulator);auto* frame=SDL_RenderReadPixels(static_cast<SDL_Renderer*>(lv_sdl_window_get_renderer(lv_display_get_default())),nullptr);
    Input::Require(frame,"Cannot capture Numeric Text Box");const bool saved=SDL_SaveBMP(frame,path.u8string().c_str());SDL_DestroySurface(frame);Input::Require(saved,"Cannot save Numeric Text Box capture");
}
}

void CheckNumericTextBoxEditor(UI& editor,SdlSimulator& simulator,const std::filesystem::path& outputDirectory) {
    std::filesystem::create_directories(outputDirectory);
    editor.ApplyDocument({{"formatVersion",2},{"canvas",{{"width",480},{"height",320}}},{"obj",json::array()},{"variables",json::array()}});
    auto* tray=Input::WindowFromTitle("Tool Tray");Input::Require(tray,"Tool Tray is missing");
    auto* category=Input::FindLabel(EditorWindow::Content(tray),"Advanced\nWidgets");Input::Require(category,"Advanced Widgets tab is missing");
    lv_obj_send_event(lv_obj_get_parent(category),LV_EVENT_CLICKED,nullptr);Input::Drain(simulator);
    auto* caption=Input::FindLabel(tray,"Numeric Text Box");Input::Require(caption,"Numeric Text Box is absent from the palette");Input::Click(Input::ParentButton(caption),simulator);Input::Drain(simulator);
    auto document=editor.ProjectDocument();Input::Require(document.at("obj").size()==1&&document.at("obj")[0].contains("numericTextBox"),"Palette created a non-numeric widget");
    const int oid=document.at("obj")[0].at("oid");
    auto* object=Properties()->GetObjectTree()->GetObjects().at(0);
    Input::Require(ObjectIcons::ForObject(object)==ObjectIcons::Widget(45),"Numeric Text Box hierarchy icon differs from palette");
    Input::Require(Settings(editor).at("numberType")=="integer"&&Settings(editor).at("min")==0&&Settings(editor).at("max")==100,"Numeric defaults are incorrect");
    Input::Require(Input::FindField(Properties()->ObjectPropWin()->GetWindow(),"Font",&lv_dropdown_class),"Numeric Text Box has no font selector");
    Type("Minimum","-20",simulator);Type("Value","-12",simulator);
    auto* maximum=Input::FindField(Properties()->ObjectPropWin()->GetWindow(),"Maximum");Input::Replace(maximum,"200",simulator);
    Input::Require(Settings(editor).at("max")==100,"Partial range input was saved before commit");
    NativeProjectDialogTest::Picker picker;const auto path=std::filesystem::absolute(outputDirectory/"numeric-text-box.json");picker.Select(path);editor.MenuAction("save-as");picker.Check();
    Input::Require(Settings(editor).at("max")==200,"Save did not commit the pending numeric limit");
    const auto valid=Settings(editor);Type("Maximum","-30",simulator);Input::Require(Settings(editor)==valid,"Invalid limits partially changed the numeric widget");Type("Maximum","200",simulator);
    auto* mode=Input::FindField(Properties()->ObjectPropWin()->GetWindow(),"Value type",&lv_dropdown_class);Input::Require(mode,"Number type selector is missing");
    const auto before=editor.ProjectDocument();lv_dropdown_set_selected(mode,1);lv_obj_send_event(mode,LV_EVENT_VALUE_CHANGED,nullptr);Input::Drain(simulator);
    Input::Require(Settings(editor).at("numberType")=="float","Float mode was not applied");Input::Require(editor.Undo()&&editor.ProjectDocument()==before,"Numeric type change cannot be undone in one step");
    Input::Require(editor.Redo(),"Numeric type change cannot be redone");Input::Drain(simulator);Type("Value","-1.25",simulator);
    Type("Value","0.00000001",simulator);
    editor.SelectObjectIds({oid});Input::Drain(simulator);
    auto* tiny=Input::FindField(Properties()->ObjectPropWin()->GetWindow(),"Value");
    Input::Require(tiny&&std::string(lv_textarea_get_text(tiny))=="0.00000001"&&Settings(editor).at("value")==0.00000001,
        "Float properties changed a small decimal through scientific notation or filtering");
    Type("Placeholder","Enter a number",simulator);
    picker.Select(path);editor.MenuAction("save-as");picker.Check();const auto saved=editor.ProjectDocument();
    editor.MenuAction("new");picker.Select(path);editor.MenuAction("open");picker.Check();Input::Drain(simulator);editor.SelectObjectIds({oid});Input::Drain(simulator);
    Input::Require(editor.ProjectDocument()==saved,"Save/open lost numeric settings");
    Input::Require(Serialization::Protobuf::Decode(Serialization::Protobuf::Encode(Serialization::EntityKind::Project,"project",saved)).data==saved,"Numeric protobuf round trip changed settings");
#if LVSERIAL_USE_XML
    Input::Require(Serialization::Xml::Decode(Serialization::Xml::Encode(Serialization::EntityKind::Project,"project",saved)).data==saved,"Numeric XML round trip changed settings");
#endif
    Capture(simulator,outputDirectory/"numeric-text-box-editor.bmp");
    document=saved;document["advancedKeyboard"]={{"enabled",false}};
    document["obj"][0]["numericTextBox"]={{"numberType","integer"},{"min",-20},{"max",20},{"value",0}};
    document["obj"][0]["base"]["coords"]={{"x",20},{"y",10},{"width",200},{"height",44}};
    document["obj"].push_back({{"oid",oid+1},{"par",-1},{"base",{{"name","Decimal"},{"coords",{{"x",20},{"y",65},{"width",200},{"height",44}}}}},{"numericTextBox",{{"numberType","float"},{"min",0},{"max",10},{"value",1.25}}}});
    document["obj"].push_back({{"oid",oid+2},{"par",-1},{"base",{{"name","Ordinary"},{"coords",{{"x",250},{"y",10},{"width",200},{"height",44}}}}},{"textarea",{{"text",""},{"oneLine",true}}}});
    editor.ApplyDocument(document);Input::Drain(simulator);const auto authored=editor.ProjectDocument();
    Input::Require(editor.HandleShortcut(SDLK_F6,false)&&editor.Running(),"F6 failed to start numeric preview");Input::Drain(simulator);
    auto* runtime=editor.RunRuntime();auto* keyboard=Keyboard(lvgl_runtime_screen(runtime,0));auto* integer=lvgl_runtime_object(runtime,0,oid);auto* floating=lvgl_runtime_object(runtime,0,oid+1);auto* ordinary=lvgl_runtime_object(runtime,0,oid+2);
    Input::Require(keyboard&&integer&&floating&&ordinary&&lv_obj_is_hidden(keyboard),"Numeric keyboard is missing or initially visible");
    Pointer(editor,ordinary,simulator);Input::Require(lv_obj_is_hidden(keyboard),"Numeric-only keyboard bound an ordinary text area");
    Pointer(editor,integer,simulator);Input::Require(!lv_obj_is_hidden(keyboard)&&lv_advanced_keyboard_get_textarea(keyboard)==integer,"Clicking Integer did not automatically open numeric keyboard");
    auto* keys=lv_advanced_keyboard_get_keyboard(keyboard);Input::Require(!VisibleKey(keys,".")&&!VisibleKey(keys,"a")&&VisibleKey(keys,"-")&&VisibleKey(keys,"Del"),"Integer layout includes invalid keys or lacks the minus/delete key");
    lv_textarea_set_text(integer,"");Key(keyboard,"-");Key(keyboard,"3");Key(keyboard,"Del");
    Input::Require(std::string(lv_textarea_get_text(integer))=="-","Delete did not remove the previous numeric character");
    Key(keyboard,"3");lv_obj_send_event(integer,LV_EVENT_READY,nullptr);
    Input::Require(Serialization::NumericTextBox::GetValue(integer)==-3,"Signed keyboard input did not commit an integer");
    lv_textarea_set_text(integer,"999");lv_obj_send_event(integer,LV_EVENT_READY,nullptr);Input::Require(std::string(lv_textarea_get_text(integer))=="-3","Out-of-range input did not restore the last accepted integer");
    Pointer(editor,floating,simulator);Input::Require(lv_advanced_keyboard_get_textarea(keyboard)==floating,"Keyboard did not switch to Float target");
    keys=lv_advanced_keyboard_get_keyboard(keyboard);Input::Require(VisibleKey(keys,".")&&VisibleKey(keys,"Del")&&!VisibleKey(keys,"-")&&!VisibleKey(keys,"a"),"Nonnegative Float layout is incorrect");
    lv_textarea_set_text(floating,"");Key(keyboard,"2");Key(keyboard,".");Key(keyboard,"5");lv_obj_send_event(floating,LV_EVENT_READY,nullptr);
    Input::Require(Serialization::NumericTextBox::GetValue(floating)==2.5,"Float keypad did not commit decimal input");
    lv_textarea_set_text(floating,".");lv_advanced_keyboard_close(keyboard);Input::Require(lv_obj_is_hidden(keyboard)&&std::string(lv_textarea_get_text(floating))=="2.5","Closing did not restore an incomplete decimal draft");
    Pointer(editor,integer,simulator);Input::Require(!lv_obj_is_hidden(keyboard)&&lv_advanced_keyboard_get_textarea(keyboard)==integer,"Numeric keyboard could not reopen and switch targets");
    Capture(simulator,outputDirectory/"numeric-text-box-runtime.bmp");editor.MenuAction("run-stop");Input::Drain(simulator);Input::Require(editor.ProjectDocument()==authored,"Numeric simulation changed authored settings");
    std::cout<<"Numeric Text Box palette, editable limits, modes, undo, save/load, formats and automatic numeric keyboard passed\n";
}
