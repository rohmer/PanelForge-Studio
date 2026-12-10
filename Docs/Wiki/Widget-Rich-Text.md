# Rich Text

Rich Text displays multiple styled spans in one flowing text block. Each span can have its own color, underline, and font or supported font size.

![Native Rich Text rendered with LVGL](images/widgets/rich-text.png)

## Add and configure

Add **Tool Tray > Advanced Widgets > Rich Text**. Add and edit spans in Properties, choose their fonts, and set alignment and wrapping for the whole block.

| Property | Purpose |
| --- | --- |
| Spans | Up to 64 sequential text segments. |
| Span text | UTF-8 text. The combined source text is limited to 16,384 bytes. |
| Span color | Color for that segment. |
| Underline | Draw an underline for that span. |
| Size | 0 inherits; built-in alternatives are 14, 18, 24, and 32 px. |
| Font | Optional project font for that span; an explicit font takes precedence over Size. |
| Alignment | Left, center, or right. |
| Wrap | Wrap text to fit the available width. |

Without a span font or size override, text follows the widget's inherited or selected font. Use a project font for additional sizes, weights, or character coverage. Select an actual bold font face when bold text is needed; there is no simulated bold switch.

## Values and events

Bind `/richText/text` to a String to replace the displayed content dynamically. It reads the concatenated span text. Setting this property replaces all spans with one span that retains the first span's style. Keep the authored span configuration when the formatting must remain different for each segment.

Rich Text is a display control, not an editable document field. Attach common click or other LVGL events through [Events and actions](Events-and-Actions) when needed. Programmatic text setters are silent. Use the generated `ui_set_v_*` setter for text bound to application state.

## C example

Use the generated `ui.h` after `ui_init()` and substitute the saved object ID.

```c
#include "ui.h"

bool show_status_text(int object_id, const char *message)
{
    lv_obj_t *rich_text = ui_get_object(0, object_id);
    return rich_text && ui_rich_text_set_text(rich_text, message);
}
```

`ui_rich_text_get_text()` returns widget-owned concatenated text. Copy it if it must outlive the widget or another update. Keep application code outside the generated folder.

## Runtime and memory

The control uses LVGL's native Spangroup implementation. Span records, owned source text, and the concatenated text cache are bounded. Screen Memory includes active span structures and the fonts used by those spans. Referenced project fonts are exported through the normal font pipeline; unused fonts are omitted.

Text is copied by the runtime, so configuration source buffers do not need to remain alive. More spans and more font sizes increase memory; prefer inherited fonts when a separate face is unnecessary.

Project JSON, Protobuf, and Creator XML preserve the span styles and font references. Native C export and the Protobuf/XML display libraries require the bundled LVGL 9.6 backend. MicroPython export rejects this extension; use a native C extension or native export.

See [Fonts and images](Fonts-and-Images), [Variables and bindings](Variables-and-Bindings), [Performance and memory](Performance-and-Memory), and [Widget properties](Widget-Properties).
