# Bootstrap components

The Bootstrap palette contains 36 native LVGL recipes. They create editable trees of ordinary widgets; they do not use HTML, CSS, JavaScript, or a web view. Each reference below includes an image, editor workflow, behavioral limits, and a native C example.

## Component reference

| Component | Use |
| --- | --- |
| [Accordion](Component-Accordion) | Independently expandable sections |
| [Alert](Component-Alert) | Persistent message with dismiss control |
| [Badge](Component-Badge) | Short status/counter emphasis |
| [Breadcrumb](Component-Breadcrumb) | Editable location trail |
| [Primary button](Component-Primary-Button) | Emphasized native action |
| [Button group](Component-Button-Group) | Exclusive checkable sibling buttons |
| [Card](Component-Card) | Title, body, and action panel |
| [Carousel](Component-Carousel) | Swipeable/tab-selectable slides |
| [Close button](Component-Close-Button) | Close-symbol action button |
| [Collapse](Component-Collapse) | Single expandable content section |
| [Dropdown](Component-Dropdown) | Compact native option selection |
| [List group](Component-List-Group) | Vertical action list |
| [Modal](Component-Modal) | Reopenable in-document confirmation composition |
| [Navbar](Component-Navbar) | Brand, navigation, and search field |
| [Navs and tabs](Component-Navs-and-Tabs) | Independent native tab pages |
| [Offcanvas](Component-Offcanvas) | Toggleable in-document drawer |
| [Pagination](Component-Pagination) | Page-selection presentation |
| [Placeholder](Component-Placeholder) | Static skeleton bars |
| [Popover](Component-Popover) | Explicitly toggled hint panel |
| [Progress](Component-Progress) | Measured completion bar and caption |
| [Scrollspy](Component-Scrollspy) | Section-navigation simulation using a Tabview |
| [Spinner](Component-Spinner) | Indeterminate native animation |
| [Toast](Component-Toast) | Dismissible notification panel |
| [Tooltip](Component-Tooltip) | Touch/pointer-accessible hint |
| [Form controls](Component-Form-Controls) | Text fields and primary form action |
| [Input group](Component-Input-Group) | Labeled input with nearby action |
| [Floating label](Component-Floating-Label) | Persistent field caption |
| [Checks and radios](Component-Checks-and-Radios) | Checkbox, switch, and radio choices |
| [Range](Component-Range) | Native integer slider |
| [Validation](Component-Validation) | Editable error-state form example |
| [Data table](Component-Data-Table) | Native tabular records |
| [Sidebar](Component-Sidebar) | Persistent vertical navigation |
| [Statistic card](Component-Statistic-Card) | Metric title, value, and detail |
| [Line chart](Component-Line-Chart) | Sampled trend presentation |
| [Bar chart](Component-Bar-Chart) | Discrete value comparison |
| [Activity feed](Component-Activity-Feed) | Editable recent-activity text |

The **Templates** palette is separate. It supplies 13 complete starter layouts assembled from native widgets and these recipes. See [Widget catalog](Widgets#templates).

## Editing recipes

Select the intended Hierarchy parent, then insert a recipe from **Tool Tray > Bootstrap**. Expand the new tree to edit its Labels, Buttons, fields, charts, and containers. Each insertion is one Undo step.

Card, Toast, and Statistic card also provide a **Content** section for their principal text. Content editing updates the existing native text objects; it does not create a second data model. Text can wrap and grow vertically, so check the panel at its target display size.

Apply shared palettes through [Themes and components](Themes-and-Components), and use normal Properties for per-widget overrides. Native Flex layouts control child positioning. A recipe's visual polish does not supply application data, routing, authentication, validation, or device services.

## Native factory and build requirements

Native C examples call the project-local LVGL 9.6 extension declared in `<lvgl/widgets/lv_bootstrap.h>`. The factory signature is:

```c
lv_obj_t * lv_bootstrap_create(lv_obj_t * parent,
                              lv_bootstrap_preset_t preset,
                              bool dark,
                              lv_bootstrap_visit_cb_t visit,
                              void * context);
```

Pass a live parent after LVGL/display initialization. The `dark` argument chooses the recipe's light/dark palette. The returned root owns its native descendants; deleting it deletes them. Keep every borrowed child handle within that lifetime.

The bundled factory requires Label, Button, Checkbox, Switch, Dropdown, Text Area, Table, Chart, Tabview, Spinner, Slider, Bar, and Flex features. If that full set is unavailable, creation returns `NULL`. Minimal firmware should usually compile the editor's generated tree and its exact requirements instead of adding the full recipe factory.

Generated C export does not need `lv_bootstrap_create()` to reconstruct an authored recipe. The individual C examples show the alternative of creating a recipe directly in an application that links this bundled extension. These extension APIs are not guaranteed in an arbitrary upstream LVGL installation.

## Find native parts without fixed child indexes

The optional visitor receives each recipe-owned object and its static name, excluding native control internals. Store the handles you need, then update them on the LVGL thread. A visitor must not delete or reparent objects during creation.

For example, Progress contains a caption named `Text` and a Bar named `Completion`:

```c
#include <stddef.h>
#include <string.h>
#include <lvgl/widgets/lv_bootstrap.h>

typedef struct {
    lv_obj_t * caption;
    lv_obj_t * bar;
} docs_progress_parts_t;

static void docs_progress_visit(lv_obj_t * object, const char * name,
                                void * context)
{
    docs_progress_parts_t * parts = context;
    if (strcmp(name, "Text") == 0) parts->caption = object;
    if (strcmp(name, "Completion") == 0) parts->bar = object;
}

lv_obj_t * docs_create_bootstrap_live_progress(lv_obj_t * parent,
                                              docs_progress_parts_t * parts)
{
    if (!parts) return NULL;
    parts->caption = NULL;
    parts->bar = NULL;
    lv_obj_t * root = lv_bootstrap_create(parent, LV_BOOTSTRAP_PROGRESS,
                                         false, docs_progress_visit, parts);
    if (root) lv_obj_center(root);
    return root;
}

void docs_update_bootstrap_progress(docs_progress_parts_t * parts,
                                    unsigned percent)
{
    if (!parts || !parts->caption || !parts->bar) return;
    if (percent > 100) percent = 100;
    lv_bar_set_value(parts->bar, (int32_t)percent, LV_ANIM_OFF);
    lv_label_set_text_fmt(parts->caption, "Project completion  %u%%", percent);
}
```

Keep `parts` alive for creation and use its handles only while the returned root is alive. A different recipe can reuse `Text` for several Labels; inspect its known names and structure rather than assuming every name is unique.

For generated UI, use saved object IDs through `ui_get_object()` instead of using this factory visitor. Attach [events](Events-and-Actions) to the actual interactive child and [bindings](Variables-and-Bindings) to its semantic value.

## Portable local actions

Two actions travel with the authored tree: **dismiss** hides the trigger's parent, while **collapse** toggles child index 1 of the trigger's parent. Preserve that structure when relying on the supplied behavior. The standalone Close button has no automatic dismiss target.

Higher-level application behavior remains explicit. Toast has no automatic timeout or queue; Carousel does not cycle on a timer; Tooltip/Popover do not perform browser-style positioning; Scrollspy does not track arbitrary scrolling content; and Validation is a visual starting point.

See [Events and actions](Events-and-Actions), [Exporting projects](Exporting-Projects), [Runtime libraries](Runtime-Libraries), and [Performance and memory](Performance-and-Memory).
