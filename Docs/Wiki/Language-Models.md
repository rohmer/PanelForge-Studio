# Language models

A prediction model supplies vocabulary, completions, context suggestions, and autocorrect candidates to [Advanced Keyboard](Advanced-Keyboard). PanelForge Studio can build models from UTF-8 text corpora and compare them before deploying them.

## Choose a workflow

| Goal | Tool |
| --- | --- |
| Use an existing language model | Project keyboard's **Load trie...** or **Language Models > Load model into project...**. |
| Train from existing `.txt` files | **Language Models > Generate language model...**. |
| Compare prediction/correction behavior | **Language Models > Model playground...**. |
| Collect web/Wikipedia corpus text or use the standalone simulator | AdvancedKeyboard's Corpus Workbench tools. |

Keyboard layout languages, bundled model languages, and generator languages are separate lists. A language can have a keyboard layout without a bundled trie or a matching built-in generator profile.

## Generate a model

1. Prepare representative UTF-8 `.txt` corpus files for one language.
2. Open **Language Models > Generate language model...**.
3. Add one or more **Corpus folders**, one per line. Enable **Include subdirectories** if needed.
4. Choose **Trie output file** and an existing destination folder.
5. Choose **Corpus language**.
6. Set the model format, size budget, and training settings.
7. Choose **Generate trie**. Progress, elapsed time, corpus-file counts, and reused caches are shown while it runs.
8. Choose **Load into project**, then select the model in the project's Advanced Keyboard settings.

**Load existing trie...** imports a previously generated model. **Stop** requests cancellation of the active job. Existing output files require replacement confirmation.

![Native language model generator with corpus input, output path, worker settings, and compressed radix format](images/language-model-generator.png)

*Configure corpus folders, model format, and resource budgets before starting generation. This example selects compressed radix v4 and a generic output path; no training job is running.*

The editor generator currently offers English, Spanish, French, German, Greek, Arabic, Hindi, Mandarin Chinese, Bengali, Indonesian, Urdu, and Russian. The five English/Spanish/French/German/Greek profiles use bundled vocabulary filters. Other profiles preserve Unicode words and combining marks; Mandarin counts Han characters.

## Generator settings

| Setting | Guidance |
| --- | --- |
| Worker threads | Default follows hardware concurrency; reduce it when competing for memory or CPU. Accepted range: 1–1024. |
| RAM budget (MiB) | Shared algorithm workspace budget, default 512 MiB; minimum 16 MiB. It is not an OS process-memory ceiling. |
| Model format | Compressed radix v4, Compact v3, or Legacy v2. |
| Prediction scoring | Counts by default. Modified Kneser-Ney is an opt-in radix-only alternative. |
| Model size budget (bytes) | Default 262144. Blank requests unlimited output, subject to training resources. |
| Additional sizes (bytes) | Comma-separated radix budgets, such as `16384,65536,262144`. Reuse one counting/training run for several deployments. |
| Unigrams / Bigrams / Trigrams | Blank uses automatic limits. `0` disables that order. |
| Reuse saved counts | Reuse compatible per-file count caches. |
| Reuse trained models | Reuse compatible combined/ranked/scored artifacts. |
| Keep counts on disk | Use disk-backed counting to reduce workspace pressure. |
| Remove offensive words | Exclude the selected language's listed words/phrases before counting. Enabled by default. |

Settings are retained between generator sessions. Previously saved format/scoring choices are preserved rather than replaced with new defaults.

### Model formats and budgets

| Format | Use | Byte-budget scope |
| --- | --- | --- |
| Compressed radix, NGTR v4 | Current default; compressed paths and indexed lookup; optional smoothed scoring. | Model **plus** lookup index. Minimum 64 bytes. |
| Compact, NGTR v3 | Compatibility with compact readers. | NGTR data only. Minimum 20 bytes. |
| Legacy, NGTR v2 | Older-reader compatibility. | NGTR data only. Minimum 40 bytes. |

