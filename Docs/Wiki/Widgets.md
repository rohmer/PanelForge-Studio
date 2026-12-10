# Widgets

Widgets are the building blocks of a PanelForge Studio screen. The Tool Tray groups them by purpose. Select an entry to insert it, then use the canvas, Hierarchy, and Properties to configure it. Use **Run (F6)** to try the control's behavior.

The current palette contains 53 authorable widget entries, plus 36 Bootstrap components and starter templates. The references below describe properties, events, data connections and code examples. Browse the [visual widget gallery](Widget-Gallery) to choose by appearance. This is the editor's inventory; it is not a list of every class available in upstream LVGL.

## Choosing a widget

| Need | Start with |
| --- | --- |
| Show text or an image | Label, Image, [Symbol](Symbols-and-Symbol-Buttons) |
| Trigger an action | Button, Image button, [Symbol Button](Symbols-and-Symbol-Buttons) |
| Enter text | Text area and project-level [Advanced Keyboard](Advanced-Keyboard) |
| Set a numeric value | [Numeric Text Box](Numeric-Text-Box), Slider, Spinbox, Value spinner, or [Advanced Slider](Advanced-Slider) |
| Choose a date or time | Date Picker or [Time picker](Time-Picker) |
| Display current time | [Clock](Widget-Clock) |
| Configure recurring periods or a countdown | [Weekly Schedule](Widget-Weekly-Schedule), [Countdown Timer](Widget-Countdown-Timer) |
| Monitor measurements and alarms | [Telemetry Card](Widget-Telemetry-Card), [Live Trend](Widget-Live-Trend), [Alarm List](Widget-Alarm-List) |
| Search choices or edit a color | [Searchable List](Widget-Searchable-List), [Color Picker](Widget-Color-Picker) |
| Combine fonts and colors in one text block | [Rich Text](Widget-Rich-Text) |
| Organize content | Container, Page, Tabview, Tile view, Window |
| Build a dashboard quickly | Bootstrap components and Templates |

## Widgets palette

| Widget | Purpose | Settings to start with |
| --- | --- | --- |
| [Arc](Widget-Arc) | Circular value display or input | Minimum, maximum, value, mode, rotation, arc angles, indicator angles, knob offset, change rate |
| [Bar](Widget-Bar) | Progress or bounded value display | Range, value, mode, range start, orientation, animation time |
| [Button](Widget-Button) | Action or checkable button | Text, Toggle; attach behavior in Events |
| [Check box](Widget-Check-Box) | Standard LVGL checkbox | Text, checked state, inactive state |
| [Container](Widget-Container) | Parent for related widgets | Size, padding, scrolling, manual/flex/grid layout |
| [Drop down list](Widget-Dropdown) | Compact option selector | Options, selected index, popup direction, fixed caption, symbol, selection highlight |
| [Image](Widget-Image) | Embedded artwork | Image source, fit, rotation, scale, pivot, blend mode, antialiasing |
| [Label](Widget-Label) | Text display | Text, alignment, long mode, maximum lines, inline text colors |
| [LED](Widget-LED) | Status indicator | On, brightness, color |
| [Line](Widget-Line) | Polyline | Point list, invert Y, line style; drag individual points on the canvas |
| [Preloader](Widget-Preloader) | Animated loading indicator | Duration and sweep |
| [Roller](Widget-Roller) | Scrolling option selector | Options, selected index, normal/infinite mode, visible rows |
| [Slider](Widget-Slider) | Standard LVGL integer slider | Minimum, maximum, value, left value, normal/symmetrical/range mode, orientation |
| [Spinbox](Widget-Spinbox) | Digit-oriented numeric entry | Range, value, step, digit count, decimal position, rollover, initially selected digit, step direction |
| [Switch](Widget-Switch) | Two-state control | Checked state and orientation |
| [Text area](Widget-Text-Area) | Editable text | Text, placeholder, input mode, accepted characters, one-line/password options, maximum length, cursor and selection options |
| [Symbol](Widget-Symbol) | Font Awesome Free symbol stored as an image | Symbol picker, color, dimensions |
| [Symbol Button](Widget-Symbol-Button) | Button containing a symbol image | Button behavior plus independently editable symbol |

**Check box** is the basic LVGL control. The separate **Checkbox** in Advanced Widgets is a larger, button-like composition.

