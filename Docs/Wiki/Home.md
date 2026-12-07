# PanelForge Studio documentation

PanelForge Studio is a visual editor for LVGL interfaces. Create screens with native controls, connect them to application data, preview interactions, and export the result for your device or desktop application.

![PanelForge Studio workspace with a device settings screen, widget palette, hierarchy, and Properties](images/editor-workspace.png)

*A device settings example in the native editor. The screen combines text entry, a Save action, and a Float Advanced Slider.*

This wiki covers the current source tree, including features that may be newer than an installed release. Check **Help > About PanelForge Studio** for your application version. Projects and exported APIs retain some `UICreator` and `LVSerial` names for compatibility.

## Start here

| Your goal | Read |
| --- | --- |
| Build your first screen | [Getting started](Getting-Started) |
| Learn the workspace and menus | [Editor workspace](Editor-Workspace) |
| Choose a control | [Widget catalog](Widgets) |
| Arrange screens, containers, and child widgets | [Screens and layout](Screens-and-Layout) |
| React to a click or value change | [Events and actions](Events-and-Actions) |
| Connect application data to several widgets | [Variables and bindings](Variables-and-Bindings) |
| Put a design on hardware | [Exporting projects](Exporting-Projects) and [Runtime libraries](Runtime-Libraries) |

## Design reference

- [Visual widget gallery](Widget-Gallery): images and individual references for all 44 widgets and 36 Bootstrap components.
- [Bootstrap components](Bootstrap-Components): native recipe examples and interaction limits.

- [Widget properties](Widget-Properties): geometry, styles, flags, states, and fonts.
- [Advanced widgets](Advanced-Widgets): composite controls, codes, clock, and selection controls.
- [Advanced Slider](Advanced-Slider): integer and decimal ranges, increments, and values.
- [Time Picker](Time-Picker): a compact time field with scrolling-wheel popup.
- [Symbols and Symbol Buttons](Symbols-and-Symbol-Buttons): picking icons and resizing their images.
- [Fonts and images](Fonts-and-Images): visual font selection, pixel sizes, embedded assets, and conversion.
- [Themes and components](Themes-and-Components): shared design tokens and reusable linked groups.
- [Accessibility and translations](Accessibility-and-Translations): focus order, text fit, and validation.

## Application behavior

- [Events and actions](Events-and-Actions)
- [Variables and bindings](Variables-and-Bindings)
- [Persistent settings](Persistent-Settings)
- [Advanced Keyboard](Advanced-Keyboard)
- [Language models](Language-Models)

## Preview, deliver, and maintain

- [Simulation and debugging](Simulation-and-Debugging)
- [Importing designs](Importing-Designs)
- [Exporting projects](Exporting-Projects)
- [Runtime libraries](Runtime-Libraries)
- [Performance and memory](Performance-and-Memory)
- [Project files and recovery](Project-Files-and-Recovery)
- [Building and testing](Building-and-Testing)
- [Keyboard shortcuts](Keyboard-Shortcuts)
- [Troubleshooting](Troubleshooting)

## The design-to-device workflow

1. **Design:** save an editable project with screens, widgets, assets, and data definitions.
2. **Connect:** add bindings, built-in actions, and application callbacks.
3. **Verify:** run the screen, review Problems, and check the intended LVGL export target.
4. **Deliver:** generate source or load a device document through a runtime library.
5. **Integrate:** supply display/input drivers, application behavior, and device services in your own firmware or host application.

Keep the editable project as the design source. Keep application-specific code outside generated output directories so exporting again preserves your integration.
