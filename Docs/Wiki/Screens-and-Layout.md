# Screens and layout

A project contains one or more screens. Each screen has a root and a tree of widgets; child coordinates and layout follow LVGL's parent-child rules.

## Manage screens

| Operation | How |
| --- | --- |
| Add | Right-click a screen row or blank space in **Screens**, then choose **Add screen** |
| Rename | Double-click a screen row, or right-click it and choose **Rename screen...** |
| Select for editing | Click its row in **Screens** |
| Set start screen, reorder, duplicate, or manage navigation | Open **View > Screens and navigation...** |
| Test the editing screen | **Debug > Run screen in editor** / **F6** |
| Test startup navigation | **Debug > Run application from start** |

![Screens panel with Home and Settings screens and its right-click Add screen command](images/screen-add-menu.png)

*Right-click a blank area of Screens to add another screen. A screen-row context menu also offers Rename.*

Confirm a rename with **Enter** or **Rename**; **Escape** or **Cancel** keeps the previous name. Screen edits support Undo/Redo. Browsing screens is a view change and does not mark the project as edited. The current editor allows up to 256 screens.

The start screen and the screen you are editing can differ. Review navigation actions after deleting a screen or a target widget. [Problems](Accessibility-and-Translations) identifies broken references.

## Create and dock children

Select the intended parent in the Hierarchy before adding a control. A child of a container moves with that container.

To dock an existing widget, drag and drop it onto an eligible container. Confirm the new parent in the Hierarchy or the **Docking** section of Properties. Docking expresses containment; it does not automatically stretch the child to fill the parent.

To return a child to the screen root, select it and choose **Undock to screen** in Properties, **Edit**, or the canvas context menu. The command preserves its visible screen position. The context-menu command appears when the selection can be undocked.

Containers and specialized controls may have managed content hosts. Use the authored Hierarchy and exposed parts rather than treating every internal LVGL object as a separate document widget.

## Move and resize

Drag a widget to move it, or use the inspector for exact coordinates. Arrow keys move an unlocked selection by one pixel; **Shift+Arrow** moves it by ten.

Hover over an edge for horizontal/vertical resizing or a corner for diagonal resizing. Resizing follows the native object bounds and supports Undo. Locked, rotated, or skewed widgets can require inspector editing. For Flex/Grid children, layout owns placement; trailing edges can adjust explicitly requested width/height while leading-edge movement is restricted.

Resizing a container changes its dimensions. Child behavior depends on fixed dimensions, percentage dimensions, and the chosen layout. It does not uniformly scale every child's font or content. Symbol Buttons have separate owner/image resizing rules; see [Symbols and Symbol Buttons](Symbols-and-Symbol-Buttons).

## Align and distribute

Select at least two widgets and choose **Edit > Align**, or right-click the canvas and open **Align**. Available commands align left/right/top/bottom edges or horizontal/vertical centers.

**Distribute > Horizontally / Vertically** requires at least three unlocked siblings with compatible movement rules. It spaces the middle controls evenly between the outer controls. Disabled menu items indicate that the selection cannot support that operation.

## Use Flex or Grid

Open **Edit > Layout designer...** with a container selected, or select Screen to configure the root.

| Layout | Settings and use |
| --- | --- |
| Manual positions | Keep explicit authored coordinates |
| Flex row / Flex column | Flow, wrapping, main/cross-axis alignment, padding, and gap |
| Grid | Pixel tracks, `content`, and positive fractional tracks such as `1fr,2fr,120` |

**Container fills available width** sets width to 100% of the parent. Blank Grid rows generate content-sized rows for current children. The designer assigns cells in authored order and stretches children within those cells.

Use **Preview layout** to review a candidate, then **Apply layout** to commit it or **Cancel** to keep the original. These are native LVGL layout properties, so generated code and compatible runtimes use the same rules.

## Design for more than one resolution

Use percentage dimensions and Flex/Grid where content should reflow. Review fixed-position controls on smaller displays with **View > Device previews...**. Changing a preview profile does not rewrite the saved screen geometry.

See [Simulation and debugging](Simulation-and-Debugging#compare-display-sizes) for profile limits and independent preview behavior.
