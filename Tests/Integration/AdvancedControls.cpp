#include <Serialization/AdvancedControls.h>
#include <Serialization/ObjectSerializer.h>
#include <Serialization/Project.h>
#include <Serialization/Xml.h>
#include <lvgl_runtime.h>
#include "../../CodeGeneration/CCodeGenerator.h"
#include <algorithm>
#include <cstring>
#include <cmath>
#include <limits>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>

using namespace Serialization;
namespace {
void Check(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}
void Flush(lv_display_t* display, const lv_area_t*, uint8_t*) { lv_display_flush_ready(display); }
void Click(lv_obj_t* object) {
    Check(object, "Missing clickable native part");
    lv_obj_send_event(object, LV_EVENT_CLICKED, nullptr);
}
json Section(lv_obj_t* object) {
    const auto* type = AdvancedControls::Type(object);
    Check(type, "Advanced control type was lost");
    return ObjectSerializer::SerializeObject(object).at(type);
}
template<class Action> void Reject(lv_obj_t* object, Action action) {
    const auto before = ObjectSerializer::SerializeObject(object);
    bool rejected = false;
    try { action(); } catch (const std::exception&) { rejected = true; }
    Check(rejected, "Invalid control settings were accepted");
    Check(ObjectSerializer::SerializeObject(object) == before, "Rejected settings mutated the live control");
}
void Changed(lv_event_t* event) { ++*static_cast<unsigned*>(lv_event_get_user_data(event)); }
json Widget(int id, const char* type, json settings, int x, int y, int width, int height) {
    return {{"oid", id}, {"par", -1}, {"base", {{"coords", {{"x", x}, {"y", y}, {"width", width}, {"height", height}}}}},
            {type, std::move(settings)}};
}
json Fixture() {
    const auto variable=[](const char* name,int type,json value,int oid,const char* property) {
        return json{{"var",{{"name",name},{"dataType",type},{"default",std::move(value)},{"history",1},
            {"bindings",{{{"screen",0},{"oid",oid},{"property",property},{"direction","two-way"}}}}}}};
    };
    json result={{"formatVersion", 2}, {"runtimeTarget", "9.6"}, {"canvas", {{"width", 640}, {"height", 600}}},
        {"variables", {variable("radioSelection",1,0,1,"/radioGroup/selected"),
            variable("checkboxValue",2,false,2,"/checkboxButton/checked"),
            variable("nestedValue",2,true,3,"/labeledCheckbox/checked"),
            variable("chosenDate",0,"2028-02-29",4,"/datePicker/date"),
            variable("menuSelection",1,1,5,"/menu/selected"),
            variable("chosenTime",0,"09:30",6,"/timePicker/time"),
            variable("sliderValue",1,45,7,"/advancedSlider/value")}},
        {"obj", {
            Widget(1, "radioGroup", {{"title", "Location"}, {"horizontal", true}, {"selected", 0}, {"options", {
                {{"text", "New York"}, {"disabled", false}}, {{"text", "Paris"}, {"disabled", false}}, {{"text", "London"}, {"disabled", true}}}}}, 12, 12, 400, 100),
            Widget(2, "checkboxButton", {{"text", "4 Star"}, {"checked", false}}, 12, 130, 170, 48),
            Widget(3, "labeledCheckbox", {{"text", "2 Queen"}, {"description", "Breakfast included"}, {"checked", true}}, 200, 130, 210, 82),
            Widget(4, "datePicker", {{"date", "2028-02-29"}, {"format", "dd/mm/yyyy"}, {"minDate", "2028-01-01"}, {"maxDate", "2028-12-31"}}, 12, 240, 270, 48),
            Widget(5, "menu", {{"title", "Menu"}, {"selected", 1}, {"items", {
                {{"id", 1}, {"parent", 0}, {"text", "Books"}}, {{"id", 2}, {"parent", 0}, {"text", "Music"}},
                {{"id", 3}, {"parent", 2}, {"text", "Jazz"}}, {{"id", 4}, {"parent", 2}, {"text", "Unavailable"}, {"disabled", true}}}}}, 430, 12, 198, 350),
            Widget(6,"timePicker",{{"time","09:30"},{"use24Hour",false},{"minuteStep",5},{"disabled",false}},12,295,180,48),
            Widget(7,"advancedSlider",{{"min",-5},{"max",102},{"tick",10},{"value",45},{"disabled",false},{"showTicks",true}},12,350,400,90)
        }}};
    for(const auto& entry:json::array({json{{"name","readNumber"},{"type",1},{"value",0}},
        json{{"name","readBool"},{"type",2},{"value",false}},json{{"name","readText"},{"type",0},{"value",""}}}))
        result["variables"].push_back({{"var",{{"name",entry.at("name")},{"dataType",entry.at("type")},{"default",entry.at("value")},{"history",1},{"oid",-1},{"property",""}}}});
    const char* names[]={"readNumber","readBool","readBool","readText","readNumber","readText","readNumber"};
    const char* paths[]={"/radioGroup/selected","/checkboxButton/checked","/labeledCheckbox/checked","/datePicker/date","/menu/selected","/timePicker/time","/advancedSlider/value"};
    for(size_t index=0;index<7;++index)result["obj"][index]["base"]["events"]=json::array({
        {{"event","ready"},{"action","set_variable"},{"variable",names[index]},{"valueSource","widget"},{"targetOid",-1},{"property",paths[index]}}
    });
    result["variables"].push_back(variable("sliderDecimal",3,-0.5,8,"/advancedSlider/value"));
    auto floatStorage=variable("sliderFloat32",3,0.25,9,"/advancedSlider/value");
    floatStorage["var"]["code"]={{"cType","float"}};
    result["variables"].push_back(std::move(floatStorage));
    result["variables"].push_back({{"var",{{"name","readFloat"},{"dataType",3},{"default",0.0},{"history",3},{"bindings",json::array()}}}});
    result["obj"].push_back(Widget(8,"advancedSlider",{{"numberType","float"},{"decimalPlaces",2},{"min",-1.5},{"max",2.35},{"tick",0.1},{"value",-0.5}},12,448,300,100));
    result["obj"].push_back(Widget(9,"advancedSlider",{{"numberType","float"},{"decimalPlaces",2},{"min",-1.0},{"max",1.1},{"tick",0.25},{"value",0.25}},330,448,300,100));
    for(size_t index=7;index<9;++index)result["obj"][index]["base"]["events"]=json::array({
        {{"event","ready"},{"action","set_variable"},{"variable","readFloat"},{"valueSource","widget"},{"targetOid",-1},{"property","/advancedSlider/value"}}
    });
    return result;
}
void Bindings(lvgl_runtime_t* runtime,const std::vector<lv_obj_t*>& objects) {
    lvgl_runtime_value_t value{};
    value.type=LVGL_RUNTIME_INTEGER;value.integer_value=65;
    Check(lvgl_runtime_set_variable(runtime,"sliderValue",&value),"Advanced Slider application binding failed");
    Check(ui_adv_slider_get_value(objects[6])==65,"Application variable did not update the Advanced Slider");
    value.integer_value=64;Check(!lvgl_runtime_set_variable(runtime,"sliderValue",&value),"An off-tick slider value was accepted");
    value.integer_value=INT64_MAX;Check(!lvgl_runtime_set_variable(runtime,"sliderValue",&value),"An overflowing slider value was accepted");
    Check(lvgl_runtime_get_variable(runtime,"sliderValue",&value)&&value.integer_value==65&&ui_adv_slider_get_value(objects[6])==65,"Rejected slider values mutated bound storage or widget");
    auto* slider=AdvancedControls::Part(objects[6],"Slider");Check(slider,"Advanced Slider native input is missing");
    lv_slider_set_value(slider,82,LV_ANIM_OFF);lv_obj_send_event(slider,LV_EVENT_VALUE_CHANGED,nullptr);
    Check(lvgl_runtime_get_variable(runtime,"sliderValue",&value)&&value.integer_value==85,"The slider did not snap its input or update the bound variable");
    Click(objects[6]);lv_obj_send_event(objects[6],LV_EVENT_READY,nullptr);
    Check(lvgl_runtime_get_variable(runtime,"readNumber",&value)&&value.integer_value==85,"Set Variable did not read the live advanced slider value");
    value.integer_value=102;Check(lvgl_runtime_set_variable(runtime,"sliderValue",&value)&&ui_adv_slider_get_value(objects[6])==102,"The non-multiple maximum endpoint was not selectable");
    value.type=LVGL_RUNTIME_STRING;value.string_value="23:55";
    Check(lvgl_runtime_set_variable(runtime,"chosenTime",&value),"Application time binding failed");
    Check(Section(objects[5]).at("time")=="23:55","Application time did not reach wheels");
    value.string_value="23:56";
    Check(!lvgl_runtime_set_variable(runtime,"chosenTime",&value),"Off-interval time binding was accepted");
    Check(lvgl_runtime_get_variable(runtime,"chosenTime",&value)&&std::string(value.string_value)=="23:55","Rejected time binding changed variable storage");
    Check(!AdvancedControls::Part(objects[5],"Minute"),"Compact time field eagerly created wheels");
    Check(ui_adv_time_open(objects[5]),"Time popup did not open");
    auto* minute=AdvancedControls::Part(objects[5],"Minute");Check(minute,"Missing popup time minute wheel");
    lv_roller_set_selected(minute,0,LV_ANIM_OFF);lv_obj_send_event(minute,LV_EVENT_VALUE_CHANGED,nullptr);
    Check(lvgl_runtime_get_variable(runtime,"chosenTime",&value)&&std::string(value.string_value)=="23:55","Unconfirmed time wheel changed its bound variable");
    Check(ui_adv_time_close(objects[5]),"Time popup cancel failed");
    Check(Section(objects[5]).at("time")=="23:55","Cancelling time popup changed selected time");
    Check(ui_adv_time_open(objects[5]),"Time popup did not reopen");
    minute=AdvancedControls::Part(objects[5],"Minute");
    lv_roller_set_selected(minute,0,LV_ANIM_OFF);lv_obj_send_event(minute,LV_EVENT_VALUE_CHANGED,nullptr);
    Check(ui_adv_time_confirm(objects[5]),"Time popup confirmation failed");
    Check(lvgl_runtime_get_variable(runtime,"chosenTime",&value)&&std::string(value.string_value)=="23:00","Confirmed time did not update its bound variable");
    value.type=LVGL_RUNTIME_INTEGER; value.integer_value=1;
    Check(lvgl_runtime_set_variable(runtime,"radioSelection",&value),"Application radio binding failed");
    Check(Section(objects[0]).at("selected")==1,"Application radio value did not reach its widget");
    value.integer_value=2;
    Check(!lvgl_runtime_set_variable(runtime,"radioSelection",&value),"Disabled radio variable value was accepted");
    Check(Section(objects[0]).at("selected")==1,"Rejected radio binding mutated the widget");
    Click(AdvancedControls::Part(objects[0],"Option0"));
    Check(lvgl_runtime_get_variable(runtime,"radioSelection",&value) && value.integer_value==0,"Radio click did not update its variable");
    for(size_t index=1;index<=2;++index) {
        const char* name=index==1 ? "checkboxValue" : "nestedValue";
        value={}; value.type=LVGL_RUNTIME_BOOLEAN; value.boolean_value=index==1;
        Check(lvgl_runtime_set_variable(runtime,name,&value),"Application checkbox binding failed");
        Check(Section(objects[index]).at("checked")==value.boolean_value,"Application checkbox value did not reach its indicator");
        Click(objects[index]);
        Check(lvgl_runtime_get_variable(runtime,name,&value) && value.boolean_value==(index==2),"Checkbox click did not update its variable");
    }
    value={}; value.type=LVGL_RUNTIME_STRING; value.string_value="2028-03-15";
    Check(lvgl_runtime_set_variable(runtime,"chosenDate",&value),"Application date binding failed");
    value.string_value="2029-01-01";
    Check(!lvgl_runtime_set_variable(runtime,"chosenDate",&value),"Out-of-range date variable was accepted");
    Check(Section(objects[3]).at("date")=="2028-03-15","Rejected date binding mutated the date display");
    Check(lvgl_runtime_get_variable(runtime,"chosenDate",&value) && std::string(value.string_value)=="2028-03-15","Rejected date binding changed variable storage");
    value.string_value="2028-02-29";
    Check(lvgl_runtime_set_variable(runtime,"chosenDate",&value),"Date binding reset failed");
    value={}; value.type=LVGL_RUNTIME_INTEGER; value.integer_value=3;
    Check(lvgl_runtime_set_variable(runtime,"menuSelection",&value),"Application menu binding failed");
    value.integer_value=2;
    Check(!lvgl_runtime_set_variable(runtime,"menuSelection",&value),"Non-leaf menu variable was accepted");
    value.integer_value=1;
    Check(lvgl_runtime_set_variable(runtime,"menuSelection",&value),"Menu binding reset failed");
}
void Exercise(lv_obj_t* radio, lv_obj_t* checkbox, lv_obj_t* label, lv_obj_t* date, lv_obj_t* menu) {
    unsigned changes = 0;
    lv_obj_add_event_cb(radio, Changed, LV_EVENT_VALUE_CHANGED, &changes);
    Click(AdvancedControls::Part(radio, "Option1"));
    Check(Section(radio).at("selected") == 1, "Radio click did not select Paris");
    Click(AdvancedControls::Part(radio, "Option2"));
    Check(Section(radio).at("selected") == 1 && changes == 1, "Disabled radio changed the selection or emitted an extra event");
    auto radioSettings = Section(radio);
    radioSettings["horizontal"] = false;
    radioSettings["options"][1]["text"] = "Updated Paris";
    AdvancedControls::Apply(radio, radioSettings);
    Check(Section(radio).at("options")[1].at("text") == "Updated Paris", "Radio properties were not editable");
    lv_obj_remove_event_cb_with_user_data(radio, Changed, &changes);

    for (auto* object : {checkbox, label}) {
        unsigned checkboxChanges=0;
        lv_obj_add_event_cb(object,Changed,LV_EVENT_VALUE_CHANGED,&checkboxChanges);
        const auto initial=Section(object).at("checked").get<bool>();
        Click(object);
        Check(Section(object).at("checked")==!initial && checkboxChanges==1,"Clicking the checkbox label/card did not toggle exactly once");
        auto* indicator=AdvancedControls::Part(object,"Checkbox");
        lv_obj_send_event(indicator,LV_EVENT_PRESSED,nullptr);
        lv_obj_send_event(indicator,LV_EVENT_RELEASED,nullptr);
        Click(indicator);
        Check(Section(object).at("checked")==initial && checkboxChanges==2,"Clicking the native checkbox indicator did not toggle exactly once");
        lv_obj_remove_event_cb_with_user_data(object,Changed,&checkboxChanges);
        auto settings = Section(object);
        const bool wasChecked = settings.at("checked").get<bool>();
        settings["checked"] = !wasChecked;
        AdvancedControls::Apply(object, settings);
        Check(Section(object).at("checked") == !wasChecked, "Checkbox state was not applied");
        settings["disabled"] = true;
        AdvancedControls::Apply(object, settings);
        Check(lv_obj_has_state(object, LV_STATE_DISABLED), "Disabled checkbox presentation is missing");
    }

    auto* navigationGroup=lv_group_create();
    lv_group_add_obj(navigationGroup,AdvancedControls::Part(date,"Display"));
    lv_group_add_obj(navigationGroup,AdvancedControls::Part(menu,"Item1"));
    lv_group_add_obj(navigationGroup,AdvancedControls::Part(menu,"Item2"));
    Reject(date, [&] { AdvancedControls::Apply(date, {{"date", "2027-02-29"}}); });
    Reject(date, [&] { AdvancedControls::Apply(date, {{"minDate", "2029-01-01"}, {"maxDate", "2028-12-31"}}); });
    Reject(date, [&] { AdvancedControls::Apply(date, {{"date", "2029-01-01"}}); });
    Click(AdvancedControls::Part(date, "Display"));
    Check(AdvancedControls::Part(date, "Calendar"), "Date click did not open its native calendar");
    Check(!lv_obj_is_hidden(AdvancedControls::Part(date, "Popup")), "Date calendar popup is hidden");
    Check(lv_group_get_focused(navigationGroup)==lv_calendar_get_btnmatrix(AdvancedControls::Part(date,"Calendar")),"Calendar keyboard focus did not move into the date grid");
    const uint32_t escape = LV_KEY_ESC;
    lv_obj_send_event(date, LV_EVENT_KEY, const_cast<uint32_t*>(&escape));
    Check(lv_obj_is_hidden(AdvancedControls::Part(date,"Popup")),"Escape did not dismiss the calendar");
    Check(lv_group_get_focused(navigationGroup)==AdvancedControls::Part(date,"Display"),"Closing the calendar did not restore focus to its input");
    for(int firstDay=0;firstDay<7;++firstDay) {
        AdvancedControls::Apply(date,{{"firstDay",firstDay},{"date","2028-02-29"},{"minDate","2028-02-05"},{"maxDate","2028-03-20"}});
        Click(AdvancedControls::Part(date,"Display"));
        auto* calendar=AdvancedControls::Part(date,"Calendar");
        auto* matrix=lv_calendar_get_btnmatrix(calendar);
        // 1 February 2028 is Tuesday. Every per-control week start must
        // display the actual date in its correct column, independent of
        // LVGL's compile-time default week start.
        const unsigned offset=(2u+7u-static_cast<unsigned>(firstDay))%7u;
        Check(std::string(lv_buttonmatrix_get_button_text(matrix,7+offset))=="1","Calendar first weekday shifted the date labels incorrectly");
        Check(lv_buttonmatrix_has_button_ctrl(matrix,7+offset,LV_BUTTONMATRIX_CTRL_DISABLED),"Calendar did not disable a date before minDate");
        const unsigned leapDay=7+offset+28;
        Check(std::string(lv_buttonmatrix_get_button_text(matrix,leapDay))=="29","Leap day is missing");
        lv_buttonmatrix_set_selected_button(matrix,leapDay);
        lv_obj_send_event(calendar,LV_EVENT_VALUE_CHANGED,nullptr);
        Check(Section(date).at("date")=="2028-02-29" && lv_obj_is_hidden(AdvancedControls::Part(date,"Popup")),"Calendar date selection did not update and dismiss");
        Click(AdvancedControls::Part(date,"Display"));
        lv_calendar_set_month_shown(calendar,2028,3);
        // Native header navigation must refresh both our map and date limits.
        const unsigned marchOffset=(3u+7u-static_cast<unsigned>(firstDay))%7u;
        Check(std::string(lv_buttonmatrix_get_button_text(matrix,7+marchOffset))=="1","Month navigation did not refresh the calendar grid");
        Check(lv_buttonmatrix_has_button_ctrl(matrix,7+marchOffset+20,LV_BUTTONMATRIX_CTRL_DISABLED),"Calendar did not disable a date after maxDate");
        Click(AdvancedControls::Part(date,"Popup"));
        Check(lv_obj_is_hidden(AdvancedControls::Part(date,"Popup")),"Clicking outside did not dismiss the calendar");
    }

    Click(AdvancedControls::Part(menu, "Item2"));
    Check(!lv_obj_is_hidden(AdvancedControls::Part(menu, "Item3")), "Menu did not open its nested page");
    Click(AdvancedControls::Part(menu, "Item4"));
    Check(Section(menu).at("selected") == 1, "Disabled menu item changed the selection");
    Click(AdvancedControls::Part(menu, "Item3"));
    Check(Section(menu).at("selected") == 3, "Menu leaf click did not select Jazz");
    Click(AdvancedControls::Part(menu, "Back"));
    Check(!lv_obj_is_hidden(AdvancedControls::Part(menu, "Item1")), "Menu back navigation failed");
    uint32_t key=LV_KEY_RIGHT;
    lv_obj_send_event(AdvancedControls::Part(menu,"Item2"),LV_EVENT_KEY,&key);
    Check(lv_group_get_focused(navigationGroup)==AdvancedControls::Part(menu,"Item3"),"Right arrow did not enter the submenu and skip its disabled item");
    key=LV_KEY_LEFT;
    lv_obj_send_event(AdvancedControls::Part(menu,"Item3"),LV_EVENT_KEY,&key);
    Check(lv_group_get_focused(navigationGroup)==AdvancedControls::Part(menu,"Item2"),"Left arrow did not return to the parent menu item");
    key=LV_KEY_UP;
    lv_obj_send_event(AdvancedControls::Part(menu,"Item2"),LV_EVENT_KEY,&key);
    Check(lv_group_get_focused(navigationGroup)==AdvancedControls::Part(menu,"Item1"),"Up arrow did not focus the previous menu item");
    lv_obj_send_event(AdvancedControls::Part(menu,"Item1"),LV_EVENT_KEY,&key);
    Check(lv_group_get_focused(navigationGroup)==AdvancedControls::Part(menu,"Item2"),"Menu keyboard navigation did not wrap");
    Reject(menu, [&] { AdvancedControls::Apply(menu, {{"items", {{{"id", 1}, {"parent", 2}}, {{"id", 2}, {"parent", 1}}}}}); });
    lv_group_delete(navigationGroup);
}
void ExerciseSlider(lv_obj_t* root) {
    unsigned events=0;lv_obj_add_event_cb(root,Changed,LV_EVENT_VALUE_CHANGED,&events);
    auto* slider=AdvancedControls::Part(root,"Slider");auto* caption=AdvancedControls::Part(root,"Value");
    Check(slider&&caption&&AdvancedControls::Part(root,"Minimum")&&AdvancedControls::Part(root,"Maximum"),"Advanced Slider parts are incomplete");
    Check(ui_adv_slider_configure(root,-5,102,10,45,false,true),"Advanced Slider configuration failed");
    Check(ui_adv_slider_set_value(root,55)&&std::string(lv_label_get_text(caption))=="55"&&events==0,"A programmatic slider value was not quiet or did not refresh its caption");
    const auto before=Section(root);Check(!ui_adv_slider_set_value(root,54)&&!ui_adv_slider_set_value(root,INT64_MAX)&&Section(root)==before,"Rejected slider values changed the control");
    Check(!ui_adv_slider_configure(root,10,10,1,10,false,true)&&!ui_adv_slider_configure(root,0,100,0,50,false,true)&&Section(root)==before,"Invalid slider configuration was not atomic");
    lv_slider_set_value(slider,62,LV_ANIM_OFF);lv_obj_send_event(slider,LV_EVENT_VALUE_CHANGED,nullptr);
    Check(ui_adv_slider_get_value(root)==65&&std::string(lv_label_get_text(caption))=="65"&&events==1,"Native slider input was not snapped and notified exactly once");
    lv_slider_set_value(slider,62,LV_ANIM_OFF);lv_obj_send_event(slider,LV_EVENT_VALUE_CHANGED,nullptr);Check(events==1,"Snapping to the unchanged value emitted an extra event");
    lv_obj_set_size(root,320,96);lv_obj_update_layout(root);
    Check(std::abs(lv_obj_get_x(caption)+lv_obj_get_width(caption)/2-lv_obj_get_x(slider)-lv_obj_get_width(slider)/2)<=2,"The value label is not centered above the resized slider");
    Check(lv_obj_get_y(caption)+lv_obj_get_height(caption)<=lv_obj_get_y(slider),"The value label overlaps its slider");
    const auto* font=lv_obj_get_style_text_font(root,LV_PART_MAIN);Check(lv_obj_get_style_text_font(caption,LV_PART_MAIN)==font,"Advanced Slider added an independent font instead of inheriting it");
    Check(ui_adv_slider_configure(root,-5,102,10,65,true,false)&&lv_obj_has_state(slider,LV_STATE_DISABLED),"Disabled state did not reach the native slider");
    lv_slider_set_value(slider,85,LV_ANIM_OFF);lv_obj_send_event(slider,LV_EVENT_VALUE_CHANGED,nullptr);
    Check(ui_adv_slider_get_value(root)==65&&events==1,"A disabled slider accepted user input");
    Check(ui_adv_slider_configure(root,-5,102,10,45,false,true),"Advanced Slider could not be re-enabled");
    Check(ui_adv_slider_set_value(root,102)&&ui_adv_slider_get_value(root)==102,"Advanced Slider rejected its non-multiple endpoint");
    Check(!ui_adv_slider_configure(root,INT32_MIN,INT32_MAX,1,0,false,true),"A native range spanning more than INT32_MAX was accepted");
    Check(ui_adv_slider_configure(root,INT32_MIN,-1,INT32_MAX,-1,false,true),"The slider could not configure the largest safe native range");
    Check(ui_adv_slider_snap(INT64_MIN,INT32_MIN,-1,INT32_MAX)==INT32_MIN&&ui_adv_slider_snap(INT64_MAX,INT32_MIN,-1,INT32_MAX)==-1,"Extreme slider snapping overflowed");
    ui_adv_slider_configure(root,-5,102,10,45,false,true);lv_obj_remove_event_cb_with_user_data(root,Changed,&events);
}
void ExerciseDecimalSlider(lv_obj_t* root) {
    auto* slider=AdvancedControls::Part(root,"Slider");auto* caption=AdvancedControls::Part(root,"Value");
    unsigned changes=0;lv_obj_add_event_cb(root,Changed,LV_EVENT_VALUE_CHANGED,&changes);
    Check(ui_adv_slider_configure_number(root,-1.5,2.35,0.1,-0.5,2,false,true),"Decimal slider configuration failed");
    Check(ui_adv_slider_is_float(root)&&ui_adv_slider_get_decimal_places(root)==2,"The slider lost its numeric mode or precision");
    Check(std::string(lv_label_get_text(caption))=="-0.50","Decimal slider did not retain fixed decimal precision");
    Check(ui_adv_slider_set_value(root,0.1)&&std::string(lv_label_get_text(caption))=="0.10"&&changes==0,"A decimal programmatic update was truncated or emitted an event");
    const auto before=Section(root);
    for(const double invalid:{0.11,0.101,-1.6,2.36,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()})
        Check(!ui_adv_slider_set_value(root,invalid)&&Section(root)==before,"Rejected decimal input changed the slider");
    Check(!ui_adv_slider_configure_number(root,0,1,0.001,0.1,2,false,true)&&Section(root)==before,"Precision loss was accepted during configuration");
    lv_slider_set_value(slider,125,LV_ANIM_OFF);lv_obj_send_event(slider,LV_EVENT_VALUE_CHANGED,nullptr);
    Check(std::abs(ui_adv_slider_get_value(root)-1.3)<1e-12&&std::string(lv_label_get_text(caption))=="1.30"&&changes==1,"Native decimal input did not snap to a logical value");
    uint32_t key=LV_KEY_RIGHT;
    for(unsigned index=0;index<20;++index)lv_obj_send_event(slider,LV_EVENT_KEY,&key);
    Check(ui_adv_slider_get_value(root)==2.35&&std::string(lv_label_get_text(caption))=="2.35","Repeated decimal ticks drifted or missed the partial endpoint");
    key=LV_KEY_LEFT;lv_obj_send_event(slider,LV_EVENT_KEY,&key);
    Check(ui_adv_slider_get_value(root)==2.3,"Left arrow did not retreat from a decimal partial endpoint");
    Check(ui_adv_slider_configure_number(root,-1,1.1,0.25,0.25,2,false,true),"Quarter-step slider configuration failed");
    Check(ui_adv_slider_set_value(root,-0.75)&&std::string(lv_label_get_text(caption))=="-0.75","A negative quarter tick was lost");
    const auto serialized=Section(root);
    Check(serialized.at("numberType")=="float"&&serialized.at("decimalPlaces")==2&&serialized.at("value")==-0.75,"Decimal slider serialization lost numeric settings");
    Check(ui_adv_slider_configure(root,0,100,1,50,false,true)&&!ui_adv_slider_is_float(root)&&std::string(lv_label_get_text(caption))=="50","Switching back to integer mode retained decimal formatting");
    Check(ui_adv_slider_configure_number(root,-1.5,2.35,0.1,-0.5,2,false,true),"The decimal range could not be restored");
    lv_obj_remove_event_cb_with_user_data(root,Changed,&changes);
}
void DecimalBindings(lvgl_runtime_t* runtime,const std::vector<lv_obj_t*>& objects) {
    auto* decimal=objects.at(7);auto* single=objects.at(8);auto* slider=AdvancedControls::Part(decimal,"Slider");
    lvgl_runtime_value_t value{};value.type=LVGL_RUNTIME_FLOAT;value.real_value=-0.2;
    Check(lvgl_runtime_set_variable(runtime,"sliderDecimal",&value),"Floating variable update was rejected");
    Check(std::abs(ui_adv_slider_get_value(decimal)+0.2)<1e-12&&std::string(lv_label_get_text(AdvancedControls::Part(decimal,"Value")))=="-0.20","Floating variable value was truncated");
    const auto history=lvgl_runtime_history_count(runtime,"sliderDecimal");
    for(const double invalid:{0.11,2.36,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()}) {
        value.real_value=invalid;
        Check(!lvgl_runtime_set_variable(runtime,"sliderDecimal",&value)&&lvgl_runtime_history_count(runtime,"sliderDecimal")==history,"Rejected decimal binding changed history");
    }
    Check(lvgl_runtime_get_variable(runtime,"sliderDecimal",&value)&&std::abs(value.real_value+0.2)<1e-12,"Rejected decimal binding changed variable storage");
    lv_slider_set_value(slider,125,LV_ANIM_OFF);lv_obj_send_event(slider,LV_EVENT_VALUE_CHANGED,nullptr);
    Check(lvgl_runtime_get_variable(runtime,"sliderDecimal",&value)&&std::abs(value.real_value-1.3)<1e-12,"Decimal user input did not update a Float variable");
    lv_obj_send_event(decimal,LV_EVENT_READY,nullptr);
    Check(lvgl_runtime_get_variable(runtime,"readFloat",&value)&&std::abs(value.real_value-1.3)<1e-12,"Widget-value action truncated a fractional slider value");
    value.type=LVGL_RUNTIME_FLOAT;value.real_value=2.35;Check(lvgl_runtime_set_variable(runtime,"sliderDecimal",&value)&&ui_adv_slider_get_value(decimal)==2.35,"A decimal maximum endpoint was rejected");
    Check(ui_adv_slider_configure_number(single,0,1,0.1,0.0,2,false,true),"Live Float storage range reconfiguration failed");
    value.real_value=0.1;Check(lvgl_runtime_set_variable(runtime,"sliderFloat32",&value),"A valid 0.1 value was rejected for C float storage");
    Check(std::abs(ui_adv_slider_get_value(single)-0.1)<1e-12,"C float storage did not reach canonical decimal units");
    const auto floatHistory=lvgl_runtime_history_count(runtime,"sliderFloat32");value.real_value=0.11;
    Check(!lvgl_runtime_set_variable(runtime,"sliderFloat32",&value)&&lvgl_runtime_history_count(runtime,"sliderFloat32")==floatHistory,"Off-tick float storage input changed history");
    Check(ui_adv_slider_set_value(single,double(float(0.3)))&&std::string(lv_label_get_text(AdvancedControls::Part(single,"Value")))=="0.30","The public setter rejected a canonical C float value");
}
}
int main(int argc, char** argv) {
    try {
        Check(argc == 2, "Pass the generated fixture directory");
        lv_init();
        auto* display = lv_display_create(640, 600);
        std::vector<uint8_t> pixels(640 * 16 * 4);
        lv_display_set_buffers(display, pixels.data(), nullptr, static_cast<uint32_t>(pixels.size()), LV_DISPLAY_RENDER_MODE_PARTIAL);
        lv_display_set_flush_cb(display, Flush);
        const auto document = Fixture();
        std::vector<lv_obj_t*> objects;
        const auto supported = ObjectSerializer::SupportedTypes();
        for (const auto& record : document.at("obj")) {
            auto* object = ObjectSerializer::DeserializeObject(record);
            Check(object, "Advanced control restoration failed");
            objects.push_back(object);
            const std::string type = AdvancedControls::Type(object);
            Check(std::find(supported.begin(), supported.end(), type) != supported.end(), "Registry omits " + type);
            const auto canonical = ObjectSerializer::SerializeObject(object);
            auto section = canonical.at(type);
            section["futureExtension"] = {{"retained", true}};
            AdvancedControls::Apply(object, section);
            Check(Section(object).at("futureExtension").at("retained") == true, "Unknown properties were lost");
            for (bool protobuf : {false, true}) {
                auto* copy = protobuf ? ObjectSerializer::FromProtobuf(ObjectSerializer::ToProtobuf(object)) : ObjectSerializer::DeserializeObject(ObjectSerializer::SerializeObject(object));
                Check(copy && Section(copy) == Section(object), "Control JSON/Protobuf round trip changed settings");
                lv_obj_delete(copy);
            }
            // Generated decoration belongs to the composite, never extra saved objects.
            const auto saved = Project::ToJSON({object}, lv_screen_active(), json::array(), 640, 480);
            Check(saved.at("obj").size() == 1, "Composite leaked native internal parts into the project");
        }
        Exercise(objects[0], objects[1], objects[2], objects[3], objects[4]);
        ExerciseSlider(objects[6]);
        ExerciseDecimalSlider(objects[7]);
        for (auto* object : objects) lv_obj_delete(object);
        const auto binary = Protobuf::Encode(EntityKind::Project, "project", document);
        const auto xml = Xml::Encode(EntityKind::Project, "project", document);
        Check(Xml::Decode(xml).data == document, "XML typed widget settings did not round trip");
        for (const auto& input : {binary, Binary(xml.begin(), xml.end())}) {
            for (bool borrowed : {false, true}) {
                lvgl_runtime_t* raw = nullptr;
                char error[512]{};
                const bool loaded = borrowed ? lvgl_runtime_load_memory_borrowed_assets(input.data(), input.size(), nullptr, &raw, error, sizeof error) :
                    lvgl_runtime_load_memory(input.data(), input.size(), nullptr, &raw, error, sizeof error);
                Check(loaded, error);
                std::unique_ptr<lvgl_runtime_t, decltype(&lvgl_runtime_destroy)> runtime(raw, lvgl_runtime_destroy);
                std::vector<lv_obj_t*> native;
                for (int id = 1; id <= 9; ++id) {
                    auto* object = lvgl_runtime_object(raw, 0, id);
                    Check(object && AdvancedControls::Type(object), "Public runtime lost an advanced control");
                    native.push_back(object);
                }
                Bindings(raw,native);
                DecimalBindings(raw,native);
                Exercise(native[0], native[1], native[2], native[3], native[4]);
                ExerciseSlider(native[6]);
                lv_tick_inc(20); lv_timer_handler();
            }
        }
        const auto output = std::filesystem::u8path(argv[1]);
        std::filesystem::create_directories(output);
        std::ofstream(output / "fixture.json") << document.dump(2);
        std::ofstream(output / "fixture.xml") << xml;
        std::ofstream pb(output / "fixture.pb", std::ios::binary);
        pb.write(reinterpret_cast<const char*>(binary.data()), static_cast<std::streamsize>(binary.size()));
        CCodeGenerator generator;
        Check(generator.LoadProject(document), generator.GetLastError());
        Check(generator.ExportProject(output.u8string()), generator.GetLastError());
        auto invalid=document;
        invalid["variables"][6]["var"]["bindings"][0]["oid"]=8;
        CCodeGenerator rejected;Check(rejected.LoadProject(invalid),rejected.GetLastError());json report;
        Check(!rejected.Preflight(report),"An integer variable accepted a Float slider binding");
        invalid=document;invalid["obj"][7]["base"]["events"][0]["variable"]="readNumber";
        CCodeGenerator rejectedAction;Check(rejectedAction.LoadProject(invalid),rejectedAction.GetLastError());
        Check(!rejectedAction.Preflight(report),"A widget-value action silently truncated a Float slider into an integer");
        lv_display_delete(display); lv_deinit();
        std::cout << "PASS: native controls, integer/decimal slider ticks/readout/validation, Float storage/bindings/actions, JSON/Protobuf/XML, owned/borrowed runtime and C export\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
