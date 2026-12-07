# Events and actions

Events turn a screen design into an interactive interface. A binding connects a widget event, such as a button click, to a built-in action or an application callback. Each authored widget has an **Events** section, including labels, images, containers, and advanced controls.

## Create an event binding

1. Select the source widget in the canvas or Hierarchy.
2. In Properties, expand **Events** and choose **Edit events and code...**. You can also use **Edit > Edit widget events...**.
3. Choose **Add action** for a built-in behavior, or **Add event code** for a native callback.
4. Select **When**, choose the behavior, and complete the fields shown for it.
5. Choose **Apply changes**, then use **Run (F6)** to test built-in behavior.

Use descriptive widget names before wiring a screen. A source named `Save settings` and a target named `Device name` are easier to distinguish than several unnamed buttons and fields.

The **Widget** selector changes the source without closing the editor. **Find an event** searches by event name or category. Available choices depend on the widget and the project's LVGL target. A previously saved event remains visible after a target change so that you can review compatibility.

## Built-in actions

| Behavior | Configure | Typical use |
| --- | --- | --- |
| Navigate to screen | Destination screen | Open a settings screen. |
| Set variable | Project variable and **Fixed value** or **Widget value** | Save a field's current value or set a mode flag. |
| Increment variable | Integer/Float variable and numeric increment | Increase a setpoint. |
| Show widget | Target widget or **This widget** | Reveal a details panel. |
| Hide widget | Target widget or **This widget** | Dismiss an overlay. |
| Toggle widget | Target widget or **This widget** | Open/close an optional panel. |
| Validate text box | Text field, required flag, optional numeric bounds | Check a form before accepting it. |

These actions run on the LVGL thread. They do not require an embedded scripting interpreter.

### Set a variable from a widget

Choose **Set variable > Widget value**, select the source widget, and choose a compatible data property. The action reads the value when the event occurs. It does not create a continuous binding.

For example, a Save button can copy the text from `Device name` into a String variable. A slider can copy its current value into a numeric variable. **This widget** reads the widget that owns the event.

Use [Variables and bindings](Variables-and-Bindings) when the value should stay connected as the user edits it. Use a widget-value action when the application should accept it at a specific moment.

