#include "catch.hpp"
#include <Serialization/NumericTextBox.h>
#include <Serialization/ObjectSerializer.h>
#include <Serialization/LVVariable.h>
#include <Serialization/PersistentSettings.h>
#include <Serialization/InteractionActions.h>
#include <Serialization/Xml.h>
#include <algorithm>
#include <limits>

#if LVSERIAL_USE_NUMERIC_TEXTBOX
using namespace Serialization;

TEST_CASE("Numeric text boxes preserve native textarea geometry and numeric values in all document formats", "[numeric-textbox][serialization]")
{
    for(const bool integer:{true,false}) {
        CAPTURE(integer);
        auto properties=NumericTextBox::Normalize({{"numberType",integer?"integer":"float"},{"min",-100},{"max",100},
            {"value",integer?json(-12):json(-12.375)},{"placeholder","Enter a value"},{"disabled",true}});
        auto* object=ObjectSerializer::DeserializeObject({{"base",{{"coords",{{"x",12},{"y",18},{"width",165},{"height",47}}}}},{"numericTextBox",properties}});
        REQUIRE(object);CHECK(ObjectSerializer::TypeName(object)==std::string("numericTextBox"));
        CHECK(lv_obj_has_class(object,&lv_textarea_class));CHECK(lv_textarea_get_one_line(object));
        // Reuse LVGL's native textarea allocation and its single label: no
        // spinner buttons, extra containers or separate font resource.
        CHECK(lv_obj_get_class(object)==&lv_textarea_class);
        REQUIRE(lv_obj_get_child_count(object)==1);
        CHECK(lv_obj_has_class(lv_obj_get_child(object,0),&lv_label_class));
        CHECK(lv_obj_get_style_text_font(object,LV_PART_MAIN)==LV_FONT_DEFAULT);
        CHECK(lv_advanced_keyboard_get_textarea_input_mode(object)==(integer?LV_ADVANCED_KEYBOARD_INPUT_INTEGER:LV_ADVANCED_KEYBOARD_INPUT_FLOAT));
        CHECK(NumericTextBox::IsFloat(object)==!integer);
        const auto original=ObjectSerializer::SerializeObject(object);
        CHECK(original.at("numericTextBox")==properties);
        for(const auto& record:{json::parse(original.dump()),Protobuf::Decode(ObjectSerializer::ToProtobuf(object)).data,
             Xml::Decode(Xml::Encode(EntityKind::Widget,"numericTextBox",original)).data}) {
            auto* restored=ObjectSerializer::DeserializeObject(record);REQUIRE(restored);
            CHECK(ObjectSerializer::SerializeObject(restored).at("numericTextBox")==properties);
            CHECK(NumericTextBox::GetValue(restored)==properties.at("value"));
            CHECK(NumericTextBox::GetValue(restored).is_number_integer()==integer);
            CHECK(lv_obj_get_width(restored)==165);CHECK(lv_obj_get_height(restored)==47);
            CHECK(lv_obj_get_x(restored)==12);CHECK(lv_obj_get_y(restored)==18);
            CHECK(lv_obj_has_state(restored,LV_STATE_DISABLED));lv_obj_delete(restored);
        }
        lv_obj_delete(object);
    }
}

TEST_CASE("Numeric text boxes keep incomplete drafts out of saved values and enforce inclusive bounds on commit", "[numeric-textbox][input-modes]")
{
    auto* object=NumericTextBox::Create();REQUIRE(object);
    NumericTextBox::Apply(object,{{"numberType","float"},{"min",-10.5},{"max",20.75},{"value",2.25}});
    for(const char* draft:{"", "-", ".", "-.", "21", "-11"}) {
        CAPTURE(draft);lv_textarea_set_text(object,draft);
        CHECK(NumericTextBox::GetValue(object)==2.25);
        CHECK(NumericTextBox::ToJSON(object).at("numericTextBox").at("value")==2.25);
        lv_obj_send_event(object,LV_EVENT_READY,nullptr);
        CHECK(std::string(lv_textarea_get_text(object))=="2.25");
        CHECK(NumericTextBox::GetValue(object)==2.25);
    }
    lv_textarea_set_text(object,"-10.5");lv_obj_send_event(object,LV_EVENT_DEFOCUSED,nullptr);
    CHECK(NumericTextBox::GetValue(object)==-10.5);
    lv_textarea_set_text(object,"20.75");lv_obj_send_event(object,LV_EVENT_READY,nullptr);
    CHECK(NumericTextBox::GetValue(object)==20.75);
    CHECK_FALSE(NumericTextBox::SetValue(object,20.751));CHECK(NumericTextBox::GetValue(object)==20.75);
    CHECK_FALSE(NumericTextBox::SetValue(object,std::numeric_limits<double>::infinity()));
    CHECK_FALSE(NumericTextBox::SetValue(object,std::numeric_limits<double>::quiet_NaN()));
    lv_obj_delete(object);
}

