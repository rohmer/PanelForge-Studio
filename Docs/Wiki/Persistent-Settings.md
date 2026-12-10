# Persistent settings

The **ESP-OS persistent setting** section connects widget data to ESP-OS's typed `persistent_settings` module. The design records the connection; firmware provides the storage service. This is useful for setpoints, preferences, and values that should survive a device restart.

The section appears for supported data properties, including standard Slider and Advanced Slider values. An ordinary variable binding alone does not enable durable storage. Advanced Slider defaults to `int64` storage in Integer mode and uses `double` in Float mode; see [Advanced Slider](Advanced-Slider).

## Connect widget data

1. Select a widget with a supported data property, such as a text field, slider, switch, or dropdown.
2. Expand **ESP-OS persistent setting** in Properties.
3. Enable **Connect to persistent storage** and select **Widget data**.
4. Enter the exact **Setting key**, select **Store**, and choose the firmware's **Value type**.
5. Choose **Load and save**, **Load only**, or **Save only**, where the property supports that direction.
6. Choose **Save changes** and, for a delay policy, its delay in milliseconds.
7. Choose **Connect setting** to apply the connection.

![Standard Slider properties with its value connected to the display brightness setting in the NVS store](images/persistent-setting-connection.png)

*Example: the standard Slider's Value is connected to `display/brightness` in NVS using the signed 64-bit setting type. The editor records this connection; the device's settings provider performs storage access.*

Keys are logical UTF-8 names of 1–63 bytes, with no control characters. They are not NVS namespace names or FAT snapshot filenames.

| Store | Meaning |
| --- | --- |
| Default | Use the store configured by ESP-OS. |
| NVS | Request the NVS store explicitly. |
| FAT | Request the FAT store explicitly. |

Widgets using the same store/key share a project variable, including widgets on other screens. They must agree on value type and save policy. An existing matching connection selects those settings in the inspector. You can also inspect the shared variable in the Variables tab.

To disconnect one widget, clear the connection option and choose **Remove connection**. Other widgets keep their connections. Changing the type of a shared setting requires disconnecting its other widgets first.

## When values are saved

| Save changes | Behavior |
| --- | --- |
| When editing finishes | Text saves after Enter/focus loss; sliders/arcs after release; choices and toggles after selection changes. |
| After a short delay | Changes are batched after the configured idle delay. |
| Manual commit | Changes remain pending until firmware explicitly commits them. |

Opening a screen does not write a missing default into storage. Authored defaults remain available when a key does not exist. Programmatic variable updates are staged; the application should explicitly commit when appropriate.

The editor and F6 simulator use authored values without accessing ESP-OS storage. Test real loading/saving in the firmware integration.

## Value types

| Setting type | Representation |
| --- | --- |
| String | Text, subject to ESP-OS's configured string limits. |
| Signed integer | Signed 64-bit value. |
| Unsigned integer | Nonnegative value, currently limited by project transport to `INT64_MAX`. |
| Double | Finite floating-point value. |
| Boolean | True/false, usually a widget's checked state. |
| Date | `YYYY-MM-DD`. |
| Time | `HH:MM:SS`. |
| Timestamp / duration | Signed milliseconds. |

Widget ranges and formats still apply. Date Picker bindings use the date value rather than the displayed caption. Partial date/time text remains editable; an invalid final value fails saving and remains pending without replacing the persisted value.

**Time Picker:** use a **String** setting containing `HH:mm`. Its five-character widget value differs from the typed Time setting's eight-character `HH:MM:SS` format. Although the current picker can offer Time, that combination does not round-trip through the strict codecs. A text field using the complete `HH:MM:SS` format can use typed Time. See [Time Picker](Time-Picker).

Persistent variables require lossless C storage (`char`, `bool`, `double`, or `int64_t`, according to type). A stored unsigned value greater than `INT64_MAX` produces an error and is protected from overwrite.

## Generated C integration

Exports that use settings include `lvgl_persistent_settings.h` and the optional ESP-OS adapter `lvgl_persistent_settings_espos.hpp`. The generated UI remains C. Compile the ESP-OS integration caller as C++20 and depend on ESP-OS's `espos_persistent_settings` component.

```cpp
#include "ui.h"
#include "lvgl_persistent_settings_espos.hpp"

static lvgl::persistent_settings::EspOsProvider settings;

/* Run on the LVGL thread after persistent.settings.ready. */
bool start_ui_with_settings()
{
    if (!ui_init()) return false;
    return ui_set_settings_provider(settings.provider(), &settings);
}

bool flush_settings()
{
    return ui_commit_settings();
}
```

Use `ui_settings_error()` to surface failures, `ui_refresh_settings()` to import external changes, and `ui_settings_pending_count()` to inspect pending keys. Commit before orderly shutdown when changes must be durable. Failed reads block writes for that setting until a successful refresh; failed writes/commits remain pending for retry.

## Protobuf/XML display library integration

```cpp
#include "lvgl_runtime.h"
#include "lvgl_persistent_settings_espos.hpp"

static lvgl::persistent_settings::EspOsProvider settings;

/* After the project is loaded and the ESP-OS settings module is ready: */
bool attach_settings(lvgl_runtime_t *runtime)
{
    return lvgl_runtime_set_settings_provider(
        runtime, settings.provider(), &settings);
}
```

Use `lvgl_runtime_refresh_settings()`, `lvgl_runtime_commit_settings()`, and `lvgl_runtime_settings_pending_count()` for refresh, explicit commit, and inspection. Errors are available through `lvgl_runtime_error()`. Refresh preserves pending edits. Destroying the runtime does not implicitly perform storage I/O.

All UI/provider operations run on the LVGL thread. Keep the provider alive until detached or the UI is destroyed. The adapter borrows ESP-OS stores and does not initialize, format, or own them. Stop UI access before shutting down the settings module. The adapter stages deferred writes and commits each changed store as a batch.

Applications outside ESP-OS can implement the portable callbacks in `lvgl_persistent_settings.h` for their own backend.

## Format support

Connections are preserved in JSON, Protobuf, XML, and generated C. MicroPython export currently reports that ESP-OS persistent settings require C export; it does not silently remove the connections. Remove those connections or choose C/native runtime integration for a project that uses them.

See also: [Variables and bindings](Variables-and-Bindings), [Events and actions](Events-and-Actions), [Runtime libraries](Runtime-Libraries), and [Troubleshooting](Troubleshooting).
