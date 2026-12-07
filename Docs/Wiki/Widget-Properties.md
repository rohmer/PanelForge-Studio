# Widget Properties

Select a widget on the canvas or in the Hierarchy to edit its Properties. The inspector combines shared layout and style controls with settings specific to the selected widget. Its contents change with the widget type and selected style part.

Use **Run (F6)** to test interaction. A click in Design mode generally selects a widget; it does not operate it as a device user would.

## Shared properties

| Area | Use it for |
| --- | --- |
| Object settings | Text, values, options, range limits and other type-specific behavior |
| Docking | Parent ownership and **Undock to screen** |
| Events | Built-in actions and application callbacks |
| Layout | Object name, position, dimensions and editor layout controls |
| Sizing and layout items | Explicit geometry, minimum/maximum dimensions, alignment, flex growth and grid placement |
| Scrolling | Scrollable state, direction, scrollbar mode, elasticity, momentum, chaining, snapping and initial offset |
| Behavior and initial states | Visibility, clickability, state flags and other exposed LVGL behavior |
| Styles by part and state | Appearance of a particular widget part in a particular state |
| Persistent settings | Connection to an ESP-OS setting for compatible data properties |

State flags and styles have different roles. Setting **Checked** in the initial state changes the starting value. Choosing **Checked** as a style target defines the appearance to use when the widget is checked.

## Dimensions and layout values

Shared native geometry fields accept the following forms where indicated:

| Form | Example | Meaning |
| --- | --- | --- |
| Pixels | `160` or `160px` | Fixed pixel coordinate or size |
| Percentage | `50%` | Relative value resolved by LVGL against the relevant parent dimension |
| Content size | `content` | Size to content; available for width and height |
| Inherited style | Blank or `inherit` | Remove the explicit override and use theme/parent behavior |

Widget-specific numeric fields may accept only plain numbers; do not assume that every field supports percentages or `content`.

A flex or grid parent can determine a child's final position. Use flex growth, grid row/column and span, or the parent's tracks and spacing to control that layout. A manually entered X coordinate cannot force a flex-managed child into an arbitrary position.

## Styles by part and state

1. Expand **Styles by part and state**.
2. Select a **Style part**, such as Main, Indicator, Knob, Selected, Items, Cursor, or Scrollbar. Available parts depend on the widget.
3. Select a **Style state**, such as Default, Pressed, Focused, Hovered, Checked, or Disabled. Use **Combine states** for a specific combination.
4. Choose a **Style group** and edit its properties.

| Style group | Examples |
| --- | --- |
| Background and gradient | Color, opacity, gradient direction/stops and geometry |
| Border and outline | Radius, border width/color, outline and corner clipping |
| Shadow and effects | Shadow settings and exposed visual effects |
| Text | Color, alignment, spacing, decoration and font |
| Spacing | Padding, margins and row/column gaps |
| Transform | Translation, scale/rotation and pivot |
| Layout and sizing | Size constraints, flex and grid settings |
| Image, line and arc | Recoloring, opacity, line widths and related drawing properties |
| Other | Additional exposed scalar styles |

Leave an override blank to inherit. **Reset this part and state** clears the explicit styles for the current selection; it does not erase every style on the widget.

Some controls expose child/part styling in their structured settings. Internal parts of a composite are managed by the control; they are not necessarily independently removable objects in the Hierarchy.

### Colors, gradients and fonts

Color entry fields use `#RRGGBB`. Opacity fields use `0–255` where labeled. Gradient stops use `position:#RRGGBB:opacity`, separated by commas; positions and opacities are `0–255` and positions must be ordered. For example:

```text
0:#124559:255, 255:#70C1B3:255
```

The common style editor exposes vertical, horizontal, linear, radial, and conical gradients supported by the current backend. Set all required geometry points when using a geometry-based gradient.

Widgets inherit the current font unless an explicit override is selected. Use **Choose font...** to preview a family and set its size in pixels. A part/state font override affects that style target. See [Fonts and Images](Fonts-and-Images) for project assets and export behavior.

## Frequently used object properties

### Text and text entry

| Widget | Properties and behavior |
| --- | --- |
| Label | Text, alignment, long mode, maximum lines and inline text colors. Long modes include Expand, Wrap, Ellipsis, Scroll, Circular scroll, and Clip. `0` maximum lines means unlimited. |
| Button | Text and Toggle. A toggle button retains a checked state instead of behaving only as a momentary control. Use Events to define application behavior. |
| Text area | Initial text, placeholder, maximum length, accepted characters, one-line mode, password mode/bullet/show time, cursor click behavior and selection. |
| Value spinner | Title, text/value, numeric enablement, minimum/maximum/step, read-only/password options, plus/minus captions and visibility, spacing and input mode. The numeric stepper retains integer semantics; editable text is stored separately. |

