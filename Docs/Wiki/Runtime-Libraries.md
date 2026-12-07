# Runtime libraries

The PanelForge runtime displays exported Protobuf and optional PanelForge XML projects without the desktop editor. It restores the design's widgets, portable resources, variables, bindings, and supported actions. The application supplies hardware behavior and compiled event handlers.

## Choose a runtime

| Target | Integration | Display ownership |
| --- | --- | --- |
| **Windows x86/x64** | Packaged DLL, C header/import library, and standalone viewer. | SDL3 window owned by the display library. |
| **Linux x64 / ARM64 Raspberry Pi** | Shared C ABI, source toolkit, or a project-selected SDK. | SDL3 window or an application-provided board flush/input backend. |
| **ESP32 with ESP-IDF** | Generated component containing selected LVGL/runtime sources and optional embedded projects. | Application's display, input drivers, and LVGL task. |
| **Arduino Nano ESP32** | Generated Arduino library with an example sketch and selected LVGL sources. | Sketch's display/input integration. |
| **Pico 1 / Pico 2 Arm** | Generated Pico SDK firmware project, in runtime or direct-C mode. | Application's display and optional touch callbacks. |
| **Existing LVGL application** | Portable runtime linked against a compatible LVGL target. | Existing display and LVGL owner thread. |

These device targets are separate from the editor's desktop installer platforms. For example, a Linux ARM64 editor package runs on 64-bit Raspberry Pi OS; a Pico UF2 is bare-metal firmware for a different processor and cannot run that package. Arduino support here is validated for **Arduino Nano ESP32**, not every board compatible with the Arduino IDE.

## Shared runtime contract

Native backends support LVGL **9.6, 9.5, 9.3, 9.2, 9.1, and 8.3** with the C-callable interface in `lvgl_runtime.h`. Project-selected bundled device toolkits use pinned LVGL 9.6. Individual custom widgets can have a narrower version requirement.

The implementation requires a C++17 toolchain, exceptions, RTTI, and heap memory. C applications can call its public API but must link the required C++ implementation/runtime. It uses a decoded typed document and retained metadata; it is not an allocation-free streaming renderer.

All calls must run on the LVGL owner thread, or under the application's existing LVGL synchronization. Initialize LVGL and the display first, keep the display alive while a runtime exists, and continue driving `lv_timer_handler()`.

```mermaid
flowchart LR
    I["Initialize LVGL and display/input drivers"] --> L["Load project successfully"]
    L --> U["Show screens, process input, update variables"]
    U --> T["Destroy the runtime"]
    T --> D["Remove display and driver resources"]
```

*Runtime lifetime inside the application's LVGL lifetime. Retain drivers and required borrowed resources throughout the active UI; runtime destruction invalidates its widget handles.*

### Load a project

The file API uses a registered **LVGL filesystem**, such as `S:/`, rather than host `stdio`:

```c
#include "lvgl_runtime.h"

lvgl_runtime_t *project = NULL;
char error[256];

if (!lvgl_runtime_load_file("S:/dashboard.pb", NULL,
                            &project, error, sizeof error)) {
    /* Report error. */
    return;
}

/* Use only after a successful load. */
lv_obj_t *widget = lvgl_runtime_object(project, 0, saved_object_id);
lvgl_runtime_show_screen(project, 0);

/* After application use, before deleting the display: */
lvgl_runtime_destroy(project);
```

For bytes from flash, a network response, or application storage, use `lvgl_runtime_load_memory(data, size, options, &project, error, error_size)`. Default options select the default display, load the initial screen, and enforce a 16 MiB input limit. Failed loads release partial resources and preserve the previous active screen.

### Ownership and lifetime

| Resource | Lifetime rule |
| --- | --- |
| Normal memory input | The caller may release it after loading returns. |
| Protobuf input passed to `lvgl_runtime_load_memory_borrowed_assets` | Keep immutable bytes alive until runtime destruction; binary trie/index assets may reference them. |
| XML input, including borrowed-assets loads | May be released after loading; decoded resources are owned. |
| Widget handles | Borrowed; invalid after deletion, screen unloading, or runtime destruction. |
| Font/image lookup results | Borrowed until runtime destruction. |
| Variable string results | Borrowed and can expire on mutation or destruction. Copy them if needed later. |

The public typed variable functions update supported bindings and retain configured history. Interactive bound widgets update their variables. See [Variables and bindings](Variables-and-Bindings) for directions and types.

Native event source stored in Protobuf/XML is authoring data. Register a compiled resolver with `lvgl_runtime_set_event_callback` to implement named handlers. The SDL window and board interfaces expose corresponding event-callback functions. See [Events and actions](Events-and-Actions).

## Windows display SDK

The SDK provides `LVGLProtobufDisplay.dll`, `lvgl_pb_display.h`, an import library, matching SDL3/Visual C++ runtime DLLs, and examples. Keep the SDK's `bin` files together and match its x86/x64 architecture to the host application.

The window API owns its SDL event loop and allows at most one owning window per process:

