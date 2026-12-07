# Exporting projects

PanelForge Studio separates the editable project from its deployment output. Save the design as project JSON, then export C, MicroPython, Device Protobuf, or PanelForge XML for the application that will display it. Exporting does not change the open document's saved path.

## Choose an output

| Output | Use it when | Integration model |
| --- | --- | --- |
| **LVGL source project** | You want compiled screen code and direct integration with firmware logic. | Compile the generated sources with a compatible LVGL library. Native handler bodies are compiled with the application. |
| **Device Protobuf (.pb)** | You want a compact, self-contained project loaded by a display library. | Load the file or memory buffer with a matching PanelForge runtime. |
| **PanelForge XML (.xml)** | You need a readable, typed project representation with the same runtime behavior as Protobuf. | Enable the runtime XML codec and use the existing memory/file loaders. |
| **MicroPython project** | Your firmware uses the supported official LVGL MicroPython binding. | Copy the generated Python modules and assets to the device and initialize its drivers. |
| **Create firmware project** | You want a board-project starting point around the design. | Choose a template, output format, and LVGL version, then build with the board vendor's tools. |

Keep the editable JSON even when the deployed application uses another format. It retains the authoring context and imported resource library.

```mermaid
flowchart TD
    P["Editable project JSON"] --> C["Generate C/C++ sources and assets"]
    P --> D["Export Protobuf or PanelForge XML"]
    P --> M["Export Python modules and assets"]
    C --> N["Compile with the selected native LVGL version"]
    D --> R["Load through a matching native runtime"]
    M --> B["Run with the pinned LVGL MicroPython binding"]
    N --> A["Application display/input drivers and device services"]
    R --> A
    B --> A
```

*Three delivery paths from the same design. Each needs the matching runtime or binding, plus application-provided drivers and services. The firmware project creator packages a starting project around the selected path.*

## Before exporting

1. Save the project and confirm its display dimensions, start screen, and target LVGL version.
2. Run **Debug > Validate screen...** and review the Problems panel.
3. Test navigation, input, [events](Events-and-Actions), and [variable bindings](Variables-and-Bindings) in Run mode (**F6**).
4. Use **Check project before export** in the export dialog. Resolve unsupported properties or missing resources before writing the output.
5. Build and test the result with the actual target configuration. Editor previews do not measure board memory or validate physical display drivers.

## Generated C and C++ integration

Choose **Export > LVGL source project...**, select the output folder and LVGL target, then export. The main generated interface is `ui.h`; supporting files describe required features, assets, and optional custom widgets or event handlers.

![C export dialog showing the generated_ui destination, LVGL 9.6 target, and a successful preflight result](images/export-c-preflight.png)

*Check project before export validates the complete design for the selected backend. This example is ready for LVGL 9.6 and reports source/asset sizes before files are written.*

The C exporter supports **LVGL 9.6, 9.5, 9.3, 9.2, 9.1, and 8.3**, defaulting to 9.6. Its headers are usable from C++. Compile against the selected version; a successful export for one version does not imply that every authored property is available in another.

After initializing LVGL and creating the display and input drivers:

```c
#include "ui.h"

if (!ui_init()) {
    /* Report initialization failure. */
}

/* Screen indexes are zero-based. Object IDs are saved design IDs. */
lv_obj_t *control = ui_get_object(0, saved_object_id);
ui_show_screen(0);

/* Continue calling lv_timer_handler() from the LVGL owner thread. */
/* Before destroying the display: */
ui_deinit();
```

Check initialization and setter results in application code. Keep board drivers and application logic outside generated files so the design can be re-exported safely.

Generated C may include C++ support code when a custom widget or integration requires it. Advanced Keyboard, for example, includes its portable C++ implementation. Use the generated build information rather than assuming every project is C-only.

### Version compatibility

The exporter adapts changed APIs and provides composites for some older widgets. Application code should use the generated interfaces and saved IDs rather than assuming that a composite's root has a particular native LVGL class.

Some properties cannot be represented on older targets. Examples include forced Slider orientation on 9.2/9.1/8.3, nonuniform image scaling on 8.3, and certain gradient settings. Preflight reports these differences. LVGL 8.3 output requires 32-bit color. Project-specific advanced controls may require 9.6; consult the control reference and preflight report.

## Device Protobuf

