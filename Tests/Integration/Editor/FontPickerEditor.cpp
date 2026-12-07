#include "FontPickerEditor.h"
#include "EditorInputTest.h"
#include "NativeProjectDialogTest.h"
#include "../../../UICreator/Windows/UI.h"
#include "../../../UICreator/Fonts/FontPicker.h"
#include "../../../UICreator/Fonts/BuiltinFonts.h"
#include "../../../UICreator/Fonts/FontConverterWindow.h"
#include "../../../UICreator/Fonts/FontManagerWindow.h"
#include "../../../UICreator/Fonts/FontMemory.h"
#include "../../../UICreator/Utils/EditorWindow.h"
#include "../../../UICreator/Utils/EditorFocus.h"
#include "../../../UICreator/Utils/EditorEdit.h"
#include "../../../UICreator/Utils/SdlSimulator.h"
#include "../../../CodeGeneration/CCodeGenerator.h"
#include "../../../CodeGeneration/MicroPythonCodeGenerator.h"
#include <Serialization/ProjectScreens.h>
#include <Serialization/LVFont.h>
#include <Serialization/Protobuf.h>
#include <Serialization/Xml.h>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
namespace Input=EditorInputTest;
namespace fs=std::filesystem;
constexpr const char* InitialSample="The quick brown fox jumps over the lazy dog.\n0123456789  Aa Bb Cc";
json Fixture(){
    return {{"canvas",{{"width",480},{"height",320}}},{"variables",json::array()},
        {"obj",json::array({{{"oid",0},{"par",-1},{"text","Preview typography 0123"},
            {"base",{{"name","Typography"},{"drag",true},{"coords",{{"x",16},{"y",24},{"width",440},{"height",80}}}}}}})}};
}
lv_obj_t* Surface(){
    auto* frame=Input::WindowFromTitle("Simulator [Size:480x320]");Input::Require(frame,"Font picker canvas is missing");
    return lv_obj_get_child(EditorWindow::Content(frame),0);
}
PropertyWindow* Properties(){
    auto* data=static_cast<ObjectUserData*>(lv_obj_get_user_data(lv_obj_get_child(Surface(),0)));
    Input::Require(data&&data->toolTray,"The font picker fixture lost its authoring metadata");return data->toolTray->GetPropertyWindow();
}
lv_obj_t* Object(){return Properties()->GetObjectTree()->GetObjects().at(0);}
lv_obj_t* Picker(){auto* root=Input::WindowFromTitle("Choose font");Input::Require(root&&FontPicker::IsOpen(),"The visual font selector did not open");return root;}
void Click(lv_obj_t* root,const char* caption,SdlSimulator& simulator){
    auto* text=Input::FindLabel(root,caption);Input::Require(text,std::string("Font action is missing: ")+caption);
    Input::Click(Input::ParentButton(text),simulator);Input::Drain(simulator);
}
lv_obj_t* LabelOutsideTextareas(lv_obj_t* root,const std::string& text){
    if(lv_obj_has_class(root,&lv_label_class)&&std::string(lv_label_get_text(root))==text){
        bool input=false;for(auto* parent=lv_obj_get_parent(root);parent;parent=lv_obj_get_parent(parent))if(lv_obj_has_class(parent,&lv_textarea_class)){input=true;break;}
        if(!input)return root;
    }
    for(uint32_t i=0;i<lv_obj_get_child_count(root);++i)if(auto* found=LabelOutsideTextareas(lv_obj_get_child(root,i),text))return found;
    return nullptr;
}
lv_obj_t* PrefixLabel(lv_obj_t* root,const std::string& prefix){
    if(lv_obj_has_class(root,&lv_label_class)&&std::string(lv_label_get_text(root)).rfind(prefix,0)==0)return root;
    for(uint32_t i=0;i<lv_obj_get_child_count(root);++i)if(auto* found=PrefixLabel(lv_obj_get_child(root,i),prefix))return found;
    return nullptr;
}
lv_obj_t* Card(lv_obj_t* root,const std::string& name){
    if(lv_obj_has_class(root,&lv_label_class)&&std::string(lv_label_get_text(root))==name)if(auto* button=Input::ParentButton(root))return button;
    for(uint32_t i=0;i<lv_obj_get_child_count(root);++i)if(auto* found=Card(lv_obj_get_child(root,i),name))return found;return nullptr;
}
lv_obj_t* SelectedName(lv_obj_t* root,const std::string& name){
    if(lv_obj_has_class(root,&lv_label_class)&&std::string(lv_label_get_text(root))==name&&!Input::ParentButton(root)){
        bool input=false;for(auto* parent=lv_obj_get_parent(root);parent;parent=lv_obj_get_parent(parent))if(lv_obj_has_class(parent,&lv_textarea_class)){input=true;break;}
        if(!input)return root;
    }
    for(uint32_t i=0;i<lv_obj_get_child_count(root);++i)if(auto* found=SelectedName(lv_obj_get_child(root,i),name))return found;return nullptr;
}
std::set<std::string> VisibleBuiltinNames(){
    std::set<std::string> names;for(const auto& entry:BuiltinFonts::Catalog())if(Card(Picker(),entry.name))names.insert(entry.name);return names;
}
template<class Predicate> void Wait(SdlSimulator& simulator,Predicate ready,const char* message){
    const auto deadline=SDL_GetTicks()+30000;
    do{Input::Require(simulator.ProcessEvents(),"The editor stopped during font preview");if(ready())return;SDL_Delay(3);}while(SDL_GetTicks()<deadline);
    throw std::runtime_error(message);
}
void Ready(SdlSimulator& simulator,const std::string& sample=InitialSample){
    Wait(simulator,[&]{auto* root=Input::WindowFromTitle("Choose font");auto* use=root?Input::ParentButton(Input::FindLabel(root,"Use font")):nullptr;return root&&use&&!lv_obj_has_state(use,LV_STATE_DISABLED)&&PrefixLabel(root,"Preview ready")&&LabelOutsideTextareas(root,sample);},"The selected font never produced its live preview");
}
lv_obj_t* PixelSize(){auto* field=Input::FindField(Picker(),"Size (px)");Input::Require(field,"The font picker has no pixel-size field");return field;}
const lv_font_t* PreviewFont(const std::string& sample=InitialSample){auto* label=LabelOutsideTextareas(Picker(),sample);Input::Require(label,"The selected font has no rendered preview");return lv_obj_get_style_text_font(label,LV_PART_MAIN);}
const lv_font_t* SetPixels(int pixels,SdlSimulator& simulator,const std::string& sample=InitialSample){
    auto* field=PixelSize();Input::Require(!lv_obj_has_state(field,LV_STATE_DISABLED),"The selected font's pixel-size field is disabled");
    const auto value=std::to_string(pixels);Input::Replace(field,value,simulator);Ready(simulator,sample);
    Input::Require(std::string(lv_textarea_get_text(field))==value,"The pixel-size field changed the requested size");return PreviewFont(sample);
}
void InvalidPixels(const char* value,SdlSimulator& simulator){
    Input::Replace(PixelSize(),value,simulator);
    Wait(simulator,[&]{auto* root=Picker();auto* use=Input::ParentButton(Input::FindLabel(root,"Use font"));return use&&lv_obj_has_state(use,LV_STATE_DISABLED)&&(PrefixLabel(root,"Enter a whole pixel size from 1 to 256.")||PrefixLabel(root,"Choose a font size from 1 to 256 pixels."));},"An invalid pixel size remained applicable or had no validation message");
}
lv_obj_t* Search(){auto* field=Input::FindPlaceholder(Picker(),"Search fonts...");Input::Require(field,"Font search is missing");return field;}
void SelectCard(const std::string& name,SdlSimulator& simulator){
    Input::Replace(Search(),name,simulator);
    // Fixture names identify one choice. Wait for the debounced filter even
    // when its card was already visible, so it cannot be recreated mid-click.
    Wait(simulator,[&]{return PrefixLabel(Picker(),"1 fonts  |  Page 1 of 1")&&Card(Picker(),name);},"Font search did not settle on the selected family's card");
    Input::Click(Card(Picker(),name),simulator);Ready(simulator);Input::Require(SelectedName(Picker(),name),"Clicking a font card did not select its family preview: "+name);
}
void OpenWidget(SdlSimulator& simulator){
    auto* field=Input::FindField(Properties()->ObjectPropWin()->GetWindow(),"Font",&lv_dropdown_class);
    Input::Require(field,"Widget font selection is missing");Input::Click(field,simulator);Picker();
}
void OpenWidgetButton(SdlSimulator& simulator){Click(Properties()->ObjectPropWin()->GetWindow(),"Choose font...",simulator);Picker();}
void OpenWidgetKey(SdlSimulator& simulator,SDL_Keycode key,SDL_Scancode scan){
    auto* field=Input::FindField(Properties()->ObjectPropWin()->GetWindow(),"Font",&lv_dropdown_class);Input::Require(field,"Keyboard font selection is missing");
    lv_obj_scroll_to_view_recursive(field,LV_ANIM_OFF);FocusEditorControl(Properties()->GetKBGroup(),field);Input::AssertFocused(field,simulator);
    Input::Key(key,scan,simulator);Picker();Input::Require(!lv_dropdown_is_open(field),"Keyboard font activation opened the legacy dropdown instead of the visual selector");
}
void Cancel(SdlSimulator& simulator){Click(Picker(),"Cancel",simulator);Input::Require(!FontPicker::IsOpen(),"Cancel left the font selector open");}
void Capture(SdlSimulator& simulator,const fs::path& path){
    Input::Drain(simulator);auto* renderer=static_cast<SDL_Renderer*>(lv_sdl_window_get_renderer(lv_display_get_default()));
    auto* frame=SDL_RenderReadPixels(renderer,nullptr);Input::Require(frame,"Cannot capture the visual font selector");const bool saved=SDL_SaveBMP(frame,path.u8string().c_str());SDL_DestroySurface(frame);Input::Require(saved,"Cannot save font selector screenshot");
}
size_t ScreenBytes(SdlSimulator& simulator){
    const auto deadline=SDL_GetTicks()+270;do{simulator.ProcessEvents();}while(SDL_GetTicks()<deadline);
    auto* frame=Input::WindowFromTitle("Simulator [Size:480x320]");auto* badge=frame?PrefixLabel(EditorWindow::Header(frame),"Screen Memory: "):nullptr;
    Input::Require(badge,"Screen Memory is missing during font selection");return std::stoull(std::string(lv_label_get_text(badge)).substr(std::string("Screen Memory: ").size()));
}
size_t FontBytes(const lv_font_t* font){ScreenFontMemory memory;memory.Begin();memory.Include(font);return memory.End();}
void Unchanged(UI& editor,const json& document,size_t history,bool dirty,const char* message){
    Input::Require(editor.ProjectDocument()==document&&editor.HistoryLogicalBytes()==history&&editor.Dirty()==dirty,message);
}
void ChooseDropdown(lv_obj_t* root,const char* caption,const std::string& value,SdlSimulator& simulator){
    auto* field=Input::FindField(root,caption,&lv_dropdown_class);Input::Require(field,std::string("Font dropdown is missing: ")+caption);
    const int index=lv_dropdown_get_option_index(field,value.c_str());Input::Require(index>=0,"A font dropdown option is missing: "+value);
    lv_dropdown_set_selected(field,index);lv_obj_send_event(field,LV_EVENT_VALUE_CHANGED,nullptr);Input::Drain(simulator);
}
void DefaultCard(SdlSimulator& simulator){
    auto* text=PrefixLabel(Picker(),"Default");Input::Require(text,"The font selector has no inherited/default choice");Input::Click(Input::ParentButton(text),simulator);Ready(simulator);
}
std::string Read(const fs::path& path){std::ifstream file(path,std::ios::binary);Input::Require(bool(file),"The font picker output is missing: "+path.u8string());return {std::istreambuf_iterator<char>(file),{}};}
std::string BundledNotice(const BuiltinFonts::Entry& font){
    const auto catalog=json::parse(Read(font.path.parent_path()/"catalog.json"));
    for(const auto& entry:catalog.at("fonts"))if(entry.at("id")==font.id)return Read(font.path.parent_path()/fs::u8path(entry.at("licenseFile").get<std::string>()));
    throw std::runtime_error("The selected built-in font has no bundled license notice");
}
void CheckExportNotice(const fs::path& directory,const std::string& usedId,const std::string& unusedId,const std::string& completeLicense){
    const auto notice=Read(directory/"font-licenses"/(usedId+"-LICENSE.txt"));
    Input::Require(notice.find(completeLicense)!=std::string::npos,"Font export omitted or truncated the complete bundled OFL notice");
    Input::Require(notice.find("UNUSED_PREVIEW_FONT_LICENSE_MUST_NOT_EXPORT")==std::string::npos&&!fs::exists(directory/"font-licenses"/(unusedId+"-LICENSE.txt")),"Font export included an unused font's license notice");
}
void CloseWindow(lv_obj_t* window,SdlSimulator& simulator){Input::Click(EditorWindow::CloseButton(window),simulator);Input::Drain(simulator);}
void StylePicker(UI& editor,SdlSimulator& simulator,const std::string& projectName,const std::string& projectId){
    auto* properties=Input::WindowFromTitle("Properties");Input::Require(properties,"The style inspector is missing");
    lv_obj_t* toggle=nullptr;const auto find=[&](const auto& self,lv_obj_t* object)->void{
        if(lv_obj_has_class(object,&lv_checkbox_class)&&std::string(lv_checkbox_get_text(object))=="Styles by part and state")toggle=object;
        for(uint32_t i=0;i<lv_obj_get_child_count(object);++i)self(self,lv_obj_get_child(object,i));
    };find(find,properties);Input::Require(toggle,"The part/state style group is missing");
    lv_obj_set_checked(toggle,true);lv_obj_send_event(toggle,LV_EVENT_VALUE_CHANGED,nullptr);Input::Drain(simulator);
    ChooseDropdown(properties,"Style part","Main",simulator);ChooseDropdown(properties,"Style state","Default",simulator);ChooseDropdown(properties,"Style group","Text",simulator);
    auto* font=Input::FindField(properties,"Part / state font",&lv_dropdown_class);Input::Require(font,"The part/state font choice is missing");Input::Click(font,simulator);Picker();
    const auto before=editor.ProjectDocument();const auto history=editor.HistoryLogicalBytes();const bool dirty=editor.Dirty();SelectCard(projectName,simulator);Cancel(simulator);
    Unchanged(editor,before,history,dirty,"Cancelling a part/state font preview changed the document");
    Input::Click(font,simulator);SelectCard(projectName,simulator);Click(Picker(),"Use font",simulator);
    Input::Require(lv_obj_get_style_text_font(Object(),LV_PART_MAIN)==Properties()->Fonts().Get(projectId),"The part/state picker did not apply the chosen project's font");
}
void CustomStylePicker(UI& editor,SdlSimulator& simulator){
    editor.ApplyDocument(Fixture());editor.SelectObjectIds({0});Input::Drain(simulator);
    const auto* inherited=lv_obj_get_style_text_font(Object(),LV_PART_MAIN);
    auto customRecord=Serialization::LVFont::ToJSON(*inherited);customRecord["lineHeight"]=inherited->line_height+7;
    const auto* custom=&Serialization::LVFont::FromJSON(customRecord);
    {EditorEdit::Scope edit(Object());lv_obj_set_style_text_font(Object(),custom,LV_PART_MAIN);}
    Properties()->SetSelectedObject(Object());Input::Drain(simulator);
    const auto before=editor.ProjectDocument();const auto history=editor.HistoryLogicalBytes();const bool dirty=editor.Dirty();
    OpenWidget(simulator);Ready(simulator);Input::Require(Card(Picker(),"Current style font")&&lv_obj_get_style_text_font(LabelOutsideTextareas(Picker(),InitialSample),LV_PART_MAIN)==custom,"The font selector did not preview the current custom style font");
    Input::Require(!lv_obj_has_state(PixelSize(),LV_STATE_DISABLED),"Source-less bitmap fonts hide the pixel-size input");Input::Replace(PixelSize(),std::to_string(custom->line_height+4),simulator);
    Wait(simulator,[&]{auto* use=Input::ParentButton(Input::FindLabel(Picker(),"Use font"));return use&&lv_obj_has_state(use,LV_STATE_DISABLED)&&PrefixLabel(Picker(),"Choose a source font to change the pixel size.");},"Resizing a source-less font did not explain that a source family is required");Cancel(simulator);
    Unchanged(editor,before,history,dirty,"Cancelling a custom-style font preview changed the authored font");
    OpenWidget(simulator);SelectCard("Current style font",simulator);Click(Picker(),"Use font",simulator);
    Unchanged(editor,before,history,dirty,"Confirming the current style font created an asset, removed its style or recorded a redundant edit");
    Input::Require(lv_obj_get_style_text_font(Object(),LV_PART_MAIN)==custom&&FontLibrary::Selection(Object()).empty(),"Keeping a custom style font replaced it with a project font");
    OpenWidget(simulator);DefaultCard(simulator);Input::Require(lv_obj_get_style_text_font(LabelOutsideTextareas(Picker(),InitialSample),LV_PART_MAIN)==inherited,"A custom style font obscured the inherited/default preview");Click(Picker(),"Use font",simulator);
    Input::Require(lv_obj_get_style_text_font(Object(),LV_PART_MAIN)==inherited&&editor.Undo()&&editor.ProjectDocument()==before,"Resetting a custom style font did not restore inheritance or preserve Undo");
}
void PixelSizing(UI& editor,SdlSimulator& simulator,const fs::path& outputDirectory){
    editor.ApplyDocument(Fixture());editor.SelectObjectIds({0});Input::Drain(simulator);
    const auto initial=editor.ProjectDocument();const auto history=editor.HistoryLogicalBytes();const bool dirty=editor.Dirty();
    OpenWidget(simulator);Ready(simulator);const auto inheritedHeight=PreviewFont()->line_height;
    const auto* enlarged=SetPixels(32,simulator);Input::Require(enlarged->line_height>inheritedHeight,"Changing the default font to 32 px did not enlarge its rendered preview");
    InvalidPixels("0",simulator);InvalidPixels("257",simulator);SetPixels(32,simulator);Cancel(simulator);
    Unchanged(editor,initial,history,dirty,"Editing or cancelling the default font's pixel size changed the document");
    OpenWidget(simulator);Ready(simulator);const auto expectedDefaultHeight=SetPixels(32,simulator)->line_height;Click(Picker(),"Use font",simulator);
    const auto defaultId=FontLibrary::Selection(Object());Input::Require(!defaultId.empty(),"A resized default font did not become an explicit widget font");
    const auto& defaultRecord=Properties()->Fonts().Record(defaultId);const auto& defaultSources=defaultRecord.at("conversion").at("sources");
    Input::Require(defaultRecord.at("conversion").at("size")==32&&lv_obj_get_style_text_font(Object(),LV_PART_MAIN)->line_height==expectedDefaultHeight,"The applied default font did not use the previewed 32 px size");
    Input::Require(defaultSources.size()==2&&defaultSources[0].at("internalId")=="lvgl-montserrat-medium"&&defaultSources[1].at("internalId")=="lvgl-fontawesome5","Resizing the default font lost LVGL's original Montserrat weight or combined symbol source");
    const auto& defaultNotices=defaultRecord.at("font").at("licenses");Input::Require(defaultNotices.size()==2,"The resized default font did not embed both source notices");
    for(size_t i=0;i<defaultSources.size();++i){const auto directory=fs::u8path(defaultSources[i].at("path").get<std::string>()).parent_path();const auto complete=Read(directory/(i==0?"Montserrat-OFL.txt":"FontAwesome5-LICENSE.txt"));Input::Require(complete.find("SIL OPEN FONT LICENSE")!=std::string::npos&&std::any_of(defaultNotices.begin(),defaultNotices.end(),[&](const auto& notice){return notice.at("text")==complete;}),"The resized default font omitted or truncated a complete SIL source notice");}
    lv_font_glyph_dsc_t newlineGlyph{};const auto* defaultFont=Properties()->Fonts().Get(defaultId);Input::Require(lv_font_get_glyph_dsc(defaultFont,&newlineGlyph,0xf8a2,0)&&!newlineGlyph.is_placeholder&&newlineGlyph.resolved_font==defaultFont&&newlineGlyph.box_w&&newlineGlyph.box_h,"Resizing the default font lost LVGL's custom NEW_LINE symbol");
    const auto defaultDevice=Serialization::ProjectScreens::Device(editor.ProjectDocument());const auto defaultProtobuf=Serialization::Protobuf::Encode(Serialization::EntityKind::Project,"project",defaultDevice);Input::Require(Serialization::Protobuf::Decode(defaultProtobuf).data.at("fonts")[0].at("font").at("licenses")==defaultNotices,"The resized default font's complete notices did not survive device serialization");
    Input::Require(editor.Undo()&&editor.ProjectDocument()==initial,"Resizing the inherited font did not undo in one step");Input::Drain(simulator);

    const auto* family=BuiltinFonts::Find("abel-regular");const auto* other=BuiltinFonts::Find("lora-regular");Input::Require(family&&other,"Pixel-size source fixtures are missing");
    OpenWidget(simulator);SelectCard(family->name,simulator);SetPixels(18,simulator);
    auto* sample=Input::FindField(Picker(),"Preview text");if(!sample)sample=Input::FindPlaceholder(Picker(),"Preview text");Input::Require(sample,"The pixel-size preview has no editable sample");
    Input::Replace(sample,"Actual pixels 18",simulator);Ready(simulator,"Actual pixels 18");Input::Require(std::string(lv_textarea_get_text(PixelSize()))=="18","Editing the sample discarded the typed pixel size");Input::Replace(sample,InitialSample,simulator);Ready(simulator);
    SelectCard(other->name,simulator);Input::Require(std::string(lv_textarea_get_text(PixelSize()))=="18","Switching source families discarded the typed pixel size");SelectCard(family->name,simulator);Click(Picker(),"Use font",simulator);
    const auto originalId=FontLibrary::Selection(Object());const auto originalRecord=Properties()->Fonts().Record(originalId);const auto originalHeight=Properties()->Fonts().Get(originalId)->line_height;
    auto shared=editor.ProjectDocument();auto peer=shared.at("obj").at(0);peer["oid"]=1;peer["base"]["name"]="Shared font peer";shared["obj"].push_back(peer);editor.ApplyDocument(shared);editor.SelectObjectIds({0});Input::Drain(simulator);
    const auto before=editor.ProjectDocument();const auto beforeHistory=editor.HistoryLogicalBytes();const bool beforeDirty=editor.Dirty();
    OpenWidget(simulator);Ready(simulator);const auto* larger=SetPixels(32,simulator);Input::Require(larger->line_height>originalHeight,"Resizing a saved project font only changed its size label");Cancel(simulator);
    Unchanged(editor,before,beforeHistory,beforeDirty,"Cancelling a project-font size preview changed shared assets or bindings");
    OpenWidget(simulator);Ready(simulator);const auto expectedHeight=SetPixels(32,simulator)->line_height;Click(Picker(),"Use font",simulator);
    const auto variantId=FontLibrary::Selection(Object());const auto variant=editor.ProjectDocument();
    Input::Require(variantId!=originalId&&variant.at("fonts").size()==2,"A new pixel size overwrote the shared project font instead of adding a variant");
    Input::Require(Properties()->Fonts().Record(originalId)==originalRecord&&FontLibrary::Selection(Properties()->GetObjectTree()->GetObjects().at(1))==originalId,"Resizing a widget changed the original font or another widget's binding");
    const auto& variantRecord=Properties()->Fonts().Record(variantId);auto expectedConversion=originalRecord.at("conversion");expectedConversion["size"]=32;Input::Require(variantRecord.at("conversion")==expectedConversion,"A project font variant lost its pixel size, glyph ranges or conversion quality settings");
    Input::Require(lv_obj_get_style_text_font(Object(),LV_PART_MAIN)->line_height==expectedHeight,"The applied project variant differs from its rendered preview");
    Input::Require(editor.Undo()&&editor.ProjectDocument()==before,"Creating and applying a project-font size variant did not undo together");Input::Require(editor.Redo()&&editor.ProjectDocument()==variant,"Redo lost the resized project font or its binding");Input::Drain(simulator);

    editor.MenuAction("font-manager");auto* manager=Input::WindowFromTitle("Project fonts");Input::Require(manager,"Project font manager is missing");auto* list=Input::FindClass(manager,&lv_dropdown_class);Input::Require(list,"Project font manager list is missing");
    Input::Click(list,simulator);SelectCard(originalRecord.at("name").get<std::string>(),simulator);SetPixels(48,simulator);Click(Picker(),"Use font",simulator);Input::Drain(simulator);
    Input::Require(Properties()->Fonts().ToJSON().size()==3&&FontLibrary::Selection(Object())==variantId&&Properties()->Fonts().Record(originalId)==originalRecord,"Resizing in the manager changed the selected widget or original asset");
    const auto& managed=Properties()->Fonts().ToJSON().back();char selected[256]{};lv_dropdown_get_selected_str(list,selected,sizeof selected);Input::Require(managed.at("conversion").at("size")==48&&managed.at("name")==std::string(selected),"The manager did not select its new 48 px project variant");CloseWindow(manager,simulator);
    Input::Require(editor.Undo()&&editor.ProjectDocument()==variant,"Adding a font-size variant from the manager was not one undoable edit");Input::Drain(simulator);

    editor.MenuAction("font-converter");auto* converter=Input::WindowFromTitle("Add project font");Input::Require(converter,"Font converter is missing");auto* source=Input::FindField(converter,"Source font",&lv_dropdown_class);Input::Require(source,"Converter source choice is missing");
    const auto converterBefore=editor.ProjectDocument();Input::Click(source,simulator);SelectCard(other->name,simulator);SetPixels(48,simulator);Click(Picker(),"Use font",simulator);
    auto* converterSize=Input::FindField(converter,"Size (pixels)");Input::Require(converterSize&&std::string(lv_textarea_get_text(converterSize))=="48","The source chooser discarded its selected pixel size when returning to the converter");Input::Require(editor.ProjectDocument()==converterBefore,"Choosing a converter source size eagerly changed the project");CloseWindow(converter,simulator);

    NativeProjectDialogTest::Picker picker;const auto path=fs::absolute(outputDirectory/"font-pixels-project.json");picker.Select(path);editor.MenuAction("save-as");picker.Check();const auto saved=editor.ProjectDocument();editor.MenuAction("new");picker.Select(path);editor.MenuAction("open");picker.Check();Input::Drain(simulator);editor.SelectObjectIds({0});Input::Drain(simulator);
    Input::Require(editor.ProjectDocument()==saved&&Properties()->Fonts().Record(variantId).at("conversion").at("size")==32&&Properties()->Fonts().Record(originalId)==originalRecord,"Save/open lost pixel size variants or altered the shared original font");
    auto exportDocument=Fixture();exportDocument["fonts"]=saved.at("fonts");exportDocument["obj"][0]["base"]["fontId"]=variantId;
    const auto device=Serialization::ProjectScreens::Device(exportDocument);Input::Require(device.at("fonts").size()==1&&device.at("fonts")[0].at("id")==variantId,"A single-sized widget exported the unused original font");
    Input::Require(device.at("fonts")[0].at("font")==Properties()->Fonts().Record(variantId).at("font"),"Device export changed the resized font data");
    CCodeGenerator generator;Input::Require(generator.LoadProject(exportDocument),"Cannot load the pixel-size export fixture");const bool exported=generator.ExportProject((outputDirectory/"pixel-sized-code").u8string());Input::Require(exported,"Pixel-size C export failed: "+generator.GetLastError());Input::Require(json::parse(Read(outputDirectory/"pixel-sized-code"/"manifest.json")).at("fonts").size()==1,"C export retained unused font-size variants");
}
}

