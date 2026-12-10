#include "catch.hpp"
#include <Serialization/ObjectSerializer.h>
#include <Serialization/ExtendedWidgets.h>
#include <Serialization/BasicWidgets.h>
#include <Serialization/CustomWidgets.h>
#include <Serialization/CodeWidgets.h>
#include <Serialization/ImageAsset.h>
#include <Serialization/Style.h>
#include <Serialization/Area.h>
#include <Serialization/AdvancedControls.h>
#include <Serialization/NumericTextBox.h>
#include <Serialization/ControlWidgets.h>
#include <Serialization/DataWidgets.h>
#include <Serialization/Xml.h>
#include <Serialization/InteractionActions.h>
#include <Serialization/LVVariable.h>
#include <limits>
#include <set>

namespace
{
    json Semantic(json value)
    {
        if (value.is_object()) { value.erase("nativeStyles"); for (auto& field : value.items()) field.value() = Semantic(field.value()); }
        else if (value.is_array()) for (auto& item : value) item = Semantic(item);
        return value;
    }
    void Populate(const std::string& type, lv_obj_t* object)
    {
        using namespace Serialization;
        lv_obj_set_size(object, 200, 120); lv_obj_set_pos(object, 7, 11);
        lv_obj_set_style_border_color(object, lv_color_hex(0x3172a4), LV_PART_MAIN);
        lv_obj_set_style_border_width(object, 3, LV_PART_MAIN);
        if (type == "arc") { lv_arc_set_range(object, -20, 120); lv_arc_set_value(object, 42); }
        if (type == "bar") { lv_bar_set_range(object, -10, 110); lv_bar_set_value(object, 37, LV_ANIM_OFF); }
        if (type == "button") LVButton::SetText(object, "Save");
        if (type == "checkbox") { lv_checkbox_set_text(object, "Checked item"); lv_obj_add_state(object, LV_STATE_CHECKED); }
        if (type == "label") lv_label_set_text(object, "Round-trip text");
        if (type == "image") lv_image_set_src(object, LV_SYMBOL_IMAGE);
        if (type == "canvas") LVCanvas::Apply(object, {{"width", 8}, {"height", 6}, {"format", LV_COLOR_FORMAT_ARGB8888}, {"fillColor", 0xff336699u}});
        if (type == "calendar") { lv_calendar_set_today_date(object, 2026, 11, 18); lv_calendar_set_month_shown(object, 2027, 2); }
        if (type == "dropdown") { lv_dropdown_set_options(object, "First\nSecond\nThird"); lv_dropdown_set_selected(object, 2); }
        if (type == "roller") { lv_roller_set_options(object, "One\nTwo\nThree", LV_ROLLER_MODE_NORMAL); lv_roller_set_selected(object, 1, LV_ANIM_OFF); }
        if (type == "slider") { lv_slider_set_range(object, -20, 200); lv_slider_set_value(object, 75, LV_ANIM_OFF); }
        if (type == "spinbox") { lv_spinbox_set_range(object, -1000, 1000); lv_spinbox_set_value(object, 123); }
        if (type == "switch") lv_obj_add_state(object, LV_STATE_CHECKED);
        if (type == "textarea") { lv_textarea_set_text(object, "Editor text"); lv_textarea_set_placeholder_text(object, "Type here"); }
        if (type == "led") { lv_led_set_brightness(object, 127); lv_led_set_color(object, lv_color_hex(0x9955ee)); }
        if (type == "line") BasicWidgets::Apply(object, {{"points", {{0, 0}, {30, 20}, {60, 10}}}, {"invertY", true}});
        if (type == "chart") ExtendedWidgets::Apply(object, {{"type", LV_CHART_TYPE_LINE}, {"pointCount", 4},
            {"series", {{{"color", 0xff4466aau}, {"axis", 0}, {"y", {10, 40, 20, 80}}}, {{"color", 0xffaa6644u}, {"axis", 1}, {"y", {80, 20, 40, 10}}}}}});
        if (type == "table") { lv_table_set_cell_value(object, 1, 1, "Cell"); lv_table_set_column_width(object, 0, 90); }
        if (type == "scale") ExtendedWidgets::Apply(object, {{"variant", "gauge"}, {"min", 0}, {"max", 100}, {"mode", LV_SCALE_MODE_ROUND_INNER}, {"value", 64}});
        if (type == "tabview") { lv_tabview_add_tab(object, "First"); lv_tabview_add_tab(object, "Second"); lv_tabview_set_active(object, 1, LV_ANIM_OFF); }
        if (type == "tileview") { lv_tileview_add_tile(object, 0, 0, LV_DIR_RIGHT); auto* tile = lv_tileview_add_tile(object, 1, 0, LV_DIR_LEFT); lv_tileview_set_tile(object, tile, LV_ANIM_OFF); }
        if (type == "window") ExtendedWidgets::Apply(object, {{"title", "Settings"}, {"headerHeight", 32}});
        if (type == "messagebox") { lv_msgbox_add_title(object, "Question"); lv_msgbox_add_text(object, "Continue?"); lv_msgbox_add_close_button(object); lv_msgbox_add_footer_button(object, "OK"); }
        if (type == "page") ExtendedWidgets::Apply(object, {{"scrollDirection", LV_DIR_VER}, {"scrollbarMode", LV_SCROLLBAR_MODE_AUTO}});
        if (type == "textBox") CustomWidgets::Apply(object, {{"title", "Level"}, {"value", 65}, {"step", 5}});
        if (type == "layerView") CustomWidgets::Apply(object, {{"title", "Hierarchy"}, {"selected", 2}, {"indent", 20}});
        if (type == "qrcode") CodeWidgets::Apply(object, {{"size", 200}});
#if LVSERIAL_USE_RADIO_GROUP
        if (type == "radioGroup") AdvancedControls::Apply(object, {{"title", "Signals"}, {"horizontal", false}, {"selected", 1},
            {"options", {{{"text", "Red"}, {"disabled", false}}, {{"text", "Green"}, {"disabled", false}}, {{"text", "Blue"}, {"disabled", true}}}}});
#endif
#if LVSERIAL_USE_CHECKBOX_BUTTON
        if (type == "checkboxButton") AdvancedControls::Apply(object, {{"text", "Opt in"}, {"checked", true}, {"disabled", true}});
#endif
#if LVSERIAL_USE_LABELED_CHECKBOX
        if (type == "labeledCheckbox") AdvancedControls::Apply(object, {{"text", "Breakfast"}, {"description", "Include breakfast with the room"}, {"checked", true}});
#endif
#if LVSERIAL_USE_DATE_PICKER
        if (type == "datePicker") AdvancedControls::Apply(object, {{"date", "2028-02-29"}, {"minDate", "2028-02-01"}, {"maxDate", "2028-03-31"},
            {"format", "dd/mm/yyyy"}, {"firstDay", 1}, {"placeholder", "Choose day"}});
#endif
#if LVSERIAL_USE_TIME_PICKER
        if (type == "timePicker") AdvancedControls::Apply(object, {{"time", "21:45"}, {"use24Hour", true}, {"minuteStep", 15}, {"disabled", true}});
#endif
#if LVSERIAL_USE_ADVANCED_SLIDER
        if(type=="advancedSlider")AdvancedControls::Apply(object,{{"min",-30},{"max",89},{"tick",7},{"value",40},{"disabled",true},{"showTicks",false}});
#endif
#if LVSERIAL_USE_NUMERIC_TEXTBOX
        if(type=="numericTextBox")NumericTextBox::Apply(object,{{"numberType","float"},{"min",-30.5},{"max",89.75},{"value",-4.25},{"placeholder","Temperature"},{"disabled",true}});
#endif
#if LVSERIAL_USE_MENU
        if (type == "menu") AdvancedControls::Apply(object, {{"title", "Tools"}, {"selected", 20}, {"items", {
            {{"id", 10}, {"parent", 0}, {"text", "Options"}, {"disabled", false}},
            {{"id", 20}, {"parent", 10}, {"text", "General"}, {"disabled", false}},
            {{"id", 30}, {"parent", 10}, {"text", "Unavailable"}, {"disabled", true}}}}});
#endif
        // These composites provide a checked-state border, so author the same
        // state explicitly to verify state-specific style round-tripping too.
        if (type == "checkboxButton" || type == "labeledCheckbox")
            lv_obj_set_style_border_color(object, lv_color_hex(0x3172a4), LV_PART_MAIN | LV_STATE_CHECKED);
        lv_obj_update_layout(object);
    }
}
TEST_CASE("Every registered object serializes and deserializes in JSON and Protobuf")
{
    using namespace Serialization;
    const auto types = ObjectSerializer::SupportedTypes();
    size_t expected = 31;
#if LVGL_VERSION_MAJOR == 9 && LVGL_VERSION_MINOR >= 6
#if LV_USE_BARCODE
    ++expected;
#endif
#if LV_USE_QRCODE
    ++expected;
#endif
#if LVSERIAL_USE_ADVANCED_KEYBOARD
    ++expected;
#endif
#endif
#if LVSERIAL_USE_RADIO_GROUP
    ++expected;
#endif
#if LVSERIAL_USE_CHECKBOX_BUTTON
    ++expected;
#endif
#if LVSERIAL_USE_LABELED_CHECKBOX
    ++expected;
#endif
#if LVSERIAL_USE_DATE_PICKER
    ++expected;
#endif
#if LVSERIAL_USE_MENU
    ++expected;
#endif
#if LVSERIAL_USE_CLOCK
    ++expected;
#endif
#if LVSERIAL_USE_TIME_PICKER
    ++expected;
#endif
#if LVSERIAL_USE_ADVANCED_SLIDER
    ++expected;
#endif
#if LVSERIAL_USE_NUMERIC_TEXTBOX
    ++expected;
#endif
#if LVSERIAL_USE_WEEKLY_SCHEDULE
    ++expected;
#endif
#if LVSERIAL_USE_TELEMETRY_CARD
    ++expected;
#endif
#if LVSERIAL_USE_LIVE_TREND
    ++expected;
#endif
#if LVSERIAL_USE_ALARM_LIST
    ++expected;
#endif
#if LVSERIAL_USE_COUNTDOWN_TIMER
    ++expected;
#endif
#if LVSERIAL_USE_SEARCHABLE_LIST
    ++expected;
#endif
#if LVSERIAL_USE_COLOR_PICKER
    ++expected;
#endif
#if LVSERIAL_USE_RICH_TEXT
    ++expected;
#endif
    CHECK(types.size() == expected);
    CHECK(std::set<std::string>(types.begin(), types.end()).size() == types.size());
    for (const auto& type : types)
    {
        DYNAMIC_SECTION(type)
        {
            auto* object = ObjectSerializer::Create(type);
            REQUIRE(object != nullptr); REQUIRE(ObjectSerializer::TypeName(object) == type);
            Populate(type, object);
            const auto original = ObjectSerializer::SerializeObject(object);
            for (bool binary : {false, true})
            {
                CAPTURE(binary);
                auto* restored = binary ? ObjectSerializer::FromProtobuf(ObjectSerializer::ToProtobuf(object)) : ObjectSerializer::DeserializeObject(original);
                REQUIRE(restored != nullptr);
                CHECK(ObjectSerializer::TypeName(restored) == type);
                const auto result = ObjectSerializer::SerializeObject(restored);
                INFO(json::diff(Semantic(original), Semantic(result)).dump(2));
                CHECK(Semantic(result) == Semantic(original));
                CHECK(lv_color_eq(lv_obj_get_style_border_color(restored, LV_PART_MAIN), lv_color_hex(0x3172a4)));
                CHECK(lv_obj_get_style_border_width(restored, LV_PART_MAIN) == 3);
                lv_obj_delete(restored);
            }
            lv_obj_delete(object);
        }
    }
}
TEST_CASE("Geometry styles and fonts have complete JSON and Protobuf round-trips")
{
    using namespace Serialization;
    const auto area = Area::ToJSON(-12, 7, 320, 240);
    const auto geometry = Area::FromJSON(Protobuf::Decode(Protobuf::Encode(EntityKind::Asset, "area", area)).data);
    CHECK(Area::ToJSON(geometry.x, geometry.y, geometry.width, geometry.height) == area);
    lv_style_t style; lv_style_init(&style); lv_style_set_bg_color(&style, lv_color_hex(0x224466)); lv_style_set_radius(&style, 9);
    const auto styleRecord = Style::ToJSON(style);
    const auto& styleCopy = Style::FromJSON(Protobuf::Decode(Protobuf::Encode(EntityKind::Style, "style", styleRecord)).data);
    CHECK(Style::ToJSON(const_cast<lv_style_t&>(styleCopy)) == styleRecord);
    const auto fontRecord = LVFont::ToJSON(*LV_FONT_DEFAULT);
    const auto& fontCopy = LVFont::FromJSON(Protobuf::Decode(Protobuf::Encode(EntityKind::Font, "font", fontRecord)).data);
    CHECK(LVFont::ToJSON(fontCopy) == fontRecord);
    lv_style_reset(&style);
}


