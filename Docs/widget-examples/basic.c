/* Standalone examples for the bundled LVGL 9.6 headers. */
#include <lvgl/lvgl.h>

/* docs:arc:start */
lv_obj_t *docs_create_arc(lv_obj_t *parent)
{
    lv_obj_t *arc = lv_arc_create(parent);
    lv_obj_set_size(arc, 160, 160);
    lv_arc_set_range(arc, 0, 100);
    lv_arc_set_rotation(arc, 135);
    lv_arc_set_bg_angles(arc, 0, 270);
    lv_arc_set_value(arc, 65);
    return arc;
}
/* docs:arc:end */

/* docs:bar:start */
lv_obj_t *docs_create_bar(lv_obj_t *parent)
{
    lv_obj_t *bar = lv_bar_create(parent);
    lv_obj_set_size(bar, 240, 24);
    lv_bar_set_range(bar, 0, 100);
    lv_bar_set_value(bar, 65, LV_ANIM_OFF);
    return bar;
}
/* docs:bar:end */

/* docs:button:start */
lv_obj_t *docs_create_button(lv_obj_t *parent)
{
    lv_obj_t *button = lv_button_create(parent);
    lv_obj_set_size(button, 140, 48);
    lv_obj_t *caption = lv_label_create(button);
    lv_label_set_text(caption, "Save settings");
    lv_obj_center(caption);
    return button;
}
/* docs:button:end */

/* docs:check-box:start */
lv_obj_t *docs_create_check_box(lv_obj_t *parent)
{
    lv_obj_t *checkbox = lv_checkbox_create(parent);
    lv_checkbox_set_text(checkbox, "Automatic updates");
    lv_obj_set_checked(checkbox, true);
    return checkbox;
}
/* docs:check-box:end */

/* docs:container:start */
lv_obj_t *docs_create_container(lv_obj_t *parent)
{
    lv_obj_t *container = lv_obj_create(parent);
    lv_obj_set_size(container, 260, 140);
    lv_obj_set_flex_flow(container, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(container, 14, LV_PART_MAIN);
    lv_obj_set_style_pad_row(container, 10, LV_PART_MAIN);
    lv_obj_t *title = lv_label_create(container);
    lv_label_set_text(title, "Display settings");
    lv_obj_t *toggle = lv_switch_create(container);
    lv_obj_set_checked(toggle, true);
    return container;
}
/* docs:container:end */

/* docs:dropdown:start */
lv_obj_t *docs_create_dropdown(lv_obj_t *parent)
{
    lv_obj_t *dropdown = lv_dropdown_create(parent);
    lv_obj_set_width(dropdown, 180);
    lv_dropdown_set_options(dropdown, "Off\nEco\nBoost");
    lv_dropdown_set_selected(dropdown, 1);
    lv_dropdown_set_dir(dropdown, LV_DIR_BOTTOM);
    return dropdown;
}
/* docs:dropdown:end */

/* docs:image:start */
lv_obj_t *docs_create_image(lv_obj_t *parent)
{
    static const uint32_t pixels[4] = {
        0xff036caau, 0xff0e928bu, 0xff15835bu, 0xffa86b08u
    };
    static const lv_image_dsc_t artwork = {
        .header = { .magic = LV_IMAGE_HEADER_MAGIC,
                    .cf = LV_COLOR_FORMAT_ARGB8888,
                    .w = 2, .h = 2, .stride = 8 },
        .data_size = sizeof pixels,
        .data = (const uint8_t *)pixels
    };
    lv_obj_t *image = lv_image_create(parent);
    lv_image_set_src(image, &artwork);
    lv_image_set_scale(image, 8192); /* 32 times: 256 means 100%. */
    lv_image_set_antialias(image, false);
    return image;
}
/* docs:image:end */

/* docs:label:start */
lv_obj_t *docs_create_label(lv_obj_t *parent)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_set_width(label, 240);
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_WRAP);
    lv_label_set_text(label, "System ready\nAll sensors are connected.");
    return label;
}
/* docs:label:end */

/* docs:led:start */
lv_obj_t *docs_create_led(lv_obj_t *parent)
{
    lv_obj_t *led = lv_led_create(parent);
    lv_obj_set_size(led, 36, 36);
    lv_led_set_color(led, lv_color_hex(0x15835b));
    lv_led_on(led);
    return led;
}
/* docs:led:end */

/* docs:line:start */
lv_obj_t *docs_create_line(lv_obj_t *parent)
{
    static const lv_point_precise_t points[] = {
        { 0, 60 }, { 60, 20 }, { 120, 45 }, { 180, 0 }
    };
    lv_obj_t *line = lv_line_create(parent);
    lv_line_set_points(line, points, 4);
    lv_obj_set_style_line_width(line, 4, LV_PART_MAIN);
    lv_obj_set_style_line_color(line, lv_color_hex(0x036caa), LV_PART_MAIN);
    lv_obj_set_style_line_rounded(line, true, LV_PART_MAIN);
    return line;
}
/* docs:line:end */

/* docs:preloader:start */
lv_obj_t *docs_create_preloader(lv_obj_t *parent)
{
    lv_obj_t *preloader = lv_spinner_create(parent);
    lv_obj_set_size(preloader, 72, 72);
    lv_spinner_set_anim_duration(preloader, 1000);
    lv_spinner_set_arc_sweep(preloader, 60);
    return preloader;
}
/* docs:preloader:end */

/* docs:roller:start */
lv_obj_t *docs_create_roller(lv_obj_t *parent)
{
    lv_obj_t *roller = lv_roller_create(parent);
    lv_roller_set_options(roller, "Off\nEco\nBoost", LV_ROLLER_MODE_NORMAL);
    lv_roller_set_visible_row_count(roller, 3);
    lv_roller_set_selected(roller, 1, LV_ANIM_OFF);
    return roller;
}
/* docs:roller:end */

/* docs:slider:start */
lv_obj_t *docs_create_slider(lv_obj_t *parent)
{
    lv_obj_t *slider = lv_slider_create(parent);
    lv_obj_set_size(slider, 240, 24);
    lv_slider_set_range(slider, 0, 100);
    lv_slider_set_value(slider, 40, LV_ANIM_OFF);
    return slider;
}
/* docs:slider:end */

/* docs:spinbox:start */
lv_obj_t *docs_create_spinbox(lv_obj_t *parent)
{
    lv_obj_t *spinbox = lv_spinbox_create(parent);
    lv_obj_set_width(spinbox, 160);
    lv_spinbox_set_range(spinbox, 0, 10000);
    lv_spinbox_set_digit_format(spinbox, 5, 3);
    lv_spinbox_set_step(spinbox, 1);
    lv_spinbox_set_value(spinbox, 2550); /* Displays 025.50. */
    return spinbox;
}
/* docs:spinbox:end */

/* docs:switch:start */
lv_obj_t *docs_create_switch(lv_obj_t *parent)
{
    lv_obj_t *toggle = lv_switch_create(parent);
    lv_obj_set_size(toggle, 64, 32);
    lv_obj_set_checked(toggle, true);
    return toggle;
}
/* docs:switch:end */

/* docs:text-area:start */
lv_obj_t *docs_create_text_area(lv_obj_t *parent)
{
    lv_obj_t *entry = lv_textarea_create(parent);
    lv_obj_set_size(entry, 260, 44);
    lv_textarea_set_one_line(entry, true);
    lv_textarea_set_max_length(entry, 32);
    lv_textarea_set_placeholder_text(entry, "Device name");
    lv_textarea_set_text(entry, "Greenhouse");
    return entry;
}
/* docs:text-area:end */