Keep an exported radix model and its matching generated index together when deploying standalone files. Importing a trie into a Creator project prepares and embeds its index automatically.

The editor currently limits an imported project model to **16 MiB**. A generator can finish a larger file, but the UI will ask for a smaller budget before embedding it.

### Counts and Modified Kneser-Ney

Counts is the default baseline. Modified Kneser-Ney trains interpolated word-trigram probabilities and pruned backoff for radix models. It can improve contextual next-word ranking, but its metadata and training costs can reduce vocabulary coverage under a small byte budget. Compare both with the language, corpus, device budget, and phrases your users actually use.

More source text does not automatically produce better product predictions. Prefer clean, relevant language data and evaluate completion coverage, common-word ranking, and incorrect automatic replacements together.

### Vocabulary filtering

**Remove offensive words** applies only the selected language's literal list. Matches are excluded before counting all n-gram orders; removed spans break context rather than joining the words around them. Ordinary words containing a matching substring are not automatically banned.

The lists are curated starter data and do not classify context or regional meaning. A missing/empty selected list is reported as an error when filtering is enabled. Disabling the checkbox preserves original vocabulary; regenerate to change an existing model. Cache identities include the list contents and filter choice.

## Keep generation efficient

Keep count/training cache reuse enabled for repeat runs and size experiments. Use **Additional sizes** to avoid recounting the corpus for each output tier. Temporary data lives in local application storage even when the final model goes to a network/synced folder.

Use a local disk with adequate free space for disk-backed counts. Lower worker count or the RAM budget when the machine is under pressure. Keep the corpus stable during a training run and avoid placing generated text inside the input corpus folders.

Native tools and current formats are maintained in the shared AdvancedKeyboard dependency. Old compatibility tools and formats remain available for existing workflows; they are not the default performance path for large corpora.

## Compare in Model playground

Open **Language Models > Model playground...** and type representative phrases into the shared sample field. The playground compares two model columns using the same cursor position and preceding context.

Choose a project model or open an external model in each column. The display reports model/index bytes, workspace bytes, node count, suggestions, the candidate correction, confidence, and whether it meets the selected threshold. Move the cursor into a word to inspect its current prefix and context. **Load into project** makes a chosen model available for the project's keyboard.

A practical comparison set includes:

| Input | What to review |
| --- | --- |
| Common prefixes | Completion coverage and ordering. |
| Two-word contexts | Useful next-word predictions. |
| Typical typing mistakes | Correction candidate and confidence. |
| Correct uncommon names/terms | False corrections. |
| Accents, combining marks, script-specific input | Normalization and target rendering. |
| Numbers, identifiers, passwords | Protected-input behavior in the actual keyboard. |

The playground is a model inspection tool. Test final behavior with F6 and on the target device, including display fonts, input mode, multilingual switching, and the production autocorrect threshold.

## Corpus Workbench and standalone tools

Corpus Workbench combines web crawling, Wikipedia XML extraction, trie generation, and a keyboard simulator in the AdvancedKeyboard repository. These managed desktop frontends require Windows and .NET 8 desktop tooling. The native generator builds on Windows, Linux, and macOS with CMake and a C++17 compiler.

Collection profiles differ in preprocessing requirements. Some use Unicode boundary fallback without Java; original OpenNLP collection profiles require JDK 17+ and separately prepared models. Downloaded corpora, Java/model caches, and other large working resources are not bundled with Creator.

For source builds, initialize the pinned dependency and use its `tools/README.md` and `tools/NativeTrieGenerator/README.md` for current standalone commands. Shared trainer, codec, layout, and model changes belong in AdvancedKeyboard rather than a duplicate Creator or ESP-OS tool tree.

See also: [Advanced Keyboard](Advanced-Keyboard), [Fonts and images](Fonts-and-Images), [Exporting projects](Exporting-Projects), and [Troubleshooting](Troubleshooting).