void CheckFontPickerEditor(UI& editor,SdlSimulator& simulator,const fs::path& outputDirectory){
    fs::create_directories(outputDirectory);Input::Require(BuiltinFonts::Catalog().size()==152,"The expanded font catalog is incomplete");
    const auto* poppins=BuiltinFonts::Find("poppins-regular");const auto* serif=BuiltinFonts::Find("lora-regular");Input::Require(poppins&&serif,"Popular sans-serif and serif sources are missing");
    const auto* added=BuiltinFonts::Find("abel-regular");Input::Require(added&&added->name=="Abel Regular","The new 100-family font expansion is missing its preview fixture");
    editor.ApplyDocument(Fixture());editor.SelectObjectIds({0});Input::Drain(simulator);
    const auto before=editor.ProjectDocument();const auto history=editor.HistoryLogicalBytes();const bool dirty=editor.Dirty();const auto memory=ScreenBytes(simulator);const auto* inheritedFont=lv_obj_get_style_text_font(Object(),LV_PART_MAIN);const auto defaultBytes=FontBytes(inheritedFont);
    OpenWidgetKey(simulator,SDLK_RETURN,SDL_SCANCODE_RETURN);Cancel(simulator);OpenWidgetKey(simulator,SDLK_DOWN,SDL_SCANCODE_DOWN);Cancel(simulator);
    Unchanged(editor,before,history,dirty,"Opening the font selector with Return or Down changed the widget");
    OpenWidget(simulator);Ready(simulator);auto* root=Picker();
    Input::Require(Input::FindLabel(root,"Use font")&&Input::FindLabel(root,"Browse font...")&&Input::FindLabel(root,"Previous")&&Input::FindLabel(root,"Next"),"Font selector browsing actions are incomplete");
    const auto firstPage=VisibleBuiltinNames();Input::Require(!firstPage.empty()&&firstPage.size()<=8,"Font selector did not bound its first preview page");
    Click(Picker(),"Next",simulator);const auto nextPage=VisibleBuiltinNames();Input::Require(!nextPage.empty()&&nextPage!=firstPage&&nextPage.size()<=8,"Next did not show another bounded font page");
    Click(Picker(),"Previous",simulator);Input::Require(VisibleBuiltinNames()==firstPage,"Previous did not restore the first font page");
    // Selecting, searching and previewing source fonts must not create project assets.
    SelectCard(poppins->name,simulator);auto* first=LabelOutsideTextareas(Picker(),InitialSample);Input::Require(first&&lv_obj_get_style_text_font(first,LV_PART_MAIN)!=LV_FONT_DEFAULT,"A source font preview is only using the editor's default font");
    const auto firstFont=Serialization::LVFont::ToJSON(*lv_obj_get_style_text_font(first,LV_PART_MAIN));
    Wait(simulator,[&]{auto* specimen=Input::FindLabel(Card(Picker(),poppins->name),"Aa Bb Cc 0123");return specimen&&lv_obj_get_style_text_font(specimen,LV_PART_MAIN)!=LV_FONT_DEFAULT;},"A font card never rendered its actual family specimen");
    SelectCard(added->name,simulator);auto* additional=LabelOutsideTextareas(Picker(),InitialSample);Input::Require(additional&&lv_obj_get_style_text_font(additional,LV_PART_MAIN)!=LV_FONT_DEFAULT&&Serialization::LVFont::ToJSON(*lv_obj_get_style_text_font(additional,LV_PART_MAIN))!=firstFont,"The newly added family did not render its own font preview");
    SelectCard(serif->name,simulator);auto* second=LabelOutsideTextareas(Picker(),InitialSample);Input::Require(second&&Serialization::LVFont::ToJSON(*lv_obj_get_style_text_font(second,LV_PART_MAIN))!=firstFont,"Two different font families have identical rendered preview data");
    auto* sample=Input::FindField(Picker(),"Preview text");if(!sample)sample=Input::FindPlaceholder(Picker(),"Preview text");Input::Require(sample,"Preview sample text is missing");
    Input::Replace(sample,"Preview ABC 0123",simulator);Ready(simulator,"Preview ABC 0123");
    auto* size=PixelSize();Input::Replace(size,"31",simulator);Ready(simulator,"Preview ABC 0123");
    Input::Replace(Search(),"",simulator);auto dropdowns=Input::Fields(Picker(),&lv_dropdown_class);lv_obj_t* categories=nullptr;
    for(auto* field:dropdowns)if(std::string(lv_dropdown_get_options(field)).rfind("All categories\n",0)==0)categories=field;
    Input::Require(categories,"Font categories are missing");const int mono=lv_dropdown_get_option_index(categories,"Monospace");Input::Require(mono>=0,"Monospace fonts cannot be filtered");lv_dropdown_set_selected(categories,mono);lv_obj_send_event(categories,LV_EVENT_VALUE_CHANGED,nullptr);Input::Drain(simulator);
    const auto monospace=VisibleBuiltinNames();Input::Require(!monospace.empty(),"The Monospace category has no font cards");
    for(const auto& name:monospace){const auto& catalog=BuiltinFonts::Catalog();const auto match=std::find_if(catalog.begin(),catalog.end(),[&](const auto& entry){return entry.name==name;});Input::Require(match!=catalog.end()&&match->category=="Monospace","The Monospace category included a different font family");}
    Capture(simulator,outputDirectory/"font-picker.bmp");Cancel(simulator);
    Unchanged(editor,before,history,dirty,"Browsing font names, styles, sample text or sizes changed the project or history");Input::Require(ScreenBytes(simulator)==memory,"Unused font previews changed Screen Memory");

    OpenWidgetButton(simulator);SelectCard(added->name,simulator);size=PixelSize();Input::Replace(size,"28",simulator);Ready(simulator);Click(Picker(),"Use font",simulator);
    Wait(simulator,[&]{return !FontPicker::IsOpen()&&!FontLibrary::Selection(Object()).empty();},"Using a bundled font did not prepare and apply a project font");
    const auto applied=editor.ProjectDocument();const auto appliedId=FontLibrary::Selection(Object());
    Input::Require(applied.at("fonts").size()==1&&applied.at("obj")[0].at("base").at("fontId")==appliedId,"Choosing one family stored unused catalog fonts or lost the widget binding");
    Input::Require(applied.at("fonts")[0].at("conversion").at("sources")[0].at("builtinId")==added->id,"The visual font selection lost the new family's stable bundled source identity");
    const auto completeLicense=BundledNotice(*added);Input::Require(completeLicense.find("SIL OPEN FONT LICENSE")!=std::string::npos,"The chosen popular font's full OFL notice is missing");
    Input::Require(applied.at("fonts")[0].at("font").at("licenses")[0].at("text")==completeLicense,"Choosing a built-in font did not store its complete bundled license");
    Input::Require(lv_obj_get_style_text_font(Object(),LV_PART_MAIN)==Properties()->Fonts().Get(appliedId),"The chosen font did not reach the rendered widget");
    Input::Require(ScreenBytes(simulator)==memory-defaultBytes+FontBytes(Properties()->Fonts().Get(appliedId)),"Screen Memory did not count the used font's actual native bytes");
    Input::Require(editor.Undo()&&editor.ProjectDocument()==before,"One Undo did not undo the new font and its widget binding together");Input::Require(editor.Redo()&&editor.ProjectDocument()==applied,"Font selection redo changed the prepared font or source metadata");Input::Drain(simulator);

    auto unused=Serialization::LVFont::ToJSON(*LV_FONT_DEFAULT);unused["lineHeight"]=(LV_FONT_DEFAULT)->line_height+3;
    unused["licenses"]=json::array({{{"family","Unused preview font fixture"},{"text","UNUSED_PREVIEW_FONT_LICENSE_MUST_NOT_EXPORT"}}});
    const auto unusedId=Properties()->Fonts().Add("Unused preview font",unused);Properties()->SetSelectedObject(Object());Input::Drain(simulator);
    const auto withUnused=editor.ProjectDocument();const auto unusedHistory=editor.HistoryLogicalBytes();const bool unusedDirty=editor.Dirty();
    OpenWidget(simulator);SelectCard("Unused preview font",simulator);Cancel(simulator);Unchanged(editor,withUnused,unusedHistory,unusedDirty,"Previewing a project font applied it before confirmation");
    OpenWidget(simulator);SelectCard("Unused preview font",simulator);Input::Key(SDLK_ESCAPE,SDL_SCANCODE_ESCAPE,simulator);Input::Drain(simulator);Input::Require(!FontPicker::IsOpen(),"Escape did not close the font selector");Unchanged(editor,withUnused,unusedHistory,unusedDirty,"Escape changed the selected project font");
    OpenWidget(simulator);DefaultCard(simulator);Input::Require(lv_obj_get_style_text_font(LabelOutsideTextareas(Picker(),InitialSample),LV_PART_MAIN)==inheritedFont,"The default-font preview showed the widget override instead of its inherited font");Click(Picker(),"Use font",simulator);Input::Require(FontLibrary::Selection(Object()).empty(),"The inherited font choice did not clear the widget override");Input::Require(editor.Undo(),"Restoring the inherited font cannot be undone");Input::Drain(simulator);

    NativeProjectDialogTest::Picker picker;const auto path=fs::absolute(outputDirectory/"font-picker-project.json");picker.Select(path);editor.MenuAction("save-as");picker.Check();const auto saved=editor.ProjectDocument();
    editor.MenuAction("new");picker.Select(path);editor.MenuAction("open");picker.Check();Input::Drain(simulator);editor.SelectObjectIds({0});Input::Drain(simulator);
    Input::Require(editor.ProjectDocument()==saved&&FontLibrary::Selection(Object())==appliedId,"Save/open lost the visually chosen font, source settings or widget binding");
    const auto device=Serialization::ProjectScreens::Device(saved);Input::Require(device.at("fonts").size()==1&&device.at("fonts")[0].at("id")==appliedId,"Device export retained unused project/catalog fonts");
    const auto protobuf=Serialization::Protobuf::Encode(Serialization::EntityKind::Project,"project",device);Input::Require(Serialization::Protobuf::Decode(protobuf).data.at("fonts").size()==1,"Protobuf retained unused fonts");
#if LVSERIAL_USE_XML
    Input::Require(Serialization::Xml::Decode(Serialization::Xml::Encode(Serialization::EntityKind::Project,"project",device)).data.at("fonts").size()==1,"XML retained unused fonts");
#endif
    CCodeGenerator generator;Input::Require(generator.LoadProject(saved),"Cannot load the selected-font export fixture");const bool exported=generator.ExportProject((outputDirectory/"code").u8string());Input::Require(exported,"Selected-font C export failed: "+generator.GetLastError());
    Input::Require(json::parse(Read(outputDirectory/"code"/"manifest.json")).at("fonts").size()==1,"C export included fonts that were only previewed or unused");
    CheckExportNotice(outputDirectory/"code",appliedId,unusedId,completeLicense);
    MicroPythonCodeGenerator python;Input::Require(python.LoadProject(saved),"Cannot load the selected-font MicroPython export fixture");
    const bool pythonExported=python.ExportProject((outputDirectory/"micropython").u8string());
    Input::Require(!pythonExported&&python.GetLastError().find("Custom bitmap fonts require a native MicroPython binding extension")!=std::string::npos&&python.GetLastError().find("select a built-in font")!=std::string::npos,"MicroPython did not report the actionable custom-font binding requirement");

    editor.MenuAction("font-converter");auto* converter=Input::WindowFromTitle("Add project font");Input::Require(converter,"The source-font editor did not open");
    auto* source=Input::FindField(converter,"Source font",&lv_dropdown_class);Input::Require(source,"The converter source-font choice is missing");const auto sourceBefore=editor.ProjectDocument();const auto selectedSource=lv_dropdown_get_selected(source);
    Input::Click(source,simulator);SelectCard(serif->name,simulator);Cancel(simulator);Input::Require(lv_dropdown_get_selected(source)==selectedSource&&editor.ProjectDocument()==sourceBefore,"Cancelling the converter's font preview changed its source or project");
    Input::Click(source,simulator);picker.Select(serif->path);Click(Picker(),"Browse font...",simulator);picker.Check();Ready(simulator);Cancel(simulator);
    Input::Require(lv_dropdown_get_selected(source)==selectedSource&&editor.ProjectDocument()==sourceBefore,"Browsing a TTF font applied it before confirmation");
    Input::Click(source,simulator);SelectCard(serif->name,simulator);Click(Picker(),"Use font",simulator);char selectedText[256]{};lv_dropdown_get_selected_str(source,selectedText,sizeof(selectedText));Input::Require(std::string(selectedText)==serif->name,"The source-font chooser did not select its previewed family");Input::Require(editor.ProjectDocument()==sourceBefore,"Selecting a source eagerly added a font to the project");CloseWindow(converter,simulator);

    editor.MenuAction("font-manager");auto* manager=Input::WindowFromTitle("Project fonts");Input::Require(manager,"The project font manager did not open");auto* list=Input::FindClass(manager,&lv_dropdown_class);Input::Require(list,"Project fonts have no choice control");
    const auto managerBefore=editor.ProjectDocument();Input::Click(list,simulator);SelectCard("Unused preview font",simulator);Click(Picker(),"Use font",simulator);
    lv_dropdown_get_selected_str(list,selectedText,sizeof(selectedText));
    Input::Require(std::string(selectedText)=="Unused preview font","The manager font chooser selected '"+std::string(selectedText)+"' at index "+std::to_string(lv_dropdown_get_selected(list))+" instead of 'Unused preview font'");
    const auto managerAfter=editor.ProjectDocument();
    if(managerAfter!=managerBefore)std::cerr<<"Font manager preview changed project JSON:\n"<<json::diff(managerBefore,managerAfter).dump(2)<<'\n';
    Input::Require(managerAfter==managerBefore,"Selecting a manager preview modified the authored project (see JSON diff)");
    const auto managerWidgetFont=FontLibrary::Selection(Object());Input::Require(managerWidgetFont==appliedId,"Selecting a manager preview changed the widget binding from '"+appliedId+"' to '"+managerWidgetFont+"'");CloseWindow(manager,simulator);
    StylePicker(editor,simulator,"Unused preview font",unusedId);
    CustomStylePicker(editor,simulator);
    PixelSizing(editor,simulator,outputDirectory);
    std::cout<<"Visual font selection: editable pixel sizes, real default/project/font previews, preserved shared assets, search/category/sample cancellation, physical pointer/keyboard entry points, one-step apply/Undo/Redo, save/load, used-only exports, complete OFL notices, Screen Memory and source/style/manager choices passed\n";
}
