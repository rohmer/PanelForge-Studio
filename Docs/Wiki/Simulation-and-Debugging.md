# Simulation and debugging

Preview the design through the runtime before integrating firmware. Simulation checks interface behavior on the host; hardware timing, memory use, input drivers, and device services require device testing.

## Run a screen

Press **F6**, click **Run (F6)**, or choose **Debug > Run screen in editor**. The editor creates a runtime copy of the current project screen. Test text input, selection controls, sliders, popups, navigation, variable bindings, and built-in actions there.

Press **F6** or **Escape** to return to Design. Escape first cancels an open Time Picker popup. Preview changes belong to the runtime copy, so typing or moving a slider does not replace the authored initial value.

Use **Debug > Run application from start** to begin at the configured start screen and exercise multi-screen navigation. This differs from running the screen currently being edited.

## Preview Advanced Keyboard

Select **Project** above the Screens list and enable Advanced Keyboard. Add a text field, enter Run mode, and select the field. The keyboard appears when editing is requested; it is not a manually added palette widget.

Use two text fields to test target switching and automatic scrolling. The keyboard stays open until Enter or its close button is selected. Numeric fields use the numeric layout. See [Advanced Keyboard](Advanced-Keyboard) for languages, tries, autocorrect, and input restrictions.

![Run screen preview with Advanced Keyboard editing the Device name field](images/advanced-keyboard-runtime.png)

*Run mode renders the device-sized screen inside the editor. Here the runtime keeps the selected text field visible while displaying the keyboard below it.*

## Compare display sizes

Open **View > Device previews...** to compare two independent runtime renders. Built-in profiles include small ESP32 displays, larger touch displays, Raspberry Pi sizes, and portrait layouts.

- Select a profile for each preview, or save a custom name, width, and height.
- **Swap orientation** exchanges width and height; it does not rotate authored objects.
- Click a preview to direct pointer and native keyboard input to it.
- Use **Refresh previews** after editing the design.
- **Remember comparison** stores the comparison profiles in the project.

Previews leave authored coordinates unchanged. Flex, Grid, and percentage dimensions can reflow; fixed-position controls can clip. Each preview owns its runtime state. Selecting an editor control returns input to the editor.

Profiles are limited to 4096 pixels per side and eight million pixels per render buffer. The preview image is fitted to its panel, but rendering uses the selected native resolution. Profile metadata does not choose a board, display driver, or RAM budget and is removed from device exports.

## Validate the design

**View > Problems** shows persistent findings as the document changes. **Debug > Validate screen...** requests explicit validation. Review missing references/assets, geometry, touch size, glyph coverage, bindings, focus order, and text fit.

Click a finding to reveal its screen and widget. Offered fixes are explicit and undoable. Export guards stop on errors; warnings remain available for review. See [Accessibility and translations](Accessibility-and-Translations).

## Use the standalone viewer

On a configured desktop build, **Debug > Debug current screen** / **F5** opens the separate Protobuf display viewer using a temporary snapshot. You do not have to save the editor document first. Repeating F5 refreshes the viewer; **Debug > Stop debug viewer** closes it. Viewer availability depends on the installed platform build and runtime tools.

## Understand callback limits

Built-in actions are portable data interpreted by the runtime. Authored C/C++ callbacks become generated application code or named runtime callbacks. The editor cannot compile and execute arbitrary callback source during F6 preview. Register callbacks in a host application or compile the generated project to test the real implementation.

Likewise, persistent settings, hardware communication, RTC synchronization, and networking require the corresponding device services. See [Events and actions](Events-and-Actions), [Persistent settings](Persistent-Settings), and [Runtime libraries](Runtime-Libraries).

## Measure behavior

Enable profiling in **Debug > Performance dashboard...**, then collect a representative interaction session. The dashboard reports host timing distributions, including rendering, flushing, loading, input, and prediction. Device budget presets are targets rather than measurements from your board.

Import an actual device report and firmware file when comparing hardware timing, memory, and compiled size. See [Performance and memory](Performance-and-Memory) for the scope of each number.
