# Variables and bindings

A project variable holds application data independently of a widget. Connect it to one or more widget properties to display the same value across screens, accept user input, or bind a generated UI to an existing C/C++ variable.

The following example shows generated C data flow. Application writes use a setter or explicit synchronization; binding does not poll arbitrary C/C++ memory automatically.

```mermaid
flowchart LR
    A["Application C/C++ storage"] <-->|"Bind / set / sync"| V["Typed project variable"]
    S["Slider or editable input"] <-->|"Read and write"| V
    V -->|"Display variable"| L["Value label"]
    B["Button event"] -->|"Set variable action"| V
```

## Create a variable

1. Open the **Variables** tab in the **Tools** panel.
2. Choose **+** and enter a unique **Name**.
3. Select the data **Type**, **Default** value, and **History** limit.
4. Select the exact **C type** required by the application.
5. Choose **Add widget**, then select the screen, widget, property, and connection direction. **Use selected** starts with the canvas/Hierarchy selection.
6. Add other connections to share the value, then test in **Run (F6)**.

**Reveal** selects a connected widget. **Edit** changes a connection. **Remove** removes that connection while retaining the variable and widget.

![Variables tab showing the Float setpoint variable with its name, history limit, and default value](images/variable-settings.png)

*The `setpoint` variable uses Float, a history limit of 16, and default `25.5`. Expand the Tools panel or scroll its contents to reach the remaining C storage and connection controls.*

## Types and storage

| Project type | Value | Generated C storage choices |
| --- | --- | --- |
| String | Text | Writable `char` buffer with capacity supplied when binding. |
| Integer | Whole signed project value | `int8_t`, `int16_t`, `int32_t`, `int64_t`, `uint8_t`, `uint16_t`, or `uint32_t`. |
| Boolean | True/false | `bool`. |
| Float | Finite decimal number | `float` or `double`. |
| DateTime | Unix time in seconds | `int64_t`. |

Choose C storage to match the actual application variable, rather than assuming that two similarly sized types are interchangeable. Values beyond the selected type's range are rejected. Float values must be finite; NaN and infinity are not valid project values.

**History** controls retained samples. `1` keeps the latest sample. `0` retains all samples and can grow without a fixed bound. Use a bounded limit on memory-constrained devices.

## Connection direction

| Direction | Data flow | Example |
| --- | --- | --- |
| Display variable | Variable → widget | A temperature label reflects sensor data. |
| Input to variable | Widget → variable and its output connections | A control submits edits without being overwritten by incoming display updates. |
| Read and write | Variable ↔ widget | A setpoint slider and its value display stay synchronized. |

Only compatible properties and directions are offered. Labels, geometry, opacity, and LED brightness are display properties. Editable text, selections, checked state, and interactive numeric values can send changes back.

![Add widget connection dialog selecting the Main screen, Main slider value, and Read and write direction](images/variable-widget-connection.png)

*Example: connect the Integer variable `counter` to the Main slider's Value using Read and write. The selected screen, widget, property, and direction define this individual connection.*

Typical data connections include:

| Widget | Property | Variable guidance |
| --- | --- | --- |
| Text Area | Text (`/textarea/text`) | String for editable text. Numeric values can also be displayed as text. |
| Value spinner | Text or Value (`/textBox/text`, `/textBox/value`) | String text or numeric value. |
| Label | Text (`/text`) | Text display, including formatted numeric values. |
| Slider, Arc, Bar, Spinbox | Value | Numeric variable; each control's range still applies. |
| Advanced Slider | Value (`/advancedSlider/value`) | Float mode requires a Float variable. Integer mode retains numeric binding choices. |
| Dropdown, Roller | Selection | Numeric index. |
| Switch or checkable Button | Checked | Boolean/numeric state as offered by the property picker. |
| Advanced Checkbox controls | Checked | Boolean. |
| Radio Group, Menu | Selected option/item | Integer. |
| Date Picker | Date (`/datePicker/date`) | String in `YYYY-MM-DD` form. |
| Time Picker | Time (`/timePicker/time`) | String in `HH:mm` form, independent of display mode. |

The property picker is authoritative for the selected widget/type. Native LVGL integer controls retain their own integer ranges even when a numeric project type is wider.

### Example: one value, several widgets

Create a Float variable named `setpoint`, with a default of `21.5` and C type `float`. Connect a Float Advanced Slider's Value using **Read and write**, then connect a Label's Text using **Display variable**. Editing the slider updates the shared variable and label. An application-side update can use the same variable to update both.

Choose slider minimum, maximum, tick, and precision that can represent the values the application supplies. Off-grid or out-of-range Advanced Slider updates fail validation instead of silently changing the requested value.

## Bind existing C/C++ storage

Export an **LVGL source project** and use its generated `ui.h`. **Copy wiring code** in the Variables tab shows the exact public function names for your project.

**C/C++ symbol** supplies an existing variable name to that wiring example. It does not add an `extern` declaration or inject application storage into `ui.c`. Leaving it blank produces a sample storage declaration.

For an Integer project variable named `temperature`, with C type `int32_t`:

```c
#include "ui.h"

static int32_t device_temperature = 22;

bool start_ui(void)
{
    if (!ui_init()) return false;
    return ui_bind_v_temperature(&device_temperature);
}

bool update_temperature_on_lvgl_thread(int32_t value)
{
    device_temperature = value;
    return ui_sync_variables();
}
```

This example assumes the generated name is `ui_bind_v_temperature`. Use **Copy wiring code** or the export's README for the actual identifier, including any collision suffixes.

Binding first imports the application's existing value. Widget input and generated setters write back to bound storage and update the other output connections. Later direct application writes become visible when you call `ui_sync_variables()` or the corresponding `ui_sync_v_NAME()` function. Unchanged values do not add history samples or redraw widgets.

Generated setters such as `ui_set_v_temperature(value)` also work without external storage. Use `ui_unbind_v_NAME()` before the bound storage expires. The public header is usable from C and C++; C++ callers can pass a namespace variable or object member with the exact selected type.

### Text buffers

```c
static char device_name[64] = "Controller";

/* After ui_init(), for a String variable named device_name: */
bool bound = ui_bind_v_device_name(device_name, sizeof device_name);
```

The buffer must be writable and NUL-terminated. Values that exceed its capacity are rejected instead of truncated. Keep every bound variable/buffer alive until unbound or `ui_deinit()` is called; bind again after UI reinitialization.

Run generated UI functions on the LVGL thread. Transfer sensor/task data to that thread using your application's synchronization mechanism.

## Bindings versus event actions

A binding maintains a continuous connection. **Events > Set variable > Widget value** takes a snapshot when an event occurs. Use a Save button action for forms that should accept edits only on confirmation. Use a binding when editing a control should immediately change the shared value.

Both paths use typed variable validation and history. Neither bypasses widget range, decimal grid, or buffer-capacity limits. A Float Advanced Slider cannot feed an Integer variable through a widget-value action; use a Float destination.

## Project editing behavior

Renaming a variable updates its actions and conditions across screens. Deleting a variable removes dependent actions; Undo restores them. Deleting a widget removes its live connections while keeping the variable. Reordering screens preserves connections. Duplicating a screen adds its explicit connections to the same shared variables.

Definitions and connections are preserved in project serialization and exports. Firmware storage persistence is a separate feature; an ordinary variable does not automatically survive a device reboot. Use [Persistent settings](Persistent-Settings) to connect it to ESP-OS storage.

See also: [Events and actions](Events-and-Actions), [Advanced Slider](Advanced-Slider), [Exporting projects](Exporting-Projects), and [Runtime libraries](Runtime-Libraries).