TEST_CASE("Default empty object records round-trip without inventing widget data")
{
    using namespace Serialization;
    for (const auto& type : ObjectSerializer::SupportedTypes())
    {
        DYNAMIC_SECTION(type)
        {
            auto* object = ObjectSerializer::Create(type);
            REQUIRE(object != nullptr);
            lv_obj_update_layout(object);
            const auto record = ObjectSerializer::SerializeObject(object);
            for (bool binary : {false, true})
            {
                CAPTURE(binary);
                auto* restored = binary ? ObjectSerializer::FromProtobuf(ObjectSerializer::ToProtobuf(object)) : ObjectSerializer::DeserializeObject(record);
                REQUIRE(restored != nullptr);
                const auto result = ObjectSerializer::SerializeObject(restored);
                INFO(json::diff(Semantic(record), Semantic(result)).dump(2));
                CHECK(Semantic(result) == Semantic(record));
                lv_obj_delete(restored);
            }
            lv_obj_delete(object);
        }
    }
}

#if LVSERIAL_USE_ADVANCED_SLIDER
TEST_CASE("Advanced slider snaps ticks safely and forwards one live value event", "[advanced-slider]")
{
    using Serialization::AdvancedControls;
    auto* root=AdvancedControls::Create("advancedSlider");REQUIRE(root);
    auto* slider=AdvancedControls::Part(root,"Slider");REQUIRE(slider);
    auto* caption=AdvancedControls::Part(root,"Value");REQUIRE(caption);
    unsigned changes=0;
    lv_obj_add_event_cb(root,[](lv_event_t* event){++*static_cast<unsigned*>(lv_event_get_user_data(event));},LV_EVENT_VALUE_CHANGED,&changes);
    REQUIRE(ui_adv_slider_configure(root,0,95,10,50,false,true));
    CHECK(ui_adv_slider_snap(5,0,95,10)==10);
    CHECK(ui_adv_slider_snap(92,0,95,10)==90);
    CHECK(ui_adv_slider_snap(93,0,95,10)==95);
    CHECK(ui_adv_slider_snap(INT64_MIN,-20,95,10)==-20);
    CHECK(ui_adv_slider_snap(INT64_MAX,-20,95,10)==95);
    CHECK_FALSE(ui_adv_slider_valid_value(0,INT32_MIN,INT32_MAX,1));
    CHECK_FALSE(ui_adv_slider_configure(root,INT32_MIN,INT32_MAX,1,0,false,true));
    CHECK_FALSE(ui_adv_slider_set_value(root,51));
    CHECK_FALSE(ui_adv_slider_set_value(root,INT64_MAX));
    CHECK(ui_adv_slider_get_value(root)==50);CHECK(changes==0);
    lv_slider_set_value(slider,74,LV_ANIM_OFF);lv_obj_send_event(slider,LV_EVENT_VALUE_CHANGED,nullptr);
    CHECK(ui_adv_slider_get_value(root)==70);CHECK(changes==1);CHECK(std::string(lv_label_get_text(caption))=="70");
    lv_slider_set_value(slider,72,LV_ANIM_OFF);lv_obj_send_event(slider,LV_EVENT_VALUE_CHANGED,nullptr);
    CHECK(lv_slider_get_value(slider)==70);CHECK(changes==1);
    uint32_t key=LV_KEY_RIGHT;lv_obj_send_event(slider,LV_EVENT_KEY,&key);
    CHECK(ui_adv_slider_get_value(root)==80);CHECK(changes==2);
    lv_obj_send_event(slider,LV_EVENT_KEY,&key);CHECK(ui_adv_slider_get_value(root)==90);CHECK(changes==3);
    lv_obj_send_event(slider,LV_EVENT_KEY,&key);CHECK(ui_adv_slider_get_value(root)==95);CHECK(changes==4);
    lv_obj_send_event(slider,LV_EVENT_KEY,&key);CHECK(ui_adv_slider_get_value(root)==95);CHECK(changes==4);
    key=LV_KEY_LEFT;lv_obj_send_event(slider,LV_EVENT_KEY,&key);CHECK(ui_adv_slider_get_value(root)==90);CHECK(changes==5);
    REQUIRE(ui_adv_slider_configure(root,-10,95,10,90,true,false));
    lv_obj_send_event(slider,LV_EVENT_KEY,&key);CHECK(ui_adv_slider_get_value(root)==90);CHECK(changes==5);
    lv_slider_set_value(slider,10,LV_ANIM_OFF);lv_obj_send_event(slider,LV_EVENT_VALUE_CHANGED,nullptr);
    CHECK(lv_slider_get_value(slider)==90);CHECK(changes==5);
    const auto record=AdvancedControls::ToJSON(root).at("advancedSlider");
    CHECK(record.at("value")==90);CHECK(record.at("min")==-10);CHECK(record.at("max")==95);CHECK(record.at("tick")==10);
    lv_obj_delete(caption);CHECK_FALSE(ui_adv_slider_accepts_value(root,80));CHECK_FALSE(ui_adv_slider_set_value(root,80));
    lv_obj_delete(root);
}