The standard Slider uses LVGL integer values. Use Advanced Slider when the screen needs explicit tick increments, an integrated value caption, or decimal values. Spinbox decimal formatting displays a scaled integer; it does not provide the Advanced Slider's logical Float value contract.

## Advanced Widgets palette

| Widget | Purpose | Key settings |
| --- | --- | --- |
| [Button matrix](Widget-Button-Matrix) | A compact grid of named buttons | Button map, per-button controls, selected button, single-selection behavior |
| [Calendar](Widget-Calendar) | Calendar displayed directly on the screen | Today, shown month, highlighted dates, arrow/dropdown header and year list |
| [Canvas](Widget-Canvas) | Pixel-backed drawing surface | Buffer dimensions, format, fill color/opacity and image data |
| [Chart](Widget-Chart) | Line, bar, or supported chart display | Chart type, point count, update mode, divisions, axes, series, cursors |
| [Gauge](Widget-Gauge) | Scale with a needle | Range, tick count, major interval, rotation, angle range, labels, needle type/value/style |
| [Image button](Widget-Image-Button) | Button with image sources for states | Released/pressed/disabled and checked-state imagery; left/center/right image segments |
| [Keyboard](Widget-Keyboard) | Standard LVGL on-screen keyboard | Mode, popovers and target reference |
| [Line meter](Widget-Line-Meter) | Scale without a needle by default | Scale mode, range, ticks, labels, colored sections; optional needle |
| [Page](Widget-Page) | Scrollable content parent | Scroll direction and scrollbar behavior |
| [Table](Widget-Table) | Rows and columns of values | Column widths, cell text/control flags and selection |
| [Tabview](Widget-Tabview) | Content organized into named tabs | Tabs, active tab, tab-bar position and size |
| [Tile view](Widget-Tile-View) | Swipe navigation between tiles | Tile row/column, allowed directions and active tile |
| [Barcode](Widget-Barcode) | Code 128 barcode | Payload, raw/GS1 encoding, scale, direction, tiling, dark/light colors |
| [QR code](Widget-QR-Code) | Two-dimensional encoded text | Payload, square bitmap size, quiet zone, dark/light colors |
| [Radio Group](Widget-Radio-Group) | One selection from named choices | Title, horizontal/vertical arrangement, options, disabled options and selected option |
| [Checkbox](Widget-Checkbox) | Themed checkbox button | Text, checked state and disabled state |
| [Checkbox nested in Label](Widget-Labeled-Checkbox) | Checkbox inside a clickable label/card | Text, description, checked state and disabled state |
| [Date Picker](Widget-Date-Picker) | Compact date field with calendar popup | Date, format, earliest/latest date, first weekday, placeholder, disabled state |
| [Menu](Widget-Menu) | Hierarchical choice list | Title, item IDs, parents, text, disabled state and selected leaf |
| [Clock](Widget-Clock) | Current local time, optionally with date | 12/24-hour display, time/date display, optional compact clock font |
| [Time picker](Time-Picker) | Compact time field with wheel popup | Initial time, 12/24-hour display, minute interval, disabled state |
| [Advanced Slider](Advanced-Slider) | Stepped Integer or Float input with captions | Value type, precision, range, tick increment, current value, ticks, disabled state |
| [Numeric Text Box](Numeric-Text-Box) | Bounded Integer or Float entry with automatic numeric keyboard | Value type, minimum, maximum, initial value, placeholder, disabled state |
| [Weekly Schedule](Widget-Weekly-Schedule) | Recurring weekday and time-period editor | Master enable, bounded periods, weekdays, start/end times, individual enable states |
| [Telemetry Card](Widget-Telemetry-Card) | Live measurement with freshness and status | Unit, precision, warning/critical limits, stale timeout, initial sample state |
| [Live Trend](Widget-Live-Trend) | Timestamped rolling measurement chart | Display range, bounded capacity, history window, threshold references, samples |
| [Alarm List](Widget-Alarm-List) | Filtered events with acknowledgment | Capacity, stable event IDs, timestamps, severity, active/acknowledged states |
| [Countdown Timer](Widget-Countdown-Timer) | Duration wheels with Start/Pause/Reset | Duration, remaining seconds, running state, hour display, disabled state |
| [Searchable List](Widget-Searchable-List) | Searchable single/multiple option selection | Stable IDs, captions, descriptions, text icons, visible rows, query, selection |
| [Color Picker](Widget-Color-Picker) | RGB/HSV/hex color editing | ARGB value, optional alpha, presets, disabled state |
| [Rich Text](Widget-Rich-Text) | Flowing text with styled spans | Text spans, colors, underline, per-span fonts/sizes, alignment, wrapping |

