# Themes and components

Themes coordinate appearance across screens. Reusable components share a widget group's design while preserving instance-specific placement and overrides.

## Preview and apply a theme

1. Open **Assets > Theme gallery...**.
2. Select a palette tile. The current gallery offers 66 light/dark palettes.
3. Review **Sample controls**, including native buttons, text field, dropdown, slider, switch, checkbox, and progress bar.
4. Change **Preview content** to **Your current screen** to inspect the actual design.
5. Choose **Apply to project** or **Apply to selection**. For a larger review, use **Preview and apply**, followed by **Apply preview** or **Cancel preview**.

![Theme gallery showing coordinated light and dark palettes, a live sample-controls preview, and project or selection application commands](images/theme-gallery.png)

*The gallery previews real controls in the selected palette. The shared-token controls below the preview adjust its coordinated colors.*

Previewing, switching preview content, or cancelling does not change the project. Applying is undoable. Preview sample controls are never inserted into your screen. Project themes also supply defaults for newly created widgets and Bootstrap components.

The gallery spans restrained neutrals, high-contrast palettes, technical blues, botanical greens, and warmer editorial styles. Examples include Porcelain, Midnight Slate, Architect, Signal Paper, Signal Night, Blueprint, Vault, Bloom, Lagoon, Graphite, Aurora, and Cloudberry, with light/dark variants where offered.

## Shared design tokens

Each palette defines background, surface, text, muted text, primary, accent, success, warning, error, border, and text-on-primary colors, plus corner radius and spacing.

Edit **Shared design tokens**, then use **Update shared token** to update participating objects together. Colors use `#RRGGBB`; spacing and radius accept whole numbers from `0` to `128`.

| Change | Result |
| --- | --- |
| Update a shared token | Participating widget properties update across the project |
| Edit a themed property directly in Properties | That property becomes a local override |
| Reset selected override | Reconnect only that property to its shared token |
| Explicitly reapply the palette | Restore the palette's bindings for affected styles |

**Selected style inheritance** distinguishes **shared token** from **local override**. Use **Refresh selected styles** after changing selection. Theme application preserves authored content, geometry, and fonts; code widget colors remain independently controlled.

Saved projects retain palette selection, tokens, and bindings. Device exports resolve the result to concrete LVGL styles. A runtime does not need the desktop theme editor or gallery.

## Create a reusable component

1. Select a widget or parent container. Capturing a parent includes its descendants.
2. Open **Assets > Reusable components...**.
3. Enter a name and choose **Capture selection**. The existing group remains editable.
4. Select the definition and choose **Insert linked instance**.
5. Place and edit the new instance as needed.

Use the library's name search and thumbnail to identify a definition. Thumbnail browsing is read-only and does not run its application actions.

## Update instances safely

Edit a linked instance, select it, and choose **Update selected master**. Review changed properties and added/removed widgets, then confirm with **Apply master update**. The update propagates to linked instances on all screens; placement and per-property overrides remain instance-specific.

**Detach selected instance** converts it to ordinary widgets. **Rename definition** changes the library name. **Delete unused** removes a definition with no linked instances.

Duplicating an entire instance creates another linked instance. Duplicating only part of one creates ordinary widgets. After removing a referenced widget from a master, review Problems for any remaining external references.

## Share a component library

**Export library** writes definitions and the project's font, image, and trie assets to a portable JSON bundle. **Import library** assigns fresh component IDs; compatible existing asset IDs can be reused. Conflicting asset IDs are rejected rather than replacing an asset already used by the destination project.

Exported definitions retain their captured concrete appearance. Apply the destination palette when the imported controls should participate in its tokens. The destination LVGL target must support the component's widgets.

## Review readability

Palette contrast checks cover selected text/surface color pairs. Local colors, images, overlays, disabled states, and authored content still need review. Use [Accessibility and translations](Accessibility-and-Translations) to check the actual screen.
