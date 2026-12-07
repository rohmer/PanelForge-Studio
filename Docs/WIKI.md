# GitHub Wiki source and publishing

The professional user and integration documentation lives in [`Wiki/Home.md`](Wiki/Home.md). The `Wiki` directory is the publication payload: workflow guides, individual widget/component references, `_Sidebar.md`, `_Footer.md`, and PNG images. Page links use GitHub Wiki slugs, such as `[Widgets](Widgets)`, rather than repository-relative `.md` paths.

The published documentation is available in the [PanelForge Studio Wiki](https://github.com/rohmer/PanelForge-Studio/wiki). Publishing these pages is a separate Git operation from committing the application repository.

## Validate the source

From the repository root, with Python 3.10 or newer:

```sh
python Docs/validate_wiki.py
git diff --check -- Docs README.md
```

The checker verifies required pages, a single title per content page, balanced code fences, internal page/fragment links, Markdown/HTML image paths, navigation coverage, and reachability from Home. The two widget catalogs also require an individual image and a C/C++ example for each of 44 widgets and 36 Bootstrap components. It uses only the Python standard library and never accesses the network or changes files. It does not validate external URL availability or compile documentation examples; those sources are maintained in [`widget-examples`](widget-examples/README.md).

## Publication layout

Copy the **contents** of `Docs/Wiki` into the wiki repository root:

```text
Home.md
_Sidebar.md
_Footer.md
Widgets.md
Events-and-Actions.md
Variables-and-Bindings.md
...other topic pages...
images/
    advanced-slider-float.png
    font-picker.png
    time-picker-popup.png
    widgets/
        arc.png
        advanced-slider.png
        bootstrap-card.png
        ...other widget/component images...
```

Do not publish this maintenance guide or the validation script as user-facing wiki pages. GitHub recognizes `_Sidebar.md` and `_Footer.md` as navigation files. See [GitHub's sidebar/footer documentation](https://docs.github.com/en/communities/documenting-your-project-with-wikis/creating-a-footer-or-sidebar-for-your-wiki).

## Initialize the destination

Enable Wiki in the repository settings if necessary. Create an initial **Home** page through the [repository Wiki](https://github.com/rohmer/PanelForge-Studio/wiki) before cloning a new wiki repository. A wiki has its own `.wiki.git` remote, and only its default branch is published. See [GitHub's local wiki workflow](https://docs.github.com/en/communities/documenting-your-project-with-wikis/adding-or-editing-wiki-pages).

Use an account with permission to update the wiki. Keep this checkout separate from the application repository's `.git` directory. If it already contains documentation, inspect differences and reconcile edits before replacing pages with the same names.

## Publish from Windows

Run from the application repository root. Use an unused destination for the first clone:

```powershell
New-Item -ItemType Directory -Path build/wiki-publish -Force | Out-Null
$wikiCheckout = Join-Path (Get-Location) 'build/wiki-publish/PanelForge-Studio.wiki'
git clone https://github.com/rohmer/PanelForge-Studio.wiki.git $wikiCheckout
```

For subsequent publications, use the existing checkout and pull its latest changes first. Stop and resolve any conflicts:

```powershell
git -C $wikiCheckout status --short
git -C $wikiCheckout pull --ff-only
python Docs/validate_wiki.py
Get-ChildItem -LiteralPath Docs/Wiki -Filter '*.md' -File |
    Copy-Item -Destination $wikiCheckout
Copy-Item -LiteralPath Docs/Wiki/images -Destination $wikiCheckout -Recurse -Force
git -C $wikiCheckout diff --check
git -C $wikiCheckout status --short
git -C $wikiCheckout diff
```

Review the complete changes, including new untracked pages and images, then publish:

```powershell
git -C $wikiCheckout add -- '*.md' images
git -C $wikiCheckout commit -m 'Document PanelForge Studio workflows, widgets, and integration'
git -C $wikiCheckout push
```

These commands do not delete unrelated wiki pages. If a topic was intentionally renamed or removed, handle the old page explicitly after reviewing incoming links. Do not force-push over another contributor's edits.

## Publish from Linux or macOS

From the application repository root, use a separate unused path for the first clone:

```sh
mkdir -p build/wiki-publish
WIKI_CHECKOUT="$PWD/build/wiki-publish/PanelForge-Studio.wiki"
git clone https://github.com/rohmer/PanelForge-Studio.wiki.git "$WIKI_CHECKOUT"
```

On later runs, set `WIKI_CHECKOUT` to the existing checkout. Ensure it is clean before pulling and copying:

```sh
git -C "$WIKI_CHECKOUT" status --short
git -C "$WIKI_CHECKOUT" pull --ff-only
python3 Docs/validate_wiki.py
cp Docs/Wiki/*.md "$WIKI_CHECKOUT/"
mkdir -p "$WIKI_CHECKOUT/images"
cp -R Docs/Wiki/images/. "$WIKI_CHECKOUT/images/"
git -C "$WIKI_CHECKOUT" diff --check
git -C "$WIKI_CHECKOUT" status --short
git -C "$WIKI_CHECKOUT" diff
```

After reviewing new and changed files:

```sh
git -C "$WIKI_CHECKOUT" add -- '*.md' images
git -C "$WIKI_CHECKOUT" commit -m 'Document PanelForge Studio workflows, widgets, and integration'
git -C "$WIKI_CHECKOUT" push
```

## Review the published result

Open Home and follow the sidebar links. Check tables, code fences, fragment links, screenshots, and Mermaid diagrams. Verify that relative image URLs resolve within the wiki checkout. The image/link syntax is described in [GitHub's wiki content guide](https://docs.github.com/en/communities/documenting-your-project-with-wikis/editing-wiki-content).

The main repository links to the public Wiki and the in-repository source. Committing application files alone does not update the separate wiki repository.

## Keep documentation aligned with features

Update the source pages in this repository alongside application changes, review them with the code, then publish the matching revision to the wiki. Do not maintain an independently edited copy that silently diverges from these pages. Bring peer-authored wiki edits back into this source before the next publication.

| Subject | Main implementation/reference sources |
| --- | --- |
| Workspace, menus, shortcuts, recovery | `UICreator/Windows/{Menus,UI,Documents,ProductWindows}.cpp`, `UICreator/SESSION.md` |
| Widget inventory and properties | `UICreator/Windows/ToolTray.cpp`, widget factories, property inspectors, serialization records |
| Slider, Time Picker, advanced controls | `LVSerial/Serialization/AdvancedControlsRuntime.h`, `AdvancedControls.h`, C/MicroPython generators, editor integration tests |
| Events and variables | `UICreator/Events.md`, `Variables.md`, interaction editor, `LVVariable.cpp`, `Runtime/INTERACTIONS.md` |
| Keyboard and language models | `Integrations/AdvancedKeyboard/README.md`, `UICreator/AdvancedKeyboard.md`, canonical dependency documentation |
| Fonts, symbols, images | Native asset/converter source, built-in catalog, `Docs/Symbol-widgets.md` |
| Themes, components, previews | `Docs/Themes-and-components.md`, `Responsive-previews.md`, `ProjectDesign.h` |
| Accessibility and translations | `UICreator/Validation/README.md`, validation implementation |
| Imports | `Integrations/Figma/README.md`, `Integrations/SquareLine/README.md`, importer source |
| Exports, runtime, memory | `CodeGeneration` guides/source, `Runtime` guides/public headers, `SimWindow.cpp` |
| Builds and delivery | `BUILD.md`, `Tests/README.md`, `Docs/CI.md`, current packaging scripts |

Read `AGENTS.md` and the keyboard integration authority before changing shared keyboard code. Documentation does not create another maintained implementation or trie copy.

## Screenshot provenance

Screenshots are real native editor renders, converted losslessly from BMP to PNG. They are not mockups. Every image is inspected for legibility, correct application state, and private information before publication.

| Wiki image | Capture source under `build/windows-architectures/x64` |
| --- | --- |
| `images/advanced-slider-float.png` | `advanced-slider-editor-tests/advanced-slider-float-editor.bmp` |
| `images/font-picker.png` | `font-picker-tests/font-picker.bmp` |
| `images/time-picker-popup.png` | `time-picker-editor-tests/time-picker-popup.bmp` |
| `images/theme-gallery.png` | `theme-gallery-tests/gallery.bmp` |
| `images/symbol-button-resizing.png` | `symbol-widget-tests/symbols.bmp` |
| `images/screen-add-menu.png` | `screen-panel-tests/context-menu.bmp` |
| `images/clock-widget.png` | `clock-editor-tests/clock-editor.bmp` |
| `images/variable-widget-connection.png` | `variables-editor-tests/variables-binding.bmp` |
| `images/persistent-setting-connection.png` | `persistent-settings-editor-tests/persistent-settings-editor.bmp` |

Additional captures use a temporary documentation driver linked against the current native editor objects. Its sample project uses Ocean Mist, a Float setpoint, two text fields, a saved widget-value action, and project-level keyboard profiles. The driver changes only its isolated editor instance and capture session; it does not alter the production application or shared keyboard source.

| Wiki image | Capture source under `build/wiki-captures` |
| --- | --- |
| `images/editor-workspace.png` | `output-polished/editor-workspace.bmp` |
| `images/events-widget-value.png` | `output-final/events-widget-value.bmp` |
| `images/variable-settings.png` | `output-final/variable-settings.bmp` |
| `images/project-keyboard-settings.png` | `output-final/project-keyboard-settings.bmp` |
| `images/keyboard-autocorrect-settings.png` | `output-final/keyboard-autocorrect-settings.bmp` |
| `images/export-c-preflight.png` | `output-final/export-c-preflight.bmp` |
| `images/language-model-generator.png` | `output-final/language-model-generator.bmp` |
| `images/advanced-keyboard-runtime.png` | `output-final/advanced-keyboard-runtime.bmp` |

Mermaid diagrams describe variable fan-out, export routes, runtime ownership, and the distinction between estimates and measured memory. Keep diagram labels aligned with current APIs and platform support.

## Individual widget images and examples

`widget-catalog.json` maps every addable widget to its dedicated page and image. `widget-examples/bootstrap-catalog.json` maps the 36 component recipes to actual enum names and IDs. Images under `Wiki/images/widgets` are 720 × 480 native LVGL renders made with the same widget factories and recipe implementation used by the editor. Their titles, category labels, example data, and neutral presentation frames are rendered by LVGL too. They are illustrative control renders rather than screenshots of the full desktop workspace.

The captures are produced in `build/widget-reference/output/images`; reviewed recaptures in `output-fixes/images` and `output-gauge/images` override only the corresponding examples. Arc enables its initially hidden Indicator style; Gauge uses a contrasting needle; Scrollspy uses a wider navigation bar; Popover and Tooltip show their expanded content. These are capture-instance settings, with no application implementation changes.

The individual reference pages contain complete C functions. Native examples are checked against bundled LVGL 9.6 headers, while generated-UI examples are checked against an actual exported `ui.h`. Keep each page's code synchronized with its file under `widget-examples`, and retain explicit prerequisites for authored variables, saved object IDs, buffers, and source lifetimes. Passing a compile check verifies API names and types; it does not replace device integration testing.

Refresh the matching integration scenario when the UI changes, inspect the result, and replace only the relevant image. Keep screenshots free of credentials, personal project content, and transient error dialogs.
