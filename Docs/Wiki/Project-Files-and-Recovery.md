# Project files and recovery

Save an editable project as your design source, and export device documents or generated source when you are ready to deliver it. Recovery snapshots protect work in progress without overwriting the saved project.

## File roles

| File or output | Role |
| --- | --- |
| Editor `.json` | Editable screens, widget settings, asset libraries, variables, and authoring metadata |
| Device `.pb` | Protobuf document for the selected runtime target |
| PanelForge `.xml` | The project's own runtime XML representation |
| Generated source folder | C or MicroPython output for integration; regenerate from the editor project |
| Component-library `.json` | Portable reusable component definitions and supporting assets |
| Trie/model file | Prediction dictionary/model loaded into the project keyboard catalog |

The Open dialog accepts editor JSON, Protobuf, and PanelForge XML. Device exports can omit editor-only metadata, so retain the original editor JSON when you need to preserve the full authoring workflow. PanelForge XML is separate from LVGL Pro XML. See [Exporting projects](Exporting-Projects).

## Save and Save As

**File > Open project...** / **Ctrl+O** and **Save project as...** / **Ctrl+Shift+S** use the operating system's file picker. Cancelling keeps the current document.

**Save project** / **Ctrl+S** writes to the current editor JSON path. An untitled project or a project opened from Protobuf/XML uses Save As with a suggested `.json` name. Exporting does not change the editable project's saved path.

A `*` in the title marks unsaved changes. New, Open, Recent projects, Exit, and native window close prompt you to Save, Discard, or Cancel when needed. Undoing back to the saved document clears its edited state.

## Asset portability

Prepared bitmap fonts, imported images, and bundled project trie resources travel with the project data. Stable library IDs connect widgets to their assets.

Original local font sources are needed when preparing another size or glyph set. Existing prepared font data can still be loaded and exported without the original file. Built-in sources resolve by catalog ID on another installation. See [Fonts and images](Fonts-and-Images).

Named device-tool commands can depend on installed SDKs, local paths, credentials, and board connections. Saving those settings does not install the associated toolchain on another computer.

## Recovery snapshots

Interactive sessions write a changed document to a separate `recovery.json` every 30 seconds by default and when the editor loses focus. **View > Workspace preferences...** adjusts the interval from 10 to 300 seconds.

A snapshot never replaces the project file. A successful save or an explicit discard clears that session's snapshot. After an interrupted session, the editor offers:

| Choice | Result |
| --- | --- |
| Recover | Restore the snapshot as an unsaved document for inspection and explicit saving |
| Discard snapshot | Remove that recovery candidate |
| Exit | Leave it available for another launch |

A malformed recovery file stays on disk for inspection. The workspace preferences show session-storage errors. A process lock prevents two editors from writing the same session storage; if unavailable, ordinary editing and save prompts still work, while autosave and remembered preferences may be unavailable for that instance.

## Storage locations

| Platform | Session storage |
| --- | --- |
| Windows | `%LOCALAPPDATA%\LVGL_UI_Creator\Session` |
| Linux | `$XDG_STATE_HOME/LVGL_UI_Creator`, or `~/.local/state/LVGL_UI_Creator` when unset |
| macOS | `~/Library/Application Support/LVGL UI Creator/Session` |
| Explicit override | The directory in `UICREATOR_SESSION_DIR` |

These compatibility names are intentional. Workspace state includes panel visibility/sizes, zoom, grid/snapping/guides, and recent paths. It is separate from device project content. The editor remembers up to eight successfully opened/saved projects.

## Updates

The app checks for a newer stable GitHub release in the background at startup. It opens the update dialog when an update is found. A current installation or a failed network check does not interrupt startup.

Use **Help > Check for Update** for an explicit check. **Download release** selects the running app's OS and architecture, supports cancellation, and verifies the expected package size and SHA256. The default destination is Downloads; **Choose folder...** selects another location. After downloading, open the folder and run the installer or unpack the supported archive.

For the first upgrade from an old LVGL UI Creator release, obtain the PanelForge Studio installer from [GitHub Releases](https://github.com/rohmer/PanelForge-Studio/releases). Older updater clients can still enforce the former repository URL.
