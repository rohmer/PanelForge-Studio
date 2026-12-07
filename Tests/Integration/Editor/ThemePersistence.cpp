#include "ThemePersistence.h"
#include "EditorInputTest.h"
#include "NativeProjectDialogTest.h"
#include "../../../UICreator/Windows/UI.h"
#include "../../../UICreator/ProjectThemes/ThemeGallery.h"
#include "../../../UICreator/Utils/EditorWindow.h"
#include "../../../UICreator/Utils/SdlSimulator.h"
#include <Serialization/ObjectSerializer.h>
#include <Serialization/ProjectDesign.h>
#include <Serialization/ProjectScreens.h>
#include <fstream>
#include <iostream>
#include <string>

namespace {
namespace Input=EditorInputTest;
namespace Design=Serialization::ProjectDesign;
namespace Screens=Serialization::ProjectScreens;
namespace fs=std::filesystem;
json Widget(int id,const char* name,int x,int y,int width,int height){
    return {{"oid",id},{"par",-1},{"base",{{"name",name},{"drag",true},{"coords",{{"x",x},{"y",y},{"width",width},{"height",height}}}}}};
}
json Fixture(bool multiple){
    auto readout=Widget(0,"Readout",16,12,400,30);readout["text"]="Theme persistence";
    auto action=Widget(1,"Action",16,60,200,44);action["button"]={{"text","Continue"}};
    auto entry=Widget(2,"Entry",16,120,260,42);entry["textarea"]={{"text","Saved content"},{"oneLine",true}};
    auto panel=Widget(3,"Panel",310,60,130,110);
    json doc={{"canvas",{{"width",480},{"height",320}}},{"obj",json::array({readout,action,entry,panel})},{"variables",json::array()}};
    if(multiple){Screens::EnsureMulti(doc);auto second=doc["screens"][0];second["id"]="settings";second["name"]="Settings";doc["screens"].push_back(std::move(second));Screens::Select(doc,0);}
    return doc;
}
void Click(lv_obj_t* window,const char* caption,SdlSimulator& simulator){
    auto* label=Input::FindLabel(window,caption);Input::Require(label,std::string("Theme persistence action is missing: ")+caption);
    Input::Click(Input::ParentButton(label),simulator);Input::Drain(simulator);
}
void ApplyTheme(UI& editor,SdlSimulator& simulator,const char* id){
    editor.SelectObjectIds({});editor.MenuAction("theme-gallery");
    auto* gallery=Input::WindowFromTitle("Theme gallery");Input::Require(gallery,"Theme gallery did not open");
    auto* cards=lv_obj_get_child(EditorWindow::Content(gallery),0);lv_obj_t* selected=nullptr;
    const auto name=Design::Preset(id).at("name").get<std::string>();
    for(uint32_t i=0;i<lv_obj_get_child_count(cards);++i){auto* card=lv_obj_get_child(cards,i);if(Input::FindLabel(card,name.c_str())){selected=card;break;}}
    Input::Require(selected,"Selected theme card is missing: "+name);Input::Click(selected,simulator);
    Click(gallery,"Preview and apply...",simulator);auto* preview=Input::WindowFromTitle("Preview project theme");
    Input::Require(preview,"Theme preview did not open");Click(preview,"Apply preview",simulator);ProjectThemeWindow::Close();
    Input::Require(Design::ThemeId(editor.ProjectDocument())==id,"Applying preview did not commit the selected theme");
}
json Appearance(const json& record){
    const auto base=record.value("base",json::object());json styles=json::object();
    for(const auto& style:base.value("nativeStyles",json::array())){
        auto values=json::object();
        for(const auto& item:style.at("values").items()){
            const auto& key=item.key();
            if(key.find("color")!=std::string::npos||key.rfind("pad_",0)==0||key=="radius"||key=="bg_opa")values[key]=item.value();
        }
        if(!values.empty())styles[std::to_string(style.value("selector",0u))]=std::move(values);
    }
    return {{"name",base.value("name",std::string{})},{"design",base.value("design",json::object())},{"styles",std::move(styles)}};
}
json ThemeState(const json& doc){
    auto page=[](const json& source){json result={{"canvas",Appearance(source.at("canvas"))},{"widgets",json::array()}};for(const auto& record:source.at("obj"))result["widgets"].push_back(Appearance(record));return result;};
    json result={{"projectTheme",doc.value("projectTheme",json::object())},{"pages",json::array()}};
    if(Screens::Multiple(doc))for(const auto& screen:doc.at("screens"))result["pages"].push_back(page(screen));
    else result["pages"].push_back(page(doc));
    return result;
}
lv_obj_t* Canvas(const json& doc){
    const auto& size=doc.at("canvas");const auto title="Simulator [Size:"+std::to_string(size.at("width").get<int>())+"x"+std::to_string(size.at("height").get<int>())+"]";
    auto* frame=Input::WindowFromTitle(title.c_str());Input::Require(frame,"The saved screen canvas is missing");return lv_obj_get_child(EditorWindow::Content(frame),0);
}
void LiveAppearance(lv_obj_t* widget,const json& record){
    auto copy=record;const auto& style=Design::Style(copy);
    const auto name=record.value("base",json::object()).value("name",std::string("canvas"));
    auto color=[&](const char* property,lv_color_t actual){if(style.contains(property))Input::Require((lv_color_to_u32(actual)&0xffffffu)==(style.at(property).get<unsigned>()&0xffffffu),"The loaded "+name+" does not display its saved "+property);};
    color("bg_color",lv_obj_get_style_bg_color(widget,LV_PART_MAIN));
    color("text_color",lv_obj_get_style_text_color(widget,LV_PART_MAIN));
    color("border_color",lv_obj_get_style_border_color(widget,LV_PART_MAIN));
    if(style.contains("radius"))Input::Require(lv_obj_get_style_radius(widget,LV_PART_MAIN)==style.at("radius").get<int>(),"The loaded widget lost its theme radius");
}
void LivePage(UI& editor,SdlSimulator& simulator){
    Input::Drain(simulator);const auto doc=editor.ProjectDocument();auto* canvas=Canvas(doc);LiveAppearance(canvas,doc.at("canvas"));
    if(doc.at("obj").empty())return;
    auto* first=lv_obj_get_child(canvas,0);auto* data=first?static_cast<ObjectUserData*>(lv_obj_get_user_data(first)):nullptr;
    Input::Require(data&&data->toolTray,"The saved screen has no authored objects");
    const auto objects=data->toolTray->GetPropertyWindow()->GetObjectTree()->GetObjects();
    Input::Require(objects.size()==doc.at("obj").size(),"The loaded screen lost authored objects");
    for(size_t i=0;i<objects.size();++i)LiveAppearance(objects[i],doc.at("obj").at(i));
}
json Read(const fs::path& path){std::ifstream file(path);Input::Require(bool(file),"The themed project was not saved");return json::parse(file);}
void Save(UI& editor,NativeProjectDialogTest::Picker& picker,const fs::path& path){
    picker.Select(path);editor.MenuAction("save-as");picker.Check();Input::Require(!editor.Dirty(),"Saving the themed project left it dirty");
}
void Reopen(UI& editor,SdlSimulator& simulator,NativeProjectDialogTest::Picker& picker,const fs::path& path,const json& expected){
    editor.MenuAction("new");editor.ApplyDocument(Fixture(false));ApplyTheme(editor,simulator,"rose-light");
    picker.Select(path);editor.MenuAction("open");picker.Check();Input::Drain(simulator);
    const auto actual=ThemeState(editor.ProjectDocument());
    Input::Require(actual==expected,"Opening the saved project lost its palette, shared tokens or widget/canvas theme styles: "+json::diff(expected,actual).dump());
    Input::Require(!editor.Dirty()&&!editor.CanUndo(),"Opening the themed project was dirty or retained another project's history");LivePage(editor,simulator);
}
void AddButton(UI& editor,SdlSimulator& simulator){
    editor.SelectObjectIds({});auto* tray=Input::WindowFromTitle("Tool Tray");Input::Require(tray,"Widget palette is missing");
    const auto count=editor.ProjectDocument().at("obj").size();Click(EditorWindow::Content(tray),"Button",simulator);
    auto doc=editor.ProjectDocument();Input::Require(doc.at("obj").size()==count+1,"Adding a widget after reopening did not add one button");
    const auto& button=doc.at("obj").back();const auto tokens=Design::Tokens(doc,Design::ThemeId(doc));auto copy=button;
    Input::Require(button.at("base").at("design").at("theme").at("preset")=="project"&&
        (Design::Style(copy).at("bg_color").get<unsigned>()&0xffffffu)==tokens.at("primary"),"A new widget did not inherit the reopened project theme");
    LivePage(editor,simulator);
}
}

