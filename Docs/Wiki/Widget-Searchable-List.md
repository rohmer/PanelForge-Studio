# Searchable List

Searchable List combines a search field and a scrollable list with stable option IDs. It supports single or multiple selection, descriptions, optional text icons, and disabled options.

![Native Searchable List rendered with LVGL](images/widgets/searchable-list.png)

## Add and configure

Add **Tool Tray > Advanced Widgets > Searchable List**. Edit the options and selection in Properties, then use **Run (F6)** to search and select.

| Property | Purpose |
| --- | --- |
| Title | Caption above the search field. |
| Query | Initial search text, up to 128 bytes. |
| Multiple | Allow more than one selected option. |
| Visible rows | Visible row budget, from 3 to 12. |
| Options | Up to 4,096 entries with unique positive IDs. |
| Option text / Description | Caption and supporting text, up to 256 bytes each. |
| Icon | Optional short text prefix, up to 32 bytes. |
| Disabled | Keep an option visible but unavailable for selection. |
| Selected | Selected option IDs. |

Search checks captions and descriptions with ASCII case-insensitive matching. It does not provide language-aware Unicode case folding. Option IDs remain stable when filtering changes the row order. A selected option remains selected when hidden by a query.

The search field can use the project-level [Advanced Keyboard](Advanced-Keyboard). Enable and configure that keyboard when the device has no physical text input.

## Values, events, and persistence

| Binding | Type | Meaning |
| --- | --- | --- |
| `/searchableList/selectedId` | Integer | Single-selection mode: selected ID, or 0 for none. |
| `/searchableList/query` | String | Current search query. |
| `/searchableList/selected` | String | Multiple-selection mode: canonical compact JSON array of selected IDs, ordered as options, such as `[3,7]`. |

User search and selection edits emit `LV_EVENT_VALUE_CHANGED` on the root. Completing or leaving the search field also emits `LV_EVENT_READY`. Connect the selection string to a persistent String setting when multiple selection must be restored.

Programmatic setters are silent. Use generated `ui_set_v_*` variable setters when updating bound application state.

## C example

Use the generated `ui.h` after `ui_init()` and substitute your saved object ID and an existing, enabled option ID.

```c
#include "ui.h"

bool select_search_result(int object_id, uint32_t option_id)
{
    lv_obj_t *list = ui_get_object(0, object_id);
    if (!list || !ui_searchable_list_set_query(list, "")) return false;
    return ui_searchable_list_set_selected_id(list, option_id);
}
```

Use `ui_searchable_list_set_selection(list, "[3,7]")` for multiple selection. `ui_searchable_list_get_selection(list, buffer, capacity)` writes the canonical selection string; first call with `NULL, 0` to obtain its required capacity.

## Runtime and memory

The option data is bounded, and at most 13 reusable row controls represent the visible window. A list with many options consumes memory for its text and option records rather than one LVGL object tree per option. Memory use still depends on the number and length of options.

Project JSON, Protobuf, and Creator XML preserve configuration and options. Native C export and the Protobuf/XML display libraries require the bundled LVGL 9.6 backend. MicroPython export rejects this extension; use a native C extension or native export.

See [Variables and bindings](Variables-and-Bindings), [Persistent settings](Persistent-Settings), [Performance and memory](Performance-and-Memory), and [Widget properties](Widget-Properties).