![Widget events editor configuring Save settings to copy the Device name field's current Text into a variable](images/events-widget-value.png)

*A saved Clicked action on `Save settings` reads `Device name` → Text into the `device_name` variable. Apply changes is disabled here because the shown binding is already saved.*

### Conditions and execution order

An optional condition compares a project variable using equals, does not equal, greater than, less than, or true/nonempty. Condition values accept JSON literals such as `3`, `true`, and `"ready"`, as well as plain text.

Bindings execute in their displayed order. **Move up** and **Move down** change that order. A useful form submission sequence is:

1. Validate the required field.
2. Copy the field's current text into a variable.
3. Navigate to the confirmation screen.

Validation failure gives the target a red border, scrolls it into view, and stops the remaining actions for that event. An optional empty field passes. A nonempty field with numeric bounds must contain a finite number. Validation reserves `LV_STATE_USER_4` on its target; application code should leave that state available.

Integer increments reject overflow. Variable actions use the same validation, history, and output connections as other variable updates. Reentrant action events caused by variable propagation are suppressed.

## Choose an event

| Category | Examples | Use |
| --- | --- | --- |
| Pointer | Clicked, Pressed, Released, Short clicked, Long pressed, While pressing, Press lost | Buttons and touch interaction. |
| Value | Value changed, Ready / Enter, Cancelled | Sliders, selections, toggles, and committed text. |
| Text | Before text insertion | Native code that inspects or replaces incoming text. |
| Focus and keyboard | Focus gained/lost, Editing finished, Key received, Encoder rotated | Input devices and editing flow. |
| Gesture and scroll | Gesture, Scroll started, Scrolling, Scroll finished | Swipe and scrolling behavior. |
| Lifecycle and layout | Refresh requested, Size or position changed, Style changed, Layout changed, child notifications | Native layout/application integration. |
| Advanced drawing | Hit test, Coverage check, Extra draw size, draw phases, Measure content | Custom native drawing and measurement. |

Some events require newer LVGL targets: hover events need 9.2+, single/double/triple click events need 9.3+, state changes need 9.5+, and checked/unchecked plus directional gestures need 9.6+. The event picker applies these version rules.

Before-text-insertion, deletion, measurement, and advanced drawing events accept code callbacks rather than built-in actions. Root/display construction events are outside the authored widget event catalog.

For pointer events on a label, image, or container, enable **Accept pointer input on this widget** beside its bindings. This does not override the widget's Disabled state. Input/focus events on a Value spinner are routed through its editable entry; drawing and layout events describe its outer frame.

## Run C/C++ code

Choose **Add event code > Run C/C++ code**, supply a portable function name, select the language, and enter the function body. Do not enter another function declaration inside the body field.

For a function named `on_start_clicked`, the generated signature is:

```c
void on_start_clicked(lv_event_t *event)
```

Example body:

```c
lv_obj_t *widget = (lv_obj_t *)lv_event_get_target(event);
lv_obj_set_style_bg_color(widget, lv_color_hex(0x2563eb), LV_PART_MAIN);
```

The body has the generated `ui.h` and LVGL declarations available. Select C++ for bodies that use C++17 language features. Keep drawing callbacks short and avoid modifying the widget tree during drawing. A Before delete callback must not recursively delete its own source.

### Call an application function

For hardware access, application headers, or larger handlers, choose **Call application function**. Implement the function in your application and include the exported header:

```c
#include "ui_events.h"

void on_start_clicked(lv_event_t *event)
{
    /* Dispatch to application services on the LVGL thread. */
    (void)event;
}
```

You can deliberately reuse a callback name across widgets or events. Reused inline callbacks must have the same source language and identical body; conflicting definitions are reported before export.

## Simulator and export behavior

| Environment | Built-in actions | Native C/C++ callbacks |
| --- | --- | --- |
| Run (F6) | Execute against an isolated preview of the design | Requests are traced with handler/source information; bodies are not compiled or interpreted. |
| Generated C/C++ project | Generated as ordinary callbacks | Compiled with the application. |
| Protobuf/XML display library | Installed after screens and variables load | The host registers `lvgl_runtime_set_event_callback()` and resolves handler names. Saved body text is authoring data, not executable code. |
| MicroPython export | Authored actions support Clicked, Value changed, and Ready / Enter | Active native bindings are rejected. Disable them and attach Python callbacks in application code. |

The generated C API exposes `ui_last_action_error()` for the latest built-in action failure. The display library reports errors through `lvgl_runtime_error()`. A callback dispatcher returns false for an unresolved handler so the runtime can report it.

F6 values and visibility changes are discarded when you return to Design. The Protobuf/XML runtime does not execute authored callbacks while constructing or performing managed teardown of the project.

## Manage edits safely

**Binding enabled** temporarily disables a binding. **Remove binding** removes it from the draft; **Apply changes** saves the removal. Switching widgets retains unapplied drafts. **Discard changes** discards them.

Enter inserts a newline in the code field; Tab inserts four spaces. Standard copy, cut, paste, and select-all operate on the focused field. Ctrl+Z/Ctrl+Y undo/redo draft edits. Applying creates a project undo step. Ctrl+S applies valid drafts before saving. Invalid drafts stay visible when Save, Run, exports, or document-changing commands need attention.

Deleting a target makes its reference unavailable instead of redirecting it to another object. Run **Debug > Validate screen...** before export to catch missing targets, variables, assets, and incompatible parameters.

See also: [Variables and bindings](Variables-and-Bindings), [Exporting projects](Exporting-Projects), [Runtime libraries](Runtime-Libraries), and [Troubleshooting](Troubleshooting).
