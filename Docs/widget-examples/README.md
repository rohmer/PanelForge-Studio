# Widget reference code examples

These C files contain the examples shown in the individual [widget](../Wiki/Widgets.md) and [Bootstrap component](../Wiki/Bootstrap-Components.md) pages. They are documentation examples, not another widget implementation.

| File | Requirements |
| --- | --- |
| `basic.c` | The bundled LVGL 9.6 headers and matching enabled native widget features |
| `advanced.c` | The bundled LVGL 9.6 headers and matching enabled native widget features |
| `bootstrap.c` | The bundled native `lv_bootstrap.h` recipe extension; generated screens do not need this factory |
| `advanced-generated.c` | A generated `ui.h` from a design using the corresponding composite controls and the documented variables |
| `symbol-generated.c` | A generated `ui.h` and saved IDs for exported Symbol images and Symbol Buttons |
| `keyboard-native.c` | The canonical AdvancedKeyboard dependency and compatible LVGL configuration; prediction models are attached separately |

Initialize LVGL and the application's display/input drivers before creating controls. Run UI operations on the LVGL thread and keep application integration outside regenerated output folders. Copy a relevant example into the application, or compile its source with the same configuration and include paths as the firmware; these files intentionally provide no `main()` or board drivers.

Native creation examples create new controls. Generated-UI examples work with already-authored controls obtained through `ui_get_object()`. They are alternatives: do not create a duplicate native control when the intended target already exists in the exported screen.

`widget-catalog.json` in the parent directory maps the 44 palette widgets to their pages and image slugs. `bootstrap-catalog.json` maps all 36 native recipes to actual factory enum values. `Docs/validate_wiki.py` checks catalog coverage, individual images, code blocks, and wiki links.

Compile checks for this documentation used C11, the bundled LVGL 9.6 configuration, and a real generated header from the combined widget sample. Implicit function declarations, incompatible pointer types, and deprecated API calls were treated as errors. This verifies the demonstrated APIs and signatures; hardware drivers and application behavior still require integration testing.
