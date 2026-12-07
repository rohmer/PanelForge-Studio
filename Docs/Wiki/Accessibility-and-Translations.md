# Accessibility and translations

Use the Problems panel to find usability issues while you design. These checks provide actionable guidance; they do not certify an interface's accessibility.

## Review Problems

Open **View > Problems**. Analysis runs after a short pause when the document changes. Use **Check now** to force an update and filter for errors or warnings. Click a finding to select its screen and widget.

Available quick fixes include enlarging a small touch target to 44 pixels, restoring natural focus order, clearing an invalid variable binding while keeping the variable, and removing actions with broken references. Fixes participate in Undo/Redo. If the document changed, the panel refreshes before applying a fix.

## Touch targets and geometry

Check interactive controls at the intended physical size and resolution. A control can look comfortable on a zoomed desktop canvas while remaining too small on a touch panel. Review bounds, clipping, overlap, and container scrolling in a native-size preview and on hardware.

## Contrast

Contrast analysis compares text against a known opaque solid background, using an advisory minimum of 4.5:1 by default. Translucent, gradient, and image backgrounds are skipped when a simple solid-color calculation would be misleading.

Themes provide coordinated color tokens, but local styles and content can change the result. Review disabled, selected, pressed, and focused states as well as the default state. A project can store a custom threshold in `base.accessibility.minimumContrast`.

## Keyboard focus order

Use the **Focus order** tab to configure the selected control's order:

| Value | Meaning |
| --- | --- |
| Natural order | Remove the explicit override |
| Nonnegative integer | Explicit priority before naturally ordered controls |
| `-1` | Exclude the control and its internal focusable descendants |

Validation identifies duplicate/invalid priorities and explicit order on hidden or disabled controls. The stored property is `base.accessibility.tabIndex`; portable runtime focus helpers apply it to LVGL focus groups, including the input targets inside composite controls.

## Maintain translated text

The **Translations** tab stores locale text and assigns a translation key to a selected widget.

1. Enter a locale, key, and translated text.
2. Use **Assign key and save** to assign the key and save that locale entry.
3. Use **Save translation** to change a locale entry without reassigning a widget.
4. Use **Load saved text** to retrieve an existing value for editing.

Typing alone does not commit these changes. Authored widget text remains its fallback. The validation editor does not silently replace screen content or switch Advanced Keyboard languages.

The project data has this shape:

```json
{
  "translations": {
    "defaultLocale": "en",
    "locales": {
      "en": { "settings.title": "Settings" },
      "fr": { "settings.title": "Paramètres" }
    }
  }
}
```

The selected widget stores `base.translationKey`, such as `settings.title`. This fragment describes metadata rather than a complete importable project or an automatic runtime locale-switching API.

## Check fit and glyph coverage

Validation checks missing locale entries, prepared-font glyph coverage, and translated text that does not fit its actual content area. Font-dependent checks use the live editing screen; navigate to another screen to check its resolved fonts and layout.

Labels use wrapping measurements; buttons and single-line text fields use single-line width. Prepare all required glyphs in [Fonts and images](Fonts-and-Images), allow space for longer translations, and verify the device's font/rendering configuration for complex scripts.

Keyboard language profiles and UI translations serve different purposes. A French prediction trie does not translate labels, and a translated label does not automatically select a keyboard profile.