```c
#include "lvgl_pb_display.h"

char error[512];
lvgl_pb_window_t *window =
    lvgl_pb_window_create(320, 240, "Dashboard", error, sizeof error);
if (!window) { /* Report error. */ return; }

/* After successful creation: */
if (!lvgl_pb_window_load_file(window, "C:/designs/dashboard.pb")) {
    /* Report lvgl_pb_window_error(window). */
    lvgl_pb_window_destroy(window);
    return;
}
while (lvgl_pb_window_poll(window)) {
    /* Optional variable updates on this same UI thread. */
}
lvgl_pb_window_destroy(window);
```

The standalone viewer can exercise the same loader:

```powershell
UICreatorViewer.exe dashboard.pb --watch
UICreatorViewer.exe dashboard.pb --screen 1 --frames 30 --screenshot preview.bmp
```

Screen indexes begin at zero. `--watch` retains the last valid scene if a reload fails. F5 Debug in the editor starts this runtime path from a snapshot.

## ESP32 component

Generate from all designs that the firmware will load:

```sh
python Runtime/esp32/make_component.py dashboard.pb settings.pb --output build/lvgl_pb_esp32 --zip
```

The generator includes the minimum safe LVGL feature/source closure for those inputs, plus required dependencies and licenses. `features.json` records selections and their reasons. Unused widget sources, built-in fonts, decoders, and prediction/model features can be omitted.

Use ESP-IDF **5.3+**. Add the generated folder as a component, apply its `sdkconfig.defaults`, and supply board drivers. It contains LVGL; do not add a second independent LVGL component. Initialize ticks with `lvgl_pb_esp32_configure_tick()` unless the board port already supplies them. `lvgl_pb_esp32_load_embedded("dashboard", ...)` loads a named bundled project; `lvgl_pb_esp32_load_file` accepts an ESP-IDF VFS path.

Enabled, initialized PSRAM is preferred for compact trie/index storage. Models are shared; per-keyboard prediction workspace remains separate. If PSRAM is unavailable, embedded immutable model ranges can remain in flash. PSRAM does not make every display buffer DMA-capable.

## Arduino Nano ESP32

```sh
python Runtime/arduino/make_library.py dashboard.pb --output build/LVGLProtobuf --zip
```

Install the ZIP through **Sketch > Include Library > Add .ZIP Library**, install **Arduino ESP32 Boards**, and select **Arduino Nano ESP32**. The validated FQBN is `arduino:esp32:nano_nora`.

Open the generated **ProtobufDisplay** example. Keep its `build_opt.h` beside the sketch: it supplies required C++17, exception, RTTI, and LVGL configuration flags. Replace the example's placeholder pixel-write/touch callbacks with the selected panel driver. No separate LVGL library is needed.

```sh
arduino-cli compile --fqbn arduino:esp32:nano_nora --library build/LVGLProtobuf build/LVGLProtobuf/examples/ProtobufDisplay
```

The example compiles without choosing a real panel because its default flush function discards drawing. A successful build therefore does not verify a screen, wiring, or touch input.

## Raspberry Pi / Linux

Generate a project-specific source SDK:

```sh
python3 Runtime/linux/make_sdk.py dashboard.pb --output generated/linux-project
cmake -S generated/linux-project -B generated/linux-project/build -G Ninja
cmake --build generated/linux-project/build --parallel
```

The SDL backend offers the same `lvgl_pb_window_*` API as Windows. For a hardware display, configure `LVGL_PB_WITH_SDL=OFF`, include `lvgl_pb_board.h`, and implement its flush/input integration. Call `lvgl_pb_board_flush_ready` after a transfer completes, and finish pending transfers before destruction.

A binary SDK must match the target's ELF architecture and system-library ABI. Inspect `sdk.json`, or compile the source toolkit on the target distribution. Linux ARM64 output targets 64-bit Raspberry Pi OS; it does not imply ARMv7 support.

## Pico 1 and Pico 2

```sh
python Runtime/pico/make_sdk.py dashboard.pb --board pico --output build/pico-display --zip
python Runtime/pico/make_sdk.py dashboard.pb --board pico2 --output build/pico2-display --zip
```

Build with Pico SDK **2.3.1+**, an Arm GNU toolchain, CMake, Ninja, and Python. Set `PICO_SDK_PATH`, configure the generated folder, and build its UF2 for the selected board. Pico 2 uses the **RP2350 Arm** platform; these templates do not select RISC-V.

The example has a partial draw buffer and placeholder display callback. Implement real pixel transport and optional touch input before hardware use. Pico 1 and Pico 2 firmware images are different targets.

For direct C integration, export C first and pass `--generated-c path/to/export` to `make_sdk.py`. This omits the Protobuf/JSON loader from firmware. Ordinary Pico boards have no PSRAM; choose compact resources and small models that fit their flash and SRAM.

## Project-selected profiles and XML

Regenerate a profile when project inputs change. Generated build checks reject stale inputs rather than silently compiling a mismatched feature set. An arbitrary downloaded design can only use the features compiled into the profile.

Pass `--enable-xml` to ESP32, Arduino, or Pico generators when XML input is needed. XML uses the same renderer; it does not bypass the widget profile. Keep application code outside generated folders before using generator `--replace` options.

## Related guides

- [Exporting projects](Exporting-Projects)
- [Advanced Keyboard](Advanced-Keyboard)
- [Performance and memory](Performance-and-Memory)
- [Building and testing](Building-and-Testing)
