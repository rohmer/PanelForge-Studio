"""Advanced composites opt in only to their actual native LVGL dependencies."""
import copy
import sys
from pathlib import Path
import tempfile
import unittest

TOOLS = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOLS))
import feature_plan as profile
from make_component import make_component


def project(*types):
    return {"formatVersion": 2, "runtimeTarget": "9.6",
            "canvas": {"width": 640, "height": 480},
            "obj": [{"oid": index, "par": -1, "base": {}, kind: {}}
                    for index, kind in enumerate(types)]}


class AdvancedControlProfiles(unittest.TestCase):
    def test_numeric_text_box_adds_only_numeric_keyboard_without_prediction(self):
        document = project("numericTextBox", "textarea")
        document["obj"][0]["numericTextBox"] = {"numberType": "float", "min": -2.5, "max": 10.5, "value": -1.25}
        original = copy.deepcopy(document)
        for options in (None, {"enabled": False, "language": "zh-CN", "trieId": "missing"}):
            candidate = copy.deepcopy(document)
            if options is not None:
                candidate["advancedKeyboard"] = options
            optimized = profile.optimize_document(candidate)
            keyboard = optimized["obj"][-1]["advancedKeyboard"]
            self.assertTrue(keyboard["numericOnly"])
            self.assertEqual(keyboard["trieId"], "")
            self.assertEqual(keyboard["language"], "en-US")
            plan = profile.analyze_projects([candidate])
            self.assertEqual(set(plan["enabledFeatures"]), {"TEXTAREA", "LABEL", "BUTTON"})
            self.assertEqual(set(plan["customFeatures"]), {"LVSERIAL_USE_NUMERIC_TEXTBOX", "LVSERIAL_USE_ADVANCED_KEYBOARD"})
            sources = profile.source_plan(plan, profile.repository_root())
            self.assertTrue(any(path.endswith("/TextAreaInputMode.c") or path.endswith("/TextareaInputMode.c") for path in sources))
            self.assertFalse(any("Prediction" in path or "Pinyin" in path for path in sources))
            self.assertNotIn("LVSERIAL_USE_ADVANCED_KEYBOARD_PREDICTION", plan["customFeatures"])
        self.assertEqual(document, original)
        generic = copy.deepcopy(document)
        generic["advancedKeyboard"] = {"enabled": True, "trieId": ""}
        self.assertNotIn("numericOnly", profile.optimize_document(generic)["obj"][-1]["advancedKeyboard"])

    def test_numeric_text_box_validates_finite_typed_bounds_and_value(self):
        for fields in ({"numberType": "decimal"}, {"min": 10, "max": 0}, {"value": 101},
                       {"value": 1.25}, {"value": True}, {"min": -(1 << 54)},
                       {"numberType": "float", "max": float("inf")},
                       {"numberType": "float", "value": float("nan")}, {"disabled": 0}):
            with self.subTest(fields=fields), self.assertRaises(ValueError):
                document = project("numericTextBox")
                document["obj"][0]["numericTextBox"] = fields
                profile.analyze_projects([document])

    def test_numeric_text_box_component_preserves_new_serializer_and_keyboard_gate(self):
        import json
        with tempfile.TemporaryDirectory(prefix="numeric-text-box-profile-") as temporary:
            root = Path(temporary)
            source = root / "numeric.json"
            source.write_text(json.dumps(project("numericTextBox")))
            output = root / "component"
            make_component([source], output)
            relative = Path("LVSerial/Serialization/NumericTextBox.h")
            self.assertEqual((output / "vendor" / relative).read_bytes(), (profile.repository_root() / relative).read_bytes())
            config = (output / "config/lv_conf.h").read_text()
            self.assertIn("#define LVSERIAL_USE_NUMERIC_TEXTBOX 1", config)
            self.assertIn("#define LVSERIAL_USE_ADVANCED_KEYBOARD 1", config)
            self.assertIn("#define LVSERIAL_USE_ADVANCED_KEYBOARD_PREDICTION 0", config)
            saved = profile.decode_project((output / "projects/numeric.pb").read_bytes())
            self.assertTrue(saved["obj"][-1]["advancedKeyboard"]["numericOnly"])

    def test_float_slider_has_decimal_ticks_without_extra_widget_dependencies(self):
        document = project("advancedSlider")
        document["obj"][0]["advancedSlider"] = {"numberType": "float", "decimalPlaces": 2,
            "min": -1.25, "max": 2.53, "tick": .1, "value": .75}
        plan = profile.analyze_projects([document])
        self.assertEqual(set(plan["enabledFeatures"]), {"SLIDER", "BAR", "LABEL"})
        for fields in ({"numberType": "decimal"}, {"numberType": "float", "decimalPlaces": 7},
                       {"numberType": "float", "decimalPlaces": True},
                       {"numberType": "float", "decimalPlaces": 2, "tick": .001},
                       {"numberType": "float", "min": 0, "max": 100000000},
                       {"numberType": "float", "min": float("inf")},
                       {"numberType": "float", "value": float("nan")},
                       {"numberType": "float", "tick": True}):
            invalid = project("advancedSlider")
            invalid["obj"][0]["advancedSlider"] = fields
            with self.subTest(fields=fields), self.assertRaises(ValueError):
                profile.analyze_projects([invalid])

    def test_advanced_slider_uses_only_slider_bar_label_and_bounded_native_ticks(self):
        document = project("advancedSlider")
        document["obj"][0]["advancedSlider"] = {"min": -20, "max": 91, "tick": 7,
            "value": 50, "disabled": False, "showTicks": True}
        plan = profile.analyze_projects([document])
        self.assertEqual(set(plan["enabledFeatures"]), {"SLIDER", "BAR", "LABEL"})
        self.assertEqual(plan["customFeatures"], ["LVSERIAL_USE_ADVANCED_SLIDER"])
        self.assertEqual(profile.decode_project(profile.encode_project(document)), document)
        config = profile.lvgl_config(plan, profile.repository_root())
        self.assertIn("#define LVSERIAL_USE_ADVANCED_SLIDER 1", config)
        self.assertIn("#define LV_USE_SCALE 0", config)
        self.assertIn("#define LV_USE_LINE 0", config)
        self.assertIn("#define LV_USE_FLEX 0", config)
        sources = profile.source_plan(plan, profile.repository_root())
        self.assertTrue(any("/widgets/slider/" in path for path in sources))
        self.assertFalse(any("/widgets/scale/" in path or "/widgets/line/" in path for path in sources))
        for fields in ({"min": 10, "max": 10}, {"min": 15, "max": 5}, {"tick": 0},
                       {"tick": -1}, {"tick": True}, {"value": 1.5}, {"disabled": 0},
                       {"showTicks": "true"}, {"min": -(1 << 31), "max": (1 << 31) - 1}):
            invalid = project("advancedSlider")
            invalid["obj"][0]["advancedSlider"] = fields
            with self.subTest(fields=fields), self.assertRaises(ValueError):
                profile.analyze_projects([invalid])

    def test_time_picker_uses_only_roller_and_label_and_preserves_typed_data(self):
        document = project("timePicker")
        document["obj"][0]["timePicker"] = {"time": "23:45", "use24Hour": False, "minuteStep": 15, "disabled": False}
        plan = profile.analyze_projects([document])
        self.assertEqual(set(plan["enabledFeatures"]), {"ROLLER", "LABEL"})
        self.assertEqual(plan["customFeatures"], ["LVSERIAL_USE_TIME_PICKER"])
        self.assertEqual(profile.decode_project(profile.encode_project(document)), document)
        config = profile.lvgl_config(plan, profile.repository_root())
        self.assertIn("#define LVSERIAL_USE_TIME_PICKER 1", config)
        self.assertIn("#define LV_USE_FLEX 0", config)
        sources = profile.source_plan(plan, profile.repository_root())
        self.assertTrue(any("/widgets/roller/" in source for source in sources))
        self.assertFalse(any("/widgets/button/" in source or "/widgets/calendar/" in source for source in sources))
        for fields in ({"time": "24:00"}, {"time": "23:44", "minuteStep": 15}, {"minuteStep": True}, {"disabled": "false"}):
            invalid = project("timePicker")
            invalid["obj"][0]["timePicker"] = fields
            with self.assertRaises(ValueError): profile.analyze_projects([invalid])

    def test_each_control_selects_only_its_native_dependencies(self):
        for kind, gate in {
            "radioGroup": "RADIO_GROUP", "checkboxButton": "CHECKBOX_BUTTON",
            "labeledCheckbox": "LABELED_CHECKBOX", "datePicker": "DATE_PICKER", "menu": "MENU"
        }.items():
            with self.subTest(kind=kind):
                document = project(kind)
                original = copy.deepcopy(document)
                plan = profile.analyze_projects([document])
                self.assertEqual(document, original)
                self.assertEqual(plan["customFeatures"], ["LVSERIAL_USE_" + gate])
                required = {"BUTTON", "LABEL", "FLEX"}
                if kind in ("checkboxButton", "labeledCheckbox"):
                    required.add("CHECKBOX")
                if kind == "datePicker":
                    required |= {"CALENDAR", "BUTTONMATRIX", "CALENDAR_HEADER_ARROW"}
                self.assertEqual(set(plan["enabledFeatures"]), required)
                config = profile.lvgl_config(plan, profile.repository_root())
                self.assertIn("#define LVSERIAL_USE_" + gate + " 1", config)
                self.assertIn("#define LVSERIAL_USE_ADVANCED_KEYBOARD 0", config)
                sources = profile.source_plan(plan, profile.repository_root())
                self.assertFalse(any("/widgets/menu/" in source for source in sources))
                self.assertEqual(any("/widgets/checkbox/" in source for source in sources), kind in ("checkboxButton", "labeledCheckbox"))
                self.assertFalse(any("/widgets/textarea/" in source for source in sources))
                self.assertEqual(any("/widgets/calendar/" in source for source in sources), kind == "datePicker")

    def test_native_suite_selects_exact_primitives_and_no_keyboard(self):
        expected = {
            "weeklySchedule": {"LABEL","BUTTON","DROPDOWN","SWITCH","FLEX"},
            "countdownTimer": {"LABEL","BUTTON","ROLLER","FLEX"},
            "colorPicker": {"LABEL","BUTTON","SLIDER","BAR","TEXTAREA","FLEX"},
            "richText": {"SPAN"},
            "telemetryCard": {"LABEL","FLEX"},
            "liveTrend": {"LABEL","CHART","DROPDOWN","FLEX"},
            "alarmList": {"LABEL","BUTTON","DROPDOWN","FLEX"},
            "searchableList": {"LABEL","BUTTON","TEXTAREA","FLEX"}}
        for kind, features in expected.items():
            with self.subTest(kind=kind):
                plan = profile.analyze_projects([project(kind)])
                self.assertEqual(set(plan["enabledFeatures"]), features)
                self.assertEqual(plan["customFeatures"], [profile.CUSTOM[kind]])
                self.assertNotIn("LVSERIAL_USE_ADVANCED_KEYBOARD", plan["customFeatures"])
                sources = profile.source_plan(plan, profile.repository_root())
                self.assertFalse(any("AdvancedKeyboard" in path and not path.endswith(("TextareaInputMode.c","TextAreaInputMode.c")) for path in sources))

    def test_rich_text_compiles_only_selected_builtin_sizes(self):
        self.assertEqual(profile.analyze_projects([project("richText")])["builtinFontSizes"], [14])
        document = project("richText")
        document["obj"][0]["richText"] = {"spans":[{"text":"Inherited"},{"text":"Large","size":32}]}
        plan = profile.analyze_projects([document])
        self.assertEqual(plan["builtinFontSizes"], [14,32])
        config = profile.lvgl_config(plan, profile.repository_root())
        self.assertIn("#define LV_FONT_MONTSERRAT_32 1", config)
        self.assertIn("#define LV_FONT_MONTSERRAT_24 0", config)
        sources = profile.source_plan(plan, profile.repository_root())
        self.assertTrue(any(path.endswith("lv_font_montserrat_32.c") for path in sources))
        self.assertFalse(any(path.endswith("lv_font_montserrat_24.c") for path in sources))

    def test_suite_strict_models_preserve_double_precision_and_large_timestamps(self):
        document = project("telemetryCard","liveTrend","alarmList")
        document["obj"][0]["telemetryCard"] = {"value":5000000000.25}
        document["obj"][1]["liveTrend"] = {"samples":[{"timestamp":5000000000000,"value":-5000000000.125}]}
        document["obj"][2]["alarmList"] = {"events":[{"id":4000000000,"timestamp":5000000000000,"text":"High","severity":"warning"}],"selected":4000000000}
        profile.analyze_projects([document])
        for compact in (False,True):
            self.assertEqual(profile.decode_project(profile.encode_project(document,omit_defaults=compact)),document)
        cases = (("weeklySchedule",{"periods":[{"days":0}]}),("countdownTimer",{"duration":20,"remaining":21}),
                 ("colorPicker",{"color":-1}),("richText",{"spans":[{"size":15}]}),
                 ("telemetryCard",{"value":float("nan")}),("liveTrend",{"samples":[{"timestamp":2},{"timestamp":1}]}),
                 ("alarmList",{"selected":123}),("searchableList",{"options":[{"id":2,"disabled":True}],"selected":[2]}))
        for kind, fields in cases:
            candidate = project(kind);candidate["obj"][0][kind] = fields
            with self.subTest(kind=kind), self.assertRaises(ValueError):profile.analyze_projects([candidate])

    def test_models_roundtrip_as_typed_properties(self):
        document = project("radioGroup", "checkboxButton", "labeledCheckbox", "datePicker", "menu")
        document["obj"][0]["radioGroup"] = {"options": [{"text": "Paris"}, {"text": "London", "disabled": True}], "selected": 0}
        document["obj"][1]["checkboxButton"] = {"text": "4 Star", "checked": True}
        document["obj"][2]["labeledCheckbox"] = {"text": "2 Queen", "description": "With breakfast", "checked": False}
        document["obj"][3]["datePicker"] = {"date": "2028-02-29", "format": "dd/mm/yyyy", "minDate": "2028-01-01", "maxDate": "2028-12-31"}
        document["obj"][4]["menu"] = {"items": [{"id": 1, "parent": 0, "text": "Music"}, {"id": 2, "parent": 1, "text": "Jazz"}], "selected": 2}
        for compact in (False, True):
            with self.subTest(compact=compact):
                self.assertEqual(profile.decode_project(profile.encode_project(document, omit_defaults=compact)), document)

    def test_unused_composites_do_not_increase_a_label_profile(self):
        document = project()
        document["obj"] = [{"oid": 1, "par": -1, "base": {}, "text": "Hello"}]
        document["components"] = [{"records": project("datePicker", "menu")["obj"]}]
        plan = profile.analyze_projects([document])
        self.assertEqual(plan["customFeatures"], [])
        self.assertEqual(plan["enabledFeatures"], ["LABEL"])

    def test_generated_component_contains_native_helper_and_selected_gates(self):
        import json
        with tempfile.TemporaryDirectory(prefix="advanced-controls-profile-") as temporary:
            root = Path(temporary)
            source = root / "controls.json"
            source.write_text(json.dumps(project("radioGroup", "checkboxButton", "labeledCheckbox", "datePicker", "menu")))
            output = root / "component"
            make_component([source], output)
            config = (output / "config/lv_conf.h").read_text()
            for gate in ("RADIO_GROUP", "CHECKBOX_BUTTON", "LABELED_CHECKBOX", "DATE_PICKER", "MENU"):
                self.assertIn("#define LVSERIAL_USE_" + gate + " 1", config)
            for header in ("AdvancedControls.h", "AdvancedControlsRuntime.h"):
                relative = Path("LVSerial/Serialization") / header
                self.assertEqual((output / "vendor" / relative).read_bytes(), (profile.repository_root() / relative).read_bytes())
            saved = profile.decode_project((output / "projects/controls.pb").read_bytes())
            self.assertEqual([set(item) & set(profile.CUSTOM) for item in saved["obj"]],
                             [{kind} for kind in ("radioGroup", "checkboxButton", "labeledCheckbox", "datePicker", "menu")])


if __name__ == "__main__":
    unittest.main()
