#include "BootstrapContent.h"
#include "EditorInputTest.h"
#include "NativeProjectDialogTest.h"
#include "../../../UICreator/Windows/UI.h"
#include "../../../UICreator/Utils/EditorWindow.h"
#include "../../../UICreator/Utils/SdlSimulator.h"
#include "../../../CodeGeneration/CCodeGenerator.h"
#include "../../../CodeGeneration/MicroPythonCodeGenerator.h"
#include <Serialization/ProjectDesign.h>
#include <Serialization/Protobuf.h>
#include <Serialization/Xml.h>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

namespace {
namespace Input=EditorInputTest;
namespace fs=std::filesystem;
constexpr const char* Toast="bootstrap.toast";
constexpr const char* Statistic="bootstrap.statistic_card";
constexpr const char* Card="bootstrap.card";
lv_obj_t* Surface(){
    auto* frame=Input::WindowFromTitle("Simulator [Size:640x480]");Input::Require(frame,"Bootstrap content canvas is missing");
    return lv_obj_get_child(EditorWindow::Content(frame),0);
}
PropertyWindow* Properties(){
    auto* data=static_cast<ObjectUserData*>(lv_obj_get_user_data(lv_obj_get_child(Surface(),0)));
    Input::Require(data&&data->toolTray,"Bootstrap content authoring metadata is missing");return data->toolTray->GetPropertyWindow();
}
std::vector<lv_obj_t*> Objects(){return Properties()->GetObjectTree()->GetObjects();}
int RootIndex(UI& editor,const char* key){
    const auto document=editor.ProjectDocument();
    for(size_t i=0;i<document.at("obj").size();++i){const auto& base=document.at("obj").at(i).at("base");
        if(base.value("design",json::object()).value("paletteIcon",std::string{})==key)return static_cast<int>(i);
    }
    throw std::runtime_error(std::string("Bootstrap root is missing: ")+key);
}
lv_obj_t* Root(UI& editor,const char* key){return Objects().at(static_cast<size_t>(RootIndex(editor,key)));}
lv_obj_t* Select(UI& editor,SdlSimulator& simulator,const char* key){editor.SelectObjectIds({RootIndex(editor,key)});Input::Drain(simulator);return Root(editor,key);}
void Click(lv_obj_t* root,const char* caption,SdlSimulator& simulator){
    auto* label=Input::FindLabel(root,caption);Input::Require(label,std::string("Bootstrap action is missing: ")+caption);
    Input::Click(Input::ParentButton(label),simulator);Input::Drain(simulator);
}
void Palette(UI& editor,SdlSimulator& simulator,const char* caption){
    editor.MenuAction("select-screen");auto* tray=Input::WindowFromTitle("Tool Tray");Input::Require(tray,"Bootstrap palette is missing");
    Click(EditorWindow::Content(tray),caption,simulator);
}
std::vector<lv_obj_t*> Labels(lv_obj_t* root){
    std::vector<lv_obj_t*> result;for(uint32_t i=0;i<lv_obj_get_child_count(root);++i){auto* child=lv_obj_get_child(root,i);if(lv_obj_has_class(child,&lv_label_class))result.push_back(child);}return result;
}
lv_obj_t* Button(lv_obj_t* root){
    for(uint32_t i=0;i<lv_obj_get_child_count(root);++i){auto* child=lv_obj_get_child(root,i);if(lv_obj_has_class(child,&lv_button_class))return child;}
    return nullptr;
}
lv_obj_t* Part(UI& editor,const char* key,const char* caption){
    auto* root=Root(editor,key);const auto labels=Labels(root);
    const size_t index=std::string(caption)=="Title"?0:std::string(caption)=="Detail"?2:1;
    if(std::string(caption)=="Button text"){
        auto* button=Button(root);Input::Require(button,"The Card action button is missing");const auto captions=Labels(button);
        Input::Require(captions.size()==1,"Editing a Card added a duplicate action caption");return captions[0];
    }
    Input::Require(labels.size()>index,"The component lost an authored content label");return labels[index];
}
lv_obj_t* Field(const char* caption){
    auto* properties=Properties()->ObjectPropWin()->GetWindow();auto* heading=Input::FindLabel(properties,"Content");Input::Require(heading,"The parent Content section is missing");
    auto* field=Input::FindField(lv_obj_get_parent(heading),caption);Input::Require(field,std::string("Parent content field is missing: ")+caption);return field;
}
void Type(lv_obj_t* field,const std::string& value,SdlSimulator& simulator){
    const auto old=std::string(lv_textarea_get_text(field));
    if(old.find('\n')==std::string::npos){Input::Replace(field,value,simulator);return;}
    Input::Click(field,simulator);Input::AssertFocused(field,simulator);Input::Key('a',SDL_SCANCODE_A,simulator,SDL_KMOD_CTRL);
    if(value.empty())Input::Key(SDLK_BACKSPACE,SDL_SCANCODE_BACKSPACE,simulator);else Input::Text(value.c_str(),simulator);
    Input::Require(std::string(lv_textarea_get_text(field))==value,"Multiline content did not accept physical keyboard replacement");
}
void Preserved(const json& before,const json& after){
    Input::Require(after.at("obj").size()==before.at("obj").size(),"A content edit changed the authored widget count");
    for(size_t i=0;i<before.at("obj").size();++i){const auto& a=before.at("obj").at(i);const auto& b=after.at("obj").at(i);
        Input::Require(a.at("oid")==b.at("oid")&&a.at("par")==b.at("par")&&a.at("base").at("name")==b.at("base").at("name"),"A content edit replaced, renamed or reparented document objects");
        auto oldStyles=a.at("base").value("nativeStyles",json::array()),newStyles=b.at("base").value("nativeStyles",json::array());
        const auto role=b.at("base").value("design",json::object()).value("bootstrapContentRole",std::string{});
        if(a.value("text",json())!=b.value("text",json())&&(role=="message"||role=="body"||role=="detail")){
            // Editing wrapping content deliberately restores automatic height;
            // all other authored styling and geometry remain untouched.
            for(auto* styles:{&oldStyles,&newStyles})for(auto& style:*styles)if(style.value("selector",0u)==0)style["values"].erase("height");
        }
        Input::Require(oldStyles==newStyles,"A content edit changed unrelated widget styles");
        for(const auto* property:{"bootstrapAction","events"})Input::Require(a.at("base").value(property,json())==b.at("base").value(property,json()),"A content edit changed widget events or the dismiss action");
    }
    Input::Require(before.value("fonts",json::array())==after.value("fonts",json::array()),"A content edit changed project fonts");
}
void Edit(UI& editor,SdlSimulator& simulator,const char* key,const char* caption,const std::string& value,bool history=false){
    Select(editor,simulator,key);auto* field=Field(caption);const auto old=std::string(lv_label_get_text(Part(editor,key,caption)));
    Input::Require(std::string(lv_textarea_get_text(field))==old,"The parent Content field does not show its child's current text");
    const auto before=editor.ProjectDocument();Type(field,value,simulator);Input::Drain(simulator);
    Input::Require(std::string(lv_label_get_text(Part(editor,key,caption)))==value,"Typing in a parent Content field did not update the live child label");
    if(value.find('\n')!=std::string::npos){auto* label=Part(editor,key,caption);Input::Require(lv_obj_get_height(label)>lv_obj_get_style_text_font(label,LV_PART_MAIN)->line_height,"Multiline component content was clipped to one line");}
    const auto after=editor.ProjectDocument();Preserved(before,after);
    if(history){
        Input::Require(editor.Undo(),"A content edit cannot be undone");Input::Drain(simulator);
        if(std::string(lv_label_get_text(Part(editor,key,caption)))!=old||editor.ProjectDocument()!=before)
            std::cerr<<"Content Undo "<<key<<" / "<<caption<<": expected "<<json(old)<<", restored "<<json(lv_label_get_text(Part(editor,key,caption)))<<'\n'<<json::diff(before,editor.ProjectDocument()).dump(2)<<'\n';
        Input::Require(std::string(lv_label_get_text(Part(editor,key,caption)))==old&&editor.ProjectDocument()==before,"One Undo did not restore the complete content edit");
        Input::Require(editor.Redo(),"A content edit cannot be redone");Input::Drain(simulator);
        Input::Require(editor.ProjectDocument()==after&&std::string(lv_label_get_text(Part(editor,key,caption)))==value,"Redo lost edited content or styles");
    }
}
std::string Read(const fs::path& path){std::ifstream stream(path,std::ios::binary);Input::Require(bool(stream),"The component test output is missing: "+path.u8string());return {std::istreambuf_iterator<char>(stream),{}};}
void Capture(SdlSimulator& simulator,const fs::path& path){
    Input::Drain(simulator);auto* renderer=static_cast<SDL_Renderer*>(lv_sdl_window_get_renderer(lv_display_get_default()));auto* image=SDL_RenderReadPixels(renderer,nullptr);Input::Require(image,"Cannot capture component content controls");
    const bool saved=SDL_SaveBMP(image,path.u8string().c_str());SDL_DestroySurface(image);Input::Require(saved,"Cannot save component content screenshot");
}
void Runtime(UI& editor,SdlSimulator& simulator){
    const auto authored=editor.ProjectDocument();editor.MenuAction("run-toggle");Input::Require(editor.Running(),"Edited component content could not start F6 preview");Input::Drain(simulator);
    auto* runtime=editor.RunRuntime();int dismiss=-1,toast=-1;
    for(const auto& record:authored.at("obj")){
        const int id=record.at("oid").get<int>();auto* object=lvgl_runtime_object(runtime,0,id);Input::Require(object,"F6 preview lost an authored component object");
        if(record.contains("text")){
            const auto text=record.at("text").get<std::string>();
            Input::Require(lv_obj_has_class(object,&lv_label_class)&&std::string(lv_label_get_text(object))==text,"F6 preview lost an edited component label");
            if(text.find('\n')!=std::string::npos)Input::Require(lv_obj_get_height(object)>lv_obj_get_style_text_font(object,LV_PART_MAIN)->line_height,"F6 preview clipped multiline component content");
        }
        if(record.at("base").value("bootstrapAction",std::string{})=="dismiss")dismiss=id;
        if(record.at("base").value("design",json::object()).value("paletteIcon",std::string{})==Toast)toast=id;
    }
    Input::Require(toast>=0&&dismiss>=0,"Toast dismissal controls were lost");
    lv_obj_send_event(lvgl_runtime_object(runtime,0,dismiss),LV_EVENT_CLICKED,nullptr);
    Input::Require(lv_obj_is_hidden(lvgl_runtime_object(runtime,0,toast)),"Editing Toast content removed its dismiss behavior");
    editor.MenuAction("run-stop");Input::Require(editor.ProjectDocument()==authored,"Running or dismissing an edited Toast changed the authored project");
}
void Legacy(UI& editor,SdlSimulator& simulator,NativeProjectDialogTest::Picker& picker,const fs::path& directory,const json& original){
    auto legacy=original;
    for(auto& object:legacy["obj"])if(object["base"].contains("design")){
        object["base"]["design"].erase("bootstrapContent");object["base"]["design"].erase("bootstrapContentRole");
    }
    editor.ApplyDocument(legacy);picker.Select(fs::absolute(directory/"bootstrap-content-legacy.json"));editor.MenuAction("save-as");picker.Check();
    const auto before=editor.ProjectDocument();const auto history=editor.HistoryLogicalBytes();
    for(const auto* key:{Toast,Statistic,Card}){Select(editor,simulator,key);Field("Title");}
    // Selection highlights legitimately invalidate the native style cache.
    // Authored data, undo history and the saved state must remain unchanged.
    Input::Require(editor.ProjectDocument()==before&&editor.HistoryLogicalBytes()==history&&!editor.Dirty(),"Selecting an older component authored role metadata or dirtied the project");
    Edit(editor,simulator,Toast,"Title",u8"Legacy café",true);
    Input::Require(editor.Undo(),"The older component edit could not be restored");Input::Drain(simulator);
    Input::Require(editor.ProjectDocument()==before,"Editing an older component changed unrelated content or metadata");
    editor.ApplyDocument(original);Input::Drain(simulator);
}
void Exports(const json& document,const fs::path& directory){
    for(const auto* target:{"9.6","9.5","9.3","9.2","9.1","8.3"}){
        CCodeGenerator generator;Input::Require(generator.LoadProject(document),"Cannot load edited component project for C export");generator.SetTargetVersion(target);
        const auto output=directory/(std::string("code")+std::string(target).erase(1,1));const bool exported=generator.ExportProject(output.u8string());Input::Require(exported,"Edited component C export failed for "+std::string(target)+": "+generator.GetLastError());
        const auto source=Read(output/"ui.c");
        for(const auto* text:{"Batch is ready.","ROOM TEMPERATURE","23.7","Updated moments ago","All systems online.","Open details"})Input::Require(source.find(text)!=std::string::npos,"C export omitted edited component content");
        for(const auto* text:{"A new report is ready to view.","TOTAL REVENUE","A flexible native card with editable content and actions."})Input::Require(source.find(text)==std::string::npos,"C export restored the component's example content");
        Input::Require(source.find("\\012")!=std::string::npos&&source.find("\\303\\251")!=std::string::npos,"C export lost multiline or UTF-8 content encoding");
        Input::Require(source.find("lv_bootstrap_create(")==std::string::npos,"Edited components require the recipe factory on the device");
    }
    MicroPythonCodeGenerator python;Input::Require(python.LoadProject(document),"Cannot load edited components for MicroPython");const bool exported=python.ExportProject((directory/"python").u8string());Input::Require(exported,"Edited component MicroPython export failed: "+python.GetLastError());
    const auto generated=json::parse(Read(directory/"python"/"ui.json"));const auto& records=generated.at("screens").at(0).at("obj");
    for(const auto& record:document.at("obj"))if(record.contains("text")){
        const auto found=std::find_if(records.begin(),records.end(),[&](const json& value){return value.at("oid")==record.at("oid");});
        Input::Require(found!=records.end()&&found->at("text")==record.at("text"),"MicroPython export lost edited component text");
    }
}
}

