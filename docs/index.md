---
generator: doxide
---


# BronzeCore

Allocation-free Vietnamese composition engine.

## Types

| Name | Description |
| ---- | ----------- |
| [BronzeCore](BronzeCore/) | Composition state for one input stream. |
| [BronzeCoreKeymap](BronzeCoreKeymap/) | Caller-owned keymap. |
| [BronzeCoreMergeStatus](BronzeCoreMergeStatus/) | Result of merging rules into two caller-owned output buffers. |
| [BronzeCoreMergeResult](BronzeCoreMergeResult/) | Rule counts returned by bronzecore_merge_rules(). |
| [BronzeCoreEdit](BronzeCoreEdit/) | Edit delta returned by the edit API. |
| [BronzeCoreHistory](BronzeCoreHistory/) | Caller-owned optional undo stack. |
| [BronzeCoreKeyIndex](BronzeCoreKeyIndex/) | Optional shared ASCII index over an immutable keymap. |
| [BronzeCoreUndoLog](BronzeCoreUndoLog/) | Caller-owned LIFO undo log. |

## Type Aliases

| Name | Description |
| ---- | ----------- |
| [BronzeCoreRule](#BronzeCoreRule) | Packed rule: trigger key plus source and destination characters. The low byte is the ASCII trigger. The high byte holds source and destination nibbles; source 0 is a tone, source 14 a horn pair, and source 13 the letter d.  |

## Macros

| Name | Description |
| ---- | ----------- |
| [BRONZECORE_CFG](#BRONZECORE_CFG) | Pack a field value into a configuration. |
| [BRONZECORE_GET](#BRONZECORE_GET) | Extract a masked field from a configuration. |
| [BRONZECORE_R](#BRONZECORE_R) | Build a rule from a trigger key and source/destination values. |
| [BRONZECORE_T](#BRONZECORE_T) | Build a tone rule. |
| [BRONZECORE_H](#BRONZECORE_H) | Build a horn rule for o and u. |
| [BRONZECORE_D](#BRONZECORE_D) | Source nibble denoting the letter d. |
| [BRONZECORE_ESCAPE](#BRONZECORE_ESCAPE) | Mark an ASCII key as an explicit escape rather than a rule trigger. |

## Variables

| Name | Description |
| ---- | ----------- |
| [bronzecore_telex_rules](#bronzecore_telex_rules) | Built-in Telex rules, sorted by ASCII trigger. |
| [BRONZECORE_TELEX](#BRONZECORE_TELEX) | Ready-to-use Telex keymap. |
| [bronzecore_vni_rules](#bronzecore_vni_rules) | Built-in VNI rules, sorted by ASCII trigger. |
| [BRONZECORE_VNI](#BRONZECORE_VNI) | Ready-to-use VNI keymap. |
| [bronzecore_viqr_rules](#bronzecore_viqr_rules) | Built-in VIQR rules, sorted by ASCII trigger. |
| [BRONZECORE_VIQR](#BRONZECORE_VIQR) | Ready-to-use VIQR keymap. |

## Functions

| Name | Description |
| ---- | ----------- |
| [bronzecore_config_valid](#bronzecore_config_valid) | Check that a configuration only uses defined field values. |
| [bronzecore_merge_rules](#bronzecore_merge_rules) | Merge sorted input keymaps without allocating. |
| [bronzecore_key](#bronzecore_key) | Feed one key through the keymap. |
| [bronzecore_valid](#bronzecore_valid) | Test whether the current composition is structurally valid. |
| [bronzecore_commit](#bronzecore_commit) | Write the committed word as NUL-terminated UTF-8. |
| [bronzecore_raw](#bronzecore_raw) | Write the raw keystroke view as NUL-terminated UTF-8. |
| [bronzecore_render](#bronzecore_render) | Write the currently visible text as NUL-terminated UTF-8. |
| [bronzecore_import](#bronzecore_import) | Seed a state from existing UTF-8 text. |
| [bronzecore_delete_output](#bronzecore_delete_output) | Delete the last composed character or cancel a pending key. |
| [bronzecore_edit](#bronzecore_edit) | Feed one key and describe the resulting edit. |
| [bronzecore_restore](#bronzecore_restore) | Switch between the composed and explicit raw-key views. |
| [bronzecore_key_history](#bronzecore_key_history) | Feed one key while recording states in a caller-owned history. |
| [bronzecore_rollback](#bronzecore_rollback) | Restore the most recent state from a caller-owned history. |
| [bronzecore_import_suffix](#bronzecore_import_suffix) | Adopt the longest valid Vietnamese suffix of UTF-8 text. |
| [bronzecore_index](#bronzecore_index) | Build an index over a keymap. |
| [bronzecore_key_indexed](#bronzecore_key_indexed) | Feed one key using a prebuilt index. |
| [bronzecore_edit_indexed](#bronzecore_edit_indexed) | Feed one key and describe the edit using a prebuilt index. |
| [bronzecore_edit_surrounding](#bronzecore_edit_surrounding) | Edit an owned surrounding suffix immediately before the cursor. |
| [bronzecore_edit_surrounding_indexed](#bronzecore_edit_surrounding_indexed) | Indexed variant of bronzecore_edit_surrounding(). |
| [bronzecore_key_log](#bronzecore_key_log) | Feed one key while appending to a caller-owned undo log. |
| [bronzecore_rollback_log](#bronzecore_rollback_log) | Undo the most recent entry in a caller-owned undo log. |

  - `BRONZECORE_OUTPUT_CAPACITY = 161`
    Required size of the caller-owned UTF-8 output buffer, including the
terminating NUL.


  - `BRONZECORE_PENDING_SHIFT = 0`
    Bit positions of the fields packed into a BronzeCoreConfig.

A zero config enables: pending off, traditional style, key undo,
spelling off, restore off, same-key undo, contextual normalization,
and scalar delta units.


  - `BRONZECORE_TRADITIONAL = 0`
    Tone placement style for open oa / oe / uy syllables.

BRONZECORE_TRADITIONAL gives hòa, khỏe, thủy (default);
BRONZECORE_MODERN gives hoà, khoẻ, thuỷ.

BRONZECORE_KEYSTROKE and BRONZECORE_GRAPHEME select the units used by
edit deltas.


  - `BRONZECORE_SPELL_OFF = 0`
    Spelling validation level.


  - `BRONZECORE_RESTORE_OFF = 0`
    Raw-key restore mode.


  - `BRONZECORE_SAME_KEY = 0`
    Repeated-key behavior for tone and shape keys.


  - `BRONZECORE_CONTEXTUAL = 0`
    Contextual normalization mode.


  - `BRONZECORE_GLIDE_AS_VOWEL = 0`
    Glide handling for u following q.


  - `BRONZECORE_SCALAR = 0`
    Units used for the delete side of an edit delta.


  - `BRONZECORE_PENDING_OFF`
    Pending-key handling modes.


  - `BRONZECORE_A = 1`
    Character IDs understood by rule targets and the engine.



## Type Alias Details

### BronzeCoreRule<a name="BronzeCoreRule"></a>

> **`typedef uint16_t BronzeCoreRule`**
> 
> Packed rule: trigger key plus source and destination characters.
> 
> The low byte is the ASCII trigger. The high byte holds source and
> destination nibbles; source 0 is a tone, source 14 a horn pair, and
> source 13 the letter d.
> 

## Macro Details

### BRONZECORE_CFG<a name="BRONZECORE_CFG"></a>

> **`#define BRONZECORE_CFG(value, shift)`**
> 
> Pack a field value into a configuration.
> 
> 
>   - **`value`**
> 
>      Field value.
> 
>   - **`shift`**
> 
>      One of the BRONZECORE_*_SHIFT constants.
> 

### BRONZECORE_D<a name="BRONZECORE_D"></a>

> **`#define BRONZECORE_D`**
> 
> Source nibble denoting the letter d.
> 

### BRONZECORE_ESCAPE<a name="BRONZECORE_ESCAPE"></a>

> **`#define BRONZECORE_ESCAPE(k)`**
> 
> Mark an ASCII key as an explicit escape rather than a rule trigger.
> 
> 
>   - **`k`**
> 
>      ASCII key value.
> 

### BRONZECORE_GET<a name="BRONZECORE_GET"></a>

> **`#define BRONZECORE_GET(cfg, shift, mask)`**
> 
> Extract a masked field from a configuration.
> 
> 
>   - **`cfg`**
> 
>      Configuration.
> 
>   - **`shift`**
> 
>      One of the BRONZECORE_*_SHIFT constants.
> 
>   - **`mask`**
> 
>      Field mask.
> 

### BRONZECORE_H<a name="BRONZECORE_H"></a>

> **`#define BRONZECORE_H(k)`**
> 
> Build a horn rule for o and u.
> 
> 
>   - **`k`**
> 
>      ASCII trigger key.
> 

### BRONZECORE_R<a name="BRONZECORE_R"></a>

> **`#define BRONZECORE_R(k, a, b)`**
> 
> Build a rule from a trigger key and source/destination values.
> 
> 
>   - **`k`**
> 
>      ASCII trigger key.
> 
>   - **`a`**
> 
>      Source character or tone selector.
> 
>   - **`b`**
> 
>      Destination character.
> 

### BRONZECORE_T<a name="BRONZECORE_T"></a>

> **`#define BRONZECORE_T(k, t)`**
> 
> Build a tone rule.
> 
> 
>   - **`k`**
> 
>      ASCII trigger key.
> 
>   - **`t`**
> 
>      Tone to apply.
> 

## Variable Details

### BRONZECORE_TELEX<a name="BRONZECORE_TELEX"></a>

> **`static const BronzeCoreKeymap BRONZECORE_TELEX`**
> 
> Ready-to-use Telex keymap.
> 

### BRONZECORE_VIQR<a name="BRONZECORE_VIQR"></a>

> **`static const BronzeCoreKeymap BRONZECORE_VIQR`**
> 
> Ready-to-use VIQR keymap.
> 

### BRONZECORE_VNI<a name="BRONZECORE_VNI"></a>

> **`static const BronzeCoreKeymap BRONZECORE_VNI`**
> 
> Ready-to-use VNI keymap.
> 

### bronzecore_telex_rules<a name="bronzecore_telex_rules"></a>

> **`static const BronzeCoreRule bronzecore_telex_rules[]`**
> 
> Built-in Telex rules, sorted by ASCII trigger.
> 

### bronzecore_viqr_rules<a name="bronzecore_viqr_rules"></a>

> **`static const BronzeCoreRule bronzecore_viqr_rules[]`**
> 
> Built-in VIQR rules, sorted by ASCII trigger.
> 

### bronzecore_vni_rules<a name="bronzecore_vni_rules"></a>

> **`static const BronzeCoreRule bronzecore_vni_rules[]`**
> 
> Built-in VNI rules, sorted by ASCII trigger.
> 

## Function Details

### bronzecore_commit<a name="bronzecore_commit"></a>
> **`size_t bronzecore_commit(const BronzeCore* s, BronzeCoreConfig config, char* out, int nfd)`**
> 
> Write the committed word as NUL-terminated UTF-8.
> 
> Each output buffer must hold BRONZECORE_OUTPUT_CAPACITY bytes.
> 
> 
>   - **`s`**
> 
>      Composition state.
> 
>   - **`config`**
> 
>      Packed configuration.
> 
>   - **`out`**
> 
>      Output buffer.
> 
>   - **`nfd`**
> 
>      Non-zero for NFD output, zero for NFC.
> 
> 
>   - **Return**
> 
> 
>      Bytes written, excluding the terminating NUL.
> 

### bronzecore_config_valid<a name="bronzecore_config_valid"></a>
> **`int bronzecore_config_valid(BronzeCoreConfig config)`**
> 
> Check that a configuration only uses defined field values.
> 
> 
>   - **`config`**
> 
>      Configuration to validate.
> 
> 
>   - **Return**
> 
> 
>      1 if valid, 0 otherwise.
> 

### bronzecore_delete_output<a name="bronzecore_delete_output"></a>
> **`int bronzecore_delete_output(BronzeCore* s, BronzeCoreConfig config)`**
> 
> Delete the last composed character or cancel a pending key.
> 
> 
>   - **`s`**
> 
>      Composition state.
> 
>   - **`config`**
> 
>      Packed configuration.
> 
> 
>   - **Return**
> 
> 
>      1 if the state changed, 0 if there was nothing to delete.
> 

### bronzecore_edit<a name="bronzecore_edit"></a>
> **`BronzeCoreEdit bronzecore_edit(BronzeCore* s, const BronzeCoreKeymap* map, BronzeCoreConfig config, unsigned key, char* out, int nfd)`**
> 
> Feed one key and describe the resulting edit.
> 
> 
>   - **`s`**
> 
>      Composition state.
> 
>   - **`map`**
> 
>      Rule map.
> 
>   - **`config`**
> 
>      Packed configuration.
> 
>   - **`key`**
> 
>      Key value, either ASCII or wrapped by BRONZECORE_ESCAPE().
> 
>   - **`out`**
> 
>      Output buffer of BRONZECORE_OUTPUT_CAPACITY bytes.
> 
>   - **`nfd`**
> 
>      Non-zero for NFD output, zero for NFC.
> 
> 
>   - **Return**
> 
> 
>      Edit delta; a non-zero boundary leaves the state unchanged so the
> caller can commit and retry.
> 

### bronzecore_edit_indexed<a name="bronzecore_edit_indexed"></a>
> **`BronzeCoreEdit bronzecore_edit_indexed(BronzeCore* s, const BronzeCoreKeyIndex* index, BronzeCoreConfig cfg, unsigned key, char* out, int nfd)`**
> 
> Feed one key and describe the edit using a prebuilt index.
> 
> 
>   - **`s`**
> 
>      Composition state.
> 
>   - **`index`**
> 
>      Prebuilt index.
> 
>   - **`cfg`**
> 
>      Packed configuration.
> 
>   - **`key`**
> 
>      Key value.
> 
>   - **`out`**
> 
>      Output buffer of BRONZECORE_OUTPUT_CAPACITY bytes.
> 
>   - **`nfd`**
> 
>      Non-zero for NFD output, zero for NFC.
> 
> 
>   - **Return**
> 
> 
>      Same as bronzecore_edit().
> 

### bronzecore_edit_surrounding<a name="bronzecore_edit_surrounding"></a>
> **`int bronzecore_edit_surrounding(BronzeCore* s, const BronzeCoreKeymap* map, BronzeCoreConfig cfg, unsigned key, const char* visible, size_t visible_bytes, char* out, int nfd, BronzeCoreEdit* delta)`**
> 
> Edit an owned surrounding suffix immediately before the cursor.
> 
> `visible` is a non-null bounded UTF-8 span of at most 160 bytes; a
> terminator is not required. The caller must revalidate focus, cursor,
> selection and span before applying the edit, and must pass the exact app
> text rather than bronzecore_render() output. Buffers and state must not
> overlap; `out` holds BRONZECORE_OUTPUT_CAPACITY bytes.
> 
> 
>   - **`s`**
> 
>      Composition state.
> 
>   - **`map`**
> 
>      Rule map.
> 
>   - **`cfg`**
> 
>      Packed configuration.
> 
>   - **`key`**
> 
>      Key value.
> 
>   - **`visible`**
> 
>      Existing app text immediately before the cursor.
> 
>   - **`visible_bytes`**
> 
>      Length of visible in bytes.
> 
>   - **`out`**
> 
>      Output buffer.
> 
>   - **`nfd`**
> 
>      Non-zero for NFD output, zero for NFC.
> 
>   - **`delta`**
> 
>      Receives the edit delta.
> 
> 
>   - **Return**
> 
> 
>      1 if the suffix was verified, 0 on mismatch. On 0 the state and
> delta are not usable; do not commit or delete based on the result.
> 

### bronzecore_edit_surrounding_indexed<a name="bronzecore_edit_surrounding_indexed"></a>
> **`int bronzecore_edit_surrounding_indexed(BronzeCore* s, const BronzeCoreKeyIndex* index, BronzeCoreConfig cfg, unsigned key, const char* visible, size_t visible_bytes, char* out, int nfd, BronzeCoreEdit* delta)`**
> 
> Indexed variant of bronzecore_edit_surrounding().
> 
> 
>   - **`s`**
> 
>      Composition state.
> 
>   - **`index`**
> 
>      Prebuilt index.
> 
>   - **`cfg`**
> 
>      Packed configuration.
> 
>   - **`key`**
> 
>      Key value.
> 
>   - **`visible`**
> 
>      Existing app text immediately before the cursor.
> 
>   - **`visible_bytes`**
> 
>      Length of visible in bytes.
> 
>   - **`out`**
> 
>      Output buffer.
> 
>   - **`nfd`**
> 
>      Non-zero for NFD output, zero for NFC.
> 
>   - **`delta`**
> 
>      Receives the edit delta.
> 
> 
>   - **Return**
> 
> 
>      Same as bronzecore_edit_surrounding().
> 

### bronzecore_import<a name="bronzecore_import"></a>
> **`int bronzecore_import(BronzeCore* s, BronzeCoreConfig config, const char* text)`**
> 
> Seed a state from existing UTF-8 text.
> 
> The import is transactional: the state is only replaced on success.
> 
> 
>   - **`s`**
> 
>      Composition state.
> 
>   - **`config`**
> 
>      Packed configuration.
> 
>   - **`text`**
> 
>      NUL-terminated UTF-8 input.
> 
> 
>   - **Return**
> 
> 
>      1 on success, 0 if the text is outside the supported repertoire.
> 

### bronzecore_import_suffix<a name="bronzecore_import_suffix"></a>
> **`size_t bronzecore_import_suffix(BronzeCore* s, BronzeCoreConfig config, const char* text)`**
> 
> Adopt the longest valid Vietnamese suffix of UTF-8 text.
> 
> The prefix remains owned by the caller.
> 
> 
>   - **`s`**
> 
>      Composition state.
> 
>   - **`config`**
> 
>      Packed configuration.
> 
>   - **`text`**
> 
>      NUL-terminated UTF-8 input.
> 
> 
>   - **Return**
> 
> 
>      Byte offset of the adopted suffix, or SIZE_MAX if none is valid.
> 

### bronzecore_index<a name="bronzecore_index"></a>
> **`int bronzecore_index(BronzeCoreKeyIndex* index, const BronzeCoreKeymap* map)`**
> 
> Build an index over a keymap.
> 
> 
>   - **`index`**
> 
>      Index to populate.
> 
>   - **`map`**
> 
>      Source keymap, which must remain alive and unchanged.
> 
> 
>   - **Return**
> 
> 
>      1 on success, 0 if the map is invalid or unsorted.
> 

### bronzecore_key<a name="bronzecore_key"></a>
> **`int bronzecore_key(BronzeCore* s, const BronzeCoreKeymap* map, BronzeCoreConfig config, unsigned key)`**
> 
> Feed one key through the keymap.
> 
> 
>   - **`s`**
> 
>      Composition state.
> 
>   - **`map`**
> 
>      Rule map.
> 
>   - **`config`**
> 
>      Packed configuration.
> 
>   - **`key`**
> 
>      Key value, either ASCII or wrapped by BRONZECORE_ESCAPE().
> 
> 
>   - **Return**
> 
> 
>      1 if the key was consumed, 0 at a boundary or when the buffer is
> full. On 0 the caller may commit, reset and retry, or pass the key through.
> 

### bronzecore_key_history<a name="bronzecore_key_history"></a>
> **`int bronzecore_key_history(BronzeCore* s, const BronzeCoreKeymap* map, BronzeCoreConfig config, unsigned key, BronzeCoreHistory* history)`**
> 
> Feed one key while recording states in a caller-owned history.
> 
> 
>   - **`s`**
> 
>      Composition state.
> 
>   - **`map`**
> 
>      Rule map.
> 
>   - **`config`**
> 
>      Packed configuration.
> 
>   - **`key`**
> 
>      Key value.
> 
>   - **`history`**
> 
>      Undo stack.
> 
> 
>   - **Return**
> 
> 
>      Same as bronzecore_key().
> 

### bronzecore_key_indexed<a name="bronzecore_key_indexed"></a>
> **`int bronzecore_key_indexed(BronzeCore* s, const BronzeCoreKeyIndex* index, BronzeCoreConfig cfg, unsigned key)`**
> 
> Feed one key using a prebuilt index.
> 
> 
>   - **`s`**
> 
>      Composition state.
> 
>   - **`index`**
> 
>      Prebuilt index.
> 
>   - **`cfg`**
> 
>      Packed configuration.
> 
>   - **`key`**
> 
>      Key value.
> 
> 
>   - **Return**
> 
> 
>      Same as bronzecore_key().
> 

### bronzecore_key_log<a name="bronzecore_key_log"></a>
> **`int bronzecore_key_log(BronzeCore* s, const BronzeCoreKeymap* map, BronzeCoreConfig cfg, unsigned key, BronzeCoreUndoLog* log)`**
> 
> Feed one key while appending to a caller-owned undo log.
> 
> 
>   - **`s`**
> 
>      Composition state.
> 
>   - **`map`**
> 
>      Rule map.
> 
>   - **`cfg`**
> 
>      Packed configuration.
> 
>   - **`key`**
> 
>      Key value.
> 
>   - **`log`**
> 
>      Undo log.
> 
> 
>   - **Return**
> 
> 
>      Same as bronzecore_key().
> 

### bronzecore_merge_rules<a name="bronzecore_merge_rules"></a>
> **`BronzeCoreMergeResult bronzecore_merge_rules(const BronzeCoreKeymap* maps, size_t map_count, BronzeCoreRule* merged, size_t merged_capacity, BronzeCoreRule* conflicts, size_t conflict_capacity)`**
> 
> Merge sorted input keymaps without allocating.
> 
> Exact duplicates collapse. Rules with the same trigger and source nibble
> but different destinations form a conflict: every distinct candidate goes
> to conflicts and none to merged. Distinct source nibbles are separate
> selectors, ordered by first appearance for each key. Conflicts for one
> selector are contiguous. Neither buffer is written unless both are large
> enough.
> 
> 
>   - **`maps`**
> 
>      Array of source maps, sorted by trigger within each map.
> 
>   - **`map_count`**
> 
>      Number of source maps. NULL maps is allowed at count 0.
> 
>   - **`merged`**
> 
>      Caller storage for active rules, sorted by ASCII trigger.
> 
>   - **`merged_capacity`**
> 
>      Capacity of merged, in rules.
> 
>   - **`conflicts`**
> 
>      Caller storage for conflicting candidates, not a keymap.
> 
>   - **`conflict_capacity`**
> 
>      Capacity of conflicts, in rules.
> 
> 
>   - **Return**
> 
> 
>      Status and exact sizes. Query sizes with NULL buffers and zero
> capacities. Conflicts alone do not make the operation fail.
> 
> NULL output buffers require zero capacity. Output storage must not overlap
> either the other output buffer or any input. An indexed keymap still
> supports at most 255 rules; the merge itself does not impose that limit.
> 

### bronzecore_raw<a name="bronzecore_raw"></a>
> **`size_t bronzecore_raw(const BronzeCore* s, char* out)`**
> 
> Write the raw keystroke view as NUL-terminated UTF-8.
> 
> 
>   - **`s`**
> 
>      Composition state.
> 
>   - **`out`**
> 
>      Output buffer of BRONZECORE_OUTPUT_CAPACITY bytes.
> 
> 
>   - **Return**
> 
> 
>      Bytes written, excluding the terminating NUL.
> 

### bronzecore_render<a name="bronzecore_render"></a>
> **`size_t bronzecore_render(const BronzeCore* s, BronzeCoreConfig config, char* out, int nfd)`**
> 
> Write the currently visible text as NUL-terminated UTF-8.
> 
> 
>   - **`s`**
> 
>      Composition state.
> 
>   - **`config`**
> 
>      Packed configuration.
> 
>   - **`out`**
> 
>      Output buffer of BRONZECORE_OUTPUT_CAPACITY bytes.
> 
>   - **`nfd`**
> 
>      Non-zero for NFD output, zero for NFC.
> 
> 
>   - **Return**
> 
> 
>      Bytes written, excluding the terminating NUL.
> 

### bronzecore_restore<a name="bronzecore_restore"></a>
> **`int bronzecore_restore(BronzeCore* s, int raw)`**
> 
> Switch between the composed and explicit raw-key views.
> 
> 
>   - **`s`**
> 
>      Composition state.
> 
>   - **`raw`**
> 
>      Non-zero for the raw view.
> 
> 
>   - **Return**
> 
> 
>      1 on success, 0 when the state came from an import or seed.
> 

### bronzecore_rollback<a name="bronzecore_rollback"></a>
> **`int bronzecore_rollback(BronzeCore* s, BronzeCoreHistory* history)`**
> 
> Restore the most recent state from a caller-owned history.
> 
> 
>   - **`s`**
> 
>      Composition state.
> 
>   - **`history`**
> 
>      Undo stack.
> 
> 
>   - **Return**
> 
> 
>      1 if a state was restored, 0 if the history is empty.
> 

### bronzecore_rollback_log<a name="bronzecore_rollback_log"></a>
> **`int bronzecore_rollback_log(BronzeCore* s, BronzeCoreUndoLog* log)`**
> 
> Undo the most recent entry in a caller-owned undo log.
> 
> 
>   - **`s`**
> 
>      Composition state.
> 
>   - **`log`**
> 
>      Undo log.
> 
> 
>   - **Return**
> 
> 
>      1 if an entry was undone, 0 if the log is empty.
> 

### bronzecore_valid<a name="bronzecore_valid"></a>
> **`int bronzecore_valid(const BronzeCore* s, BronzeCoreConfig config)`**
> 
> Test whether the current composition is structurally valid.
> 
> 
>   - **`s`**
> 
>      Composition state.
> 
>   - **`config`**
> 
>      Packed configuration.
> 
> 
>   - **Return**
> 
> 
>      1 if valid, 0 otherwise.
> 

