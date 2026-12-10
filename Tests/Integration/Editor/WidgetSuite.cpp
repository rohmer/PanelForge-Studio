#include "WidgetSuite.h"
#include "EditorInputTest.h"
#include "NativeProjectDialogTest.h"
#include "../../../UICreator/Windows/UI.h"
#include "../../../UICreator/Utils/EditorWindow.h"
#include "../../../UICreator/Utils/EditorEdit.h"
#include "../../../UICreator/Utils/ObjectIcons.h"
#include "../../../UICreator/Utils/SdlSimulator.h"
#include <Serialization/ControlWidgets.h>
#include <Serialization/DataWidgets.h>
#include <Serialization/Protobuf.h>
#include <Serialization/Xml.h>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>

namespace {
namespace Input=EditorInputTest;
struct Widget {int id;const char* type;const char* name;int width,height;};
constexpr Widget Widgets[]={
    {46,"weeklySchedule","Weekly Schedule",720,400},
    {47,"telemetryCard","Telemetry Card",350,170},
    {48,"liveTrend","Live Trend Chart",720,380},
    {49,"alarmList","Alarm / Event List",720,400},
    {50,"countdownTimer","Countdown Timer",360,380},
    {51,"searchableList","Searchable Data List",520,380},
    {52,"colorPicker","Color Picker",520,380},
    {53,"richText","Rich Text",720,180}};

PropertyWindow* Properties() {
    auto* frame=Input::WindowFromTitle("Simulator [Size:800x480]");Input::Require(frame,"The new widget test canvas is missing");
    auto* surface=lv_obj_get_child(EditorWindow::Content(frame),0);Input::Require(lv_obj_get_child_count(surface)>0,"New widget has no authored root");
    auto* data=static_cast<ObjectUserData*>(lv_obj_get_user_data(lv_obj_get_child(surface,0)));Input::Require(data&&data->toolTray,"New widget metadata is missing");return data->toolTray->GetPropertyWindow();
}
lv_obj_t* Object(){return Properties()->GetSelectedObject();}
void Type(const char* caption,const std::string& text,SdlSimulator& simulator) {
    auto* field=Input::FindField(Properties()->ObjectPropWin()->GetWindow(),caption);Input::Require(field,std::string("Missing editable widget property: ")+caption);
    Input::Replace(field,text,simulator);
    if(lv_textarea_get_one_line(field))Input::Key(SDLK_RETURN,SDL_SCANCODE_RETURN,simulator);
    else {
        auto* next=Input::FindField(Properties()->ObjectPropWin()->GetWindow(),"Text alignment",&lv_dropdown_class);Input::Require(next,"Text alignment is missing for committing multiline text by defocus");Input::Click(next,simulator);
        next=Input::FindField(Properties()->ObjectPropWin()->GetWindow(),"Text alignment",&lv_dropdown_class);if(next&&lv_dropdown_is_open(next))lv_dropdown_close(next);
    }
    Input::Drain(simulator);
}
void Capture(SdlSimulator& simulator,const std::filesystem::path& path) {
    Input::Drain(simulator);auto* frame=SDL_RenderReadPixels(static_cast<SDL_Renderer*>(lv_sdl_window_get_renderer(lv_display_get_default())),nullptr);
    Input::Require(frame,"Cannot capture new widget preview");const bool saved=SDL_SaveBMP(frame,path.u8string().c_str());SDL_DestroySurface(frame);Input::Require(saved,"Cannot save new widget capture");
}
void Pointer(UI& editor,lv_obj_t* target,SdlSimulator& simulator) {
    Input::Require(target,"An interactive widget part is missing");lv_obj_scroll_to_view_recursive(target,LV_ANIM_OFF);lv_obj_update_layout(lv_obj_get_screen(target));lv_obj_update_layout(editor.RunImage());
    lv_area_t box{},image{};lv_obj_get_coords(target,&box);lv_obj_get_coords(editor.RunImage(),&image);
    const float x=image.x1+(box.x1+box.x2)*.5f*lv_obj_get_width(editor.RunImage())/800.0f;
    const float y=image.y1+(box.y1+box.y2)*.5f*lv_obj_get_height(editor.RunImage())/480.0f;
    const auto window=SDL_GetWindowID(lv_sdl_window_get_window(lv_display_get_default()));
    SDL_Event motion{};motion.type=SDL_EVENT_MOUSE_MOTION;motion.motion.windowID=window;motion.motion.x=x;motion.motion.y=y;SDL_PushEvent(&motion);
    SDL_Event button{};button.type=SDL_EVENT_MOUSE_BUTTON_DOWN;button.button.windowID=window;button.button.button=SDL_BUTTON_LEFT;button.button.down=true;button.button.x=x;button.button.y=y;SDL_PushEvent(&button);Input::Drain(simulator);
    button.type=SDL_EVENT_MOUSE_BUTTON_UP;button.button.down=false;SDL_PushEvent(&button);Input::Drain(simulator);
}
void RuntimeText(UI& editor,lv_obj_t* field,const char* text,SdlSimulator& simulator,bool ready=false) {
    Pointer(editor,field,simulator);lv_textarea_set_text(field,"");Input::Text(text,simulator);Input::Drain(simulator);
    if(ready){Input::Key(SDLK_RETURN,SDL_SCANCODE_RETURN,simulator);Input::Drain(simulator);}
}
void Choice(lv_obj_t* field,unsigned index,SdlSimulator& simulator) {
    Input::Require(field&&lv_obj_has_class(field,&lv_dropdown_class),"Widget choice is missing");lv_dropdown_set_selected(field,index);lv_obj_send_event(field,LV_EVENT_VALUE_CHANGED,nullptr);Input::Drain(simulator);
}
void Roll(lv_obj_t* field,unsigned index,SdlSimulator& simulator) {
    Input::Require(field&&lv_obj_has_class(field,&lv_roller_class),"Duration wheel is missing");lv_roller_set_selected(field,index,LV_ANIM_OFF);lv_obj_send_event(field,LV_EVENT_VALUE_CHANGED,nullptr);Input::Drain(simulator);
}
json Seed(const std::string& type,json settings) {
    if(type=="telemetryCard"){settings["title"]="Reservoir temperature";settings["unit"]="C";settings["value"]=21.5;settings["hasSample"]=true;settings["staleAfterMs"]=10000;}
    if(type=="alarmList")settings["events"]=json::array({{{"id",11},{"timestamp",1000},{"severity","warning"},{"text","Low reservoir"},{"active",true},{"acknowledged",false}},{{"id",12},{"timestamp",2000},{"severity","info"},{"text","Inspection complete"},{"active",false},{"acknowledged",true}}});
    if(type=="countdownTimer"){settings["duration"]=2;settings["remaining"]=2;settings["running"]=false;}
    if(type=="searchableList"){settings["multiple"]=true;settings["options"]=json::array({{{"id",11},{"text","Basil"},{"description","Herb"}},{{"id",12},{"text","Mint"},{"description","Herb"}},{{"id",13},{"text","Unavailable"},{"disabled",true}}});}
    if(type=="colorPicker")settings["showAlpha"]=true;
    if(type=="richText"){settings["spans"][1]["size"]=24;settings["spans"][1]["underline"]=true;}
    return settings;
}
void RuntimeChecks(const std::string& type,UI& editor,lv_obj_t* live,SdlSimulator& simulator) {
    using namespace Serialization;
    if(type=="weeklySchedule") {
        auto* state=ui_control_schedule_state(live);Input::Require(state&&state->count==1,"Schedule did not retain its period");const auto days=state->periods[0].days;
        Pointer(editor,state->rows[0].days[0],simulator);Input::Require(state->periods[0].days==(days^1u),"Clicking a weekday did not toggle that period's day mask");
        Pointer(editor,ControlWidgets::Part(live,"Add"),simulator);Input::Require(state->count==2,"Add period did not create another schedule row");
        Pointer(editor,state->rows[1].remove,simulator);Input::Require(state->count==1,"Remove period did not remove the selected schedule row");
        Choice(state->rows[0].hours[0],9,simulator);ui_control_period_t period{};Input::Require(ui_control_schedule_get_period(live,0,&period)&&period.start/60==9,"Schedule time selection did not update the stored start time");
    } else if(type=="telemetryCard") {
        Input::Require(ui_data_telemetry_set_value(live,26.25)&&ui_data_telemetry_get_value(live)==26.25,"A live telemetry update did not preserve a double value");
        Input::Require(std::string(lv_label_get_text(DataWidgets::Part(live,"Value"))).find("26.")!=std::string::npos,"Telemetry value and unit did not render");
        Input::Require(ui_data_telemetry_set_value(live,150),"Telemetry rejected a finite threshold outlier");
        Input::Require(std::string(lv_label_get_text(DataWidgets::Part(live,"Status")))=="Critical threshold","Telemetry did not display its threshold state");
    } else if(type=="liveTrend") {
        for(unsigned index=0;index<20;++index)Input::Require(ui_data_trend_append(live,20.0+index*.35,uint64_t(index)*10000),"Trend rejected timestamped readings");
        Input::Require(std::abs(ui_data_trend_get_value(live)-26.65)<1e-8,"Trend lost the latest decimal reading");
        Choice(DataWidgets::Part(live,"History"),0,simulator);Input::Require(ui_data_trend_get_history_seconds(live)==60,"History choice did not select a one-minute window");
        Input::Require(ui_data_trend_state(live)->count==20,"Changing the history window discarded retained readings");
    } else if(type=="alarmList") {
        auto* state=ui_data_alarm_state(live);Input::Require(state&&state->count==2,"Event history did not load");
        Pointer(editor,state->rows[1].button,simulator);Input::Require(ui_data_alarm_get_selected(live)==11,"Event row did not select its stable ID");
        Pointer(editor,DataWidgets::Part(live,"Acknowledge"),simulator);Input::Require(state->events[0].acknowledged,"Acknowledgement was not retained in the event history");
        Choice(DataWidgets::Part(live,"Filter"),1,simulator);Input::Require(ui_data_alarm_get_filter(live)==1,"Active-event filter did not change");
    } else if(type=="countdownTimer") {
        auto* state=ui_control_countdown_state(live);Input::Require(state,"Countdown state is missing");
        Roll(ControlWidgets::Part(live,"Seconds"),3,simulator);Input::Require(ui_control_countdown_get_duration(live)==3,"Seconds wheel did not update duration");
        Pointer(editor,ControlWidgets::Part(live,"Start"),simulator);Input::Require(ui_control_countdown_get_running(live),"Start did not run the countdown");
        Pointer(editor,ControlWidgets::Part(live,"Start"),simulator);Input::Require(!ui_control_countdown_get_running(live),"Pause did not stop the countdown");
        Roll(ControlWidgets::Part(live,"Seconds"),2,simulator);unsigned completed=0;lv_obj_add_event_cb(live,[](lv_event_t* event){++*static_cast<unsigned*>(lv_event_get_user_data(event));},LV_EVENT_READY,&completed);
        Pointer(editor,ControlWidgets::Part(live,"Start"),simulator);const auto beforeCompletion=completed;state->last_tick=lv_tick_get()-2100;ui_control_countdown_tick(state->timer);
        Input::Require(!ui_control_countdown_get_running(live)&&ui_control_countdown_get_remaining(live)==0&&completed==beforeCompletion+1,"Countdown did not stop and emit Ready once on completion");
        Pointer(editor,ControlWidgets::Part(live,"Reset"),simulator);Input::Require(ui_control_countdown_get_remaining(live)==2,"Reset did not restore the selected duration");
    } else if(type=="searchableList") {
        auto* state=ui_data_list_state(live);Input::Require(state&&state->count==3,"Searchable list did not load its items");
        Pointer(editor,state->rows[0].button,simulator);Input::Require(ui_data_list_get_value(live)==11,"List row did not select its stable item ID");
        RuntimeText(editor,DataWidgets::Part(live,"Search"),"Mint",simulator);
        Input::Require(std::string(ui_data_list_get_query(live))=="Mint"&&state->rows[0].item==1,"Typing search text did not filter the recycled rows");
        Input::Require(ui_data_list_get_value(live)==11,"Filtering cleared a selected item");
        Pointer(editor,state->rows[0].button,simulator);uint32_t ids[3]{};Input::Require(ui_data_list_get_selected(live,ids,3)==2&&ids[0]==11&&ids[1]==12,"Multiple selection did not retain both stable IDs");
        Input::Require(!ui_data_list_set_value(live,13),"Disabled list item accepted selection");
    } else if(type=="colorPicker") {
        auto* state=ui_control_color_state(live);Input::Require(state,"Color picker state is missing");
        RuntimeText(editor,ControlWidgets::Part(live,"Hex"),"#12345678",simulator,true);
        Input::Require(ui_control_color_get_value(live)==0x78123456u,"Hex editing did not preserve RGB and alpha");
        Pointer(editor,ControlWidgets::Part(live,"Mode"),simulator);Input::Require(state->hsv,"Color mode did not switch to HSV");
        lv_slider_set_value(ControlWidgets::Part(live,"Hue"),120,LV_ANIM_OFF);lv_obj_send_event(ControlWidgets::Part(live,"Hue"),LV_EVENT_VALUE_CHANGED,nullptr);Input::Drain(simulator);
        Input::Require((ui_control_color_get_value(live)&0xffffffu)!=0x123456u,"HSV slider did not update the color");
        Input::Require(state->preset_count>0,"Color presets did not load");const uint32_t expected=state->presets[0];Pointer(editor,lv_obj_get_child(state->swatches,0),simulator);Input::Require(ui_control_color_get_value(live)==expected,"Clicking a preset did not select its color");
    } else if(type=="richText") {
        Input::Require(ui_control_rich_count(live)>=2,"Rich text did not retain multiple spans");ui_control_span_t first{},second{};
        Input::Require(ui_control_rich_get_span(live,0,&first)&&ui_control_rich_get_span(live,1,&second),"Rich text spans cannot be inspected");
        Input::Require(first.font==lv_obj_get_style_text_font(live,LV_PART_MAIN),"Inherited rich text span did not follow its widget font");
        Input::Require(second.size==24&&second.font&&second.font->line_height>=24,"Styled rich text span did not retain its pixel size");
        Input::Require(std::string(ui_control_rich_get_text(live)).find("HydroGarden")!=std::string::npos,"Edited rich text did not render");
    }
}
}

