# Time picker

Add **Time picker** from **Advanced Widgets**. The compact field displays the
selected time. Click it in F6 or on the device to open a popup with scrolling
hour and minute wheels. In 12-hour mode the popup includes AM/PM; 24-hour mode
hides it while preserving the selected time. The field and popup use the current
font and theme. The popup and wheels are allocated only when opened and are
released on dismissal; they remain implementation details outside the project
hierarchy.

Wheel changes are a draft until **Done**. Done saves the selected time, updates
the field and raises one `value_changed` event if the value changed. **Cancel**,
Escape or clicking outside closes the popup without changing the time or its
bindings. In F6, Escape dismisses the popup before stopping the preview.

The properties panel provides:

- **Time (HH:mm)**: the initial time, always entered and saved in 24-hour form.
- **24-hour time**: choose 00–23 hours or 1–12 plus AM/PM.
- **Minute interval**: 1, 5, 10, 15, 20 or 30 minutes. Changing the interval in
  the editor rounds the selected minute down to a valid choice in the same
  undoable edit.
- **Disabled**: keep the picker visible while blocking wheel interaction.

For example, `00:00` displays as `12:00 AM`; `12:00` displays as `12:00 PM`.
The value represents a time of day, without a date or timezone. It does not
read or update the system clock.

```json
"timePicker": {
  "time": "09:30",
  "use24Hour": false,
  "minuteStep": 15,
  "disabled": false
}
```

Project JSON, protobuf and XML retain these options. Use F6 to try the popup
without changing the authored initial value. The `/timePicker/time` string
property can be bound to a project variable or persistent setting. Only confirmed
changes update those bindings. Programmatic setters are silent and close an
open draft before applying a new committed time or configuration.

Generated C uses the shared native roller implementation and exposes
`ui_time_picker_set_time()` and `ui_time_picker_get_time()`. Values must be valid
`HH:mm` strings and their minutes must match the configured interval. Invalid
values are rejected before mutation. As with the other advanced controls,
native C export targets the bundled LVGL 9.6 runtime. The picker requires
rollers and labels, inherits fonts, and adds no clock timer or font asset.
The C getter returns a borrowed string that remains valid until the picker
changes or is deleted.
`ui_time_picker_open()`, `ui_time_picker_close()` and `ui_time_picker_confirm()`
control the popup. Closing cancels the draft. Popup state is never saved in
project files, and its overlay belongs to the widget's display so the same
behavior works in F6 and on the device.