See [Advanced Widgets](Advanced-Widgets) for interaction, data, and runtime requirements. Advanced Keyboard is configured on **Project** above Screens; it is not inserted from this palette. The standard Keyboard remains a separate LVGL control.

## Dialogs and Custom palettes

| Palette | Widget | Purpose and settings |
| --- | --- | --- |
| Dialogs | [Message box](Widget-Message-Box) | Title, content, footer buttons and close behavior |
| Dialogs | [Window](Widget-Window) | Titled content area with configurable header height |
| Custom | [Value spinner](Widget-Value-Spinner) | Labeled text entry with optional plus/minus buttons; numeric range, step, read-only state, placeholder and text-input settings |
| Custom | [Layer view](Widget-Layer-View) | Tree-style list with named nodes, parent IDs, expanded/disabled states, selection, indentation and row height |

**Value spinner** is the current name of the control formerly called a custom text box. Its saved record still uses `textBox` for compatibility. Use a Text area for ordinary free-form text entry.

## Bootstrap components

The Bootstrap palette provides 36 editable native compositions. Each has an [individual component reference](Bootstrap-Components) with an image and code example. They use LVGL widgets and styles; they do not require a browser or execute HTML, CSS, or JavaScript.

| Group | Components |
| --- | --- |
| Structure and navigation | Accordion, Breadcrumb, Button group, Carousel, Collapse, List group, Navbar, Navs and tabs, Offcanvas, Pagination, Scrollspy, Sidebar |
| Feedback and overlays | Alerts, Badge, Close button, Modal, Placeholders, Popovers, Progress, Spinners, Toasts, Tooltips |
| Content and data | Card, Data table, Statistic card, Line chart, Bar chart, Activity feed |
| Buttons and forms | Buttons, Dropdowns, Form controls, Input group, Floating label, Checks and radios, Range, Validation |

Expand a composition in the Hierarchy to edit its document objects. Toast, Card, and Statistic card also expose a **Content** section for editing their principal captions. Those fields update the existing text objects; they do not create a second content model.

These recipes provide presentation and selected local interactions. Supply application data, navigation, validation, authentication, and device actions yourself. For example, Toast has a dismiss control but no automatic timeout or notification queue; Carousel permits swipe/direct slide selection but does not automatically cycle; Validation is an editable visual example, not an application validation service.

## Templates

The Templates palette inserts one of 13 editable layouts at the screen root:

| Template | Starting content |
| --- | --- |
| Admin dashboard | Navigation, metric cards, trend, records and activity |
| Analytics dashboard | Metrics, chart, progress and records |
| Commerce dashboard | Sales chart, orders and activity |
| User management | Search, invite action and records |
| Settings page | Account fields, switches and choices |
| Sign in | Email, masked password and sign-in action |
| Checkout | Billing fields, sample total and continue action |
| Pricing | Plan cards and actions |
| Album | Media placeholder cards |
| Blog | Article content and related content |
| Product | Hero, primary action and feature content |
| Cover | Introductory content and focused action |
| Component gallery | All 36 component recipes in a scrollable reference screen |

Templates contain illustrative data. Resize the screen for a desktop dashboard or adjust the native layout for your target display.

## Editing and integration

All widget roots can be resized from the canvas edges and corners. Parent layouts may determine the final child size or position. Drop a widget onto a supported container to dock it, then use **Undock to screen** when it should move independently. See [Screens and Layout](Screens-and-Layout).

Use the widget's Events section for actions or application callbacks, and use Variables for shared state. See [Widget Properties](Widget-Properties), [Events and Actions](Events-and-Actions), and [Variables and Bindings](Variables-and-Bindings).

Export support depends on the chosen LVGL backend and feature profile. A widget present in the editor does not imply availability in every historical LVGL version. Check export preflight and the generated requirements before deploying; see [Exporting Projects](Exporting-Projects) and [Runtime Libraries](Runtime-Libraries).