Choose **Export > Device Protobuf (.pb)...**. The file records screens, objects, styles, typed variables, bindings, actions, and referenced portable assets. Selected keyboard models travel with the design; the runtime does not need the original corpus folder.

Use **F5** or **Debug > Debug current screen** to exercise a Protobuf snapshot in the external display viewer. This tests the loader independently of the editable canvas. It does not emulate a microcontroller's CPU, heap, panel, or touch driver.

For small firmware, generate a project-specific runtime from the exported JSON or Protobuf. Its feature report selects the required LVGL source closure. Regenerate it whenever the design adds widgets, resources, or layouts. See [Runtime libraries](Runtime-Libraries).

## PanelForge XML

Choose **Export > PanelForge XML (.xml)...**. This is PanelForge Studio's own typed format, independent of LVGL Pro XML. It uses a versioned `uicreator` envelope, explicit value types, and base64 for binary resources.

The same runtime loaders detect Protobuf or XML. Full desktop runtime builds enable XML by default. Project-selected device builds normally omit the parser; request `--enable-xml` when generating the runtime, or enable the generated build's `LVGL_PB_ENABLE_XML` option.

Generate the feature profile from the matching JSON or Protobuf design. Enabling XML adds an input codec; it does not add widget implementations omitted from that profile.

XML is useful for inspection and interchange. Protobuf is usually the better choice for minimum embedded input size and load-time memory. XML resources are decoded into owned storage even when a borrowed-assets loading API is used.

## MicroPython

Choose **Export > MicroPython project...**. The export contains `ui.py`, `ui.json`, portable runtime modules, `main.py`, pixel assets, requirements, and a manifest.

The supported binding is the pinned official `lvgl/lv_binding_micropython` source with **LVGL 9.3**. It is independent of the editor's native LVGL version. Ordinary MicroPython firmware without `import lvgl` cannot run the output. Use the exported manifest's binding/LVGL revisions and merge its configuration requirements when building firmware.

Initialize the display, input drivers, and LVGL event loop before creating the UI:

```python
import ui

app = ui.create()
app.set_variable("temperature", 21)  # Must be authored in the project.
app.show_screen(0)

# Retain app and the drivers while the UI is active.
# Before removing the display:
app.deinit()
```

Supported native widgets, variables, multiple bindings, and built-in actions use the Python API. Images are decoded during export into pixel assets. QR codes and barcodes are exported as authored bitmaps; changing their content requires re-exporting.

Advanced Keyboard, Value spinner, and Layer view require native custom-widget support and use C or Protobuf export instead. The pinned binding omits the native Spinner class. Custom bitmap fonts require compatible native font-binding support. Preflight identifies these and other unsupported features rather than silently substituting them. Native C/C++ callback code is not a Python interpreter extension.

## Firmware project creator

Open **Export > Create firmware project...**. Select a vendor/template, inspect its hardware information, choose the output format, and create the project in an empty destination.

The catalog includes vendor templates and built-in Raspberry Pi Linux, Pico 1, and Pico 2 entries. Template availability is not proof that a particular panel or board wiring has been tested. Install the required vendor SDK and implement the display/input callbacks described in the generated guide.

The built-in Linux and Pico projects include editable project JSON and a runnable Protobuf design; selecting C also includes generated source. Pico C mode links the screens directly and omits the Protobuf/JSON runtime from firmware. Source revisions and template settings are recorded in `uicreator-project.json`.

## Command-line workflows

Run these from a directory where the tools are on `PATH`, or substitute their full paths:

```sh
LVGLCompiler project.json --format c --target 9.6 --output generated-c
LVGLCompiler project.json --format protobuf --target 9.6 --output project.pb
LVGLCompiler project.json --format xml --target 9.6 --output project.xml
LVGLCompiler project.json --format micropython --output generated-python

UICreatorCodeGen project.json generated-c
UICreatorCodeGen --format micropython project.pb generated-python
UICreatorCodeGen --format xml project.pb project.xml
```

`LVGLCompiler` exposes explicit target selection. MicroPython output is fixed to 9.3; if specifying its `--target`, use `9.3`. Both frontends accept JSON, Protobuf, and supported PanelForge XML inputs. An XML-disabled build cannot read or generate XML.

## Related guides

- [Runtime libraries](Runtime-Libraries)
- [Fonts and images](Fonts-and-Images)
- [Advanced Keyboard](Advanced-Keyboard)
- [Performance and memory](Performance-and-Memory)
- [Troubleshooting](Troubleshooting)