void CheckBootstrapContent(UI& editor,SdlSimulator& simulator,const fs::path& outputDirectory){
    fs::create_directories(outputDirectory);editor.ApplyDocument({{"canvas",{{"width",640},{"height",480}}},{"variables",json::array()},{"obj",json::array()}});
    auto* tray=Input::WindowFromTitle("Tool Tray");Input::Require(tray,"The widget palette is missing");Click(EditorWindow::Content(tray),"Bootstrap",simulator);
    Palette(editor,simulator,"Toast");Palette(editor,simulator,"Statistic card");Palette(editor,simulator,"Card");
    auto positioned=editor.ProjectDocument();
    for(const auto& placement:std::vector<std::pair<const char*,std::pair<int,int>>>{{Toast,{16,12}},{Statistic,{324,12}},{Card,{16,230}}}){
        auto& record=positioned["obj"][RootIndex(editor,placement.first)];record["base"]["coords"]["x"]=placement.second.first;record["base"]["coords"]["y"]=placement.second.second;
        auto& style=Serialization::ProjectDesign::Style(record);style["x"]=placement.second.first;style["y"]=placement.second.second;
    }
    editor.ApplyDocument(positioned);editor.MenuAction("fit-canvas");
    Edit(editor,simulator,Toast,"Title",u8"Brew ready – café",true);Edit(editor,simulator,Toast,"Message","Batch is ready.\nRemove the carafe.",true);
    Edit(editor,simulator,Statistic,"Title","ROOM TEMPERATURE");Edit(editor,simulator,Statistic,"Value",u8"23.7 °C",true);
    Edit(editor,simulator,Statistic,"Detail","",true);Edit(editor,simulator,Statistic,"Detail","Updated moments ago\nSensor A");
    Edit(editor,simulator,Card,"Title","Device overview");Edit(editor,simulator,Card,"Body","All systems online.\nPump ready.");Edit(editor,simulator,Card,"Button text","Open details",true);
    const auto document=editor.ProjectDocument();NativeProjectDialogTest::Picker picker;const auto file=fs::absolute(outputDirectory/"bootstrap-content.json");picker.Select(file);editor.MenuAction("save-as");picker.Check();
    Input::Require(json::parse(Read(file))==document&&!editor.Dirty(),"Saving parent-level content did not persist the complete document");
    editor.MenuAction("new");picker.Select(file);editor.MenuAction("open");picker.Check();Input::Drain(simulator);
    Input::Require(editor.ProjectDocument()==document&&!editor.Dirty(),"Reopening parent-level content changed the project");
    for(const auto* key:{Toast,Statistic,Card}){Select(editor,simulator,key);Input::Require(std::string(lv_textarea_get_text(Field("Title")))==lv_label_get_text(Part(editor,key,"Title")),"A reopened component inspector shows stale content");}
    Select(editor,simulator,Toast);auto* panel=Properties()->ObjectPropWin()->GetWindow();if(auto* title=Input::FindLabel(panel,"Content"))lv_obj_scroll_to_view_recursive(title,LV_ANIM_OFF);Capture(simulator,outputDirectory/"toast-content.bmp");
    Select(editor,simulator,Statistic);panel=Properties()->ObjectPropWin()->GetWindow();if(auto* title=Input::FindLabel(panel,"Content"))lv_obj_scroll_to_view_recursive(title,LV_ANIM_OFF);Capture(simulator,outputDirectory/"statistic-card-content.bmp");
    const auto binary=Serialization::Protobuf::Encode(Serialization::EntityKind::Project,"project",document);Input::Require(Serialization::Protobuf::Decode(binary).data==document,"Protobuf lost edited component content");
    {std::ofstream stream(outputDirectory/"bootstrap-content.pb",std::ios::binary);stream.write(reinterpret_cast<const char*>(binary.data()),static_cast<std::streamsize>(binary.size()));}
#if LVSERIAL_USE_XML
    const auto xml=Serialization::Xml::Encode(Serialization::EntityKind::Project,"project",document);Input::Require(Serialization::Xml::Decode(xml).data==document,"XML lost edited component content");{std::ofstream stream(outputDirectory/"bootstrap-content.xml");stream<<xml;}
#endif
    Legacy(editor,simulator,picker,outputDirectory,document);Exports(document,outputDirectory);Runtime(editor,simulator);
    std::cout<<"Bootstrap content: Toast, Statistic card and Card parent fields; physical typing, UTF-8/multiline/empty text, live preview, Undo/Redo, native save/open, Protobuf/XML, six C targets, MicroPython and Toast dismissal passed\n";
}