TEST_CASE("Advanced slider authoring validates ranges and tolerates deletion during input", "[advanced-slider]")
{
    using Serialization::AdvancedControls;
    const auto normalized=AdvancedControls::Normalize("advancedSlider",{{"min",-30},{"max",89},{"tick",7},{"value",40}});
    CHECK(normalized.at("value")==40);
    CHECK(AdvancedControls::Normalize("advancedSlider",{{"min",0},{"max",95},{"tick",10},{"value",96}}).at("value")==95);
    CHECK(AdvancedControls::Normalize("advancedSlider",{{"min",-10},{"max",10},{"tick",7},{"value",0}}).at("value")==-3);
    CHECK_THROWS_AS(AdvancedControls::Normalize("advancedSlider",{{"min",5},{"max",5}}),std::invalid_argument);
    CHECK_THROWS_AS(AdvancedControls::Normalize("advancedSlider",{{"tick",0}}),std::invalid_argument);
    CHECK_THROWS_AS(AdvancedControls::Normalize("advancedSlider",{{"value",1.5}}),std::invalid_argument);
    CHECK_THROWS_AS(AdvancedControls::Normalize("advancedSlider",{{"showTicks",1}}),std::invalid_argument);
    auto* root=AdvancedControls::Create("advancedSlider");REQUIRE(root);
    auto* slider=AdvancedControls::Part(root,"Slider");REQUIRE(slider);
    bool deleted=false;
    lv_obj_add_event_cb(root,[](lv_event_t* event){*static_cast<bool*>(lv_event_get_user_data(event))=true;lv_obj_delete(lv_event_get_current_target_obj(event));},LV_EVENT_VALUE_CHANGED,&deleted);
    lv_slider_set_value(slider,60,LV_ANIM_OFF);lv_obj_send_event(slider,LV_EVENT_VALUE_CHANGED,nullptr);
    CHECK(deleted);
}