void CheckWidgetSuiteEditor(UI& editor,SdlSimulator& simulator,const std::filesystem::path& outputDirectory) {
    using namespace Serialization;std::filesystem::create_directories(outputDirectory);NativeProjectDialogTest::Picker picker;
    for(const auto& widget:Widgets) {
        const std::string type=widget.type;std::cout<<"Widget suite editor: "<<type<<std::endl;
        editor.ApplyDocument({{"formatVersion",2},{"lvglVersion","9.6.0"},{"canvas",{{"width",800},{"height",480}}},{"obj",json::array()},{"variables",json::array()}});
        auto* tray=Input::WindowFromTitle("Tool Tray");Input::Require(tray,"Tool Tray is missing");auto* category=Input::FindLabel(EditorWindow::Content(tray),"Advanced\nWidgets");Input::Require(category,"Advanced Widgets tab is missing");lv_obj_send_event(lv_obj_get_parent(category),LV_EVENT_CLICKED,nullptr);Input::Drain(simulator);
        auto* caption=Input::FindLabel(tray,widget.name);Input::Require(caption,std::string("New palette entry is missing: ")+widget.name);Input::Click(Input::ParentButton(caption),simulator);Input::Drain(simulator);
        auto document=editor.ProjectDocument();Input::Require(document.at("obj").size()==1&&document.at("obj")[0].contains(type),"Palette created the wrong widget");const int oid=document.at("obj")[0].at("oid");
        Input::Require(ObjectIcons::ForObject(Object())==ObjectIcons::Widget(widget.id),"New widget hierarchy and palette icons differ");Input::Require(Properties()->GetObjectTree()->GetObjects().size()==1,"Managed widget parts leaked into the hierarchy");
        document["obj"][0][type]=Seed(type,document.at("obj")[0].at(type));editor.ApplyDocument(document);editor.SelectObjectIds({oid});Input::Drain(simulator);
        {EditorEdit::Scope edit(Object());lv_obj_set_pos(Object(),24,24);lv_obj_set_size(Object(),widget.width,widget.height);}Input::Drain(simulator);
        const auto before=editor.ProjectDocument();
        if(type=="telemetryCard")Type("Value","26.25",simulator);
        else if(type=="colorPicker")Type("Color","#42A5F5",simulator);
        else if(type=="richText")Type("Text","HydroGarden ",simulator);
        else Type("Title","HydroGarden "+std::string(widget.name),simulator);
        const auto edited=editor.ProjectDocument();Input::Require(edited!=before,"Typing a new widget property did not update the project");Input::Require(editor.Undo(),"New widget property edit cannot be undone");Input::Drain(simulator);Input::Require(editor.ProjectDocument()==before,"New widget property undo changed unrelated settings");Input::Require(editor.Redo(),"New widget property edit cannot be redone");Input::Drain(simulator);Input::Require(editor.ProjectDocument()==edited,"New widget property redo did not restore the edit");
        const char* draftCaption=type=="telemetryCard"?"Value":type=="colorPicker"?"Color":type=="richText"?"Text":"Title";
        const std::string draft=type=="telemetryCard"?"27.5":type=="colorPicker"?"#7E57C2":type=="richText"?"HydroGarden saved ":"HydroGarden saved "+std::string(widget.name);
        auto* draftField=Input::FindField(Properties()->ObjectPropWin()->GetWindow(),draftCaption);Input::Require(draftField,"A staged widget property is missing");Input::Replace(draftField,draft,simulator);
        Input::Require(editor.ProjectDocument()==edited,"A widget property draft was committed before Enter, defocus or Save");
        const auto path=std::filesystem::absolute(outputDirectory/(type+".json"));picker.Select(path);editor.MenuAction("save-as");picker.Check();const auto saved=editor.ProjectDocument();Input::Require(saved!=edited,"Save did not commit a staged widget property");editor.MenuAction("new");picker.Select(path);editor.MenuAction("open");picker.Check();Input::Drain(simulator);editor.SelectObjectIds({oid});Input::Drain(simulator);Input::Require(editor.ProjectDocument()==saved,"Save/open lost a new widget's configuration");
        const auto bytes=Protobuf::Encode(EntityKind::Project,"project",saved);Input::Require(Protobuf::Decode(bytes).data==saved,"Protobuf changed a new widget's configuration");
#if LVSERIAL_USE_XML
        Input::Require(Xml::Decode(Xml::Encode(EntityKind::Project,"project",saved)).data==saved,"XML changed a new widget's configuration");
#endif
        Capture(simulator,outputDirectory/(type+"-editor.bmp"));Input::Require(editor.HandleShortcut(SDLK_F6,false)&&editor.Running(),"F6 did not start a new widget");Input::Drain(simulator);auto* live=lvgl_runtime_object(editor.RunRuntime(),0,oid);Input::Require(live,"F6 did not load the new widget root");
        RuntimeChecks(type,editor,live,simulator);Capture(simulator,outputDirectory/(type+"-runtime.bmp"));editor.MenuAction("run-stop");Input::Drain(simulator);Input::Require(editor.ProjectDocument()==saved,"F6 interaction modified authored widget settings");
    }
    std::cout<<"All eight advanced widgets passed palette/icons, typed properties, undo, save/load, Protobuf/XML and F6 interaction checks\n";
}
