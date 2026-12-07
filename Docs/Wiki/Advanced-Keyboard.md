# Advanced Keyboard

Advanced Keyboard provides on-screen input, language-specific layouts, suggestions, optional autocorrect, and spelling marks. Configure it once at project level; it appears when an editable text field is selected during runtime.

## Enable the keyboard

1. Select **Project** above the screen list in the Screens pane.
2. In **Properties > Object**, enable **Advanced Keyboard**.
3. Choose its language, prediction trie, and optional correction settings.
4. Add a Text Area or Value spinner to a screen.
5. Choose **Run (F6)** and click the editable field.

The keyboard is hidden from the design canvas and Hierarchy. New projects do not require an Advanced Keyboard widget or a manual target connection. Existing projects with legacy per-widget keyboards remain supported.

![Project Properties with Advanced Keyboard enabled and English and French language profiles selected](images/project-keyboard-settings.png)

*Select Project above Screens to enable the keyboard and choose supported language profiles. Prediction models are assigned separately for each language.*

The focused text field is the typing target. Selecting another field switches targets and preserves both fields' text. The editor temporarily scrolls the target above the keyboard and restores the viewport when it closes. This does not alter saved layout coordinates.

The keyboard stays open when focus moves elsewhere. Press **Enter** to commit the current word, send the field a Ready event, and close it. Enter does not insert a newline. Use **X** to dismiss it. Clicking an editable field again reopens it.

## Project settings

| Setting | Purpose |
| --- | --- |
| Language / Default language | Choose the initial layout and language profile. |
| Support multiple languages | Enable a selectable set of language/trie profiles. |
| Trie size | Import an available bundled corpus tier for the selected language. |
| Prediction trie | Select built-in English, an imported project model, or None. |
| Load trie... | Import a specific NGTR v2, v3, or compressed radix v4 model. |
| Right-to-left display | Apply RTL input direction while that profile edits a target. |
| Highlight misspelled words | Underline words missing from the selected trie. Off by default. |
| Autocorrect | Enable eligible correction at word boundaries. |
| Autocorrect confidence (%) | Minimum confidence for automatic acceptance; defaults to 90%. |
| Key colors / radius | Adjust keyboard appearance. |
| Keyboard height | Blank uses automatic sizing; a pixel value is constrained to the screen. |

Disabling Advanced Keyboard preserves its settings for later use.

![English keyboard profile showing the prediction trie, Load trie button, autocorrect, and spelling options](images/keyboard-autocorrect-settings.png)

*The English profile uses its built-in trie. Load trie imports a custom model; the adjacent options control autocorrect and spelling marks for text input.*

## Languages and switching

Layout options include English (US), Spanish, French, German, Italian, Portuguese, Mandarin Chinese (Pinyin), Arabic, Hindi, Bengali, Indonesian, Urdu, Russian, and Greek.

For multilingual input:

1. Enable **Support multiple languages**.
2. Check each language the user should be able to select.
3. Configure the trie, size, and direction for each profile.
4. Select the **Default language**.

With at least two enabled languages, a square **globe key** appears beside the space bar. It opens a list containing only the enabled languages. Choosing one switches the keys and prediction trie while retaining the current text field, text, and cursor. Switching can be repeated throughout the editing session.

![Advanced Keyboard in Run mode with the active text field visible above its suggestion row and letter keys](images/advanced-keyboard-runtime.png)

*A 480 × 320 runtime preview with English suggestions, a spelling underline, the globe key beside Space, and the X close control. The active text field remains visible above the keyboard.*

A single enabled language has no globe key. Numeric input also hides it. Runtime language selection does not rewrite the project's saved default. Disabling multilingual support retains editable profiles in the project but exports only the default profile.

Arabic and Urdu enable RTL display by default. The active target's authored direction is restored when the keyboard closes or switches targets. Saved Unicode text remains in logical order.

## Prediction tries

The bundled model catalog provides language-dependent 16 KiB, 64 KiB, 256 KiB, and 4 MiB tiers. Bundled corpus models cover English, Spanish, French, German, Portuguese, Greek, Arabic, Hindi, and Mandarin Chinese. Availability is shown in the inspector; not every keyboard language has a bundled corpus model.

A new keyboard starts with the built-in English dictionary. **None** disables predictions. Use **Load trie...** for your own vocabulary or for a language without a bundled corpus model. Changing to a language without a bundled model clears another language's corpus selection instead of using the wrong vocabulary. Single-language layout changes retain an explicitly loaded custom trie.

Selecting a bundled model or loading a file imports its data and index into the project. The project is portable and does not retain a requirement for the original corpus path. Identical model assets are shared. Model-size labels describe a corpus tier; inspect the actual model and index byte counts when budgeting memory.

Deployable exports include models referenced by the default profile or enabled language list. The editable project can retain other imported choices. See [Language models](Language-Models) to build or compare a custom trie.

## Text input modes

Set **Input mode** in each Text Area or Value spinner's own properties.

| Mode | Accepted input and keyboard |
| --- | --- |
| Alpha Numeric | Unrestricted default, subject to the field's other character/length limits. |
| Upper case | Letters are converted to uppercase; letter keys stay uppercase. |
| Lower case | Letters are converted to lowercase; letter keys stay lowercase. |
| Numeric | Digits `0`–`9` and one decimal point; dedicated digit/decimal/delete keypad. |

Enter and X remain available on the numeric keyboard. Input restrictions also apply to paste and physical keyboard input. Selecting another field changes the keyboard mode automatically. Password fields suppress suggestions, spelling marks, and autocorrect.

## Suggestions, spelling, and autocorrect

Type a prefix to see word completions. After a word, the model can use up to two preceding words for next-word suggestions. Tap a suggestion to accept it.