TEST_CASE("Advanced slider supports decimal ticks without cumulative drift", "[advanced-slider][float]")
{
    using namespace Serialization;
    auto* root=AdvancedControls::Create("advancedSlider");REQUIRE(root);
    auto* slider=AdvancedControls::Part(root,"Slider");REQUIRE(slider);
    REQUIRE(ui_adv_slider_configure_number(root,-1.25,2.53,.1,.75,2,false,true));
    CHECK(ui_adv_slider_is_float(root));CHECK(ui_adv_slider_get_decimal_places(root)==2);
    CHECK(ui_adv_slider_get_value(root)==.75);CHECK(std::string(ui_adv_slider_get_display_text(root))=="0.75");
    CHECK(std::string(lv_label_get_text(AdvancedControls::Part(root,"Minimum")))=="-1.25");
    CHECK(std::string(lv_label_get_text(AdvancedControls::Part(root,"Maximum")))=="2.53");
    CHECK(ui_adv_slider_set_value(root,.85));CHECK(ui_adv_slider_get_value(root)==.85);
    const auto original=AdvancedControls::ToJSON(root).at("advancedSlider");
    for(const double value:{.86,-1.26,2.54,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()}){
        CHECK_FALSE(ui_adv_slider_set_value(root,value));CHECK(AdvancedControls::ToJSON(root).at("advancedSlider")==original);
    }
    unsigned changes=0;lv_obj_add_event_cb(root,[](lv_event_t* event){++*static_cast<unsigned*>(lv_event_get_user_data(event));},LV_EVENT_VALUE_CHANGED,&changes);
    lv_slider_set_value(slider,150,LV_ANIM_OFF);lv_obj_send_event(slider,LV_EVENT_VALUE_CHANGED,nullptr);
    CHECK(ui_adv_slider_get_value(root)==1.55);CHECK(changes==1);CHECK(std::string(ui_adv_slider_get_display_text(root))=="1.55");
    uint32_t key=LV_KEY_RIGHT;for(unsigned count=0;count<100;++count)lv_obj_send_event(slider,LV_EVENT_KEY,&key);
    CHECK(ui_adv_slider_get_value(root)==2.53);CHECK(std::string(ui_adv_slider_get_display_text(root))=="2.53");
    key=LV_KEY_LEFT;lv_obj_send_event(slider,LV_EVENT_KEY,&key);CHECK(ui_adv_slider_get_value(root)==2.45);
    key=LV_KEY_RIGHT;lv_obj_send_event(slider,LV_EVENT_KEY,&key);CHECK(ui_adv_slider_get_value(root)==2.53);
    REQUIRE(ui_adv_slider_configure_number(root,0,1,.1,.3,2,false,true));
    CHECK(ui_adv_slider_set_value(root,(double).1f));CHECK(ui_adv_slider_get_value(root)==.1);
    lv_obj_set_width(root,24);lv_obj_update_layout(root);
    CHECK(std::string(ui_adv_slider_get_display_text(root))=="0.10");
    // DOTS mode can rewrite the LVGL label buffer. It must never become the
    // numeric inspector or application API's source of truth.
    lv_label_set_text(AdvancedControls::Part(root,"Value"),"...");
    CHECK(std::string(ui_adv_slider_get_display_text(root))=="0.10");
    lv_obj_set_width(root,240);
    CHECK_FALSE(ui_adv_slider_set_value(root,.11));CHECK_FALSE(ui_adv_slider_set_value(root,.100000002));
    REQUIRE(ui_adv_slider_configure_number(root,2000,2001,.1,2000.1,6,false,true));
    CHECK(ui_adv_slider_set_value(root,(double)2000.1f));CHECK(ui_adv_slider_get_value(root)==2000.1);
    REQUIRE(ui_adv_slider_configure_number(root,-1,1,.25,.5,2,false,true));
    const auto saved=AdvancedControls::ToJSON(root).at("advancedSlider");CHECK(saved.at("value").is_number_float());CHECK(saved.at("value")==.5);
    auto* restored=ObjectSerializer::FromProtobuf(ObjectSerializer::ToProtobuf(root));REQUIRE(restored);
    CHECK(AdvancedControls::ToJSON(restored).at("advancedSlider")==saved);CHECK(std::string(ui_adv_slider_get_display_text(restored))=="0.50");lv_obj_delete(restored);
#if LVSERIAL_USE_XML
    const auto record=ObjectSerializer::SerializeObject(root);
    restored=ObjectSerializer::DeserializeObject(Xml::Decode(Xml::Encode(EntityKind::Widget,"advancedSlider",record)).data);REQUIRE(restored);
    CHECK(AdvancedControls::ToJSON(restored).at("advancedSlider")==saved);lv_obj_delete(restored);
#endif
    const auto widget=ObjectSerializer::SerializeObject(root);
    CHECK(InteractionActions::WidgetValueProperties(widget,VariableType::Integer).empty());
    CHECK_FALSE(InteractionActions::WidgetValueProperties(widget,VariableType::Float).empty());
    CHECK(InteractionActions::ReadWidgetValue(root,"/advancedSlider/value",0.0)==json(.5));
    CHECK_THROWS(InteractionActions::ReadWidgetValue(root,"/advancedSlider/value",int64_t(0)));
    REQUIRE(ui_adv_slider_configure(root,0,100,1,50,false,true));CHECK_FALSE(ui_adv_slider_is_float(root));
    CHECK(ui_adv_slider_get_decimal_places(root)==0);CHECK(std::string(ui_adv_slider_get_display_text(root))=="50");
    lv_obj_delete(root);
}

