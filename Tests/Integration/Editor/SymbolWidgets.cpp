#include "SymbolWidgets.h"
#include "EditorInputTest.h"
#include "NativeProjectDialogTest.h"
#include "../../../UICreator/Windows/UI.h"
#include "../../../UICreator/Utils/SdlSimulator.h"
#include "../../../UICreator/Utils/EditorWindow.h"
#include "../../../UICreator/Utils/ObjectIcons.h"
#include "../../../UICreator/Symbols/SymbolAssets.h"
#include "../../../UICreator/Symbols/SymbolPicker.h"
#include "../../../UICreator/Symbols/SymbolResize.h"
#include "../../../CodeGeneration/CCodeGenerator.h"
#include "../../../CodeGeneration/MicroPythonCodeGenerator.h"
#include <Serialization/ObjectSerializer.h>
#include <Serialization/ProjectScreens.h>
#include <Serialization/Protobuf.h>
#include <Serialization/Xml.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>

namespace {
namespace Input=EditorInputTest;
namespace fs=std::filesystem;
struct Geometry {int x,y,width,height;};
struct Point {float x,y;};
Geometry Read(lv_obj_t* object){lv_obj_update_layout(object);return {lv_obj_get_x(object),lv_obj_get_y(object),lv_obj_get_width(object),lv_obj_get_height(object)};}
bool Equal(Geometry a,Geometry b){return a.x==b.x&&a.y==b.y&&a.width==b.width&&a.height==b.height;}
lv_obj_t* SymbolCanvas(){auto* frame=Input::WindowFromTitle("Simulator [Size:480x320]");Input::Require(frame,"Symbol canvas is missing");return lv_obj_get_child(EditorWindow::Content(frame),0);}
PropertyWindow* Properties(){auto* root=lv_obj_get_child(SymbolCanvas(),0);auto* data=root?static_cast<ObjectUserData*>(lv_obj_get_user_data(root)):nullptr;Input::Require(data&&data->toolTray,"Symbol authoring metadata is missing");return data->toolTray->GetPropertyWindow();}
std::vector<lv_obj_t*> Objects(){return Properties()->GetObjectTree()->GetObjects();}
lv_obj_t* Object(size_t id){return Objects().at(id);}
void Click(lv_obj_t* root,const char* name,SdlSimulator& simulator){auto* label=Input::FindLabel(root,name);Input::Require(label,std::string("Symbol control is missing: ")+name);Input::Click(Input::ParentButton(label),simulator);Input::Drain(simulator);}
void Palette(const char* name,SdlSimulator& simulator){auto* tray=Input::WindowFromTitle("Tool Tray");Input::Require(tray,"Symbol palette is missing");Click(EditorWindow::Content(tray),name,simulator);}
std::string SymbolId(lv_obj_t* image){return Serialization::ObjectSerializer::SerializeObject(image).at("img").at("symbol").at("id").get<std::string>();}
void Pick(SdlSimulator& simulator,const char* id,bool apply=true){
    Click(Properties()->ObjectPropWin()->GetWindow(),"Choose symbol...",simulator);
    auto* picker=Input::WindowFromTitle("Choose symbol");Input::Require(picker&&SymbolPicker::IsOpen(),"The visual symbol picker did not open");
    auto* search=Input::FindPlaceholder(picker,"Search symbols...");Input::Require(search,"Symbol search is missing");
    const auto& choice=SymbolAssets::Find(id);const auto style=choice.at("style").get<std::string>();
    lv_obj_t* filter=nullptr;for(auto* dropdown:Input::Fields(picker,&lv_dropdown_class))if(std::string(lv_dropdown_get_options(dropdown))=="All styles\nSolid\nRegular\nBrands")filter=dropdown;
    Input::Require(filter,"Symbol style filter is missing");lv_dropdown_set_selected(filter,style=="solid"?1:style=="regular"?2:3);lv_obj_send_event(filter,LV_EVENT_VALUE_CHANGED,nullptr);
    Input::Replace(search,id,simulator);
    const auto name=choice.at("name").get<std::string>();Click(picker,name.c_str(),simulator);
    Click(picker,apply?"Apply symbol":"Cancel",simulator);Input::Require(!SymbolPicker::IsOpen(),"Closing the symbol picker left it active");
}
void Pointer(SdlSimulator& simulator,Uint32 type,Point point){
    SDL_Event event{};event.type=type;const auto window=SDL_GetWindowID(lv_sdl_window_get_window(lv_display_get_default()));
    if(type==SDL_EVENT_MOUSE_MOTION){event.motion.windowID=window;event.motion.x=point.x;event.motion.y=point.y;}
    else{event.button.windowID=window;event.button.button=SDL_BUTTON_LEFT;event.button.down=type==SDL_EVENT_MOUSE_BUTTON_DOWN;event.button.x=point.x;event.button.y=point.y;}
    Input::Require(SDL_PushEvent(&event),"Cannot queue symbol resize pointer input");Input::Drain(simulator);lv_obj_update_layout(lv_screen_active());
}
Point Edge(lv_obj_t* object){lv_obj_update_layout(lv_screen_active());lv_area_t bounds{};lv_obj_get_coords(object,&bounds);lv_obj_get_transformed_area(object,&bounds,LV_OBJ_POINT_TRANSFORM_FLAG_RECURSIVE);return {float(bounds.x2-1),float(bounds.y2-1)};}
Point Scale(lv_obj_t* object){Point scale{1,1};for(;object;object=lv_obj_get_parent(object)){scale.x*=lv_obj_get_style_transform_scale_x(object,LV_PART_MAIN)/256.0f;scale.y*=lv_obj_get_style_transform_scale_y(object,LV_PART_MAIN)/256.0f;}return scale;}
void Drag(SdlSimulator& simulator,lv_obj_t* object,int dx,int dy,bool release=true){const auto start=Edge(object),scale=Scale(object);const Point finish{start.x+dx*scale.x,start.y+dy*scale.y};Pointer(simulator,SDL_EVENT_MOUSE_MOTION,start);Pointer(simulator,SDL_EVENT_MOUSE_BUTTON_DOWN,start);Pointer(simulator,SDL_EVENT_MOUSE_MOTION,finish);if(release)Pointer(simulator,SDL_EVENT_MOUSE_BUTTON_UP,finish);}
std::string ReadFile(const fs::path& path){std::ifstream file(path,std::ios::binary);Input::Require(bool(file),"Missing symbol output: "+path.u8string());return {std::istreambuf_iterator<char>(file),{}};}
void Image(lv_obj_t* image){
    Input::Require(lv_obj_has_class(image,&lv_image_class)&&SymbolAssets::IsSymbol(image),"A symbol is not a native LVGL image");
    const auto record=Serialization::ObjectSerializer::SerializeObject(image);const auto& pixels=record.at("img");
    Input::Require(pixels.at("srcType")==0&&pixels.at("cf")==LV_COLOR_FORMAT_A8&&pixels.at("data").is_string()&&!pixels.at("data").get_ref<const std::string&>().empty(),"The symbol was not saved as embedded alpha pixels");
    Input::Require(!pixels.contains("sym")&&!pixels.contains("fileName"),"The symbol depends on an icon font or external file");
    Input::Require(lv_image_src_get_type(lv_image_get_src(image))==LV_IMAGE_SRC_VARIABLE,"The live symbol is not backed by an image descriptor");
    Input::Require(lv_image_get_inner_align(image)==LV_IMAGE_ALIGN_CONTAIN,"Symbol resizing does not preserve image aspect ratio");
}
void Sharp(lv_obj_t* image){
    const auto record=Serialization::ObjectSerializer::SerializeObject(image).at("img");
    const auto geometry=Read(image);const int resolution=std::clamp((std::max)(geometry.width,geometry.height),8,512);
    Input::Require(record.at("w")==resolution&&record.at("h")==resolution,"A resized symbol retained a blurry bitmap at its previous resolution");
}
void Capture(SdlSimulator& simulator,const fs::path& path){Input::Drain(simulator);auto* renderer=static_cast<SDL_Renderer*>(lv_sdl_window_get_renderer(lv_display_get_default()));auto* frame=SDL_RenderReadPixels(renderer,nullptr);Input::Require(frame,"Cannot capture symbol widgets");const bool saved=SDL_SaveBMP(frame,path.u8string().c_str());SDL_DestroySurface(frame);Input::Require(saved,"Cannot save symbol preview");}
void CheckScaled(lv_obj_t* button,Geometry original,int innerWidth,int innerHeight){
    const auto actual=Read(SymbolAssets::ButtonSymbol(button));const double sx=lv_obj_get_content_width(button)/double(innerWidth),sy=lv_obj_get_content_height(button)/double(innerHeight),scale=(std::min)(sx,sy);
    const int width=static_cast<int>(std::lround(original.width*scale)),height=static_cast<int>(std::lround(original.height*scale));
    const int x=static_cast<int>(std::lround((original.x+original.width/2.0)*sx-width/2.0)),y=static_cast<int>(std::lround((original.y+original.height/2.0)*sy-height/2.0));
    Input::Require(std::abs(actual.width-width)<=1&&std::abs(actual.height-height)<=1&&std::abs(actual.x-x)<=1&&std::abs(actual.y-y)<=1,"Resizing the Symbol Button did not scale and position its image with the content box");
}
void Drafts(UI& editor,SdlSimulator& simulator,const fs::path& directory,const json& original){
    auto project=original;Serialization::ProjectScreens::EnsureMulti(project);
    project["screens"].push_back({{"id","untouched"},{"name","Untouched"},{"canvas",{{"width",480},{"height",320}}},{"obj",json::array()}});
    Serialization::ProjectScreens::Select(project,0);editor.ApplyDocument(project);editor.SelectObjectIds({0});Input::Drain(simulator);
    NativeProjectDialogTest::Picker picker;picker.Select(fs::absolute(directory/"symbol-drafts-multi-screen.json"));editor.MenuAction("save-as");picker.Check();
    const auto before=editor.ProjectDocument();const auto revision=editor.DocumentRevision();const auto history=editor.HistoryLogicalBytes();Input::Require(!editor.Dirty(),"The symbol draft fixture was not saved cleanly");
    auto* color=Input::FindPlaceholder(Properties()->ObjectPropWin()->GetWindow(),"#RRGGBB");Input::Require(color,"Symbol color draft is missing");Input::Replace(color,"#123456",simulator);
    Input::Require(editor.ProjectDocument()==before&&editor.DocumentRevision()==revision&&editor.HistoryLogicalBytes()==history&&!editor.Dirty(),"Typing an unapplied symbol color modified the saved project, inactive screen or history");
    Click(Properties()->ObjectPropWin()->GetWindow(),"Choose symbol...",simulator);auto* pickerWindow=Input::WindowFromTitle("Choose symbol");Input::Require(pickerWindow,"Symbol draft picker is missing");
    auto* search=Input::FindPlaceholder(pickerWindow,"Search symbols...");Input::Require(search,"Symbol draft search is missing");Input::Replace(search,"solid/heart",simulator);
    auto dropdowns=Input::Fields(pickerWindow,&lv_dropdown_class);Input::Require(!dropdowns.empty(),"Symbol draft style filter is missing");lv_dropdown_set_selected(dropdowns.front(),1);lv_obj_send_event(dropdowns.front(),LV_EVENT_VALUE_CHANGED,nullptr);Input::Drain(simulator);
    Click(pickerWindow,"Cancel",simulator);
    Input::Require(editor.ProjectDocument()==before&&editor.DocumentRevision()==revision&&editor.HistoryLogicalBytes()==history&&!editor.Dirty(),"Searching, filtering or cancelling the symbol picker modified a clean multi-screen project or history");
    editor.ApplyDocument(original);Input::Drain(simulator);
}
void Runtime(UI& editor,SdlSimulator& simulator){
    auto document=editor.ProjectDocument();document["variables"]=json::array({{{"var",{{"name","symbol_clicks"},{"dataType",1},{"default",0},{"oid",-1},{"property",""}}}}});
    document["obj"][1]["base"]["events"]=json::array({{{"event","clicked"},{"action","increment_variable"},{"variable","symbol_clicks"},{"value",1}}});
    editor.ApplyDocument(document);const auto authored=editor.ProjectDocument();editor.MenuAction("run-toggle");Input::Require(editor.Running(),"Symbols could not start F6 runtime preview");Input::Drain(simulator);
    auto* runtime=editor.RunRuntime();auto* button=lvgl_runtime_object(runtime,0,1);auto* image=lvgl_runtime_object(runtime,0,2);
    Input::Require(button&&image&&lv_obj_has_class(button,&lv_button_class)&&lv_obj_has_class(image,&lv_image_class),"Runtime replaced a Symbol Button with custom controls");
    Input::Require(lv_image_src_get_type(lv_image_get_src(image))==LV_IMAGE_SRC_VARIABLE&&!lv_obj_is_clickable(image),"Runtime symbol pixels are missing or intercept button taps");
    lv_obj_update_layout(button);lv_area_t target{},preview{};lv_obj_get_coords(image,&target);lv_obj_get_coords(editor.RunImage(),&preview);
    const Point point{float(preview.x1+(target.x1+target.x2)/2),float(preview.y1+(target.y1+target.y2)/2)};
    Pointer(simulator,SDL_EVENT_MOUSE_MOTION,point);Pointer(simulator,SDL_EVENT_MOUSE_BUTTON_DOWN,point);Pointer(simulator,SDL_EVENT_MOUSE_BUTTON_UP,point);
    lvgl_runtime_value_t count{};Input::Require(lvgl_runtime_get_variable(runtime,"symbol_clicks",&count)&&count.integer_value==1,"Tapping the symbol did not invoke its button's clicked event exactly once");
    editor.MenuAction("run-stop");Input::Require(editor.ProjectDocument()==authored,"Runtime symbol input changed the authored project");
}
void Exports(const json& project,const fs::path& directory){
    for(const auto* target:{"9.6","9.5","9.3","9.2","9.1","8.3"}){
        CCodeGenerator generator;Input::Require(generator.LoadProject(project),"Cannot load symbol C project");generator.SetTargetVersion(target);
        const auto output=directory/(std::string("code")+std::string(target).erase(1,1));
        const bool exported=generator.ExportProject(output.u8string());
        Input::Require(exported,"Symbol C export failed for "+std::string(target)+": "+generator.GetLastError());
        const auto source=ReadFile(output/"ui.c");Input::Require(source.find("lv_image_create(")!=std::string::npos&&source.find("lv_button_create(")!=std::string::npos,"Symbols did not export as ordinary LVGL images/buttons");
        Input::Require(fs::exists(output/"Font-Awesome-NOTICE.txt"),"Symbol C export omitted Font Awesome attribution");
        const auto assets=ReadFile(output/"ui_assets.c");Input::Require(assets.find("lv_font_t")==std::string::npos&&assets.find("FT_")==std::string::npos,"Symbol C export included a font renderer or icon font");
    }
    MicroPythonCodeGenerator python;Input::Require(python.LoadProject(project)&&python.ExportProject((directory/"python").u8string()),"Symbol MicroPython export failed: "+python.GetLastError());
    Input::Require(fs::exists(directory/"python"/"Font-Awesome-NOTICE.txt"),"Symbol MicroPython export omitted Font Awesome attribution");
}
}

