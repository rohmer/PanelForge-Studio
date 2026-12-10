# Performance and memory

Use the editor's estimates to guide design, then measure the compiled application on its real target. Screen Memory, host profiling, linked firmware size, and device peak heap describe different parts of the budget.

```mermaid
flowchart LR
    A["Design review"] --> E["Screen Memory estimate: widget instances and used fonts"]
    A --> H["Host profiling: render, flush, input and prediction timing"]
    A --> T["Target measurement: firmware size, peak heap, stack and panel timing"]
    E --> R["Review the device budget"]
    H --> R
    T --> R
```

*Use each source for its stated scope. Screen Memory is not total device RAM, and desktop timings do not include a physical panel transfer. These figures are separate evidence, not values to add together.*

## Screen Memory

The screen frame displays **Screen Memory: _N_ bytes**. Click the total to see its explanation. It combines native LVGL widget-instance sizes with unique used bitmap-font resources for that screen.

| Included | How it is counted |
| --- | --- |
| Screen and widget instances | Current native LVGL class sizes, including managed child widgets. |
| Used bitmap fonts | Glyph descriptors, bitmaps, Unicode maps, and kerning tables; shared data counted once per screen. |
| Enabled project keyboard | Largest configured layout plus fonts required by its enabled languages. |
| Dashboard control data | The eight dashboard controls' helper state, owned strings, allocated trend sample/coordinate buffers, alarm and searchable-list storage, and rich-text span descriptors. |

The estimate excludes prediction workspace, source TTFs, allocator overhead, native timer records, other widgets' state, native text/style/image buffers, opaque external font data, temporary menus, and rendering memory. It uses the current desktop LVGL build; pointer width and configuration can differ on a microcontroller. Increasing the Live Trend's capacity or the Alarm List's history capacity increases the displayed total even before those buffers fill.

Built-in font tables normally reside in flash/read-only memory. A larger Screen Memory font total does not imply that the same number of bytes is newly allocated from device RAM for every widget. The default font avoids adding another separate font resource; an optional compact Clock font can be useful when its restricted glyph set fits the design.

## Build a complete budget

Measure or account for these independently:

| Area | Typical contents |
| --- | --- |
| Flash / executable | LVGL and application code, immutable fonts/images/models, embedded project bytes. |
| Retained heap | LVGL objects, dynamic strings/styles, decoded runtime metadata, images/fonts, variables and histories. |
| Temporary load memory | File buffer, decoding/validation structures, resource conversion workspace. |
| Rendering memory | Partial/full draw buffers, driver framebuffers, DMA staging, decoder caches. |
| Stack | Application/LVGL task stack and loader/callback call depth. |
| Prediction | Shared trie/index storage plus each active keyboard's inference workspace. |

For example, a partial RGB565 buffer is approximately `width × buffered_lines × 2` bytes before alignment and driver requirements. A full framebuffer has a different cost. Neither is included in Screen Memory.

## Reduce the deployed feature set

For Protobuf devices, generate a project-selected runtime from **all** designs the firmware will load. The builder follows dependencies and selects required LVGL widget sources, layouts, fonts, decoders, and optional prediction features. Its `features.json` records the source closure and reasons.

The profile is the minimum safe feature closure for those inputs, not a mathematical guarantee of globally smallest firmware. Common LVGL core, software rendering, the inherited theme, and a fallback font remain. Enable compiler section garbage collection and measure the final link map.

Regenerate after changing designs. A profile that excludes a widget cannot display a later project containing it. Source-byte totals in the feature report are an audit, not measured firmware flash size.

For suitable applications, direct generated C removes the Protobuf decoder and retained project-document layer. Pico's direct-C mode excludes the JSON/Protobuf runtime entirely. Compare both approaches with the actual screen set and application behavior.

## Fonts and images

- Start with inherited/default fonts. Add families, sizes, and glyph ranges that the design uses; exported code includes referenced fonts and their required notices.
- Reuse the same font variant across controls when practical. Selecting a different pixel size creates different raster data.
- Use converted device image frames and suitable color formats. Reconvert older imported images to avoid legacy image decoding at load time.
- Reuse identical immutable assets. Mutable canvases still need independent writable storage.
- Prefer dimensions appropriate to the physical display. Large raster fallbacks from imported designs can dominate resource size.

See [Fonts and images](Fonts-and-Images) and [Importing designs](Importing-Designs).

## Variables and history

