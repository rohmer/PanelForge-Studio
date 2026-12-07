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
