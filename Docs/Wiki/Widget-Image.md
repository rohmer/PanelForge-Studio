# Image

[Widget catalog](Widgets) · [Common properties](Widget-Properties)

Image displays imported artwork or a reusable project image. Its source and conversion options travel with the project.

![Native Image widget example](images/widgets/image.png)

*Image rendered with native LVGL controls. Colors, dimensions, and content are editable.*

## Add and configure

1. Add **Widgets > Image**.
2. Choose a project image or use **Load image from disk...** for GIF, PNG, JPG/JPEG, BMP, or SVG.
3. Adjust fit, dimensions, transform, and conversion options for the device.

| Property | Use |
| --- | --- |
| Project image / Load image | Select reusable artwork or import a source. |
| Image conversion options | Pixel format, stride, compression, and supported processing options. |
| Fit / Inner alignment | Relationship between the image content and its object bounds. |
| Rotation / Scale / Pivot | Image transformation geometry. |
| Blend / Antialiasing / Recolor | Rendering appearance and edge quality. |

## Events and data

An image is normally presentation content. Enable pointer input and attach **Clicked** only when the image should be interactive. Use Image button or Symbol Button when button states and a clear touch target are required.

Use [Events and actions](Events-and-Actions) for behavior and [Variables and bindings](Variables-and-Bindings) for connected application state.

## C example

This standalone example targets the bundled **LVGL 9.6** API. Initialize LVGL and the display/input drivers before calling it with a valid parent; continue processing LVGL ticks and timers. The example inherits the current font and theme.

For an exported screen, use `ui_get_object(screen_index, saved_object_id)` to retrieve the authored control instead of creating a duplicate. Keep application code outside generated files and run UI calls on the LVGL owner thread.

```c
#include <lvgl/lvgl.h>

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
```

## Usage notes

The native example is a self-contained four-color bitmap enlarged for inspection. Replace its static descriptor with your converted image resource in an application. Keep descriptor and pixel data alive while the Image uses them. Animated imports and compressed formats have additional timer/decoder requirements described in Fonts and images.

See also: [Fonts and images](Fonts-and-Images), [Symbol](Widget-Symbol), and [Exporting projects](Exporting-Projects).
