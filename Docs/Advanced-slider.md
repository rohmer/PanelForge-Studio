# Advanced Slider

Add **Advanced Slider** from **Advanced Widgets**. Its current value stays
centered above the track; the minimum and maximum appear below it. Captions use
the current font, with the usual **Choose font...** option for an override.

Choose **Value type > Integer** for whole numbers or **Float** for decimal
values. Existing sliders retain Integer mode. In Float mode, **Decimal places**
selects 0–6 digits of precision and the readout keeps that many decimal places.
Float starts with two decimal places when the range permits it, or the highest
safe precision below two for a wide existing integer range.
For example, a minimum of `-1.50`, maximum of `2.35`, and tick of `0.25` can
display `0.50` without accumulating floating point stepping errors.

Set **Minimum**, **Maximum**, **Tick value**, and **Value** in Properties.
The minimum must be smaller than the maximum and the tick value must be
positive and fit the selected precision. Values snap to `Minimum + n × Tick value`. The maximum
is always selectable, even when it falls between ticks. Changing the range or
tick value applies when you press Enter or leave the field, then adjusts the
saved value to the closest available tick. Invalid
settings leave the existing slider unchanged. Switching to Integer rounds the
range and value to whole numbers and uses a tick of at least 1. Reducing
precision rounds values consistently; a collapsed range is rejected.

**Show tick marks** controls the visual scale. Dense ranges show a bounded
selection of marks while retaining the full value step. **Disabled** prevents
editing. Resize the widget normally; the value remains centered above its
track. In Design, clicks select the widget. Use **Run (F6)** to drag it.

Connect `/advancedSlider/value` to a numeric project variable to synchronize
other widgets. Float sliders use a **Float** project variable so fractional
values cannot be silently truncated. **Set variable > Widget value** can read the slider's current
value when an event runs. Runtime setters reject out-of-range and off-tick
variable values before changing state or history. Settings and values survive
JSON, Protobuf, XML, Undo/Redo, and supported screen exports.
