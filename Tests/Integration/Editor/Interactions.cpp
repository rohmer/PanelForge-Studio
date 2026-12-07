#include "Interactions.h"
#include "EditorInputTest.h"
#include "NativeProjectDialogTest.h"
#include "../../../UICreator/Windows/UI.h"
#include "../../../UICreator/Utils/SdlSimulator.h"
#include "../../../UICreator/Utils/EditorWindow.h"
#include "../../../UICreator/Utils/EditorFocus.h"
#include "../../../UICreator/Interactions/InteractionEditor.h"
#include "../../../UICreator/Validation/ScreenValidation.h"
#include <Serialization/ObjectSerializer.h>
#include <Serialization/Protobuf.h>
#include <Serialization/CustomWidgets.h>
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
using json=nlohmann::json;
namespace Input=EditorInputTest;
void Require(bool value,const char* message){if(!value)throw std::runtime_error(message);}
lv_obj_t* Label(lv_obj_t* root,const char* text){if(lv_obj_has_class(root,&lv_label_class)&&std::string(lv_label_get_text(root))==text)return root;for(uint32_t i=0;i<lv_obj_get_child_count(root);++i)if(auto* child=Label(lv_obj_get_child(root,i),text))return child;return nullptr;}
lv_obj_t* Dialog(){auto* title=Label(lv_layer_top(),"Widget events");Require(title,"Widget Events editor did not open");return lv_obj_get_parent(lv_obj_get_parent(title));}
void Click(const char* text){auto* label=Label(Dialog(),text);Require(label,"Expected event editor button missing");auto* button=lv_obj_get_parent(label);Require(lv_obj_has_class(button,&lv_button_class),"Event editor button parent mismatch");lv_obj_send_event(button,LV_EVENT_CLICKED,nullptr);}
lv_obj_t* Field(const char* title){auto* label=Label(Dialog(),title);Require(label,"Expected event editor field missing");return lv_obj_get_child(lv_obj_get_parent(label),lv_obj_get_index(label)+1);}
void Choose(lv_obj_t* dropdown,const std::string& option) {
    const std::string options=lv_dropdown_get_options(dropdown);size_t start=0;uint32_t index=0;
    for(;;){const auto end=options.find('\n',start);if(options.substr(start,end==std::string::npos?end:end-start)==option){lv_dropdown_set_selected(dropdown,index);lv_obj_send_event(dropdown,LV_EVENT_VALUE_CHANGED,nullptr);return;}if(end==std::string::npos)break;start=end+1;++index;}
    throw std::runtime_error("Event editor option missing: "+option);
}
void Source(unsigned index){auto* picker=Field("Widget");lv_dropdown_set_selected(picker,index+1);lv_obj_send_event(picker,LV_EVENT_VALUE_CHANGED,nullptr);}
void Binding(const char* caption){auto* label=Label(Dialog(),caption);Require(label,"Saved event binding is missing from the sidebar");lv_obj_send_event(lv_obj_get_parent(label),LV_EVENT_CLICKED,nullptr);}
lv_obj_t* Checkbox(const char* title) {
    const auto find=[&](const auto& self,lv_obj_t* object)->lv_obj_t* {
        if(lv_obj_has_class(object,&lv_checkbox_class)&&std::string(lv_checkbox_get_text(object))==title)return object;
        for(uint32_t i=0;i<lv_obj_get_child_count(object);++i)if(auto* result=self(self,lv_obj_get_child(object,i)))return result;return nullptr;
    };
    auto* control=find(find,Dialog());Require(control,"Expected Events checkbox is missing");return control;
}
void Checked(const char* title,bool checked){auto* control=Checkbox(title);lv_obj_set_state(control,LV_STATE_CHECKED,checked);lv_obj_send_event(control,LV_EVENT_VALUE_CHANGED,nullptr);}
json Widget(int oid,const char* kind,int x,int y,int width,int height){return {{"oid",oid},{"par",-1},{"base",{{"name",std::string(kind)+std::to_string(oid)},{"coords",{{"x",x},{"y",y},{"width",width},{"height",height}}}}},{kind,json::object()}};}
json Events(const UI& editor,size_t oid){return editor.ProjectDocument().at("obj").at(oid).at("base").value("events",json::array());}
void WidgetValueActions(UI& editor,SdlSimulator& simulator) {
    InteractionEditor::Close();
    auto button=Widget(0,"button",8,8,130,44),slider=Widget(1,"slider",155,10,140,30),entry=Widget(2,"textarea",8,70,140,48),toggle=Widget(3,"switch",180,75,80,44),custom=Widget(4,"textBox",8,145,280,48);
    slider["slider"]={{"value",25}};entry["textarea"]={{"text","Before"}};custom["textBox"]={{"text",""}};
    json variables=json::array();for(const auto& item:{std::make_pair("counter",1),std::make_pair("caption",0),std::make_pair("enabled",2)})variables.push_back({{"var",{{"name",item.first},{"dataType",item.second},{"default",item.second==0?json(""):item.second==2?json(false):json(0)},{"history",4},{"bindings",json::array()}}}});
    json document={{"canvas",{{"width",320},{"height",240}}},{"runtimeTarget","9.6"},{"obj",json::array({button,slider,entry,toggle,custom})},{"variables",variables}};
    editor.ApplyDocument(document);editor.SelectObjectIds({0});Input::Drain(simulator);editor.MenuAction("events-editor");Click("Add action");Choose(Field("Behavior"),"Set variable");
    Require(std::string(lv_dropdown_get_options(Field("Value source")))=="Fixed value\nWidget value","Set variable has no clear value source choices");
    Input::Replace(Field("Value (JSON or plain text)"),"42",simulator);Click("Apply changes");const auto fixed=editor.ProjectDocument();
    Require(Events(editor,0)[0]["value"]==42&&!Events(editor,0)[0].contains("valueSource"),"The default fixed-value action changed format");
    Choose(Field("Value source"),"Widget value");Require(lv_obj_is_hidden(lv_obj_get_parent(Field("Value (JSON or plain text)"))),"Widget value mode still shows a literal input");Require(lv_obj_has_state(Field("Widget property"),LV_STATE_DISABLED),"An ordinary button offered unrelated geometry as its data value");
    Choose(Field("Source widget"),"slider1  #1");Choose(Field("Variable"),"caption");Require(lv_obj_has_state(Field("Widget property"),LV_STATE_DISABLED),"The source selector offered a numeric slider value for a string variable");Choose(Field("Variable"),"counter");Choose(Field("Widget property"),"Value");Click("Apply changes");
    const auto dynamic=editor.ProjectDocument();const auto dynamicAction=Events(editor,0)[0];
    Require(dynamicAction["valueSource"]=="widget"&&dynamicAction["targetOid"]==1&&dynamicAction["property"]=="/slider/value"&&!dynamicAction.contains("value"),"The action stored a snapshot or lost its widget/property source");
    InteractionEditor::Close();Require(editor.Undo()&&editor.ProjectDocument()==fixed,"Widget value selection did not undo as one edit");Require(editor.Redo()&&editor.ProjectDocument()==dynamic,"Redo lost the widget value source");editor.MenuAction("events-editor");
    Require(lv_dropdown_get_selected(Field("Value source"))==1,"Reopening the action lost Widget value mode");
    Choose(Field("Value source"),"Fixed value");Input::Replace(Field("Value (JSON or plain text)"),"9",simulator);Click("Apply changes");
    Require(Events(editor,0)[0]["value"]==9&&!Events(editor,0)[0].contains("valueSource")&&!Events(editor,0)[0].contains("targetOid")&&!Events(editor,0)[0].contains("property"),"Returning to a fixed value retained live widget source fields");
    Choose(Field("Value source"),"Widget value");Choose(Field("Source widget"),"slider1  #1");Click("Apply changes");

    Source(2);Click("Add action");Choose(Field("Behavior"),"Set variable");Choose(Field("Variable"),"caption");Choose(Field("Value source"),"Widget value");Choose(Field("When"),"Value / Ready / Enter");Click("Apply changes");
    Require(Events(editor,2)[0]["targetOid"]==-1&&Events(editor,2)[0]["property"]=="/textarea/text","This widget did not select the compatible text input property");
    Source(3);Click("Add action");Choose(Field("Behavior"),"Set variable");Choose(Field("Variable"),"enabled");Choose(Field("Value source"),"Widget value");Choose(Field("When"),"Value / Value changed");Click("Apply changes");
    Require(Events(editor,3)[0]["property"]=="/base/checked","A switch did not expose its live checked state");
    Source(4);Click("Add action");Choose(Field("Behavior"),"Set variable");Choose(Field("Variable"),"caption");Choose(Field("Value source"),"Widget value");Choose(Field("When"),"Value / Ready / Enter");Click("Apply changes");
    Require(Events(editor,4)[0]["targetOid"]==-1&&Events(editor,4)[0]["property"]=="/textBox/text","Custom text entry did not retain its authored widget as the source");InteractionEditor::Close();

    const auto authored=editor.ProjectDocument();const auto issues=ScreenValidation::Analyze(authored);Require(std::none_of(issues.begin(),issues.end(),[](const ScreenValidation::Issue& issue){return issue.severity==ScreenValidation::Severity::Error&&issue.group=="Actions";}),"Valid widget value actions fail screen validation");
    const auto bytes=Serialization::Protobuf::Encode(Serialization::EntityKind::Project,"project",authored);Require(Serialization::Protobuf::Decode(bytes).data.at("obj")[0]["base"]["events"]==authored.at("obj")[0]["base"]["events"],"Protobuf lost the widget source instead of preserving the live read");
    const auto directory=std::filesystem::absolute("widget-value-action-tests");std::filesystem::create_directories(directory);const auto path=directory/("project-"+std::to_string(SDL_GetTicks())+".json");
    NativeProjectDialogTest::Picker picker;picker.Select(path);editor.MenuAction("save-as");picker.Check();const auto saved=editor.ProjectDocument();editor.MenuAction("new");picker.Select(path);editor.MenuAction("open");picker.Check();Input::Drain(simulator);Require(editor.ProjectDocument()==saved,"Saving/reopening the project lost widget value actions");
    editor.MenuAction("run-toggle");Require(editor.Running(),"F6 cannot start a project containing widget value actions");auto* runtime=editor.RunRuntime();auto* runButton=lvgl_runtime_object(runtime,0,0);auto* runSlider=lvgl_runtime_object(runtime,0,1);auto* runEntry=lvgl_runtime_object(runtime,0,2);auto* runToggle=lvgl_runtime_object(runtime,0,3);auto* runCustom=lvgl_runtime_object(runtime,0,4);
    Require(runButton&&runSlider&&runEntry&&runToggle&&runCustom,"F6 widget value targets are missing");lvgl_runtime_value_t value{};
    lv_slider_set_value(runSlider,71,LV_ANIM_OFF);lv_obj_send_event(runButton,LV_EVENT_CLICKED,nullptr);Require(lvgl_runtime_get_variable(runtime,"counter",&value)&&value.integer_value==71,"F6 read the slider's saved value instead of its current value");
    lv_textarea_set_text(runEntry,"Edited live text");lv_obj_send_event(runEntry,LV_EVENT_READY,nullptr);Require(lvgl_runtime_get_variable(runtime,"caption",&value)&&std::string(value.string_value)=="Edited live text","F6 did not read current text on Ready");
    lv_obj_set_checked(runToggle,true);lv_obj_send_event(runToggle,LV_EVENT_VALUE_CHANGED,nullptr);Require(lvgl_runtime_get_variable(runtime,"enabled",&value)&&value.boolean_value,"F6 did not read a switch's live checked state");
    auto* customEntry=Serialization::CustomWidgets::Part(runCustom,"Entry");Require(customEntry,"Custom text box Entry is missing");lv_textarea_set_text(customEntry,"73");lv_obj_send_event(customEntry,LV_EVENT_READY,nullptr);Require(lvgl_runtime_get_variable(runtime,"caption",&value)&&std::string(value.string_value)=="73","An internal Entry event did not read the authored custom text box's live value");
    editor.MenuAction("run-stop");Require(editor.ProjectDocument()==saved,"Live widget value actions mutated the authored project");

    auto invalid=saved;invalid["obj"][0]["base"]["events"][0]["property"]="/spinbox/value";editor.ApplyDocument(invalid);editor.SelectObjectIds({0});editor.MenuAction("events-editor");
    char selected[256]{};lv_dropdown_get_selected_str(Field("Widget property"),selected,sizeof selected);Require(std::string(selected)=="Unavailable property: /spinbox/value","An imported unavailable property was silently changed");
    const auto invalidIssues=ScreenValidation::Analyze(editor.ProjectDocument());Require(std::any_of(invalidIssues.begin(),invalidIssues.end(),[](const ScreenValidation::Issue& issue){return issue.severity==ScreenValidation::Severity::Error&&issue.group=="Actions";}),"Screen validation missed an incompatible widget value property");
    Choose(Field("Widget property"),"Value");Click("Apply changes");Require(Events(editor,0)[0]["property"]=="/slider/value","The unavailable property could not be repaired");InteractionEditor::Close();
    auto missing=editor.ProjectDocument();missing["obj"][0]["base"]["events"][0]["targetOid"]=999;editor.ApplyDocument(missing);editor.SelectObjectIds({0});editor.MenuAction("events-editor");lv_dropdown_get_selected_str(Field("Source widget"),selected,sizeof selected);Require(std::string(selected).find("Missing widget")==0&&Events(editor,0)[0]["targetOid"].get<int>()< -1,"An imported broken widget reference silently selected another source");Choose(Field("Source widget"),"slider1  #1");Click("Apply changes");Require(Events(editor,0)[0]["targetOid"]==1,"The broken widget source could not be repaired");InteractionEditor::Close();
    std::cout<<"Widget value actions: fixed/live source UI, compatible data properties, current/other widget references, Undo/Redo, project+protobuf persistence, live F6 values and custom Entry source passed\n";
}
}