void CheckThemePersistence(UI& editor,SdlSimulator& simulator,const fs::path& outputDirectory,const fs::path& project){
    fs::create_directories(outputDirectory);NativeProjectDialogTest::Picker picker;
    for(const auto* id:{"ocean-dark","lagoon-light","aurora-dark"}){
        editor.ApplyDocument(Fixture(false));ApplyTheme(editor,simulator,id);LivePage(editor,simulator);
        const auto expected=ThemeState(editor.ProjectDocument());const auto path=fs::absolute(outputDirectory/(std::string(id)+".json"));
        Save(editor,picker,path);Input::Require(ThemeState(Read(path))==expected,"Save omitted single-screen theme information");
        Reopen(editor,simulator,picker,path,expected);AddButton(editor,simulator);
        const auto withNew=ThemeState(editor.ProjectDocument());editor.MenuAction("save");
        Input::Require(ThemeState(Read(path))==withNew,"Saving a new widget lost the restored theme");Reopen(editor,simulator,picker,path,withNew);
    }
    editor.ApplyDocument(Fixture(true));ApplyTheme(editor,simulator,"ocean-dark");
    auto doc=editor.ProjectDocument();Design::SetToken(doc,"ocean-dark","primary",0x126247);Design::SetToken(doc,"ocean-dark","background",0x102132);
    Design::Style(doc["screens"][1]["obj"][1])["bg_color"]=0xff8a296bu;Screens::Select(doc,0);editor.ApplyDocument(std::move(doc));
    const auto expected=ThemeState(editor.ProjectDocument());const auto path=fs::absolute(outputDirectory/"multi-screen.json");Save(editor,picker,path);
    Input::Require(ThemeState(Read(path))==expected,"Save lost inactive-screen styles or shared-token overrides");Reopen(editor,simulator,picker,path,expected);
    for(size_t i:{1u,0u,1u}){Input::Require(editor.SelectScreen(i),"Could not switch the restored themed screen");LivePage(editor,simulator);Input::Require(ThemeState(editor.ProjectDocument())==expected,"Switching screens changed saved theme data");}
    AddButton(editor,simulator);auto updated=editor.ProjectDocument();Design::SetToken(updated,"ocean-dark","primary",0x3456a7);Screens::SyncAlias(updated);editor.ApplyDocument(std::move(updated));
    auto after=editor.ProjectDocument();auto local=after["screens"][1]["obj"][1];auto shared=after["screens"][0]["obj"][1];
    Input::Require((Design::Style(local).at("bg_color").get<unsigned>()&0xffffffu)==0x8a296b&&
        (Design::Style(shared).at("bg_color").get<unsigned>()&0xffffffu)==0x3456a7,"Shared tokens stopped updating after reopen or overwrote a local widget color");
    const auto final=ThemeState(after);editor.MenuAction("save");Input::Require(ThemeState(Read(path))==final,"Saving after screen edits lost theme data");Reopen(editor,simulator,picker,path,final);
    Input::Require(editor.SelectScreen(1),"Could not restore the screen with a local color override");LivePage(editor,simulator);
    if(!project.empty()){
        const auto source=Read(project);const auto sourceTheme=ThemeState(source);
        picker.Select(project);editor.MenuAction("open");picker.Check();LivePage(editor,simulator);
        const auto loaded=ThemeState(editor.ProjectDocument());
        Input::Require(loaded==sourceTheme,"Opening the provided project changed its theme: "+json::diff(sourceTheme,loaded).dump());
        const auto copy=fs::absolute(outputDirectory/"provided-project-copy.json");Save(editor,picker,copy);
        Input::Require(ThemeState(Read(copy))==loaded,"Saving a copy changed the provided project's theme");Reopen(editor,simulator,picker,copy,loaded);
        for(size_t i=0;i<editor.ScreenCount();++i){Input::Require(editor.SelectScreen(i),"Could not open a provided project screen");LivePage(editor,simulator);}
        auto changed=editor.ProjectDocument();const auto id=Design::ThemeId(changed);Design::SetToken(changed,id,"primary",0x126247);Screens::SyncAlias(changed);editor.ApplyDocument(std::move(changed));
        const auto changedTheme=ThemeState(editor.ProjectDocument());editor.MenuAction("save");Reopen(editor,simulator,picker,copy,changedTheme);
        Input::Require(Read(project)==source,"The verification modified the original provided project");
        std::cout<<"Provided project theme verified through native Open/Save copy/reopen, live colors and shared-token edit; original preserved\n";
    }
    std::cout<<"Theme persistence: gallery Apply preview, native Save As/Save/Open, dark/light palettes, canvas and widget colors, multi-screen switching, token and local overrides, and new-widget inheritance passed\n";
}
