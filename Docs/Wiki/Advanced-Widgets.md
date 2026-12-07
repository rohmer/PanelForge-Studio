# Advanced Widgets

Advanced Widgets combine LVGL primitives into controls for forms, dashboards, and device interfaces. They run natively. They do not require jQuery, a web view, or a browser.

Add them from **Tool Tray → Advanced Widgets**, configure them in Properties, and use **Run (F6)** to operate them. For the full palette, including Chart, Calendar, Table, and navigation containers, see [Widgets](Widgets).

## Composite form controls

| Control | Value | Main settings | Interaction |
| --- | --- | --- | --- |
| Radio Group | Selected option index; `-1` means none | Title, options, individual disabled states, selected option, horizontal/vertical layout | Choosing one enabled option clears the previous choice |
| Checkbox | Boolean checked state | Text, checked, disabled | Click the checkbox button to toggle |
| Checkbox nested in Label | Boolean checked state | Text, description, checked, disabled | Clicking the surrounding label/card also toggles the checkbox |
| Date Picker | Date string | Date, display format, earliest/latest dates, first weekday, placeholder, disabled | Click the compact field, then choose a day in its calendar |
| Menu | Selected leaf item ID; `0` means none | Title, item IDs, parent IDs, text, disabled states, selected item | Enter submenus; use Back to navigate up; select a leaf |
| Clock | Display of local system time | 12/24-hour mode, time only/time and date, optional compact font | Updates every 30 seconds |
| [Time picker](Time-Picker) | Canonical `HH:mm` string | Time, 12/24-hour display, minute interval, disabled | Compact field opens hour/minute wheels; Done confirms |
| [Advanced Slider](Advanced-Slider) | Logical Integer or Float | Value type, precision, range, tick, value, visual tick marks, disabled | Drag or use directional keys to choose a legal tick |

The controls' generated labels, indicators, rows and popups are implementation parts. The root remains a single composite document object. Use the provided structured settings and part styling; do not rely on a generated child's numeric index in application code.

### Radio Group

Expand **Options** to add or remove choices and edit captions. Each option can be disabled separately. **Selected option** is a dropdown. Disabling or removing the selected choice can leave the group unselected.

The serialized selection is zero-based. For a list of `Off`, `Eco`, and `Boost`, Eco has index `1`. Use a matching numeric variable when sharing the selected index with application state.

### Checkbox controls

Use the basic **Check box** when you want a conventional compact checkbox. Choose advanced **Checkbox** for a button-style treatment or **Checkbox nested in Label** for a larger touch target and explanatory text.

The checked value is Boolean. The disabled state keeps the control visible while preventing user changes.

### Date Picker

Dates are stored as `YYYY-MM-DD`, regardless of their display format. Available display formats are `yyyy-mm-dd`, `dd/mm/yyyy`, and `mm/dd/yyyy`. Leave either date bound empty to omit that bound.

For a booking screen, set an earliest date and latest date, then choose an initial date inside that range. Invalid calendar dates, inverted bounds, or an initial date outside the bounds are rejected. The picker uses a date value; it does not represent a timestamp or convert timezones.

Do not confuse Date Picker with Calendar. Calendar is visible on the screen at all times; Date Picker shows a compact field and allocates its calendar when opened.

### Menu

Each item has a unique positive **ID**. **Parent** `0` puts it at the root; another item's ID puts it in that item's submenu.

| ID | Parent | Caption | Result |
| --- | --- | --- | --- |
| 1 | 0 | Settings | Opens a submenu |
| 2 | 1 | Display | Selectable leaf |
| 3 | 1 | Network | Selectable leaf |
| 4 | 0 | About | Selectable root leaf |

The selected value is the leaf ID, not its row number. Parent dropdowns exclude descendants so the editor cannot create a cycle. Removing a branch also removes its descendants. Attach Events to implement application behavior after a leaf selection.

Menu is built from buttons, labels and layout containers; it does not depend on LVGL's deprecated native Menu widget.

### Clock

Clock reads the device's local system clock and refreshes every 30 seconds. Choose **24-hour time** and **Display → Time only / Time and date**. Dates use `YYYY-MM-DD`.

![Clock widget displaying 24-hour time and a date, with its selection bounds and Screen Memory estimate visible in the editor](images/clock-widget.png)

*Clock in time-and-date mode. The displayed date and time come from the host or device clock rather than a saved text value.*

The default is the current inherited font. Enable **Use compact clock font** only when you want the small dedicated font containing clock characters. A normal custom font can also be selected using the shared font properties. Font usage contributes to screen memory; see [Fonts and Images](Fonts-and-Images).

Firmware must establish the correct clock and local timezone. Clock does not supply an RTC driver, network time synchronization, or timezone configuration.

## Barcodes and QR codes

These controls retain their text payload and encoding settings in the project. LVGL creates the bitmap for display.

| Setting | Barcode | QR code |
| --- | --- | --- |
| Payload | Code 128 ASCII text without NUL bytes; 1–1024 bytes | Encoded text, up to the supported byte capacity |
| Format | Raw or GS1 Code 128 | QR |
| Size controls | Dimensions, scale, horizontal/vertical direction, tiling | Square size and optional quiet zone |
| Appearance | Dark and light colors | Dark and light colors |

Barcode scale is 1–16 pixels. QR bitmap size is 29–2048 pixels, with a maximum payload limit of 2953 bytes; the actual payload must still fit the selected code size. A small widget can fail to encode even if the text is below the maximum limit.

Preserve contrast, sufficient module width and quiet space when designing a scannable code. Test scanning on the physical display. Increase the available size or shorten the payload if encoding is rejected.

## Values, events, and bindings

Use [Variables and Bindings](Variables-and-Bindings) to share a value with one or more widgets. For an explicit event action, **Set variable → Widget value** reads the current supported data property.

Use semantic properties such as selected index, checked state, date, time, or slider value. Presentation strings may be formatted differently from the underlying value. For example, a Time picker showing `9:30 AM` still stores `09:30`.

User changes produce the control's value-change behavior. Programmatic setters for Time picker and Advanced Slider are silent; use a variable setter or an explicit application update path when the change should propagate through the application's state model. See [Events and Actions](Events-and-Actions).

## Export and runtime requirements

Native C export and Protobuf/XML display runtimes for these composite controls target the bundled LVGL 9.6 backend. MicroPython export provides corresponding compositions for the official LVGL binding. Do not assume that an older LVGL backend supports these editor extensions.

Runtime profiles select the primitives required by the project. For example, Date Picker needs Calendar; Time picker needs Roller and Label; Advanced Slider needs Slider, its Bar dependency, and Label. Only enabled features and referenced assets belong in a minimal target build.

Project JSON, Protobuf and Creator XML preserve the authored control settings. Preview selections and open-popup state are not saved as new defaults. See [Exporting Projects](Exporting-Projects) and [Runtime Libraries](Runtime-Libraries).

## Bootstrap components and templates

Bootstrap components are editable trees of ordinary document widgets. Their internal objects remain visible in the Hierarchy, unlike the managed implementation parts of the composite form controls described above.

Toast, Card and Statistic card provide a **Content** section for their principal text. You can also select and edit those labels directly. Toast messages, card bodies and statistic details expand vertically for wrapped/multiline text when edited through Content; select the text object to impose a fixed height.

See [Widgets](Widgets) for all components and starter templates, and [Themes and Components](Themes-and-Components) for styling workflows.