void CheckSymbolWidgets(UI& editor,SdlSimulator& simulator,const fs::path& outputDirectory){
    fs::create_directories(outputDirectory);Input::Require(SymbolAssets::Catalog().size()>2000,"The Font Awesome Free catalog is incomplete");
    editor.ApplyDocument({{"canvas",{{"width",480},{"height",320}}},{"variables",json::array()},{"obj",json::array()}});editor.MenuAction("zoom-reset");if(EditorGrid::active)EditorGrid::active->snapping=false;
    Palette("Symbol",simulator);Input::Require(editor.ProjectDocument().at("obj").size()==1,"The Symbol palette command added the wrong number of objects");Image(Object(0));
    Input::Require(ObjectIcons::ForObject(Object(0))==ObjectIcons::Widget(41),"Symbol hierarchy/palette icons differ");
    const auto before=editor.ProjectDocument();Pick(simulator,"solid/heart");Input::Require(SymbolId(Object(0))=="solid/heart","The symbol picker did not apply its choice");
    const auto picked=editor.ProjectDocument();Input::Require(editor.Undo()&&editor.ProjectDocument()==before,"Choosing a symbol was not one undoable change");Input::Require(editor.Redo()&&editor.ProjectDocument()==picked,"Symbol picker redo lost the image or symbol identity");
    Pick(simulator,"regular/star",false);Input::Require(editor.ProjectDocument()==picked,"Cancelling a symbol preview changed the widget");
    Pick(simulator,"brands/github");Image(Object(0));Pick(simulator,"solid/heart");
    auto* color=Input::FindPlaceholder(Properties()->ObjectPropWin()->GetWindow(),"#RRGGBB");Input::Require(color,"Symbol color property is missing");Input::Replace(color,"#33BB88",simulator);Click(Properties()->ObjectPropWin()->GetWindow(),"Apply color",simulator);
    Input::Require(editor.ProjectDocument()["obj"][0]["img"]["symbol"]["color"]==0x33bb88u,"The symbol color was not saved");
    editor.SelectObjectIds({});Palette("Symbol Button",simulator);Input::Require(editor.ProjectDocument().at("obj").size()==3,"A Symbol Button did not add a separate authored image child");
    Input::Require(SymbolAssets::IsButton(Object(1))&&SymbolAssets::ButtonSymbol(Object(1))==Object(2),"Symbol Button/image hierarchy is incorrect");
    Input::Require(lv_obj_is_clickable(Object(2)),"The authored symbol child cannot be selected independently");
    Input::Require(ObjectIcons::ForObject(Object(1))==ObjectIcons::Widget(42)&&ObjectIcons::ForObject(Object(2))==ObjectIcons::Widget(41),"Symbol Button hierarchy icons differ from the palette");Image(Object(2));
    Click(Properties()->ObjectPropWin()->GetWindow(),"Select symbol to edit",simulator);Input::Require(Properties()->GetSelectedObject()==Object(2)&&editor.SelectedObjectIds()==std::vector<int>{2},"Select symbol to edit did not select its hierarchy child");
    Pick(simulator,"solid/bolt");
    {EditorEdit::Scope edit;lv_obj_set_align(Object(0),LV_ALIGN_TOP_LEFT);lv_obj_set_pos(Object(0),20,25);lv_obj_set_pos(Object(1),220,70);lv_obj_set_size(Object(1),144,92);lv_obj_update_layout(SymbolCanvas());SymbolResize::Rebase(Object(1));}
    editor.SelectObjectIds({2});Input::Drain(simulator);const auto buttonBefore=Read(Object(1)),imageBefore=Read(Object(2));const auto beforeIndependent=editor.ProjectDocument();
    Drag(simulator,Object(2),12,8);Input::Require(Equal(Read(Object(1)),buttonBefore)&&Read(Object(2)).width==imageBefore.width+12&&Read(Object(2)).height==imageBefore.height+8,"Resizing only the selected symbol resized its button or failed to resize its image");Sharp(Object(2));
    Input::Require(editor.ProjectDocument()["obj"][2]["img"]["data"]!=beforeIndependent["obj"][2]["img"]["data"],"Resizing a symbol did not regenerate its embedded image pixels");
    const auto independent=editor.ProjectDocument();Input::Require(editor.Undo()&&editor.ProjectDocument()==beforeIndependent,"Independent symbol resize cannot be undone");Input::Require(editor.Redo()&&editor.ProjectDocument()==independent,"Independent symbol resize redo failed");
    editor.SelectObjectIds({1});Input::Drain(simulator);auto original=Read(Object(2));const int innerWidth=lv_obj_get_content_width(Object(1)),innerHeight=lv_obj_get_content_height(Object(1));const auto beforeTogether=editor.ProjectDocument();
    Drag(simulator,Object(1),48,32);CheckScaled(Object(1),original,innerWidth,innerHeight);Sharp(Object(2));const auto together=editor.ProjectDocument();
    Input::Require(editor.Undo()&&editor.ProjectDocument()==beforeTogether,"Combined button/symbol resize was not one undo step");Input::Require(editor.Redo()&&editor.ProjectDocument()==together,"Combined button/symbol resize redo failed");
    editor.SelectObjectIds({1});Input::Drain(simulator);const auto beforeCancel=editor.ProjectDocument();Drag(simulator,Object(1),20,13,false);Input::Key(SDLK_ESCAPE,SDL_SCANCODE_ESCAPE,simulator);Input::Require(editor.ProjectDocument()==beforeCancel,"Cancelling button resize left symbol size, position or alignment changes");
    editor.SelectObjectIds({1});Input::Drain(simulator);original=Read(Object(2));const int beforeWidth=lv_obj_get_content_width(Object(1)),beforeHeight=lv_obj_get_content_height(Object(1));
    auto* width=Input::FindField(Properties()->GetWindow(),"Width"),*height=Input::FindField(Properties()->GetWindow(),"Height");Input::Require(width&&height,"Symbol Button size properties are missing");
    const auto current=Read(Object(1));Input::Replace(width,std::to_string(current.width+20),simulator);Input::Replace(height,std::to_string(current.height+15),simulator);Input::Drain(simulator);CheckScaled(Object(1),original,beforeWidth,beforeHeight);
    Capture(simulator,outputDirectory/"symbols.bmp");
    NativeProjectDialogTest::Picker picker;const auto projectPath=fs::absolute(outputDirectory/"symbols-editor.json");picker.Select(projectPath);editor.MenuAction("save-as");picker.Check();const auto saved=editor.ProjectDocument();
    editor.MenuAction("new");picker.Select(projectPath);editor.MenuAction("open");picker.Check();Input::Drain(simulator);Input::Require(editor.ProjectDocument()==saved,"Saving/reopening symbols lost image pixels, metadata or geometry");Image(Object(0));Image(Object(2));
    Drafts(editor,simulator,outputDirectory,saved);
    const auto binary=Serialization::Protobuf::Encode(Serialization::EntityKind::Project,"project",saved);Input::Require(Serialization::Protobuf::Decode(binary).data==saved,"Symbol project failed Protobuf roundtrip");
    {std::ofstream stream(outputDirectory/"symbols-editor.pb",std::ios::binary);stream.write(reinterpret_cast<const char*>(binary.data()),static_cast<std::streamsize>(binary.size()));}
#if LVSERIAL_USE_XML
    const auto xml=Serialization::Xml::Encode(Serialization::EntityKind::Project,"project",saved);Input::Require(Serialization::Xml::Decode(xml).data==saved,"Symbol project failed XML roundtrip");{std::ofstream stream(outputDirectory/"symbols-editor.xml");stream<<xml;}
#endif
    Exports(saved,outputDirectory);Runtime(editor,simulator);
    // Bubbled child lifecycle events must not release the parent's sizing
    // observer. Removing the image leaves an ordinary usable button.
    editor.SelectObjectIds({2});
    {EditorEdit::Scope edit;lv_obj_set_event_bubble(Object(2),true);}
    editor.MenuAction("delete");Input::Drain(simulator);
    Input::Require(editor.ProjectDocument()["obj"].size()==2&&!SymbolAssets::ButtonSymbol(Object(1)),"Deleting only the symbol removed its button");
    {EditorEdit::Scope edit;lv_obj_set_width(Object(1),lv_obj_get_width(Object(1))+10);lv_obj_update_layout(Object(1));}
    Input::Require(SymbolAssets::IsButton(Object(1)),"A child deletion damaged the button's resize observer");
    std::cout<<"Symbol widgets: Font Awesome catalog, picker/search/styles/color, alpha-image storage, hierarchy selection, independent and combined resize, Escape/Undo/Redo, JSON/PB/XML, six C targets, MicroPython and F6 button taps passed\n";
}
