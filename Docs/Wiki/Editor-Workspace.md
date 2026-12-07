# Editor workspace

The workspace separates project organization, screen design, and application data. Most editing starts by selecting an object in the canvas or Hierarchy and changing its Properties.

## Panels

| Panel | Purpose |
| --- | --- |
| Screens | Select the project or an editing screen; add and rename screens |
| Tool Tray | Add standard widgets, advanced controls, dialogs, custom controls, Bootstrap recipes, and templates |
| Hierarchy | Inspect nesting, select widgets, rename objects, and manage selection |
| Simulator preview | Design the active screen and inspect its Screen Memory estimate |
| Properties | Edit the selected screen, widget, internal part, or project configuration |
| Tools | Work with assets, variables, and persistent Problems findings |

Use **View > Show panel** to reopen an individual panel, or **View > Restore all panels** to restore the workspace. **View > Workspace preferences...** controls panel sizes and the recovery snapshot interval.

![Editor panels surrounding a device settings screen](images/editor-workspace.png)

*Screens and the Tool Tray are on the left, Hierarchy is beside the canvas, Properties is on the right, and Tools is below the canvas. The preview's zoom is independent of its display dimensions.*

## Menu map

| Menu | Main tasks |
| --- | --- |
| File | Create, open, import, save, and close projects |
| Edit | Undo/Redo, clipboard, duplicate/delete, undock, align/distribute, events, and layouts |
| View | Commands, property search, device previews, screen navigation, Problems, zoom, and workspace |
| Assets | Themes, reusable components, fonts, images, and converters |
| Language Models | Generate, load, and compare prediction models |
| Export | Generate C/MicroPython, export device documents, and create/build firmware projects |
| Debug | Run screens, run from the start screen, profile, validate, and open the standalone viewer |
| Help | Documentation, examples, shortcuts, update checks, diagnostics, and version information |

## Selection and editing

**Help > Documentation** opens this GitHub Wiki in your default web browser. It is also available through **View > Commands...**.

- Click a widget to select it. **Shift+click** adds or removes it from the selection.
- Select a container in the Hierarchy before adding children. Internal parts of composite widgets are managed by their owner; see [Widget properties](Widget-Properties).
- Double-click a Hierarchy row to rename its object. Double-click a screen row in **Screens** to rename the screen.
- Drag selected widgets to move them. Hover over an eligible edge or corner to resize; the cursor indicates the active direction.
- **Ctrl+Shift+F** finds a property of the current selection. **Ctrl+Shift+P** searches available commands.

Fields accept normal typing, selection, and text clipboard shortcuts. When a text editor has focus, Cut/Copy/Paste affect its text. Otherwise the commands operate on selected widget trees.

## Canvas controls

| Control | Effect |
| --- | --- |
| Mouse wheel over the canvas | Zoom around the pointer |
| Middle-button drag | Pan the viewport |
| Fit | Fit the screen in the available canvas area |
| Zoom percentage | Reset to 100% |
| Grid | Show the editing grid |
| Snap | Snap supported edits to the grid |
| Guides | Show alignment guides |
| Spacing | Set grid spacing in project pixels |

Canvas zoom changes your view. It does not change exported dimensions or render resolution. For another physical display size, use [device previews](Simulation-and-Debugging#compare-display-sizes) or edit the screen dimensions deliberately.

## Design and Run

In **Design**, pointer gestures select, move, and resize authored controls. In **Run**, the runtime receives those gestures so buttons, text fields, sliders, menus, and other interactive widgets operate normally. Press **F6** to switch modes.

Bindings and built-in actions can be tested in Run mode. Firmware services, external settings backends, and compiled callbacks still need application integration. See [Simulation and debugging](Simulation-and-Debugging).

## Workspace preferences and project content

Panel sizes, visibility, zoom, grid, snapping, and guides belong to the workspace. Screens, widgets, asset libraries, data definitions, themes, and project keyboard settings belong to the project. Saving a project does not transfer your complete desktop workspace to another user.

For autosave behavior and recovery locations, see [Project files and recovery](Project-Files-and-Recovery).
