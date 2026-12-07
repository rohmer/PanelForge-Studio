"""Exercise exported advanced controls with the real upstream LVGL binding.

Run with the LVGL-enabled MicroPython interpreter and the `advanced-generated`
directory produced by MicroPythonExport/test_export.py. No source override,
physical display or board driver is used.
"""
import gc
import json
import sys
import lvgl as lv

exported = sys.argv[1].rstrip("/")
sys.path.insert(0, exported)
initialize = getattr(lv, "init", None)
if initialize:
    initialize()
display = lv.display_create(320, 240)
display.set_color_format(lv.COLOR_FORMAT.RGB565)
pixels = bytearray(320 * 8 * 2)
display.set_buffers(pixels, None, len(pixels), lv.DISPLAY_RENDER_MODE.PARTIAL)
flushes = [0]


def flush(display, area, pixels):
    flushes[0] += 1
    display.flush_ready()


display.set_flush_cb(flush)
previous = lv.screen_active()
from uicreator_lvgl import UI


def render():
    churn = [bytearray(128) for unused in range(16)]
    del churn
    gc.collect()
    lv.tick_inc(40)
    lv.timer_handler()
    lv.refr_now(display)


for lifetime in range(3):
    app = UI(exported + "/ui.json").load()
    radio, checkbox, nested, date, menu = [app.get_object(0, oid) for oid in (1, 2, 3, 4, 5)]
    time_picker = app.get_object(0, 6)
    advanced_slider = app.get_object(0, 7)
    float_slider = app.get_object(0, 8)
    float_track = app.get_advanced_part(float_slider, "Slider")
    float_label = app.get_advanced_part(float_slider, "Value")
    render()
    assert float_label.get_text() == "0.00"
    assert app.get_advanced_part(float_slider, "Minimum").get_text() == "-1.50"
    float_track.set_value(25, False)
    float_track.send_event(lv.EVENT.VALUE_CHANGED, None)
    assert app.get_advanced_value(float_slider) == 0.3
    assert float_label.get_text() == "0.30"
    app.set_advanced_value(float_slider, 0.1)
    assert float_label.get_text() == "0.10"
    app.set_advanced_value(float_slider, 1.05)
    float_key = lv.C_Pointer()
    float_key.uint_val = lv.KEY.LEFT
    float_track.send_event(lv.EVENT.KEY, float_key)
    assert app.get_advanced_value(float_slider) == 1.0
    assert float_label.get_text() == "1.00"
    app.configure_advanced_slider(float_slider, -1, 1, 0.000001, 0.0, number_type="float", decimal_places=6)
    float_key.uint_val = lv.KEY.RIGHT
    for unused in range(100): float_track.send_event(lv.EVENT.KEY, float_key)
    assert app.get_advanced_value(float_slider) == 0.0001
    assert float_label.get_text() == "0.000100"
    render()
    track = app.get_advanced_part(advanced_slider, "Slider")
    value_label = app.get_advanced_part(advanced_slider, "Value")
    assert app.get_advanced_value(advanced_slider) == 45
    assert value_label.get_text() == "45"
    track.set_value(59, False)
    track.send_event(lv.EVENT.VALUE_CHANGED, None)
    assert app.get_advanced_value(advanced_slider) == 55
    assert value_label.get_text() == "55"
    app.set_advanced_value(advanced_slider, 102)
    key = lv.C_Pointer()
    key.uint_val = lv.KEY.LEFT
    track.send_event(lv.EVENT.KEY, key)
    assert app.get_advanced_value(advanced_slider) == 95
    key.uint_val = lv.KEY.RIGHT
    track.send_event(lv.EVENT.KEY, key)
    assert app.get_advanced_value(advanced_slider) == 102
    advanced_slider.set_width(280)
    advanced_slider.update_layout()
    caption_area, track_area = lv.area_t(), lv.area_t()
    value_label.get_coords(caption_area)
    track.get_coords(track_area)
    assert abs(caption_area.x1 + caption_area.x2 - track_area.x1 - track_area.x2) <= 2
    assert caption_area.y2 < track_area.y1
    render()
    app.configure_advanced_slider(advanced_slider, -2147483648, -1, 1, -2147483648)
    render()
    app.configure_advanced_slider(advanced_slider, -5, 102, 10, 45, True, False)
    track.set_value(95, False)
    track.send_event(lv.EVENT.VALUE_CHANGED, None)
    assert track.get_value() == 45
    assert app.get_time_picker_display_text(time_picker) == "9:30 AM"
    assert app.get_advanced_part(time_picker, "Minute") is None
    for confirmed in (False, True):
        assert app.open_time_picker(time_picker)
        minute = app.get_advanced_part(time_picker, "Minute")
        minute.set_selected(8, False)
        minute.send_event(lv.EVENT.VALUE_CHANGED, None)
        assert app.get_time_picker_time(time_picker) == "09:30"
        assert app.get_time_picker_display_text(time_picker) == "9:30 AM"
        render()
        app.get_advanced_part(time_picker, "Done" if confirmed else "Cancel").send_event(lv.EVENT.CLICKED, None)
        assert app.get_time_picker_time(time_picker) == ("09:40" if confirmed else "09:30")
        assert app.get_advanced_part(time_picker, "Popup") is None
        assert app.get_advanced_part(time_picker, "Minute") is None
    assert app.get_advanced_value(radio) == 1
    app.get_advanced_part(radio, "Option0").send_event(lv.EVENT.CLICKED, None)
    assert app.get_advanced_value(radio) == 0
    assert app.get_advanced_part(radio, "Option0").has_state(lv.STATE.CHECKED)
    assert not app.get_advanced_part(radio, "Option1").has_state(lv.STATE.CHECKED)
    checkbox.send_event(lv.EVENT.CLICKED, None)
    assert app.get_advanced_value(checkbox) is False
    app.set_advanced_value(nested, True)
    assert app.get_advanced_part(nested, "Checkbox").has_state(lv.STATE.CHECKED)
    assert app.get_advanced_part(date, "Popup") is None
    assert app.get_advanced_part(date, "Label").get_text() == "29/02/2028"
    try:
        app.set_advanced_value(date, "2028-02-30")
        raise AssertionError("Invalid leap date accepted")
    except ValueError:
        pass
    app.open_date_picker(date)
    popup, matrix = app.get_advanced_part(date, "Popup"), app.get_advanced_part(date, "Days")
    assert not popup.has_flag(lv.obj.FLAG.HIDDEN)
    assert matrix.get_button_text(0) == "Mo"
    state = app._advanced._find(date)[1]
    index = state["dates"].index("2028-02-16")
    matrix.set_selected_button(index)
    matrix.send_event(lv.EVENT.VALUE_CHANGED, None)
    assert app.get_advanced_value(date) == "2028-02-16"
    assert popup.has_flag(lv.obj.FLAG.HIDDEN)
    app.open_date_picker(date)
    roots = len(app._resources)
    for month in range(12):
        app.get_advanced_part(date, "Next").send_event(lv.EVENT.CLICKED, None)
        render()
    assert len(app._resources) == roots
    popup.send_event(lv.EVENT.CLICKED, None)
    assert popup.has_flag(lv.obj.FLAG.HIDDEN)
    app.get_advanced_part(menu, "Item2").send_event(lv.EVENT.CLICKED, None)
    assert not app.get_advanced_part(menu, "Item3").has_flag(lv.obj.FLAG.HIDDEN)
    app.get_advanced_part(menu, "Item3").send_event(lv.EVENT.CLICKED, None)
    assert app.get_advanced_value(menu) == 3
    app.get_advanced_part(menu, "Back").send_event(lv.EVENT.CLICKED, None)
    assert app.get_advanced_part(menu, "Item3").has_flag(lv.obj.FLAG.HIDDEN)
    render()
    app.deinit()
    assert lv.screen_active() == previous
    render()

assert flushes[0] > 0
print(json.dumps({"status": "passed", "hardware": False, "displayFlushes": flushes[0],
    "cases": ["eight exported advanced controls created and rendered in native LVGL",
              "Float Slider scaled decimal ticks, fixed readout, fractional endpoint and 100 drift-free keyboard steps",
              "Advanced Slider centered live value, tick snapping and keyboard steps, partial endpoint, bounded drawing and disable",
              "compact time field, lazy wheel popup, draft cancellation and confirmation",
              "exclusive radio, native checkbox and whole-label toggle",
              "lazy date popup, Monday-first leap calendar, selection and dismissal",
              "twelve month-map replacements survive GC without accumulating roots",
              "nested menu selection and Back navigation",
              "three complete UI lifetimes and popup cleanup"]}))
