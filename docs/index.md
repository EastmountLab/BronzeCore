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
| [BronzeCoreMergeResult](BronzeCoreMergeResult/) | Merge status and output counts in rules. |
| [BronzeCoreProfileStatus](BronzeCoreProfileStatus/) | Profile serialization and deserialization status. |
| [BronzeCoreProfileResult](BronzeCoreProfileResult/) | Profile status and exact byte and rule counts. |
| [BronzeCoreDictionaryEntry](BronzeCoreDictionaryEntry/) | Borrowed NFC UTF-8 token, not necessarily NUL-terminated. |
| [BronzeCoreDictionary](BronzeCoreDictionary/) | Immutable table sorted by unsigned UTF-8 bytes, with no duplicate keys. |
| [BronzeCoreDictionaryStatus](BronzeCoreDictionaryStatus/) | Dictionary parsing status. |
| [BronzeCoreDictionaryResult](BronzeCoreDictionaryResult/) | Dictionary parsing status and entry counts. |
| [BronzeCoreSegmentOptions](BronzeCoreSegmentOptions/) | Scoring and UTF-8 output options for segmentation. |
| [BronzeCoreSegmentStatus](BronzeCoreSegmentStatus/) | Segmentation result status. |
| [BronzeCoreSegmentResult](BronzeCoreSegmentResult/) | Segmentation status, output size and syllable count. |
| [BronzeCoreSegmentState](BronzeCoreSegmentState/) | Caller-owned live segmentation state. |
| [BronzeCoreSegmentKeyStatus](BronzeCoreSegmentKeyStatus/) | Disposition of a key in a segmentation run. |
| [BronzeCoreOutputFormat](BronzeCoreOutputFormat/) | Encodings for length-delimited output. |
| [BronzeCoreEncoder](BronzeCoreEncoder/) | Output encoding and optional custom glyph callback. |
| [BronzeCoreOutputStatus](BronzeCoreOutputStatus/) | Renderer result status. |
| [BronzeCoreOutputResult](BronzeCoreOutputResult/) | Renderer status and byte count. |
| [BronzeCoreEdit](BronzeCoreEdit/) | Edit delta returned by the edit API. |
| [BronzeCoreMacro](BronzeCoreMacro/) | An exact, case-sensitive macro. |
| [BronzeCoreLexicon](BronzeCoreLexicon/) | Caller-owned lookups. |
| [BronzeCoreText](BronzeCoreText/) | Text returned from caller scratch or borrowed from a matching macro. |
| [BronzeCoreLexicalEdit](BronzeCoreLexicalEdit/) | Lexical edit plan for the caller-owned visible UTF-8 suffix. |
| [BronzeCoreSegmentEdit](BronzeCoreSegmentEdit/) | Edit status and UTF-8 delta from the live Free Marking segment path. |
| [BronzeCoreHistory](BronzeCoreHistory/) | Caller-owned stack of composition snapshots. |
| [BronzeCoreKeyIndex](BronzeCoreKeyIndex/) | ASCII trigger index for keymaps with at most 255 rules. |
| [BronzeCoreUndoLog](BronzeCoreUndoLog/) | Caller-owned LIFO undo log. |

## Type Aliases

