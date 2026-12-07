# Getting started

Create a small screen, test it, and save it before adding device integration. You do not need an embedded toolchain to design and preview an interface.

## Install and open the editor

Choose the installer that matches your operating system and architecture from [PanelForge Studio releases](https://github.com/rohmer/PanelForge-Studio/releases). Desktop packages and firmware targets are different: a Windows editor can prepare an ESP32 or Raspberry Pi project.

Open **Help > Welcome and examples** for an editable Admin dashboard, Sign-in form, or Component gallery. To begin without an example, choose **File > New project**.

## Create a first screen

1. Select **Screen** in the **Screens** panel. **Project**, above the screen list, opens project-wide settings instead.
2. Set the target width and height using the screen/TFT settings. These are display pixels, independent of canvas zoom.
3. Select **Screen** in the Hierarchy, then choose **Label** in the Tool Tray's **Widgets** tab.
4. Edit the label's text and position in Properties. Give it a meaningful object name, such as `status_label`.
5. Add a **Button**. Edit its caption, position, and dimensions.
6. Add **Advanced Widgets > Advanced Slider**. Set **Value type** to **Integer**, Minimum to `0`, Maximum to `100`, Tick value to `5`, and Value to `50`.

Selecting the parent in the Hierarchy determines where a new widget is created. Dropping an existing widget onto an eligible container docks it there. The Hierarchy shows this parent-child relationship. See [Screens and layout](Screens-and-Layout).

![Example device settings screen assembled from text, input fields, a button, and an Advanced Slider](images/editor-workspace.png)

*An expanded example using the same workflow: name each widget in the Hierarchy, edit its properties, and preview the result before wiring device behavior.*

## Preview the screen

Press **F6**, or choose **Debug > Run screen in editor**. Interact with the button and slider as a user would. The simulator loads a runtime copy; moving the slider in Run mode does not edit its saved initial value.

Press **F6** or **Escape** to return to Design. An open Time Picker popup consumes Escape first to cancel its pending choice.

To try decimal values, return to Design and set the slider to **Float**, choose **2** decimal places, and use a range such as `0.00` to `10.00` with a tick of `0.25`. Run again. See [Advanced Slider](Advanced-Slider) for rounding and binding rules.

## Add behavior and data

| Need | Where to configure it |
| --- | --- |
| Run an action when the button is clicked | Select the button, expand **Events**, and choose **Edit events and code...** |
| Keep several widgets synchronized | Create a variable in the **Variables** tab, then add property bindings |
| Set a variable from the slider's current value | Add **Set variable** and choose the widget-value source |
| Show a predictive keyboard for text fields | Select **Project** and enable **Advanced Keyboard** |
| Remember a device setting | Configure a compatible widget's **ESP-OS persistent setting** connection and supply the device adapter |

Follow [Events and actions](Events-and-Actions), [Variables and bindings](Variables-and-Bindings), and [Advanced Keyboard](Advanced-Keyboard) for complete procedures. C/C++ callback code needs compilation or a registered application handler; the editor does not execute arbitrary compiled firmware code.

## Save, reopen, and validate

1. Press **Ctrl+Shift+S** to open the standard Save As dialog and save an editable `.json` project.
2. Use **Ctrl+S** for later saves. A `*` in the title indicates unsaved edits.
3. Open **View > Problems** and review findings. **Debug > Validate screen...** provides an explicit validation pass.
4. Reopen the saved file with **Ctrl+O** when you want to verify its initial state and assets.

Prepared font data and imported image data are embedded or referenced through the project's asset library. Changing a font's pixel size later can require its original source; simply reopening an existing prepared font does not.

## Choose a delivery format

| Format | Typical use |
| --- | --- |
| LVGL source project | Compile generated C into an existing LVGL application |
| Device Protobuf | Load a compact project through a PanelForge runtime |
| PanelForge XML | Load the project's own XML schema through a compatible runtime |
| MicroPython project | Use the supported LVGL MicroPython binding and exported Python modules |
| Firmware project | Create a board-oriented starter project and integrate its drivers |

Read [Exporting projects](Exporting-Projects) before choosing a target. Some widgets require LVGL 9.6; MicroPython has a separate binding version and capability set. Preflight errors identify unsupported combinations.
