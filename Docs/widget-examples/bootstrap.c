/* Native C examples used by the Bootstrap component wiki pages. */
#include <stddef.h>
#include <string.h>
#include <lvgl/widgets/lv_bootstrap.h>

lv_obj_t * docs_create_bootstrap_accordion(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_ACCORDION, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_alert(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_ALERT, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_badge(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_BADGE, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_breadcrumb(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_BREADCRUMB, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_primary_button(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_BUTTON, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_button_group(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_BUTTON_GROUP, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_card(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_CARD, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_carousel(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_CAROUSEL, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_close_button(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_CLOSE_BUTTON, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_collapse(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_COLLAPSE, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_dropdown(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_DROPDOWN, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_list_group(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_LIST_GROUP, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_modal(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_MODAL, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_navbar(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_NAVBAR, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_navs_and_tabs(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_TABS, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_offcanvas(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_OFFCANVAS, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_pagination(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_PAGINATION, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_placeholder(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_PLACEHOLDER, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_popover(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_POPOVER, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_progress(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_PROGRESS, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_scrollspy(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_SCROLLSPY, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_spinner(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_SPINNER, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_toast(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_TOAST, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_tooltip(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_TOOLTIP, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_form_controls(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_FORM, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_input_group(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_INPUT_GROUP, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_floating_label(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_FLOATING_LABEL, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_checks_and_radios(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_CHECKS_RADIOS, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_range(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_RANGE, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_validation(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_VALIDATION, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_data_table(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_TABLE, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_sidebar(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_SIDEBAR, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_statistic_card(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_STAT_CARD, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_line_chart(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_LINE_CHART, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_bar_chart(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_BAR_CHART, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

lv_obj_t * docs_create_bootstrap_activity_feed(lv_obj_t * parent)
{
    lv_obj_t * component = lv_bootstrap_create(
        parent, LV_BOOTSTRAP_ACTIVITY, false, NULL, NULL);
    if (!component) return NULL;
    lv_obj_center(component);
    return component;
}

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