void CheckInteractionsEditor(UI& editor,SdlSimulator& simulator) {
    auto button=Widget(0,"button",8,8,90,48),other=Widget(1,"button",55,8,90,48),small=Widget(2,"button",8,90,20,20),container=Widget(3,"container",150,10,120,160),child=Widget(4,"button",5,5,80,48);child["par"]=3;
    auto broken=Widget(5,"button",150,190,90,48);broken["base"]["events"]=json::array({{{"event","clicked"},{"action","hide"},{"targetOid",999}}});broken["base"]["fontId"]="missing-font";
    json document={{"canvas",{{"width",320},{"height",240}}},{"obj",json::array({button,other,small,container,child,broken})},{"variables",json::array()}};
    const auto issues=ScreenValidation::Analyze(document);auto has=[&](const char* group,int oid){return std::any_of(issues.begin(),issues.end(),[&](const ScreenValidation::Issue& issue){return issue.group==group&&issue.oid==oid;});};
    Require(has("Overlap",0),"Sibling overlap not detected");Require(has("Touch targets",2),"Small touch target not detected");Require(has("Actions",5),"Broken action target not detected");Require(has("Assets",5),"Missing asset not detected");Require(!has("Overlap",3),"Intentional parent/child overlap reported");

    button=Widget(0,"button",8,8,130,48);other=Widget(1,"button",165,8,130,48);
    auto label=Widget(2,"text",8,84,120,30);label["text"]={{"text","Clickable caption"}};label["base"]["click"]=false;
    auto slider=Widget(3,"slider",155,85,140,28);slider["slider"]={{"value",25}};
    auto entry=Widget(4,"textarea",8,140,140,48);entry["textarea"]={{"text",""}};
    auto custom=Widget(5,"textBox",165,140,140,48);custom["textBox"]={{"text",""}};
    document["runtimeTarget"]="9.6";document["obj"]=json::array({button,other,label,slider,entry,custom});
    editor.ApplyDocument(document);editor.SelectObjectIds({0});Input::Drain(simulator);
    auto* inspector=Input::FindLabel(lv_screen_active(),"Edit events and code...");Require(inspector,"All-widget Events inspector entry is missing");
    lv_obj_send_event(lv_obj_get_parent(inspector),LV_EVENT_CLICKED,nullptr);Dialog();
    Click("Add action");Choose(Field("Behavior"),"Hide widget");lv_dropdown_set_selected(Field("Target widget"),2);lv_obj_send_event(Field("Target widget"),LV_EVENT_VALUE_CHANGED,nullptr);
    Click("Apply changes");Require(Events(editor,0)[0]["action"]=="hide","Event editor did not save the selected action");Require(Events(editor,0)[0]["targetOid"]==1,"Event editor saved a tree ID instead of dense object ID");

    Click("Add event code");auto* code=Field("Code body");auto* handler=Field("Function name");
    Require(!lv_textarea_get_one_line(code),"Native code field is not multiline");
    Input::Replace(handler,"on_primary_pressed",simulator);
    const std::string prefix="lv_obj_t *widget = (lv_obj_t *)lv_event_get_target(event);\n";
    Input::Replace(code,prefix,simulator);Input::Key(SDLK_TAB,SDL_SCANCODE_TAB,simulator);Input::Text("lv_obj_set_style_bg_color(widget, lv_color_hex(0xe11d48), LV_PART_MAIN);",simulator);
    const std::string body=prefix+"    lv_obj_set_style_bg_color(widget, lv_color_hex(0xe11d48), LV_PART_MAIN);";
    Require(std::string(lv_textarea_get_text(code))==body,"Physical code typing lost a newline, indentation or text");
    Require(editor.SelectedObjectIds()==std::vector<int>{0},"Typing or Tab changed the canvas selection");
    Require(Events(editor,0).size()==1,"Unapplied code leaked into the project");
    Require(editor.HandleShortcut('z',true),"Draft undo was not handled");Require(std::string(lv_textarea_get_text(code))!=body,"Draft undo did not undo code typing");
    Require(editor.HandleShortcut('y',true),"Draft redo was not handled");Require(std::string(lv_textarea_get_text(code))==body,"Draft redo lost the code body");
    Input::Replace(Field("Find an event"),"press",simulator);const std::string filtered=lv_dropdown_get_options(Field("When"));
    Require(filtered.find("Pointer / Pressed")!=std::string::npos&&filtered.find("Value / Value changed")==std::string::npos,"Event search did not filter friendly names/groups");
    Choose(Field("When"),"Pointer / Pressed");Choose(Field("Source language"),"C++");

    Source(1);Require(Events(editor,0).size()==1,"Switching widgets committed a draft unexpectedly");Source(0);
    code=Field("Code body");handler=Field("Function name");Require(std::string(lv_textarea_get_text(code))==body&&std::string(lv_textarea_get_text(handler))=="on_primary_pressed","Switching widgets lost a native code draft");
    Input::Replace(handler,"bad function name",simulator);editor.MenuAction("run-toggle");Require(!editor.Running()&&Label(lv_layer_top(),"Widget events"),"Invalid draft was discarded by Run");
    Require(editor.HandleShortcut('s',true),"Ctrl+S was not handled for an invalid draft");Require(Events(editor,0).size()==1&&std::string(lv_textarea_get_text(code))==body,"Ctrl+S lost or committed invalid code");
    Input::Replace(handler,"on_primary_pressed",simulator);Click("Apply changes");
    auto saved=editor.ProjectDocument();const auto native=Events(editor,0).at(1);
    Require(native["event"]=="pressed"&&native["action"]=="code"&&native["handler"]=="on_primary_pressed"&&native["code"]==body&&native["language"]=="cpp","Event editor lost code, callback, event or source language");
    InteractionEditor::Close();Require(editor.Undo()&&Events(editor,0).size()==1,"Applied code is not undoable");Require(editor.Redo()&&Events(editor,0).size()==2,"Redo lost applied native code");
    editor.MenuAction("events-editor");Binding("Pressed\non_primary_pressed");
    code=Field("Code body");FocusEditorControl(EditorKeyboardGroup(),code);lv_textarea_set_cursor_pos(code,LV_TEXTAREA_CURSOR_LAST);Input::Text(" ",simulator);
    Require(editor.HandleShortcut('z',true)&&std::string(lv_textarea_get_text(code))==body,"Draft undo did not return to the saved baseline");
    Require(editor.HandleShortcut('y',true)&&std::string(lv_textarea_get_text(code))==body+" ","Clean-baseline local redo escaped to project redo");
    Require(editor.HandleShortcut('z',true)&&std::string(lv_textarea_get_text(code))==body,"Draft baseline was not restored after redo");
    Checked("Binding enabled",false);Click("Apply changes");Require(Events(editor,0)[1]["enabled"]==false,"Disabled event binding was not saved");
    Checked("Binding enabled",true);Click("Apply changes");Require(Events(editor,0)[1].value("enabled",true),"Reenabled binding was not saved");

    Click("Add event code");Choose(Field("Behavior"),"Call application function");Input::Replace(Field("Function name"),"on_application_click",simulator);Click("Apply changes");
    const auto external=Events(editor,0).back();Require(external["handler"]=="on_application_click"&&external.value("code",std::string{}).empty(),"External callback retained a generated body");
    Require(lv_obj_is_hidden(lv_obj_get_parent(Field("Code body"))),"External callback mode still shows an irrelevant code body");

    Source(2);auto* canvasWindow=Input::WindowFromTitle("Simulator [Size:320x240]");Require(canvasWindow,"Authoring canvas is missing");
    auto* canvas=lv_obj_get_child(EditorWindow::Content(canvasWindow),0);auto* authoredLabel=lv_obj_get_child(canvas,2);
    Require(authoredLabel&&lv_obj_has_class(authoredLabel,&lv_label_class),"Authored label target mismatch");
    lv_obj_add_state(authoredLabel,LV_STATE_DISABLED);Click("Add event code");
    Require(!lv_obj_has_state(Checkbox("Accept pointer input on this widget"),LV_STATE_CHECKED)&&!lv_obj_is_clickable(authoredLabel),"Adding a label handler silently enabled pointer input");
    Require(std::string(lv_dropdown_get_options(Field("When"))).find("Value / Value changed")==std::string::npos,"A label offers unsupported value events");
    Checked("Accept pointer input on this widget",true);Input::Replace(Field("Function name"),"on_caption_clicked",simulator);Click("Apply changes");
    Require(lv_obj_is_clickable(authoredLabel)&&lv_obj_has_state(authoredLabel,LV_STATE_DISABLED),"Pointer input was not saved or it overrode deliberate disabled state");

    Source(3);Click("Add event code");Choose(Field("When"),"Value / Value changed");Input::Replace(Field("Function name"),"on_level_changed",simulator);Click("Apply changes");
    Require(Events(editor,3)[0]["event"]=="value_changed","Slider value handler was not saved");
    Source(4);Click("Add event code");Require(std::string(lv_dropdown_get_options(Field("When"))).find("Ready / Enter")!=std::string::npos,"Textarea does not expose ready/input events");Click("Discard changes");
    Source(5);Click("Add event code");Require(lv_obj_is_hidden(Checkbox("Accept pointer input on this widget")),"Advanced Text box incorrectly controls frame pointer input for Entry callbacks");Click("Discard changes");

    Source(0);InteractionEditor::Close();saved=editor.ProjectDocument();
    const auto bytes=Serialization::Protobuf::Encode(Serialization::EntityKind::Project,"project",saved);const auto roundtrip=Serialization::Protobuf::Decode(bytes).data;
    Require(roundtrip["obj"][0]["base"]["events"]==saved["obj"][0]["base"]["events"],"Protobuf lost authored code bindings");
    editor.ApplyDocument(roundtrip);editor.SelectObjectIds({0});editor.MenuAction("run-toggle");Require(editor.Running(),"Run preview did not start with native handlers");
    auto* source=lvgl_runtime_object(editor.RunRuntime(),0,0);auto* target=lvgl_runtime_object(editor.RunRuntime(),0,1);Require(source&&target,"Run preview objects missing");
    lv_obj_send_event(source,LV_EVENT_CLICKED,nullptr);Require(lv_obj_is_hidden(target),"Authored built-in action did not execute in Run mode");
    const auto color=lv_obj_get_style_bg_color(source,LV_PART_MAIN);lv_obj_send_event(source,LV_EVENT_PRESSED,nullptr);
    Require(lv_color_eq(color,lv_obj_get_style_bg_color(source,LV_PART_MAIN)),"F6 pretended to execute an uncompiled C++ body");
    const auto trace=editor.RunEventTrace();Require(std::any_of(trace.begin(),trace.end(),[](const std::string& entry){return entry.find("on_primary_pressed")!=std::string::npos;}),"F6 did not trace the named native callback request");
    editor.MenuAction("run-stop");Require(editor.ProjectDocument()==saved,"Run event actions modified the authored project");
    editor.MenuAction("validate-screen");Require(Label(lv_layer_top(),"Validate screens"),"Validation report did not open");ScreenValidation::Close();

    const auto second=editor.AddScreen("Other");Require(second==1&&editor.SelectScreen(0),"Cannot prepare direct screen-switch checks");
    editor.SelectObjectIds({0});editor.MenuAction("events-editor");Binding("Pressed\non_primary_pressed");
    const auto screenBody=body+"\n/* Saved before switching screens. */";Input::Replace(Field("Code body"),screenBody,simulator);
    Require(editor.SelectScreen(second)&&editor.SelectScreen(0)&&Events(editor,0)[1]["code"]==screenBody,"Direct screen selection lost an unapplied code draft");
    editor.MenuAction("events-editor");Source(0);Binding("Pressed\non_primary_pressed");Input::Replace(Field("Function name"),"bad screen name",simulator);
    Require(!editor.SelectScreen(second)&&editor.ActiveScreenIndex()==0&&std::string(lv_textarea_get_text(Field("Code body")))==screenBody,"Invalid draft did not prevent screen objects from being destroyed");
    Input::Replace(Field("Function name"),"on_primary_pressed",simulator);Click("Apply changes");InteractionEditor::Close();

    auto withVariable=editor.ProjectDocument();withVariable["variables"]=json::array({{{"var",{{"name","counter"},{"dataType",1},{"default",0},{"history",1},{"bindings",json::array()}}}}});
    editor.ApplyDocument(withVariable);editor.SelectObjectIds({0});editor.MenuAction("events-editor");Binding("Pressed\non_primary_pressed");
    auto* toolbar=editor.GetToolBar();lv_tabview_set_active(toolbar->GetTabView(),1,LV_ANIM_OFF);auto* name=Input::FindField(toolbar->GetVariableTab(),"Name");Require(name,"Variable name field is missing");
    Input::Replace(Field("Function name"),"bad variable name",simulator);Input::Replace(name,"total",simulator);
    Require(editor.ProjectDocument()["variables"][0]["var"]["name"]=="counter"&&Label(lv_layer_top(),"Widget events"),"Rejected event draft partially renamed a variable or closed its editor");
    Input::Replace(Field("Function name"),"on_primary_pressed",simulator);Input::Replace(name,"total",simulator);
    Require(editor.ProjectDocument()["variables"][0]["var"]["name"]=="total"&&Events(editor,0)[1]["code"]==screenBody,"Variable rename lost the applied native code draft");

    editor.SelectObjectIds({0});editor.MenuAction("events-editor");Binding("Pressed\non_primary_pressed");
    code=Field("Code body");lv_obj_scroll_to_view_recursive(code,LV_ANIM_OFF);Input::Drain(simulator);
    std::cout<<"Widget Events: inspector, native bodies/external callbacks, typing/newlines/indent, draft undo/redo, selection retention, validation, pointer flags, filtering, Protobuf and F6 isolation passed\n";
    WidgetValueActions(editor,simulator);
}
