# Importing designs

PanelForge Studio imports Figma frames and supported SquareLine Studio project structures as editable screens. Importing is a starting point: review conversion notes, choose project fonts, and configure application behavior before deployment.

## Choose an import path

| Source | Menu command | Input |
| --- | --- | --- |
| Online Figma design | **File > Import Figma design...** | Figma design/file URL and a personal access token. |
| Local Figma bundle | **File > Import Figma design...** | JSON produced by the included Figma development plugin. |
| SquareLine Studio | **File > Import SquareLine project...** | `.spj`, `.sll`, supported JSON, or the project folder with its companions/assets. |

Both importers offer review before changing the project and support one Undo operation for the completed import. Use **Add screens** when preserving the current design. Select **Replace project** deliberately when the imported design should become the entire project.

## Online Figma import

1. Create a Figma personal access token with **`file_content:read`**. The token's account must have access to the design.
2. Open **File > Import Figma design...** and select **Online Figma link** as the source.
3. Paste the Figma `/design/` or `/file/` link and enter the token. A `node-id` link targets that node/frame; a file link lists available frames.
4. Click **Load from Figma**. Choose one frame or all frames, scale, and whether to include hidden layers.
5. Click **Review conversion**, inspect the notes, and click **Import design**.

Even a public design link requires an API token. Account permissions, quotas, and rate limits apply. Follow the retry interval displayed for a rate-limit error. **Cancel request** stops pending work without changing the project.

The token is masked and retained only in the import window and active request. It is not stored in projects, generated code, logs, or request URLs. Closing the window releases it. Downloaded artwork is embedded; the exported device UI does not need the token or a network connection.

On Linux, online import requires system `libcurl.so.4` and a working CA certificate bundle. Windows uses WinHTTP. The local bundle route avoids API credentials.

## Local Figma export plugin

The application distribution includes the plugin under `integrations/figma`; a source checkout uses `Integrations/Figma`.

1. In Figma Desktop, choose **Plugins > Development > Import plugin from manifest...** and select its `manifest.json`.
2. Select the frames, components, instances, or groups to transfer.
3. Run **PanelForge Studio export** and choose selected frames or the current page's top-level frames.
4. Save the `.figma.json` bundle.
5. In PanelForge Studio, open **File > Import Figma design...**, select **Local Figma JSON**, and load that file.
6. Review the conversion and import it.

The plugin needs no npm build, server, or token. If Figma requires a registered development-plugin ID, create a **Custom UI** development plugin, keep its assigned ID, and replace its generated `code.js`/`ui.html` with the supplied files and manifest settings.

The plugin does not modify the Figma design. Selecting a parent and its descendant exports the parent once. Hidden layers are excluded by default; enable them in both exporter and importer when needed. Binary `.fig` files must first be opened in Figma and exported with the plugin.

### What remains editable

| Figma content | Imported result |
| --- | --- |
| Frames, groups, components, instances | Containers with editable hierarchy and resolved geometry. |
| Plain text | Labels with available font substitutions. |
| Rectangles, circles, simple lines | Native objects where the corresponding properties are representable. |
| Image fills, vectors, gradients, masks, rotations, mixed text, complex effects | Embedded PNG artwork for the affected layer/subtree. |
| Auto layout | Resolved geometry at the exported size; responsive rules require authoring afterward. |
| Prototype interactions, Figma variables, component semantics | Configure behavior and relationships in PanelForge Studio. |

Flattening one complex layer does not require flattening its native parent. Check clipped effects and artwork boundaries in the imported screen.

Figma font files are not included. Choose or import the desired families through [Fonts and images](Fonts-and-Images), then check text fit. Raw Figma REST JSON is accepted, but without rendered artwork bytes some complex layers cannot use image fallback. The plugin bundle is the complete local-transfer route.

### Import limits

The Figma bundle is bounded to 10,000 layers, 24 MiB of encoded PNG data, and 48 MiB of JSON. Raster fallbacks are limited to 4096 pixels per edge and 16 million pixels per image. Split a large design into selected frames if necessary.

## SquareLine Studio import

1. Keep the original project files together, including `Themes.slt`, relative asset folders, and font configuration/source files.
2. Choose **File > Import SquareLine project...**, browse for the `.spj`/`.sll` or project folder, or type its path.
3. Select **Add screens to current project** or **Replace project**.
4. Click **Load and review**. Inspect screen/object/resource counts and conversion warnings.
5. Click **Import project**. Use **Ctrl+Z** to undo the complete import if needed.

Use `.spj` or `.sll` as the starting file. **`.slp` and `project.info` are companion settings files and do not contain the widget tree.**

The importer reads supported SquareLine Studio **1.5/1.6 JSON structures**. It embeds supported relative assets and remaps imported object/resource references when appending screens, including cross-screen action targets. The source files are not modified, and project scripts/code are not executed.

Changing the path or destination invalidates the previous review. Run **Load and review** again. A failed/cancelled conversion leaves the project unchanged.

### Font handling

Keep `assets/fonts/*.fcfg` and original TTF/OTF sources with the SquareLine project. The importer resolves aliases and converts fonts using their configured pixel size, ranges, symbols, and bit depth. Portable font data then travels with the PanelForge project and native C/Protobuf/XML outputs.

Missing font sources produce a warning and use the default font. Custom bitmap fonts in MicroPython require compatible native font-binding support. Review text fit and select replacements before deployment.

### Review unsupported behavior

Review custom callbacks, animations, theme-switching behavior, keyboard bindings, and unavailable properties. Some literal delayed screen transitions retain immediate navigation while reporting the lost delay. Arbitrary expressions and source scripts are not executed to reconstruct behavior.

Conversion limits include 256 screens, 50,000 objects, 64 widget nesting levels, 128 JSON nesting levels, 64 MiB per JSON file, 16 MiB per image, and 64 MiB total encoded assets.

## After either import

1. Check screen dimensions, hierarchy, containers, image bounds, and typography.
2. Configure [events and actions](Events-and-Actions) and [variables](Variables-and-Bindings).
3. Enable the project-level [Advanced Keyboard](Advanced-Keyboard) if imported text fields need it.
4. Validate and run the design, then save it as a PanelForge project.
5. Follow [Exporting projects](Exporting-Projects) and test the selected deployment target.