Enable **Highlight misspelled words** to show a red squiggle beneath a word absent from the selected trie. Click within a marked word to position its cursor, then tap a suggested replacement. The entire current word is replaced. Spelling marks are inactive with None selected and are suppressed for numeric/password fields.

Autocorrect evaluates virtual and physical word boundaries, including Space, Enter, and punctuation. The default threshold is **90%**. The best correction is bold when it qualifies; Space accepts it as the completed word. Lower-confidence candidates remain available for explicit selection. Existing projects retain their explicitly configured confidence thresholds.

Numeric/protected words and programmatic text changes are not automatically corrected. Choose a matching language trie and test representative names, technical words, and abbreviations before enabling automatic replacement in a product.

## Character and Pinyin input

Tap Shift for one uppercase insertion. Double-tap within 300 ms to lock it, then tap again to unlock. Hold a character key for available accented/alternate characters. **#@!** opens symbols, **=\<** opens the second page, **123** returns to the first page, and **ABC** returns to letters. Backspace handles UTF-8 text.

Mandarin uses Pinyin composition and paged Chinese-character candidates. Type a syllable, select a candidate, or press Space to accept the first visible candidate. Enter commits and closes. X discards uncommitted Pinyin. Composition is cleared when switching target/language or entering a password field. Committed Han text uses character-based contexts and predictions without Latin word spacing.

## Fonts, memory, and runtime support

Key labels/candidates use bundled language fonts. The target field retains its selected font; choose a font containing the script's glyphs. Native renderer support has limits: full Arabic/Urdu contextual shaping and Hindi/Bengali conjunct/mark positioning are not guaranteed. The Windows keyboard simulator uses OS text shaping and can look different from native device rendering.

The native keyboard requires the bundled LVGL 9.6 backend. C exports include the C++17 prediction engine, constant model/index data, and a C API. Projects with referenced models work without the source corpus folder.

Advanced Keyboard is not exposed by the pinned official MicroPython binding. An active project keyboard requires native C or Protobuf/XML output; use the standard Keyboard widget for a compatible MicroPython design.

On ESP32, including Arduino, model/index allocations prefer enabled and initialized PSRAM. Keyboards sharing a model use one model copy. If PSRAM is absent or cannot fit, embedded loaders can borrow immutable flash data; file loaders retain owned bytes. Each keyboard retains its own inference workspace. Inference itself performs no heap allocations.

**Screen Memory** includes the largest enabled keyboard layout and unique fonts needed by enabled languages. Its estimate excludes prediction model bytes and engine workspace; include those separately in the device memory budget.

Bind application String variables to the target field's Text property. Applications integrating the native keyboard directly can use `lv_advanced_keyboard_bind_textarea`, `lv_advanced_keyboard_set_predictor`, and `lv_advanced_keyboard_set_language_profiles`. Borrowed model/index bytes must stay alive, and keyboard/LVGL calls run on the UI thread.

## Native integration example

**Creator projects need no manual keyboard creation:** enable Advanced Keyboard in Project settings and let the export/runtime create and bind it. The following example is for an application integrating the canonical AdvancedKeyboard library directly with LVGL 9.6. Initialize LVGL, display/input drivers, and a manual-layout parent first; a 480 × 320 screen gives this example room for its field and keyboard.

```c
#include <lvgl/lvgl.h>
#include <lv_advanced_keyboard.h>

lv_obj_t *docs_create_native_keyboard(lv_obj_t *parent)
{
    lv_obj_t *field = lv_textarea_create(parent);
    if (!field) return NULL;
    lv_obj_set_size(field, LV_PCT(90), 44);
    lv_obj_align(field, LV_ALIGN_TOP_MID, 0, 16);
    lv_textarea_set_one_line(field, true);
    lv_textarea_set_placeholder_text(field, "Device name");

    lv_obj_t *keyboard = lv_advanced_keyboard_create(parent);
    if (!keyboard) {
        lv_obj_delete(field);
        return NULL;
    }
    lv_obj_set_size(keyboard, LV_PCT(100), 192);
    lv_obj_align(keyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
    if (!lv_advanced_keyboard_bind_textarea(keyboard, field)) {
        lv_obj_delete(keyboard);
        lv_obj_delete(field);
        return NULL;
    }
    return keyboard;
}
```

The keyboard starts hidden and opens when the bound field is focused or clicked. Binding another Text area lets the same keyboard follow that field too. `lv_advanced_keyboard_set_textarea()` can explicitly activate a bound target when the application needs it.

Typing does not require a prediction model. Suggestions, spelling checks, and autocorrect require an attached canonical predictor. A full build normally starts with its optional built-in English model. For a custom model, attach a prepared predictor with `lv_advanced_keyboard_set_predictor()` or configure language profiles with their matching trie/index resources. Selecting a layout alone does not translate or replace a prediction model.

The parent owns both objects; the keyboard borrows its target and never owns its text buffer. Keep the parent/display alive while using the controls. A custom predictor must remain alive until detached; borrowed model/index bytes must outlive the active configuration. Run these calls on the LVGL thread and retain normal tick/timer processing. The dependency's C API requires linking its portable C++ implementation; it is not supplied by an arbitrary upstream LVGL build.

Shared keyboard code, tools, and models are maintained in the pinned AdvancedKeyboard dependency; Creator owns its inspector and editor integration. Exported source snapshots are generated deliverables. Make shared implementation changes in AdvancedKeyboard and regenerate those outputs.

See also: [Widget properties](Widget-Properties), [Fonts and images](Fonts-and-Images), [Variables and bindings](Variables-and-Bindings), [Language models](Language-Models), and [Runtime libraries](Runtime-Libraries).