TEST_CASE("Numeric text box validation rejects invalid settings before changing the object", "[numeric-textbox][validation]")
{
    auto* object=NumericTextBox::Create();REQUIRE(object);const auto original=NumericTextBox::ToJSON(object).at("numericTextBox");
    for(const auto& invalid:std::vector<json>{{{"numberType","unknown"}},{{"min",10},{"max",-10}},{{"value",101}},
        {{"min",0.5}},{{"max",100.5}},{{"value",1.5}},{{"max",9007199254740992.0}},
        {{"value",std::numeric_limits<double>::infinity()}},{{"numberType","float"},{"min",std::numeric_limits<double>::quiet_NaN()}},
        {{"disabled",1}},{{"placeholder",std::string("bad\0text",8)}}}) {
        CAPTURE(invalid.dump());CHECK_THROWS(NumericTextBox::Apply(object,invalid));
        CHECK(NumericTextBox::ToJSON(object).at("numericTextBox")==original);
    }
    CHECK_FALSE(NumericTextBox::SetValue(object,-1));CHECK_FALSE(NumericTextBox::SetValue(object,0.5));
    CHECK(NumericTextBox::SetValue(object,100));CHECK(NumericTextBox::GetValue(object)==100);
    lv_obj_delete(object);
}

TEST_CASE("Numeric text box data connections expose typed readable values and persistent defaults", "[numeric-textbox][variables][persistent-settings]")
{
    const auto choice=[](const json& widget,VariableType type){
        const auto properties=LVVariable::BindingProperties(widget,type);
        return std::find_if(properties.begin(),properties.end(),[](const VariableBindingProperty& item){return item.path=="/numericTextBox/value";})!=properties.end();
    };
    for(const bool integer:{true,false}) {
        const json widget={{"numericTextBox",NumericTextBox::Normalize({{"numberType",integer?"integer":"float"},{"min",-100},{"max",100},{"value",integer?json(-12):json(-12.375)}})}};
        CHECK(choice(widget,VariableType::Integer)==integer);CHECK(choice(widget,VariableType::Float));
        CHECK_FALSE(choice(widget,VariableType::String));CHECK_FALSE(choice(widget,VariableType::Boolean));
        const auto options=PersistentSettings::Properties(widget);
        const auto selected=std::find_if(options.begin(),options.end(),[](const PersistentSettings::PropertyChoice& item){return item.path=="/numericTextBox/value";});
        REQUIRE(selected!=options.end());CHECK(selected->readable);REQUIRE_FALSE(selected->types.empty());
        CHECK(selected->types.front()==(integer?"int64":"double"));
        const json config={{"key","temperature"},{"type",integer?"int64":"double"}};
        const auto variable=PersistentSettings::MakeVariable(widget,1,5,"/numericTextBox/value",config,VariableBindingDirection::TwoWay,"temperature");
        CHECK(variable.defaultValue==widget.at("numericTextBox").at("value"));
        CHECK(variable.type==(integer?VariableType::Integer:VariableType::Float));
        CHECK(LVVariable::ToJSON(LVVariable::FromProtobuf(LVVariable::ToProtobuf(variable)))==LVVariable::ToJSON(variable));
    }
}

TEST_CASE("Numeric text boxes expose input events and committed typed values to Set variable actions", "[numeric-textbox][interactions]")
{
    auto* object=NumericTextBox::Create();REQUIRE(object);
    NumericTextBox::Apply(object,{{"numberType","float"},{"min",-100},{"max",100},{"value",-1.25}});
    const auto record=NumericTextBox::ToJSON(object);
    const auto events=InteractionEvents::ForWidget(record);
    for(const auto* name:{"value_changed","insert","ready","focused","defocused"}) {
        CHECK(std::any_of(events.begin(),events.end(),[&](const InteractionEvents::EventDefinition* event){return event->name==std::string(name);}));
    }
    CHECK(InteractionActions::WidgetValueProperties(record,VariableType::String).empty());
    CHECK(InteractionActions::WidgetValueProperties(record,VariableType::Integer).empty());
    const auto properties=InteractionActions::WidgetValueProperties(record,VariableType::Float);
    REQUIRE(properties.size()==1);CHECK(properties.front().path=="/numericTextBox/value");
    CHECK(InteractionActions::ReadWidgetValue(object,"/numericTextBox/value",0.0)==-1.25);
    CHECK_THROWS(InteractionActions::ReadWidgetValue(object,"/numericTextBox/value",0));
    CHECK_THROWS(InteractionActions::ReadWidgetValue(object,"/numericTextBox/value",false));
    lv_textarea_set_text(object,"3.75");
    CHECK(InteractionActions::ReadWidgetValue(object,"/numericTextBox/value",0.0)==-1.25);
    lv_obj_send_event(object,LV_EVENT_READY,nullptr);
    CHECK(InteractionActions::ReadWidgetValue(object,"/numericTextBox/value",0.0)==3.75);
    lv_obj_delete(object);
}
#endif