Choose the narrowest suitable C storage type and a positive history limit. **A history length of zero means unlimited history.** That can grow until memory is exhausted on a long-running device.

Generated bounded numeric histories use circular storage and the configured element type. A one-entry history avoids a separate history allocation. Runtime histories also use bounded-ring behavior where configured. The widget/text updates triggered by a variable may still allocate in LVGL.

Use one variable with multiple bindings rather than duplicating application values and manually synchronizing every label/slider. See [Variables and bindings](Variables-and-Bindings).

## Screen loading policies

Portable runtime loaders remain eager by default. Multi-screen applications can opt into lazy screen creation and inactive-screen unloading:

```c
lvgl_runtime_options_t options = { display, 0, true };
lvgl_runtime_t *runtime = NULL;
char error[256];

bool loaded = lvgl_runtime_load_memory_ex(bytes, size, &options,
    LVGL_RUNTIME_LAZY_SCREENS | LVGL_RUNTIME_UNLOAD_INACTIVE,
    &runtime, error, sizeof error);
```

Definitions and shared resources remain available. The runtime creates widgets on demand and releases inactive widgets after transitions finish. Typed variables/history survive; unbound widget state is saved before unloading.

`lvgl_runtime_object` returns null for an unloaded object. Previously acquired widget pointers expire when that screen unloads: ensure/show it again and reacquire handles. Keep the default input group alive until runtime destruction. Unloading a screen does not promise to release shared font/image resources.

## Protobuf, XML, and input ownership

Compact Protobuf usually gives the lowest embedded input/load footprint. Normal memory loading owns retained resources and lets the caller release the input after loading.

For immutable embedded/memory-mapped Protobuf, `lvgl_runtime_load_memory_borrowed_assets` can retain binary trie/index spans in that input. Keep the entire input valid and immutable until runtime destruction. Do not use it for a temporary network or file buffer.

XML decodes resources into owned storage even in borrowed-assets mode. Its text/base64 representation and decoded bytes generally require more memory. Omit the XML codec from a device build that never loads XML.

## Advanced Keyboard

Select a model size appropriate to the device and bundle only referenced language profiles. No-model profiles omit prediction engine/model data; custom-only profiles can omit the built-in English tables.

On supported ESP32 builds, the engine prefers enabled, initialized PSRAM for shared compact trie/index storage. If PSRAM cannot hold the model, embedded immutable data can remain in flash. Each active keyboard still has a separate reused inference workspace; query its compiled size with `lv_advanced_keyboard_predictor_workspace_bytes()`.

Compact radix models remain compressed rather than expanding into a heap node graph. Ordinary Pico boards have no PSRAM, so their resource and workspace budgets need particular care. See [Advanced Keyboard](Advanced-Keyboard) and [Language models](Language-Models).

## Measure responsiveness

Open **Debug > Performance dashboard...** and enable profiling before collecting a Run session. The dashboard measures host render/flush/input behavior, redraws, and prediction lookups. It reports recent distributions such as median, P95, and maximum; an idle screen can have zero observed redraw FPS.

Host flush time does not include a physical SPI/HDMI/panel transfer. Named device budgets are targets, not measurements. Import actual device samples and compare them separately from host figures. Unknown measurements should be omitted rather than recorded as zero.

The device sample format is:

```json
{
  "format": "lvgl-performance-sample",
  "version": 1,
  "device": "My display",
  "frames": 3,
  "elapsedSeconds": 0.1,
  "frameMs": [10.2, 11.1, 10.8],
  "ramPeakBytes": 160000,
  "firmwareBytes": 800000
}
```

These are illustrative values, not product benchmark results. `renderMs`, `flushMs`, and `predictionMs` arrays can supply additional measured distributions.

## Verify on hardware

1. Build the release configuration and inspect its linker map and real binary size. On ESP-IDF, use `idf.py size` and `idf.py size-components`.
2. Measure free heap, minimum free heap, task-stack margin, and allocator capabilities during startup, navigation, input, and screen reloads.
3. Exercise the largest fonts/images and selected keyboard models. Test repeated target/language switching and bounded histories.
4. Measure complete panel transfer latency and input response using the board's monotonic clock.
5. Test failure paths with the actual flash partition and RAM limits.

A desktop render, QEMU check, firmware compile, or UF2 build does not validate physical wiring or measured device performance.

## Related guides

- [Runtime libraries](Runtime-Libraries)
- [Exporting projects](Exporting-Projects)
- [Building and testing](Building-and-Testing)
- [Troubleshooting](Troubleshooting)