Text-entry **Input mode** is one of:

| Mode | Behavior |
| --- | --- |
| Alpha Numeric | General text entry; this is the default mode |
| Upper case | Letters are entered as uppercase; Advanced Keyboard shows uppercase letters |
| Lower case | Letters are entered as lowercase; Advanced Keyboard shows lowercase letters |
| Numeric | Numeric entry with digits and a decimal point; Advanced Keyboard uses its numeric layout |

An optional accepted-character list further restricts text entry. Turning the list off permits characters allowed by the remaining input settings. Enabling it with an empty list accepts no characters. Numeric entry is an input restriction, not a complete application number validator; use range/type validation when consuming the text.

Advanced Keyboard opens for authored text fields only when enabled at Project level. See [Advanced Keyboard](Advanced-Keyboard).

### Values and indicators

| Widget | Properties and notes |
| --- | --- |
| LED | **On** sets the lit state. Brightness and color control its appearance. |
| Arc | Range/value, Normal/Symmetrical/Reverse mode, rotation, knob offset, change rate, background/indicator angles and arc line appearance. |
| Bar | Range/value, Normal/Symmetrical/Range mode, range start value, orientation and animation time. Range start applies to Range mode. |
| Slider | Integer range/value, left value for Range mode, mode and orientation. |
| Advanced Slider | Integer/Float mode, decimal places, range, tick, value, tick display and disabled state; see [Advanced Slider](Advanced-Slider). |
| Spinbox | Integer range/value with digit formatting, decimal position, step, rollover and step direction. Selecting the initial digit sets a step of 1, 10, 100 and so on. |
| Switch | Checked state and automatic/horizontal/vertical orientation. |
| Check box | Text, checked state and inactive state. |
| Preloader | Animation duration and arc sweep. It does not represent measurable progress. |

### Options and structured data

Some controls expose expandable **Options**, **Items**, **Series**, **Rows**, **Tabs**, **Tiles**, **Nodes**, or other structured collections. Use their add/remove and entry controls rather than editing the saved project by hand.

| Widget | What to configure |
| --- | --- |
| Drop down list | One option per line, selected index, popup direction, selection highlight, optional fixed caption and symbol. Without a fixed caption it displays the selected option. |
| Roller | One option per line, selected index, normal/infinite mode and visible rows. |
| Radio Group | Named options, option disablement, selected option and orientation. |
| Menu | Unique positive item IDs, parent references, text and disabled state. Root items have parent `0`; selected values are leaf IDs. |
| Layer view | Node IDs, parent references, expanded/disabled states, selection, indentation and row height. |
| Chart | Type, point count/update mode, divisions, series data/colors/axes, axis ranges and cursor settings. |
| Table | Column widths and row/cell text/control flags. |
| Tabview | Named tabs, active index, bar position and size. |
| Tile view | Tile coordinates, allowed movement directions and active tile. |
| Calendar | Current/shown dates, highlighted dates, header style and optional year list. A custom year list uses consecutive descending four-digit years, one per line. |
| Gauge / Line meter | Scale mode/range/ticks, label list, colored sections, drawing order, rotation/angle range and None/Line/Image needle. A needle requires a round scale. |

## Editing line points

Select a Line to show its point handles on the canvas. Drag a handle to change one point, or edit its X/Y fields in Properties for a precise value. The point list supports adding, removing, and reordering points and keeps at least two points.

Point fields accept pixel coordinates or whole percentages such as `50%`. Canvas handle edits use pixels. The supported coordinate range is shown by validation; an LVGL configuration without float coordinates requires whole-pixel values.

## Saving and validation

Property edits participate in Undo/Redo. Invalid values are indicated by the editor and preserve the last valid state. For Advanced Slider range and tick entry, press Enter or leave the field to commit the complete value.

Save a project after authoring changes. F6 interactions test runtime behavior and do not replace the authored initial values. For data-driven behavior, configure [Variables and Bindings](Variables-and-Bindings) and [Events and Actions](Events-and-Actions).

See also [Widgets](Widgets), [Screens and Layout](Screens-and-Layout), and [Exporting Projects](Exporting-Projects).
