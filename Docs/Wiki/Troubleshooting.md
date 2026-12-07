# Troubleshooting

Start with **View > Problems**, then reproduce the issue in the smallest saved project that shows it. For export errors, use the exact LVGL target and inspect the preflight message before changing firmware settings.

## Editing and layout

| Symptom | Check |
| --- | --- |
| A panel is missing | Use **View > Show panel** or **Restore all panels** |
| A widget cannot be moved/resized | Return to Design, inspect position locks, and check whether Flex/Grid owns its placement |
| Only some edges resize a child | Layout-managed children restrict leading-edge movement; edit requested dimensions or the parent layout |
| A rotated/skewed object has no edge resize gesture | Use its inspector properties |
| A control moves with another widget | Inspect its parent in Hierarchy; use **Undock to screen** if containment is unintended |
| Delete or Copy affects text rather than a widget | Leave the focused text editor and select the widget root in Hierarchy |
| Align/Distribute is disabled | Select enough eligible widgets; distribution requires at least three unlocked siblings |
| A second display size clips controls | Review fixed coordinates versus percentage sizes and Flex/Grid; preview profiles do not scale the design automatically |

See [Editor workspace](Editor-Workspace) and [Screens and layout](Screens-and-Layout).

## Data and interactions

| Symptom | Check |
| --- | --- |
| A button does nothing in Design | Press F6 to run the runtime copy |
| An action does not affect the expected object | Check its event, enabled state, target screen/object, and Problems findings |
| Authored C/C++ code does not run in F6 | Compile the generated code or register the named callback in your host runtime |
| Several controls do not stay synchronized | Check each variable binding's property, compatible type, and update direction |
| A C/C++ variable changes but the UI does not | Use generated setters or the appropriate runtime update path so bindings/history are updated |
| A Float slider rejects a binding | Bind to a Float variable; incompatible integer/Boolean/time destinations cannot silently discard decimals |
| A decimal slider value changes after entry | Check tick snapping, decimal places, and range; off-grid application assignments can be rejected |
| A persistent setting resets on the device | Verify its key, type, connection policy, and the application's settings adapter |

See [Events and actions](Events-and-Actions), [Variables and bindings](Variables-and-Bindings), [Advanced Slider](Advanced-Slider), and [Persistent settings](Persistent-Settings).

## Keyboard and prediction

| Symptom | Check |
| --- | --- |
| No Advanced Keyboard appears | Select **Project**, enable Advanced Keyboard, enter Run, and select a supported text input |
| No Advanced Keyboard palette entry exists | Configure it at Project level; it is intentionally not a manually added widget |
| No globe key appears | Enable more than one language profile; numeric input omits the language key |
| A language switches but predictions look wrong | Check that profile's selected trie, model language, and bundled/custom model assignment |
| Suggestions are absent | Load a compatible trie, check prediction settings and language, and test in the model playground |
| Text is forced to uppercase/lowercase or digits | Inspect the target field's Input mode and accepted-character restrictions |
| Characters render as missing boxes | Prepare a font with the required glyphs and verify complex-script support on the target |

See [Advanced Keyboard](Advanced-Keyboard) and [Language models](Language-Models). A keyboard layout, prediction model, and displayed font each solve a different part of text input.

## Assets, export, and memory

| Symptom | Check |
| --- | --- |
| A saved font cannot be resized | Restore its original source or select a built-in source family; existing bitmap data is still usable at its saved size |
| Theme changes do not affect one property | Inspect **Selected style inheritance** for a local override and reset that override if desired |
| A device font differs from the editor | Check embedded prepared-font support, target LVGL version, and exporter limitations |
| MicroPython rejects the project | Review its pinned binding capabilities; native C export features are not all available in Python |
| Generated C stops with an LVGL requirement | Enable the reported LVGL feature/codec or choose a compatible widget/version; retain generated configuration checks |
| XML fails in another LVGL XML reader | PanelForge XML uses its own schema; load it through a compatible PanelForge runtime |
| Screen Memory seems too large | Hover for scope, inspect used fonts, and distinguish the estimate from total device heap/flash |
| Hardware uses more memory than Screen Memory | Account for display buffers, image decode buffers, histories, tries, application memory, and platform overhead |

See [Fonts and images](Fonts-and-Images), [Exporting projects](Exporting-Projects), and [Performance and memory](Performance-and-Memory).

## Saving, recovery, and updates

If saving opens Save As, the project may be untitled or have been opened from a device Protobuf/XML file. Save an editor JSON project for subsequent Ctrl+S saves.

If autosave or remembered preferences are unavailable, open Workspace preferences for the session-storage error. Another editor can own the session lock. Preserve any offered recovery snapshot until you have reviewed or saved it. See [Project files and recovery](Project-Files-and-Recovery).

If an update download fails, retry **Help > Check for Update** and check network access and destination write access. Choose the matching installer manually from [GitHub Releases](https://github.com/rohmer/PanelForge-Studio/releases) when upgrading a legacy updater.

## Report a reproducible problem

Use **Help > Diagnostics report** to collect the app, LVGL/SDL, renderer, and project information. Include:

1. Application version, operating system, and architecture.
2. A minimal saved project and exact steps to reproduce.
3. Expected behavior and actual behavior, with a screenshot when useful.
4. Export format, LVGL target, device model, and relevant build/runtime error text for device issues.

Open a report in [PanelForge Studio Issues](https://github.com/rohmer/PanelForge-Studio/issues). Keep matching executable/PDB files when investigating a Windows crash dump. Windows dumps default to `%LOCALAPPDATA%\LVGL_UI_Creator\CrashDumps`; `UICREATOR_DUMP_DIR` overrides that directory.
