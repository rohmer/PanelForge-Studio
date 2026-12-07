# Message box

Message box groups a title, explanatory text, and response buttons. Use it for confirmation, a short error explanation, or a decision that needs context.

![Native Message box example rendered with LVGL](images/widgets/message-box.png)

*A native rendering of Message box. The reference image demonstrates the control; its content and styling are editable in your project.*

## Add and configure

1. Select the intended parent in the Hierarchy.
2. Open **Tool Tray > Dialogs** and add **Message box**.
3. Set the object name, dimensions, and the settings below in Properties.
4. Use **Run (F6)** to test interaction; Design mode selects and edits the object.

| Property | Purpose |
| --- | --- |
| Title / content | Heading and message body. |
| Footer buttons | Named response actions. |
| Close control | Optional dismiss button. |
| Layout / styles | Dialog dimensions, typography and part appearance. |

Shared geometry, fonts, styles, states, and event controls are described in [Widget properties](Widget-Properties). Keep a suitable touch target and test the intended display resolution.

## Events and data

Attach actions to the relevant authored response buttons. Clicking Apply or Cancel is only a label until the application supplies behavior. Do not infer acceptance from any click anywhere on the message box.

Use [Events and actions](Events-and-Actions) for authored behavior and [Variables and bindings](Variables-and-Bindings) for shared application state. Native setters do not automatically become project-variable updates.

## C example

This standalone **LVGL 9.6** example creates a new control. Initialize LVGL and its display first, then call it with a valid parent. It illustrates the native API; normal editor exports already create the authored widget.

```c
#include <lvgl/lvgl.h>

lv_obj_t *docs_create_message_box(lv_obj_t *parent)
{
    lv_obj_t *message = lv_msgbox_create(parent);
    lv_obj_set_width(message, 280);
    lv_msgbox_add_title(message, "Apply settings?");
    lv_msgbox_add_text(message, "Your changes will take effect immediately.");
    lv_msgbox_add_footer_button(message, "Apply");
    lv_msgbox_add_footer_button(message, "Cancel");
    lv_msgbox_add_close_button(message);
    return message;
}
```

Run UI calls on the LVGL owner thread. Keep application code outside the generated folder so re-exporting can replace generated files safely.

## Integration notes

The standalone example creates native footer buttons but does not connect them to device operations. Use the authored Hierarchy to attach the intended action. A modal object also needs a deliberate dismissal and focus policy.

Enable the named widget and its dependencies in `lv_conf.h`. Earlier LVGL targets can use different APIs; export preflight is authoritative for a PanelForge project.

See [Exporting projects](Exporting-Projects) and [Runtime libraries](Runtime-Libraries) for delivery formats, resource lifetimes, and runtime integration.

## Related

- [Widget catalog](Widgets)
- [Events and Actions](Events-and-Actions)
- [Fonts and images](Fonts-and-Images)