| Name | Description |
| ---- | ----------- |
| [BronzeCoreU8](#BronzeCoreU8) | Unsigned 8-bit integer. |
| [BronzeCoreU16](#BronzeCoreU16) | Unsigned 16-bit integer. |
| [BronzeCoreU32](#BronzeCoreU32) | Unsigned 32-bit integer. |
| [BronzeCoreConfig](#BronzeCoreConfig) | Packed composition configuration. |
| [BronzeCoreRule](#BronzeCoreRule) | Packed rule: trigger key plus source and destination characters. The low byte is the ASCII trigger. The high byte holds source and destination nibbles; source 0 is a tone, source 14 a horn pair, and source 13 the letter d.  |
| [BronzeCoreSegmentScore](#BronzeCoreSegmentScore) | Score an NFC UTF-8 segmentation candidate. |
| [BronzeCoreEncodeGlyph](#BronzeCoreEncodeGlyph) | Encode one composition symbol. |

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
| [BRONZECORE_ENCODER_UTF8](#BRONZECORE_ENCODER_UTF8) | UTF-8 encoder. |
| [BRONZECORE_ENCODER_UTF16_LE](#BRONZECORE_ENCODER_UTF16_LE) | UTF-16LE encoder. |
| [BRONZECORE_ENCODER_UTF16_BE](#BRONZECORE_ENCODER_UTF16_BE) | UTF-16BE encoder. |
| [BRONZECORE_ENCODER_UTF32_LE](#BRONZECORE_ENCODER_UTF32_LE) | UTF-32LE encoder. |
| [BRONZECORE_ENCODER_UTF32_BE](#BRONZECORE_ENCODER_UTF32_BE) | UTF-32BE encoder. |
| [BRONZECORE_ENCODER_VIQR](#BRONZECORE_ENCODER_VIQR) | VIQR encoder. |
| [BRONZECORE_ENCODER_VISCII](#BRONZECORE_ENCODER_VISCII) | VISCII encoder. |
| [BRONZECORE_ENCODER_WINDOWS_1258](#BRONZECORE_ENCODER_WINDOWS_1258) | Windows-1258 encoder. |
| [BRONZECORE_ENCODER_TCVN3](#BRONZECORE_ENCODER_TCVN3) | TCVN3 (ABC) encoder. |
| [BRONZECORE_ENCODER_VNI_WINDOWS](#BRONZECORE_ENCODER_VNI_WINDOWS) | VNI Windows encoder. |
| [BRONZECORE_ENCODER_VPS](#BRONZECORE_ENCODER_VPS) | VPS encoder. |
| [BRONZECORE_ENCODER_BKHCM1](#BRONZECORE_ENCODER_BKHCM1) | BKHCM 1 encoder. |
| [BRONZECORE_ENCODER_BKHCM2](#BRONZECORE_ENCODER_BKHCM2) | BKHCM 2 encoder. |
| [BRONZECORE_ENCODER_VIETWARE_FULL](#BRONZECORE_ENCODER_VIETWARE_FULL) | Vietware Full encoder. |
| [BRONZECORE_ENCODER_VIETWARE_X](#BRONZECORE_ENCODER_VIETWARE_X) | Vietware X encoder. |
| [BRONZECORE_ENCODER_NCR_DECIMAL](#BRONZECORE_ENCODER_NCR_DECIMAL) | Decimal numeric character references encoder. |
| [BRONZECORE_ENCODER_NCR_HEX](#BRONZECORE_ENCODER_NCR_HEX) | Hexadecimal numeric character references encoder. |
| [BRONZECORE_ENCODER_C_UNICODE](#BRONZECORE_ENCODER_C_UNICODE) | C Unicode escapes encoder. |
| [BRONZECORE_ENCODER_C_UTF8_OCTAL](#BRONZECORE_ENCODER_C_UTF8_OCTAL) | C octal escapes for UTF-8 bytes encoder. |
| [BRONZECORE_ENCODER_XKB_COMPOSE](#BRONZECORE_ENCODER_XKB_COMPOSE) | XKB keysyms serialized as consecutive 32-bit little-endian values. |

## Functions

| Name | Description |
| ---- | ----------- |
| [bronzecore_config_valid](#bronzecore_config_valid) | Check that a configuration only uses defined field values. |
| [bronzecore_merge_rules](#bronzecore_merge_rules) | Merge sorted input keymaps without allocating. |
| [bronzecore_profile_serialize](#bronzecore_profile_serialize) | Serialize the configuration and ordered rules. |
| [bronzecore_profile_deserialize](#bronzecore_profile_deserialize) | Decode one entire profile, preserving rule order (including duplicates). |
| [bronzecore_dictionary_valid](#bronzecore_dictionary_valid) | Validate UTF-8, positive weights and strictly increasing byte order. |
| [bronzecore_dictionary_find](#bronzecore_dictionary_find) | Look up an exact case-sensitive word; return its weight or zero.  |
| [bronzecore_dictionary_load](#bronzecore_dictionary_load) | Parse, sort and deduplicate ASCII-whitespace-separated NFC UTF-8 tokens. |
| [bronzecore_segment_keys](#bronzecore_segment_keys) | Segment a contiguous printable ASCII keystroke run, composing each part with the selected keymap. |
| [bronzecore_segment_key](#bronzecore_segment_key) | BUFFERED means consumed (including backspace). |
| [bronzecore_segment_flush](#bronzecore_segment_flush) | Clear the run only after successful output (including literal fallback). |
| [bronzecore_key](#bronzecore_key) | Feed one key through the keymap. |
| [bronzecore_valid](#bronzecore_valid) | Test whether the current composition is structurally valid. |
| [bronzecore_render](#bronzecore_render) | Render raw output bytes, without a NUL terminator or BOM. |
| [bronzecore_commit](#bronzecore_commit) | Render a committed word, applying raw restoration and no lexical rules. |
| [bronzecore_raw](#bronzecore_raw) | Write the raw keystroke view as NUL-terminated UTF-8. |
| [bronzecore_import](#bronzecore_import) | Seed a state from existing UTF-8 text. |
| [bronzecore_delete_output](#bronzecore_delete_output) | Delete the last composed character or cancel a pending key. |
| [bronzecore_valid_lexicon](#bronzecore_valid_lexicon) | Validate with exact NFC exceptions in addition to the regular grammar. |
| [bronzecore_commit_lexicon](#bronzecore_commit_lexicon) | Finalize a word; consider automatic macros and spell exceptions before commit-time restoration. Explicit raw view bypasses the lexicon. Supply BRONZECORE_OUTPUT_CAPACITY bytes of scratch even when a macro matches; the returned text may be longer and borrow lexicon storage.  |
| [bronzecore_edit_lexicon](#bronzecore_edit_lexicon) | Feed a regular key, or BRONZECORE_MACRO_TRIGGER for explicit expansion. |
| [bronzecore_segment_edit](#bronzecore_segment_edit) | Feed a key, composing separate syllables as you type without inserting spaces. |
| [bronzecore_edit](#bronzecore_edit) | Feed one key and describe the resulting edit. |
| [bronzecore_restore](#bronzecore_restore) | Switch between the composed and explicit raw-key views. |
| [bronzecore_key_history](#bronzecore_key_history) | Feed one key while recording states in a caller-owned history. |
| [bronzecore_rollback](#bronzecore_rollback) | Restore the most recent state from a caller-owned history. |
| [bronzecore_import_suffix](#bronzecore_import_suffix) | Adopt the longest valid Vietnamese suffix of UTF-8 text. |
| [bronzecore_index](#bronzecore_index) | Build an index over a keymap. |
| [bronzecore_key_indexed](#bronzecore_key_indexed) | Feed one key using a prebuilt index. |
| [bronzecore_edit_indexed](#bronzecore_edit_indexed) | Feed one key and describe the edit using a prebuilt index. |
| [bronzecore_edit_lexicon_indexed](#bronzecore_edit_lexicon_indexed) | Indexed variant of bronzecore_edit_lexicon(). |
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
scalar delta units, contextual shape marking, and standard onsets.


  - `BRONZECORE_TRADITIONAL = 0`
    Tone placement style for open oa / oe / uy syllables.

BRONZECORE_TRADITIONAL gives hòa, khỏe, thủy (default);
BRONZECORE_MODERN gives hoà, khoẻ, thuỷ.

BRONZECORE_KEYSTROKE undoes a key; BRONZECORE_GRAPHEME deletes an
output grapheme.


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


  - `BRONZECORE_MARK_CONTEXTUAL = 0`
    Shape marking policy. Free marking accepts the first matching keymap
rule without an orthographic probe. Tone placement, pending keys and
normalization keep their own policies. Spelling validation and raw-key
restore are not disabled; keep restore off to commit invalid syllables
with their marks intact.


  - `BRONZECORE_FOREIGN_ONSET_OFF = 0`
    Permit single-letter f/j/w/z onsets without relaxing rhyme or tone rules.


  - `BRONZECORE_SCALAR = 0`
    Units used for the delete side of an edit delta.


  - `BRONZECORE_PENDING_OFF`
    Pending-key handling modes.


  - `BRONZECORE_A = 1`
    Character IDs understood by rule targets and the engine.


  - `BRONZECORE_PROFILE_HEADER_SIZE = 9`
    Serialized profile v1: BCRP, version 1, LE16 config and count, LE16 rules.


  - `BRONZECORE_SEGMENT_MAX_KEYS = 128`
    Maximum raw keys in one optional auto-segment run.


  - `BRONZECORE_ENCODE_GLYPH_CAPACITY = 12`
    Byte capacity supplied to a custom glyph encoder.


  - `BRONZECORE_ENCODER_NFD = 1`
    Encoder option bits. Unicode encoders use NFC when options is zero.


  - `BRONZECORE_ENCODER_COMPOSE_ALL = 2`
    XKB Compose only; requires the bundled table.


  - `BRONZECORE_XKB_COMPOSE_BYTES_PER_SYMBOL = 12`
    Maximum output bytes per input symbol in an XKB Compose stream.


  - `BRONZECORE_MACRO_AUTO = 1`
    Events and matching modes for optional lexical rules.



## Type Alias Details

### BronzeCoreConfig<a name="BronzeCoreConfig"></a>

> **`typedef BronzeCoreU16 BronzeCoreConfig`**
>
> Packed composition configuration.
>

### BronzeCoreEncodeGlyph<a name="BronzeCoreEncodeGlyph"></a>

> **`typedef size_t (*BronzeCoreEncodeGlyph)(void* userdata, unsigned symbol, unsigned uppercase, unsigned tone, BronzeCoreU8* out)`**
>
> Encode one composition symbol.
>
>
>   - **`userdata`**
>
>      Caller context from BronzeCoreEncoder.
>
>   - **`symbol`**
>
>      Vowel/đ ID or a literal ASCII byte.
>
>   - **`uppercase`**
>
>      1 for an uppercase vowel/đ; 0 otherwise.
>
>   - **`tone`**
>
>      0–5: none, acute, grave, hook, tilde, dot.
>
>   - **`out`**
>
>      Buffer of BRONZECORE_ENCODE_GLYPH_CAPACITY bytes.
>
>
>   - **Return**
>
>
>      Count written, or 0 if unrepresentable.
>
> The callback runs for both sizing and output. It must be deterministic
> and must not modify the composition.
>

### BronzeCoreRule<a name="BronzeCoreRule"></a>

> **`typedef BronzeCoreU16 BronzeCoreRule`**
>
> Packed rule: trigger key plus source and destination characters.
>
> The low byte is the ASCII trigger. The high byte holds source and
> destination nibbles; source 0 is a tone, source 14 a horn pair, and
> source 13 the letter d.
>

### BronzeCoreSegmentScore<a name="BronzeCoreSegmentScore"></a>

> **`typedef int (*BronzeCoreSegmentScore)(void* userdata, const char* nfc, size_t bytes)`**
>
> Score an NFC UTF-8 segmentation candidate.
>
>
>   - **`userdata`**
>
>      Caller context from BronzeCoreSegmentOptions.
>
>   - **`nfc`**
>
>      Candidate bytes, not necessarily NUL-terminated.
>
>   - **`bytes`**
>
>      Length of the candidate.
>
>
>   - **Return**
>
>
>      Negative to reject, zero to use grammar, positive to accept with
> that weight.
>

### BronzeCoreU16<a name="BronzeCoreU16"></a>

> **`typedef uint16_t BronzeCoreU16`**
>
> Unsigned 16-bit integer.
>

### BronzeCoreU32<a name="BronzeCoreU32"></a>

> **`typedef uint32_t BronzeCoreU32`**
>
> Unsigned 32-bit integer.
>

### BronzeCoreU8<a name="BronzeCoreU8"></a>

> **`typedef uint8_t BronzeCoreU8`**
>
> Unsigned 8-bit integer.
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

### BRONZECORE_ENCODER_BKHCM1<a name="BRONZECORE_ENCODER_BKHCM1"></a>

> **`extern const BronzeCoreEncoder BRONZECORE_ENCODER_BKHCM1`**
>
> BKHCM 1 encoder.
>

### BRONZECORE_ENCODER_BKHCM2<a name="BRONZECORE_ENCODER_BKHCM2"></a>

> **`extern const BronzeCoreEncoder BRONZECORE_ENCODER_BKHCM2`**
>
> BKHCM 2 encoder.
>

### BRONZECORE_ENCODER_C_UNICODE<a name="BRONZECORE_ENCODER_C_UNICODE"></a>

> **`extern const BronzeCoreEncoder BRONZECORE_ENCODER_C_UNICODE`**
>
> C Unicode escapes encoder.
>

### BRONZECORE_ENCODER_C_UTF8_OCTAL<a name="BRONZECORE_ENCODER_C_UTF8_OCTAL"></a>

> **`extern const BronzeCoreEncoder BRONZECORE_ENCODER_C_UTF8_OCTAL`**
>
> C octal escapes for UTF-8 bytes encoder.
>

### BRONZECORE_ENCODER_NCR_DECIMAL<a name="BRONZECORE_ENCODER_NCR_DECIMAL"></a>

> **`extern const BronzeCoreEncoder BRONZECORE_ENCODER_NCR_DECIMAL`**
>
> Decimal numeric character references encoder.
>

### BRONZECORE_ENCODER_NCR_HEX<a name="BRONZECORE_ENCODER_NCR_HEX"></a>

> **`extern const BronzeCoreEncoder BRONZECORE_ENCODER_NCR_HEX`**
>
> Hexadecimal numeric character references encoder.
>

### BRONZECORE_ENCODER_TCVN3<a name="BRONZECORE_ENCODER_TCVN3"></a>

> **`extern const BronzeCoreEncoder BRONZECORE_ENCODER_TCVN3`**
>
> TCVN3 (ABC) encoder.
>

### BRONZECORE_ENCODER_UTF16_BE<a name="BRONZECORE_ENCODER_UTF16_BE"></a>

> **`extern const BronzeCoreEncoder BRONZECORE_ENCODER_UTF16_BE`**
>
> UTF-16BE encoder.
>

### BRONZECORE_ENCODER_UTF16_LE<a name="BRONZECORE_ENCODER_UTF16_LE"></a>

> **`extern const BronzeCoreEncoder BRONZECORE_ENCODER_UTF16_LE`**
>
> UTF-16LE encoder.
>

### BRONZECORE_ENCODER_UTF32_BE<a name="BRONZECORE_ENCODER_UTF32_BE"></a>

> **`extern const BronzeCoreEncoder BRONZECORE_ENCODER_UTF32_BE`**
>
> UTF-32BE encoder.
>

### BRONZECORE_ENCODER_UTF32_LE<a name="BRONZECORE_ENCODER_UTF32_LE"></a>

> **`extern const BronzeCoreEncoder BRONZECORE_ENCODER_UTF32_LE`**
>
> UTF-32LE encoder.
>

### BRONZECORE_ENCODER_UTF8<a name="BRONZECORE_ENCODER_UTF8"></a>

> **`extern const BronzeCoreEncoder BRONZECORE_ENCODER_UTF8`**
>
> UTF-8 encoder.
>

### BRONZECORE_ENCODER_VIETWARE_FULL<a name="BRONZECORE_ENCODER_VIETWARE_FULL"></a>

> **`extern const BronzeCoreEncoder BRONZECORE_ENCODER_VIETWARE_FULL`**
>
> Vietware Full encoder.
>

### BRONZECORE_ENCODER_VIETWARE_X<a name="BRONZECORE_ENCODER_VIETWARE_X"></a>

> **`extern const BronzeCoreEncoder BRONZECORE_ENCODER_VIETWARE_X`**
>
> Vietware X encoder.
>

### BRONZECORE_ENCODER_VIQR<a name="BRONZECORE_ENCODER_VIQR"></a>

> **`extern const BronzeCoreEncoder BRONZECORE_ENCODER_VIQR`**
>
> VIQR encoder.
>

### BRONZECORE_ENCODER_VISCII<a name="BRONZECORE_ENCODER_VISCII"></a>

> **`extern const BronzeCoreEncoder BRONZECORE_ENCODER_VISCII`**
>
> VISCII encoder.
>

### BRONZECORE_ENCODER_VNI_WINDOWS<a name="BRONZECORE_ENCODER_VNI_WINDOWS"></a>

> **`extern const BronzeCoreEncoder BRONZECORE_ENCODER_VNI_WINDOWS`**
>
> VNI Windows encoder.
>

### BRONZECORE_ENCODER_VPS<a name="BRONZECORE_ENCODER_VPS"></a>

> **`extern const BronzeCoreEncoder BRONZECORE_ENCODER_VPS`**
>
> VPS encoder.
>

### BRONZECORE_ENCODER_WINDOWS_1258<a name="BRONZECORE_ENCODER_WINDOWS_1258"></a>

> **`extern const BronzeCoreEncoder BRONZECORE_ENCODER_WINDOWS_1258`**
>
> Windows-1258 encoder.
>

### BRONZECORE_ENCODER_XKB_COMPOSE<a name="BRONZECORE_ENCODER_XKB_COMPOSE"></a>

> **`extern const BronzeCoreEncoder BRONZECORE_ENCODER_XKB_COMPOSE`**
>
> XKB keysyms serialized as consecutive 32-bit little-endian values.
>
> Printable ASCII and untoned vowels use one keysym. Toned vowels use a
> dead key followed by their base vowel, and đ/Đ use Multi_key, minus, d/D.
> Set BRONZECORE_ENCODER_COMPOSE_ALL to prefix the otherwise bare keysyms
> with Multi_key and F12. The client must load the bundled
> data/compose/XCompose table. This is not text or a physical keycode sequence.
> The caller supplies the layout and Compose context.
>
> COMPOSE_ALL requires BRONZECORE_XKB_COMPOSE_BYTES_PER_SYMBOL bytes per
> symbol in the selected view: raw keys when restoring, otherwise composed
> characters plus any pending key. Insufficient capacity is rejected before
> encoding. Without COMPOSE_ALL only the exact byte count is required.
>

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
> **`BronzeCoreOutputResult bronzecore_commit(const BronzeCore* s, BronzeCoreConfig config, const BronzeCoreEncoder* encoder, void* out, size_t capacity)`**
>
> Render a committed word, applying raw restoration and no lexical rules.
>

### bronzecore_commit_lexicon<a name="bronzecore_commit_lexicon"></a>
> **`BronzeCoreText bronzecore_commit_lexicon(const BronzeCore* s, BronzeCoreConfig cfg, const BronzeCoreLexicon* lexicon, char* scratch, int nfd)`**
>
> Finalize a word; consider automatic macros and spell exceptions before
> commit-time restoration. Explicit raw view bypasses the lexicon.
> Supply BRONZECORE_OUTPUT_CAPACITY bytes of scratch even when a macro
> matches; the returned text may be longer and borrow lexicon storage.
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

### bronzecore_dictionary_find<a name="bronzecore_dictionary_find"></a>
> **`unsigned bronzecore_dictionary_find(const BronzeCoreDictionary* dictionary, const char* nfc, size_t bytes)`**
>
> Look up an exact case-sensitive word; return its weight or zero.
>

### bronzecore_dictionary_load<a name="bronzecore_dictionary_load"></a>
> **`BronzeCoreDictionaryResult bronzecore_dictionary_load( const char* text, size_t bytes, BronzeCoreDictionaryEntry* entries, size_t capacity)`**
>
> Parse, sort and deduplicate ASCII-whitespace-separated NFC UTF-8 tokens.
>
> A leading BOM is optional. Entries have weight 1 and borrow input, which
> must remain immutable and alive. Input and output must not overlap.
> Pass NULL/0 to query capacity. Errors leave entries unchanged.
>

### bronzecore_dictionary_valid<a name="bronzecore_dictionary_valid"></a>
> **`int bronzecore_dictionary_valid(const BronzeCoreDictionary* dictionary)`**
>
> Validate UTF-8, positive weights and strictly increasing byte order.
> Supply normalized NFC yourself. NULL represents an empty dictionary.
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
>      Edit delta. A nonzero boundary leaves the state unchanged.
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

### bronzecore_edit_lexicon<a name="bronzecore_edit_lexicon"></a>
> **`BronzeCoreLexicalEdit bronzecore_edit_lexicon(BronzeCore* s, const BronzeCoreKeymap* map, BronzeCoreConfig cfg, unsigned key, const BronzeCoreLexicon* lexicon, char* scratch, int nfd)`**
>
> Feed a regular key, or BRONZECORE_MACRO_TRIGGER for explicit expansion.
> On an explicit trigger with no match: no edit, no boundary, not consumed.
> With a match: finalize, consume the trigger, and leave clearing the
> finished state to the caller. Regular non-boundary edits do not look up
> macros. On a delimiter boundary, the caller still handles the delimiter.
>

### bronzecore_edit_lexicon_indexed<a name="bronzecore_edit_lexicon_indexed"></a>
> **`BronzeCoreLexicalEdit bronzecore_edit_lexicon_indexed( BronzeCore* s, const BronzeCoreKeyIndex* index, BronzeCoreConfig cfg, unsigned key, const BronzeCoreLexicon* lexicon, char* scratch, int nfd)`**
>
> Indexed variant of bronzecore_edit_lexicon().
>

### bronzecore_edit_surrounding<a name="bronzecore_edit_surrounding"></a>
> **`int bronzecore_edit_surrounding(BronzeCore* s, const BronzeCoreKeymap* map, BronzeCoreConfig cfg, unsigned key, const char* visible, size_t visible_bytes, char* out, int nfd, BronzeCoreEdit* delta)`**
>
> Edit an owned surrounding suffix immediately before the cursor.
>
> `visible` is a non-null bounded UTF-8 span of at most 160 bytes; a
> terminator is not required. The caller must revalidate focus, cursor,
> selection and span before applying the edit, and must pass the exact app
> text rather than a regenerated UTF-8 string. Buffers and state must not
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
>      Byte offset of the adopted suffix, or BRONZECORE_SIZE_MAX if none is
> valid.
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

### bronzecore_profile_deserialize<a name="bronzecore_profile_deserialize"></a>
> **`BronzeCoreProfileResult bronzecore_profile_deserialize( const BronzeCoreU8* bytes, size_t length, BronzeCoreConfig* config, BronzeCoreRule* rules, size_t rule_capacity)`**
>
> Decode one entire profile, preserving rule order (including duplicates).
> No outputs change on error. config is optional; rules may be NULL at zero
> capacity. Input and output storage must not overlap.
>

### bronzecore_profile_serialize<a name="bronzecore_profile_serialize"></a>
> **`BronzeCoreProfileResult bronzecore_profile_serialize( BronzeCoreConfig cfg, const BronzeCoreKeymap* map, BronzeCoreU8* bytes, size_t capacity)`**
>
> Serialize the configuration and ordered rules.
>
> Pass NULL/0 to query size. Invalid input or insufficient capacity leaves
> the output unchanged. Input and output must not overlap.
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
> **`BronzeCoreOutputResult bronzecore_render(const BronzeCore* s, BronzeCoreConfig config, const BronzeCoreEncoder* encoder, void* out, size_t capacity)`**
>
> Render raw output bytes, without a NUL terminator or BOM.
> A NULL encoder selects UTF-8 NFC. Copy a Unicode encoder and set
> BRONZECORE_ENCODER_NFD to select NFD, or copy the XKB Compose encoder and set
> BRONZECORE_ENCODER_COMPOSE_ALL. Other formats require options to be zero.
> Pass NULL/0 to query capacity.
> On failure no bytes are written.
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

### bronzecore_segment_edit<a name="bronzecore_segment_edit"></a>
> **`BronzeCoreSegmentEdit bronzecore_segment_edit( BronzeCoreSegmentState* state, const BronzeCoreKeymap* map, BronzeCoreConfig cfg, unsigned key, const BronzeCoreSegmentOptions* options, char* out, size_t capacity)`**
>
> Feed a key, composing separate syllables as you type without inserting
> spaces. The incomplete tail remains editable. Output is a NUL-terminated
> insertion suffix; delta.delete_chars uses cfg's configured units.
>
> A buffered key is consumed only on successful output. Boundaries and
> FULL leave both state and key untouched; commit the already-visible text
> (or call bronzecore_segment_flush) before passing the boundary/retrying.
> On NO_SPACE no state or output changes, and the delta still reports both
> deletion units and required insertion bytes (excluding the NUL). Pass
> sufficient capacity to consume the key.
>
> The caller must own the previous visible suffix. Keep config, keymap,
> dictionary and normalization mode stable until the run is committed.
>

### bronzecore_segment_flush<a name="bronzecore_segment_flush"></a>
> **`BronzeCoreSegmentResult bronzecore_segment_flush( BronzeCoreSegmentState* state, const BronzeCoreKeymap* map, BronzeCoreConfig cfg, const BronzeCoreSegmentOptions* options, char* out, size_t capacity)`**
>
> Clear the run only after successful output (including literal fallback).
>

### bronzecore_segment_key<a name="bronzecore_segment_key"></a>
> **`BronzeCoreSegmentKeyStatus bronzecore_segment_key(BronzeCoreSegmentState* state, const BronzeCoreKeymap* map, BronzeCoreConfig cfg, unsigned key)`**
>
> BUFFERED means consumed (including backspace). BOUNDARY and FULL leave
> the key unconsumed: flush, then pass the boundary key or retry a full key.
> Escaped keys are boundaries. Punctuation in the keymap is an operator.
>

### bronzecore_segment_keys<a name="bronzecore_segment_keys"></a>
> **`BronzeCoreSegmentResult bronzecore_segment_keys( const BronzeCoreKeymap* map, BronzeCoreConfig cfg, const char* keys, size_t key_count, const BronzeCoreSegmentOptions* options, char* out, size_t capacity)`**
>
> Segment a contiguous printable ASCII keystroke run, composing each part
> with the selected keymap. Boundaries are internal; no separators are
> inserted. A tie or no valid path returns the input intact.
> With spelling disabled in cfg, segmentation itself uses Strict grammar.
> Optional lexical coverage ranks before fewer syllables and summed weight.
> Pass NULL, 0 for sizing; input and output must not overlap.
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

### bronzecore_valid_lexicon<a name="bronzecore_valid_lexicon"></a>
> **`int bronzecore_valid_lexicon(const BronzeCore* s, BronzeCoreConfig cfg, const BronzeCoreLexicon* lexicon)`**
>
> Validate with exact NFC exceptions in addition to the regular grammar.
> Exceptions affect the commit decision, not candidate generation.
>
