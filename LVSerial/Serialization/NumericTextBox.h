#pragma once

#include "LVObject.h"
#include "WidgetRecords.h"
#include "RuntimeFeatures.h"
#include <cmath>
#include <stdexcept>

#if LVGL_VERSION_MAJOR >= 9 || defined(LV_RUNTIME_PORTABLE)
#include <lv_textarea_input_mode.h>

namespace Serialization {
// A native textarea whose editing/validation is owned by AdvancedKeyboard.
// Saved records contain its committed value, never an incomplete edit draft.
class NumericTextBox {
public:
    static json Normalize(const json& input)
    {
        if(!input.is_object()) throw std::invalid_argument("Numeric text box properties must be an object");
        auto result=input;
        const auto kind=input.value("numberType",std::string("integer"));
        if(kind!="integer" && kind!="float") throw std::invalid_argument("Numeric text box number type must be integer or float");
        const bool integer=kind=="integer";
        const auto number=[&](const char* key,double fallback) {
            const auto found=input.find(key);
            if(found==input.end()) return fallback;
            if(!found->is_number() || !std::isfinite(found->get<double>()))
                throw std::invalid_argument(std::string("Numeric text box ")+key+" must be a finite number");
            const auto value=found->get<double>();
            if(integer && (std::trunc(value)!=value || std::abs(value)>9007199254740991.0))
                throw std::invalid_argument(std::string("Integer text box ")+key+" must be a whole number between -9007199254740991 and 9007199254740991");
            return value;
        };
        const auto minimum=number("min",0),maximum=number("max",100),value=number("value",0);
        if(minimum>maximum) throw std::invalid_argument("Numeric text box minimum must not exceed its maximum");
        if(value<minimum || value>maximum) throw std::invalid_argument("Numeric text box value must be between its minimum and maximum");
        result["numberType"]=kind;
        result["min"]=integer?json(int64_t(minimum)):json(minimum);
        result["max"]=integer?json(int64_t(maximum)):json(maximum);
        result["value"]=integer?json(int64_t(value)):json(value);
        const auto placeholder=input.value("placeholder",std::string{});
        if(placeholder.size()>4096 || placeholder.find('\0')!=std::string::npos)
            throw std::invalid_argument("Numeric text box placeholder is too long or contains a NUL byte");
        result["placeholder"]=placeholder;
        if(input.contains("disabled") && !input.at("disabled").is_boolean())
            throw std::invalid_argument("Numeric text box disabled must be a checkbox value");
        result["disabled"]=input.value("disabled",false);
        return result;
    }

    static const char* Type(lv_obj_t* object)
    {
#if LVSERIAL_USE_NUMERIC_TEXTBOX
        lv_advanced_keyboard_numeric_config_t config{};
        if(object && lv_advanced_keyboard_get_textarea_numeric_config(object,&config)) return "numericTextBox";
#else
        (void)object;
#endif
        return nullptr;
    }

    static bool IsFloat(lv_obj_t* object)
    {
#if LVSERIAL_USE_NUMERIC_TEXTBOX
        lv_advanced_keyboard_numeric_config_t config{};
        return lv_advanced_keyboard_get_textarea_numeric_config(object,&config) && !config.integer;
#else
        (void)object;return false;
#endif
    }

    static json GetValue(lv_obj_t* object)
    {
#if LVSERIAL_USE_NUMERIC_TEXTBOX
        double value=0;
        if(!lv_advanced_keyboard_get_textarea_numeric_value(object,&value))
            throw std::invalid_argument("Expected a numeric text box");
        return IsFloat(object)?json(value):json(int64_t(value));
#else
        (void)object;throw std::invalid_argument("Numeric text box is disabled in this runtime");
#endif
    }

    static bool SetValue(lv_obj_t* object,double value)
    {
#if LVSERIAL_USE_NUMERIC_TEXTBOX
        return lv_advanced_keyboard_set_textarea_numeric_value(object,value);
#else
        (void)object;(void)value;return false;
#endif
    }

    static void Apply(lv_obj_t* object,const json& input)
    {
        const auto record=Normalize(input);
#if LVSERIAL_USE_NUMERIC_TEXTBOX
        if(!object || !lv_obj_has_class(object,&lv_textarea_class))
            throw std::invalid_argument("Numeric text box needs a textarea");
        const lv_advanced_keyboard_numeric_config_t config{record.at("numberType")=="integer",
            record.at("min").get<double>(),record.at("max").get<double>()};
        lv_textarea_set_accepted_chars(object,nullptr);
        lv_textarea_set_max_length(object,0);
        if(!lv_advanced_keyboard_configure_textarea_numeric(object,&config,record.at("value").get<double>()))
            throw std::invalid_argument("Could not configure numeric text box");
        lv_textarea_set_one_line(object,true);
        lv_textarea_set_placeholder_text(object,record.at("placeholder").get_ref<const std::string&>().c_str());
        lv_obj_set_state(object,LV_STATE_DISABLED,record.at("disabled").get<bool>());
        PreserveSection(object,"numericTextBox",record);
#else
        (void)object;throw std::invalid_argument("Numeric text box is disabled in this runtime");
#endif
    }

    static lv_obj_t* Create(lv_obj_t* parent=nullptr)
    {
#if LVSERIAL_USE_NUMERIC_TEXTBOX
        auto* object=lv_textarea_create(parent?parent:lv_screen_active());
        LVObject::FromJSON(json::object(),object);
        lv_obj_set_size(object,200,44);
        Apply(object,json::object());
        return object;
#else
        (void)parent;return nullptr;
#endif
    }

    static json ToJSON(lv_obj_t* object)
    {
#if LVSERIAL_USE_NUMERIC_TEXTBOX
        lv_advanced_keyboard_numeric_config_t config{};
        if(!lv_advanced_keyboard_get_textarea_numeric_config(object,&config))
            throw std::invalid_argument("Expected a numeric text box");
        auto record=ReadSection(object,"numericTextBox");
        record["numberType"]=config.integer?"integer":"float";
        record["min"]=config.integer?json(int64_t(config.minimum)):json(config.minimum);
        record["max"]=config.integer?json(int64_t(config.maximum)):json(config.maximum);
        record["value"]=GetValue(object);
        const auto* placeholder=lv_textarea_get_placeholder_text(object);
        record["placeholder"]=placeholder?placeholder:"";
        record["disabled"]=lv_obj_has_state(object,LV_STATE_DISABLED);
        return {{"base",LVObject::ToJSON(object)},{"numericTextBox",record}};
#else
        (void)object;throw std::invalid_argument("Numeric text box is disabled in this runtime");
#endif
    }

    static lv_obj_t* FromJSON(const json& record)
    {
        if(!record.contains("numericTextBox")) return nullptr;
        const auto properties=Normalize(record.at("numericTextBox"));
        auto* object=Create();
        if(!object) throw std::invalid_argument("Numeric text box is disabled in this runtime");
        try {
            LVObject::FromJSON(record.at("base"),object);
            Apply(object,properties);
            LVObject::FromJSON(record.at("base"),object);
        } catch(...) { lv_obj_delete(object);throw; }
        return object;
    }
};
}
#endif