TEST_CASE("Advanced slider decimal authoring validates numeric modes and selected precision", "[advanced-slider][float]")
{
    using Serialization::AdvancedControls;
    const auto integer=AdvancedControls::Normalize("advancedSlider",json::object());
    CHECK(integer.at("numberType")=="integer");CHECK(integer.at("decimalPlaces")==0);CHECK(integer.at("value").is_number_integer());
    const auto real=AdvancedControls::Normalize("advancedSlider",{{"numberType","float"},{"min",-1.25},{"max",2.53},{"tick",.1},{"value",.8}});
    CHECK(real.at("decimalPlaces")==2);CHECK(real.at("value")==.85);CHECK(real.at("value").is_number_float());
    CHECK(AdvancedControls::Normalize("advancedSlider",{{"numberType","float"},{"decimalPlaces",1},{"min",-1},{"max",1},{"tick",.1},{"value",-.05}}).at("value")==0.0);
    for(const auto& settings:std::vector<json>{{{"numberType","unknown"}},{{"numberType","float"},{"decimalPlaces",7}},
        {{"numberType","float"},{"tick",.001}},{{"numberType","float"},{"min",true}},
        {{"numberType","float"},{"max",std::numeric_limits<double>::infinity()}},{{"numberType","float"},{"min",0},{"max",100000000}}})
        CHECK_THROWS(AdvancedControls::Normalize("advancedSlider",settings));
}
#endif
