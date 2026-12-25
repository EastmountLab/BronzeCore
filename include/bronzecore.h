/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef BRONZECORE_H_INCLUDED
#define BRONZECORE_H_INCLUDED
#include <limits.h>
#include <stddef.h> /* size_t in the public API and struct fields */

/* Override BRONZECORE_HAVE_STDINT=0 or 1 when the compiler cannot probe it. */
#ifndef BRONZECORE_HAVE_STDINT
#if (defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L) || \
    (defined(__cplusplus) && __cplusplus >= 201103L)
#define BRONZECORE_HAVE_STDINT 1
#elif defined(__has_include)
#if __has_include(<stdint.h>)
#define BRONZECORE_HAVE_STDINT 1
#else
#define BRONZECORE_HAVE_STDINT 0
#endif
#else
#define BRONZECORE_HAVE_STDINT 0
#endif
#endif

#if CHAR_BIT != 8
#error BronzeCore requires octets (CHAR_BIT == 8)
#endif

#if BRONZECORE_HAVE_STDINT
#include <stdint.h>
/** Unsigned 8-bit integer. */
typedef uint8_t BronzeCoreU8;
/** Unsigned 16-bit integer. */
typedef uint16_t BronzeCoreU16;
/** Unsigned 32-bit integer. */
typedef uint32_t BronzeCoreU32;
#else
/* Fixed-width aliases without <stdint.h>. */
typedef unsigned char BronzeCoreU8;
#if USHRT_MAX == 65535U
typedef unsigned short BronzeCoreU16;
#elif UINT_MAX == 65535U
typedef unsigned int BronzeCoreU16;
#elif ULONG_MAX == 65535UL
typedef unsigned long BronzeCoreU16;
#else
#error BronzeCore requires an unsigned 16-bit integer type
#endif
#if UINT_MAX == 4294967295UL
typedef unsigned int BronzeCoreU32;
#elif ULONG_MAX == 4294967295UL
typedef unsigned long BronzeCoreU32;
#elif USHRT_MAX == 4294967295UL
typedef unsigned short BronzeCoreU32;
#else
#error BronzeCore requires an unsigned 32-bit integer type
#endif
#endif

#define BRONZECORE_U16_MAX 65535U
#define BRONZECORE_SIZE_MAX ((size_t)-1)
#ifdef __cplusplus
extern "C" {
#endif
/* Runtime memory and string operations with optional macro overrides. */
#ifndef bronze_memcpy
#include <string.h>
#define bronze_memcpy memcpy
#else
void* bronze_memcpy(void*, const void*, size_t);
#endif
#ifndef bronze_memmove
#include <string.h>
#define bronze_memmove memmove
#else
void* bronze_memmove(void*, const void*, size_t);
#endif
#ifndef bronze_memcmp
#include <string.h>
#define bronze_memcmp memcmp
#else
int bronze_memcmp(const void*, const void*, size_t);
#endif
#ifndef bronze_memchr
#include <string.h>
#define bronze_memchr memchr
#else
void* bronze_memchr(const void*, int, size_t);
#endif
#ifndef bronze_strlen
#include <string.h>
#define bronze_strlen strlen
#else
size_t bronze_strlen(const char*);
#endif
/** Packed composition configuration. */
typedef BronzeCoreU16 BronzeCoreConfig;
/**
 * Required size of the caller-owned UTF-8 output buffer, including the
 * terminating NUL.
 */
enum { BRONZECORE_OUTPUT_CAPACITY = 161 };

/**
 * Bit positions of the fields packed into a BronzeCoreConfig.
 *
 * A zero config enables: pending off, traditional style, key undo,
 * spelling off, restore off, same-key undo, contextual normalization,
 * scalar delta units, contextual shape marking, and standard onsets.
 */
enum {
  BRONZECORE_PENDING_SHIFT = 0,
  BRONZECORE_STYLE_SHIFT = 2,
  BRONZECORE_BACKSPACE_SHIFT = 3,
  BRONZECORE_SPELL_SHIFT = 4,
  BRONZECORE_RESTORE_SHIFT = 6,
  BRONZECORE_UNDO_SHIFT = 8,
  BRONZECORE_NORM_SHIFT = 10,
  BRONZECORE_DELTA_SHIFT = 11,
  BRONZECORE_GLIDE_SHIFT = 13,
  BRONZECORE_MARK_SHIFT = 14,
  BRONZECORE_FOREIGN_ONSET_SHIFT = 15
};

/**
 * Tone placement style for open oa / oe / uy syllables.
 *
 * BRONZECORE_TRADITIONAL gives hòa, khỏe, thủy (default);
 * BRONZECORE_MODERN gives hoà, khoẻ, thuỷ.
 *
 * BRONZECORE_KEYSTROKE undoes a key; BRONZECORE_GRAPHEME deletes an
 * output grapheme.
 */
enum {
  BRONZECORE_TRADITIONAL = 0,
  BRONZECORE_MODERN = 1,
  BRONZECORE_KEYSTROKE = 0,
  BRONZECORE_GRAPHEME = 1
};

/** Spelling validation level. */
enum {
  BRONZECORE_SPELL_OFF = 0,
  BRONZECORE_RELAXED = 1,
  BRONZECORE_STRICT = 2
};

/** Raw-key restore mode. */
enum {
  BRONZECORE_RESTORE_OFF = 0,
  BRONZECORE_ON_COMMIT = 1,
  BRONZECORE_IMMEDIATE = 2
};

/** Repeated-key behavior for tone and shape keys. */
enum {
  BRONZECORE_SAME_KEY = 0,
  BRONZECORE_SAME_ACTION = 1,
  BRONZECORE_UNDO_OFF = 2
};

/** Contextual normalization mode. */
enum { BRONZECORE_CONTEXTUAL = 0, BRONZECORE_NORM_OFF = 1 };

/** Glide handling for u following q. */
enum { BRONZECORE_GLIDE_AS_VOWEL = 0, BRONZECORE_GLIDE_PENDING = 1 };

/**
 * Shape marking policy. Free marking accepts the first matching keymap
 * rule without an orthographic probe. Tone placement, pending keys and
 * normalization keep their own policies. Spelling validation and raw-key
 * restore are not disabled; keep restore off to commit invalid syllables
 * with their marks intact.
 */
enum { BRONZECORE_MARK_CONTEXTUAL = 0, BRONZECORE_MARK_FREE = 1 };

/** Permit single-letter f/j/w/z onsets without relaxing rhyme or tone rules. */
enum { BRONZECORE_FOREIGN_ONSET_OFF = 0, BRONZECORE_FOREIGN_ONSET_ON = 1 };

/** Units used for the delete side of an edit delta. */
enum {
  BRONZECORE_SCALAR = 0,
  BRONZECORE_BYTE = 1,
  BRONZECORE_DELTA_GRAPHEME = 2
};

/**
 * Pack a field value into a configuration.
 *
 * @param value Field value.
 * @param shift One of the BRONZECORE_*_SHIFT constants.
 */
#define BRONZECORE_CFG(value, shift) \
  ((BronzeCoreConfig)((unsigned)(value) << (shift)))

/**
 * Extract a masked field from a configuration.
 *
 * @param cfg Configuration.
 * @param shift One of the BRONZECORE_*_SHIFT constants.
 * @param mask Field mask.
 */
#define BRONZECORE_GET(cfg, shift, mask) (((unsigned)(cfg) >> (shift)) & (mask))

/**
 * Check that a configuration only uses defined field values.
 *
 * @param config Configuration to validate.
 * @return 1 if valid, 0 otherwise.
 */
int bronzecore_config_valid(BronzeCoreConfig config);

/**
 * Composition state for one input stream.
 *
 * Zero-initialize to start or reset; copy by value to snapshot.
 * Do not modify individual fields or access one state concurrently.
 */
typedef struct BronzeCore {
  BronzeCoreU8 c[32], n, tone, pending_key, pending_pos, raw[64], raw_n,
      seed[32], seed_n, seed_tone, literal_undo, raw_view;
} BronzeCore;

/** Pending-key handling modes. */
enum {
  BRONZECORE_PENDING_OFF,
  BRONZECORE_PENDING_AFTER_ONSET,
  BRONZECORE_PENDING_ANYWHERE
};

/** Character IDs understood by rule targets and the engine. */
enum {
  BRONZECORE_A = 1,
  BRONZECORE_A_BREVE,
  BRONZECORE_A_CIRC,
  BRONZECORE_E,
  BRONZECORE_E_CIRC,
  BRONZECORE_I,
  BRONZECORE_O,
  BRONZECORE_O_CIRC,
  BRONZECORE_O_HORN,
  BRONZECORE_U,
  BRONZECORE_U_HORN,
  BRONZECORE_Y,
  BRONZECORE_D_STROKE
};

/**
 * Packed rule: trigger key plus source and destination characters.
 *
 * The low byte is the ASCII trigger. The high byte holds source and
 * destination nibbles; source 0 is a tone, source 14 a horn pair, and
 * source 13 the letter d, and source 15 a direct insertion.
 */
typedef BronzeCoreU16 BronzeCoreRule;

/**
 * Build a rule from a trigger key and source/destination values.
 *
 * @param k ASCII trigger key.
 * @param a Source character or tone selector.
 * @param b Destination character.
 */
#define BRONZECORE_R(k, a, b)                                  \
  ((BronzeCoreRule)((BronzeCoreU8)(k) | ((unsigned)(a) << 8) | \
                    ((unsigned)(b) << 12)))

/**
 * Build a tone rule.
 *
 * @param k ASCII trigger key.
 * @param t Tone to apply.
 */
#define BRONZECORE_T(k, t) BRONZECORE_R(k, 0, t)

/**
 * Build a horn rule for o and u.
 *
 * @param k ASCII trigger key.
 */
#define BRONZECORE_H(k) BRONZECORE_R(k, 14, BRONZECORE_O_HORN)

/** Explicit uppercase targets for nonalphabetic direct triggers. */
#define BRONZECORE_DIRECT_UPPER_O_HORN 14
#define BRONZECORE_DIRECT_UPPER_U_HORN 15

/**
 * Insert a letter without requiring a base key. An alphabetic uppercase
 * trigger preserves uppercase. A trigger shared with any other rule
 * only inserts directly at the start of a composition.
 */
#define BRONZECORE_DIRECT(k, symbol) BRONZECORE_R(k, 15, symbol)

/** Source nibble denoting the letter d. */
#define BRONZECORE_D 13

/**
 * Caller-owned keymap.
 *
 * Rules must be sorted by ASCII trigger; equal triggers are tried in list
 * order. The map must outlive every index and state that references it.
 */
typedef struct BronzeCoreKeymap {
  const BronzeCoreRule* rules;
  size_t count;
} BronzeCoreKeymap;

/** Built-in Telex rules, sorted by ASCII trigger. */
static const BronzeCoreRule bronzecore_telex_rules[] = {
    BRONZECORE_R('a', BRONZECORE_A, BRONZECORE_A_CIRC),
    BRONZECORE_R('d', BRONZECORE_D, BRONZECORE_D_STROKE),
    BRONZECORE_R('e', BRONZECORE_E, BRONZECORE_E_CIRC),
    BRONZECORE_T('f', 2),
    BRONZECORE_T('j', 5),
    BRONZECORE_R('o', BRONZECORE_O, BRONZECORE_O_CIRC),
    BRONZECORE_T('r', 3),
    BRONZECORE_T('s', 1),
    BRONZECORE_H('w'),
    BRONZECORE_R('w', BRONZECORE_O, BRONZECORE_O_HORN),
    BRONZECORE_R('w', BRONZECORE_U, BRONZECORE_U_HORN),
    BRONZECORE_R('w', BRONZECORE_A, BRONZECORE_A_BREVE),
    BRONZECORE_T('x', 4),
    BRONZECORE_T('z', 0),
};
/** Ready-to-use Telex keymap. */
static const BronzeCoreKeymap BRONZECORE_TELEX = {
    bronzecore_telex_rules,
    sizeof bronzecore_telex_rules / sizeof bronzecore_telex_rules[0]};

/** Built-in VNI rules, sorted by ASCII trigger. */
static const BronzeCoreRule bronzecore_vni_rules[] = {
    BRONZECORE_T('0', 0),
    BRONZECORE_T('1', 1),
    BRONZECORE_T('2', 2),
    BRONZECORE_T('3', 3),
    BRONZECORE_T('4', 4),
    BRONZECORE_T('5', 5),
    BRONZECORE_R('6', BRONZECORE_A, BRONZECORE_A_CIRC),
    BRONZECORE_R('6', BRONZECORE_E, BRONZECORE_E_CIRC),
    BRONZECORE_R('6', BRONZECORE_O, BRONZECORE_O_CIRC),
    BRONZECORE_H('7'),
    BRONZECORE_R('7', BRONZECORE_O, BRONZECORE_O_HORN),
    BRONZECORE_R('7', BRONZECORE_U, BRONZECORE_U_HORN),
    BRONZECORE_R('8', BRONZECORE_A, BRONZECORE_A_BREVE),
    BRONZECORE_R('9', BRONZECORE_D, BRONZECORE_D_STROKE),
};
/** Ready-to-use VNI keymap. */
static const BronzeCoreKeymap BRONZECORE_VNI = {
    bronzecore_vni_rules,
    sizeof bronzecore_vni_rules / sizeof bronzecore_vni_rules[0]};

/** Built-in VIQR rules, sorted by ASCII trigger. */
static const BronzeCoreRule bronzecore_viqr_rules[] = {
    BRONZECORE_T('\'', 1),
    BRONZECORE_R('(', BRONZECORE_A, BRONZECORE_A_BREVE),
    BRONZECORE_H('+'),
    BRONZECORE_R('+', BRONZECORE_O, BRONZECORE_O_HORN),
    BRONZECORE_R('+', BRONZECORE_U, BRONZECORE_U_HORN),
    BRONZECORE_T('.', 5),
    BRONZECORE_T('0', 0),
    BRONZECORE_T('?', 3),
    BRONZECORE_R('^', BRONZECORE_A, BRONZECORE_A_CIRC),
    BRONZECORE_R('^', BRONZECORE_E, BRONZECORE_E_CIRC),
    BRONZECORE_R('^', BRONZECORE_O, BRONZECORE_O_CIRC),
    BRONZECORE_T('`', 2),
    BRONZECORE_R('d', BRONZECORE_D, BRONZECORE_D_STROKE),
    BRONZECORE_T('~', 4),
};
/** Ready-to-use VIQR keymap. */
static const BronzeCoreKeymap BRONZECORE_VIQR = {
    bronzecore_viqr_rules,
    sizeof bronzecore_viqr_rules / sizeof bronzecore_viqr_rules[0]};

/** Result of merging rules into two caller-owned output buffers. */
typedef enum BronzeCoreMergeStatus {
  BRONZECORE_MERGE_OK,
  BRONZECORE_MERGE_NO_SPACE,
  BRONZECORE_MERGE_INVALID
} BronzeCoreMergeStatus;

/**
 * Merge status and output counts in rules.
 */
typedef struct BronzeCoreMergeResult {
  BronzeCoreMergeStatus status;
  size_t merged_count;   /**< Unique, unambiguous rules. */
  size_t conflict_count; /**< All distinct candidates in conflicting groups. */
} BronzeCoreMergeResult;

/**
 * Merge sorted input keymaps without allocating.
 *
 * Exact duplicates collapse. Rules with the same trigger and source nibble
 * but different destinations form a conflict: every distinct candidate goes
 * to conflicts and none to merged. Distinct source nibbles are separate
 * selectors, ordered by first appearance for each key. Conflicts for one
 * selector are contiguous. Neither buffer is written unless both are large
 * enough.
 *
 * @param maps Array of source maps, sorted by trigger within each map.
 * @param map_count Number of source maps. NULL maps is allowed at count 0.
 * @param merged Caller storage for active rules, sorted by ASCII trigger.
 * @param merged_capacity Capacity of merged, in rules.
 * @param conflicts Caller storage for conflicting candidates, not a keymap.
 * @param conflict_capacity Capacity of conflicts, in rules.
 * @return Status and exact sizes. Query sizes with NULL buffers and zero
 * capacities. Conflicts alone do not make the operation fail.
 *
 * NULL output buffers require zero capacity. Output storage must not overlap
 * either the other output buffer or any input. An indexed keymap still
 * supports at most 255 rules; the merge itself does not impose that limit.
 */
BronzeCoreMergeResult bronzecore_merge_rules(const BronzeCoreKeymap* maps,
                                             size_t map_count,
                                             BronzeCoreRule* merged,
                                             size_t merged_capacity,
                                             BronzeCoreRule* conflicts,
                                             size_t conflict_capacity);

/** Serialized profile v1: BCRP, version 1, LE16 config and count, LE16 rules.
 */
enum { BRONZECORE_PROFILE_HEADER_SIZE = 9 };

/** Profile serialization and deserialization status. */
typedef enum BronzeCoreProfileStatus {
  BRONZECORE_PROFILE_OK,
  BRONZECORE_PROFILE_NO_SPACE,
  BRONZECORE_PROFILE_INVALID,
  BRONZECORE_PROFILE_UNSUPPORTED_VERSION
} BronzeCoreProfileStatus;

/** Profile status and exact byte and rule counts. */
typedef struct BronzeCoreProfileResult {
  BronzeCoreProfileStatus status;
  size_t bytes;      /**< Exact serialized byte count. */
  size_t rule_count; /**< Exact decoded rule count. */
} BronzeCoreProfileResult;

/**
 * Serialize the configuration and ordered rules.
 *
 * Pass NULL/0 to query size. Invalid input or insufficient capacity leaves
 * the output unchanged. Input and output must not overlap.
 */
BronzeCoreProfileResult bronzecore_profile_serialize(
    BronzeCoreConfig cfg,
    const BronzeCoreKeymap* map,
    BronzeCoreU8* bytes,
    size_t capacity);

/**
 * Decode one entire profile, preserving rule order (including duplicates).
 * No outputs change on error. config is optional; rules may be NULL at zero
 * capacity. Input and output storage must not overlap.
 */
BronzeCoreProfileResult bronzecore_profile_deserialize(
    const BronzeCoreU8* bytes,
    size_t length,
    BronzeCoreConfig* config,
    BronzeCoreRule* rules,
    size_t rule_capacity);

/** Maximum raw keys in one optional auto-segment run. */
enum {
  BRONZECORE_SEGMENT_MAX_KEYS = 128,
  BRONZECORE_SEGMENT_OUTPUT_CAPACITY = BRONZECORE_SEGMENT_MAX_KEYS * 5 + 1
};

/** Borrowed NFC UTF-8 token, not necessarily NUL-terminated. Weight is > 0. */
typedef struct BronzeCoreDictionaryEntry {
  const char* word;
  BronzeCoreU16 bytes, weight;
} BronzeCoreDictionaryEntry;

/** Immutable table sorted by unsigned UTF-8 bytes, with no duplicate keys. */
typedef struct BronzeCoreDictionary {
  const BronzeCoreDictionaryEntry* entries;
  size_t count;
} BronzeCoreDictionary;

/** Dictionary parsing status. */
typedef enum BronzeCoreDictionaryStatus {
  BRONZECORE_DICTIONARY_OK,
  BRONZECORE_DICTIONARY_NO_SPACE,
  BRONZECORE_DICTIONARY_INVALID
} BronzeCoreDictionaryStatus;

/** Dictionary parsing status and entry counts. */
typedef struct BronzeCoreDictionaryResult {
  BronzeCoreDictionaryStatus status;
  size_t count;    /**< Unique entries on success. */
  size_t required; /**< Token count before deduplication. */
} BronzeCoreDictionaryResult;

/** Validate UTF-8, positive weights and strictly increasing byte order.
 * Supply normalized NFC yourself. NULL represents an empty dictionary. */
int bronzecore_dictionary_valid(const BronzeCoreDictionary* dictionary);

/** Look up an exact case-sensitive word; return its weight or zero. */
unsigned bronzecore_dictionary_find(const BronzeCoreDictionary* dictionary,
                                    const char* nfc,
                                    size_t bytes);

/**
 * Parse, sort and deduplicate ASCII-whitespace-separated NFC UTF-8 tokens.
 *
 * A leading BOM is optional. Entries have weight 1 and borrow input, which
 * must remain immutable and alive. Input and output must not overlap.
 * Pass NULL/0 to query capacity. Errors leave entries unchanged.
 */
BronzeCoreDictionaryResult bronzecore_dictionary_load(
    const char* text,
    size_t bytes,
    BronzeCoreDictionaryEntry* entries,
    size_t capacity);

/**
 * Score an NFC UTF-8 segmentation candidate.
 *
 * @param userdata Caller context from BronzeCoreSegmentOptions.
 * @param nfc Candidate bytes, not necessarily NUL-terminated.
 * @param bytes Length of the candidate.
 * @return Negative to reject, zero to use grammar, positive to accept with
 * that weight.
 */
typedef int (*BronzeCoreSegmentScore)(void* userdata,
                                      const char* nfc,
                                      size_t bytes);

/** Scoring and UTF-8 output options for segmentation. */
typedef struct BronzeCoreSegmentOptions {
  BronzeCoreSegmentScore score; /**< Optional deterministic lexical score. */
  void* userdata;
  const BronzeCoreDictionary* dictionary; /**< Optional external NFC words. */
  int nfd;
} BronzeCoreSegmentOptions;

/** Segmentation result status. */
typedef enum BronzeCoreSegmentStatus {
  BRONZECORE_SEGMENT_OK,
  BRONZECORE_SEGMENT_LITERAL,
  BRONZECORE_SEGMENT_NO_SPACE,
  BRONZECORE_SEGMENT_INVALID
} BronzeCoreSegmentStatus;

/** Segmentation status, output size and syllable count. */
typedef struct BronzeCoreSegmentResult {
  BronzeCoreSegmentStatus status;
  size_t
      output_bytes; /**< Required bytes excluding the NUL, also on NO_SPACE. */
  size_t syllables; /**< Zero if no unique partition was found. */
} BronzeCoreSegmentResult;

/**
 * Segment a contiguous printable ASCII keystroke run, composing each part
 * with the selected keymap. Boundaries are internal; no separators are
 * inserted. A tie or no valid path returns the input intact.
 * With spelling disabled in cfg, segmentation itself uses Strict grammar.
 * Optional lexical coverage ranks before fewer syllables and summed weight.
 * Pass NULL, 0 for sizing; input and output must not overlap.
 */
BronzeCoreSegmentResult bronzecore_segment_keys(
    const BronzeCoreKeymap* map,
    BronzeCoreConfig cfg,
    const char* keys,
    size_t key_count,
    const BronzeCoreSegmentOptions* options,
    char* out,
    size_t capacity);

/** Caller-owned live segmentation state. Zero-initialize before use. */
typedef struct BronzeCoreSegmentState {
  char keys[BRONZECORE_SEGMENT_MAX_KEYS];
  size_t count;
  char visible[BRONZECORE_SEGMENT_OUTPUT_CAPACITY]; /**< Cached edit view. */
  size_t visible_bytes;
  int visible_valid;
} BronzeCoreSegmentState;

/** Disposition of a key in a segmentation run. */
typedef enum BronzeCoreSegmentKeyStatus {
  BRONZECORE_SEGMENT_BUFFERED,
  BRONZECORE_SEGMENT_BOUNDARY,
  BRONZECORE_SEGMENT_FULL,
  BRONZECORE_SEGMENT_KEY_INVALID
} BronzeCoreSegmentKeyStatus;

/**
 * BUFFERED means consumed (including backspace). BOUNDARY and FULL leave
 * the key unconsumed: flush, then pass the boundary key or retry a full key.
 * Escaped keys are boundaries. Punctuation in the keymap is an operator.
 */
BronzeCoreSegmentKeyStatus bronzecore_segment_key(BronzeCoreSegmentState* state,
                                                  const BronzeCoreKeymap* map,
                                                  BronzeCoreConfig cfg,
                                                  unsigned key);

/** Clear the run only after successful output (including literal fallback). */
BronzeCoreSegmentResult bronzecore_segment_flush(
    BronzeCoreSegmentState* state,
    const BronzeCoreKeymap* map,
    BronzeCoreConfig cfg,
    const BronzeCoreSegmentOptions* options,
    char* out,
    size_t capacity);

/**
 * Feed one key through the keymap.
 *
 * @param s Composition state.
 * @param map Rule map.
 * @param config Packed configuration.
 * @param key Key value, either ASCII or wrapped by BRONZECORE_ESCAPE().
 * @return 1 if the key was consumed, 0 at a boundary or when the buffer is
 * full. On 0 the caller may commit, reset and retry, or pass the key through.
 */
int bronzecore_key(BronzeCore* s,
                   const BronzeCoreKeymap* map,
                   BronzeCoreConfig config,
                   unsigned key);

/**
 * Test whether the current composition is a complete syllable or a lone
 * Vietnamese vowel or barred d. An unfinished prefix may render while typing
 * without passing this check at commit.
 *
 * @param s Composition state.
 * @param config Packed configuration.
 * @return 1 if valid, 0 otherwise.
 */
int bronzecore_valid(const BronzeCore* s, BronzeCoreConfig config);

/** Encodings for length-delimited output. */
typedef enum BronzeCoreOutputFormat {
  BRONZECORE_OUTPUT_UTF8,
  BRONZECORE_OUTPUT_UTF16_LE,
  BRONZECORE_OUTPUT_UTF16_BE,
  BRONZECORE_OUTPUT_UTF32_LE,
  BRONZECORE_OUTPUT_UTF32_BE,
  BRONZECORE_OUTPUT_VIQR,
  BRONZECORE_OUTPUT_VISCII,
  BRONZECORE_OUTPUT_WINDOWS_1258,
  BRONZECORE_OUTPUT_TCVN3,
  BRONZECORE_OUTPUT_VNI_WINDOWS,
  BRONZECORE_OUTPUT_VPS,
  BRONZECORE_OUTPUT_BKHCM1,
  BRONZECORE_OUTPUT_BKHCM2,
  BRONZECORE_OUTPUT_VIETWARE_FULL,
  BRONZECORE_OUTPUT_VIETWARE_X,
  BRONZECORE_OUTPUT_NCR_DECIMAL,
  BRONZECORE_OUTPUT_NCR_HEX,
  BRONZECORE_OUTPUT_C_UNICODE,
  BRONZECORE_OUTPUT_C_UTF8_OCTAL,
  BRONZECORE_OUTPUT_CUSTOM,
  BRONZECORE_OUTPUT_XKB_COMPOSE
} BronzeCoreOutputFormat;

/** Byte capacity supplied to a custom glyph encoder. */
enum { BRONZECORE_ENCODE_GLYPH_CAPACITY = 12 };

/** Encoder option bits. Unicode encoders use NFC when options is zero. */
enum {
  BRONZECORE_ENCODER_NFD = 1,
  BRONZECORE_ENCODER_COMPOSE_ALL = 2 /**< XKB Compose only; requires the bundled table. */
};

/**
 * Encode one composition symbol.
 *
 * @param userdata Caller context from BronzeCoreEncoder.
 * @param symbol Vowel/đ ID or a literal ASCII byte.
 * @param uppercase 1 for an uppercase vowel/đ; 0 otherwise.
 * @param tone 0–5: none, acute, grave, hook, tilde, dot.
 * @param[out] out Buffer of BRONZECORE_ENCODE_GLYPH_CAPACITY bytes.
 * @return Count written, or 0 if unrepresentable.
 *
 * The callback runs for both sizing and output. It must be deterministic
 * and must not modify the composition.
 */
typedef size_t (*BronzeCoreEncodeGlyph)(void* userdata,
                                        unsigned symbol,
                                        unsigned uppercase,
                                        unsigned tone,
                                        BronzeCoreU8* out);

/** Output encoding and optional custom glyph callback. */
typedef struct BronzeCoreEncoder {
  BronzeCoreOutputFormat format;
  unsigned options; /**< NFD for Unicode encoders; COMPOSE_ALL for XKB Compose. */
  BronzeCoreEncodeGlyph glyph; /**< Required for OUTPUT_CUSTOM. */
  void* userdata;
} BronzeCoreEncoder;

/** UTF-8 encoder. */
extern const BronzeCoreEncoder BRONZECORE_ENCODER_UTF8;
/** UTF-16LE encoder. */
extern const BronzeCoreEncoder BRONZECORE_ENCODER_UTF16_LE;
/** UTF-16BE encoder. */
extern const BronzeCoreEncoder BRONZECORE_ENCODER_UTF16_BE;
/** UTF-32LE encoder. */
extern const BronzeCoreEncoder BRONZECORE_ENCODER_UTF32_LE;
/** UTF-32BE encoder. */
extern const BronzeCoreEncoder BRONZECORE_ENCODER_UTF32_BE;
/** VIQR encoder. */
extern const BronzeCoreEncoder BRONZECORE_ENCODER_VIQR;
/** VISCII encoder. */
extern const BronzeCoreEncoder BRONZECORE_ENCODER_VISCII;
/** Windows-1258 encoder. */
extern const BronzeCoreEncoder BRONZECORE_ENCODER_WINDOWS_1258;
/** TCVN3 (ABC) encoder. */
extern const BronzeCoreEncoder BRONZECORE_ENCODER_TCVN3;
/** VNI Windows encoder. */
extern const BronzeCoreEncoder BRONZECORE_ENCODER_VNI_WINDOWS;
/** VPS encoder. */
extern const BronzeCoreEncoder BRONZECORE_ENCODER_VPS;
/** BKHCM 1 encoder. */
extern const BronzeCoreEncoder BRONZECORE_ENCODER_BKHCM1;
/** BKHCM 2 encoder. */
extern const BronzeCoreEncoder BRONZECORE_ENCODER_BKHCM2;
/** Vietware Full encoder. */
extern const BronzeCoreEncoder BRONZECORE_ENCODER_VIETWARE_FULL;
/** Vietware X encoder. */
extern const BronzeCoreEncoder BRONZECORE_ENCODER_VIETWARE_X;
/** Decimal numeric character references encoder. */
extern const BronzeCoreEncoder BRONZECORE_ENCODER_NCR_DECIMAL;
/** Hexadecimal numeric character references encoder. */
extern const BronzeCoreEncoder BRONZECORE_ENCODER_NCR_HEX;
/** C Unicode escapes encoder. */
extern const BronzeCoreEncoder BRONZECORE_ENCODER_C_UNICODE;
/** C octal escapes for UTF-8 bytes encoder. */
extern const BronzeCoreEncoder BRONZECORE_ENCODER_C_UTF8_OCTAL;
/** Maximum output bytes per input symbol in an XKB Compose stream. */
enum { BRONZECORE_XKB_COMPOSE_BYTES_PER_SYMBOL = 12 };

/** XKB keysyms serialized as consecutive 32-bit little-endian values.
 *
 * Printable ASCII and untoned vowels use one keysym. Toned vowels use a
 * dead key followed by their base vowel, and đ/Đ use Multi_key, minus, d/D.
 * Set BRONZECORE_ENCODER_COMPOSE_ALL to prefix the otherwise bare keysyms
 * with Multi_key and F12. The client must load the bundled
 * data/compose/XCompose table. This is not text or a physical keycode sequence.
 * The caller supplies the layout and Compose context.
 *
 * COMPOSE_ALL requires BRONZECORE_XKB_COMPOSE_BYTES_PER_SYMBOL bytes per
 * symbol in the selected view: raw keys when restoring, otherwise composed
 * characters plus any pending key. Insufficient capacity is rejected before
 * encoding. Without COMPOSE_ALL only the exact byte count is required.
 */
extern const BronzeCoreEncoder BRONZECORE_ENCODER_XKB_COMPOSE;

/** Renderer result status. */
typedef enum BronzeCoreOutputStatus {
  BRONZECORE_OUTPUT_OK,
  BRONZECORE_OUTPUT_NO_SPACE,
  BRONZECORE_OUTPUT_UNREPRESENTABLE,
  BRONZECORE_OUTPUT_INVALID
} BronzeCoreOutputStatus;

/** Renderer status and byte count. */
typedef struct BronzeCoreOutputResult {
  BronzeCoreOutputStatus status;
  size_t bytes; /**< Written bytes on OK, minimum capacity on NO_SPACE. */
} BronzeCoreOutputResult;

/** Render raw output bytes, without a NUL terminator or BOM.
 * A NULL encoder selects UTF-8 NFC. Copy a Unicode encoder and set
 * BRONZECORE_ENCODER_NFD to select NFD, or copy the XKB Compose encoder and set
 * BRONZECORE_ENCODER_COMPOSE_ALL. Other formats require options to be zero.
 * Pass NULL/0 to query capacity.
 * On failure no bytes are written.
 */
BronzeCoreOutputResult bronzecore_render(const BronzeCore* s,
                                         BronzeCoreConfig config,
                                         const BronzeCoreEncoder* encoder,
                                         void* out,
                                         size_t capacity);

/** Render a committed word, applying raw restoration and no lexical rules. */
BronzeCoreOutputResult bronzecore_commit(const BronzeCore* s,
                                         BronzeCoreConfig config,
                                         const BronzeCoreEncoder* encoder,
                                         void* out,
                                         size_t capacity);

/**
 * Write the raw keystroke view as NUL-terminated UTF-8.
 *
 * @param s Composition state.
 * @param out Output buffer of BRONZECORE_OUTPUT_CAPACITY bytes.
 * @return Bytes written, excluding the terminating NUL.
 */
size_t bronzecore_raw(const BronzeCore* s, char* out);

/**
 * Seed a state from existing UTF-8 text.
 *
 * The import is transactional: the state is only replaced on success.
 *
 * @param s Composition state.
 * @param config Packed configuration.
 * @param text NUL-terminated UTF-8 input.
 * @return 1 on success, 0 if the text is outside the supported repertoire.
 */
int bronzecore_import(BronzeCore* s, BronzeCoreConfig config, const char* text);

/**
 * Mark an ASCII key as an explicit escape rather than a rule trigger.
 *
 * @param k ASCII key value.
 */
#define BRONZECORE_ESCAPE(k) ((unsigned)(k) | 128u)

/**
 * Delete the last composed character or cancel a pending key.
 *
 * @param s Composition state.
 * @param config Packed configuration.
 * @return 1 if the state changed, 0 if there was nothing to delete.
 */
int bronzecore_delete_output(BronzeCore* s, BronzeCoreConfig config);

/** Edit delta returned by the edit API. */
typedef struct BronzeCoreEdit {
  size_t delete_chars; /**< Units to delete, in the configured unit. */
  size_t insert_bytes; /**< UTF-8 bytes to insert. */
  int boundary;        /**< Non-zero when the state boundary was reached. */
} BronzeCoreEdit;

/** Events and matching modes for optional lexical rules. */
enum {
  BRONZECORE_MACRO_AUTO = 1,
  BRONZECORE_MACRO_EXPLICIT = 2,
  BRONZECORE_MACRO_RAW = 4,
  BRONZECORE_MACRO_TRIGGER = 256
};

/** An exact, case-sensitive macro. All strings are immutable UTF-8. */
typedef struct BronzeCoreMacro {
  const char* trigger;     /**< Exact composed NFC or raw keys. */
  const char* replacement; /**< Borrowed verbatim; may be empty. */
  const char* nfd;         /**< Optional replacement for NFD callers. */
  unsigned flags;          /**< AUTO, EXPLICIT, or both; optionally RAW. */
} BronzeCoreMacro;

/**
 * Caller-owned lookups. Each array is sorted by unsigned UTF-8 bytes:
 * unique macro triggers and exact NFC spell exceptions. A zero count
 * permits NULL. Keep both the arrays and strings alive during use.
 */
typedef struct BronzeCoreLexicon {
  const BronzeCoreMacro* macros;
  size_t macro_count;
  const char* const* accepted;
  size_t accepted_count;
  const BronzeCoreDictionary*
      dictionary; /**< Optional added spell exceptions. */
} BronzeCoreLexicon;

/** Text returned from caller scratch or borrowed from a matching macro. */
typedef struct BronzeCoreText {
  const char* text;
  size_t bytes;
  int expanded;
} BronzeCoreText;

/**
 * Validate with exact NFC exceptions in addition to the regular grammar.
 * Exceptions affect the commit decision, not candidate generation.
 */
int bronzecore_valid_lexicon(const BronzeCore* s,
                             BronzeCoreConfig cfg,
                             const BronzeCoreLexicon* lexicon);

/**
 * Finalize a word; consider automatic macros and spell exceptions before
 * commit-time restoration. Explicit raw view bypasses the lexicon.
 * Supply BRONZECORE_OUTPUT_CAPACITY bytes of scratch even when a macro
 * matches; the returned text may be longer and borrow lexicon storage.
 */
BronzeCoreText bronzecore_commit_lexicon(const BronzeCore* s,
                                         BronzeCoreConfig cfg,
                                         const BronzeCoreLexicon* lexicon,
                                         char* scratch,
                                         int nfd);

/**
 * Lexical edit plan for the caller-owned visible UTF-8 suffix.
 *
 * Apply delta before clearing a boundary state. A nonzero consumed field
 * means the key has already been handled.
 */
typedef struct BronzeCoreLexicalEdit {
  BronzeCoreEdit delta;
  const char* text;
  int expanded;
  int consumed;
} BronzeCoreLexicalEdit;

/**
 * Feed a regular key, or BRONZECORE_MACRO_TRIGGER for explicit expansion.
 * On an explicit trigger with no match: no edit, no boundary, not consumed.
 * With a match: finalize, consume the trigger, and leave clearing the
 * finished state to the caller. Regular non-boundary edits do not look up
 * macros. On a delimiter boundary, the caller still handles the delimiter.
 */
BronzeCoreLexicalEdit bronzecore_edit_lexicon(BronzeCore* s,
                                              const BronzeCoreKeymap* map,
                                              BronzeCoreConfig cfg,
                                              unsigned key,
                                              const BronzeCoreLexicon* lexicon,
                                              char* scratch,
                                              int nfd);

/** Edit status and UTF-8 delta from the live Free Marking segment path. */
typedef struct BronzeCoreSegmentEdit {
  BronzeCoreSegmentKeyStatus key;
  BronzeCoreSegmentStatus status;
  BronzeCoreEdit delta;
} BronzeCoreSegmentEdit;

/**
 * Feed a key, composing separate syllables as you type without inserting
 * spaces. The incomplete tail remains editable. Output is a NUL-terminated
 * insertion suffix; delta.delete_chars uses cfg's configured units.
 *
 * A buffered key is consumed only on successful output. Boundaries and
 * FULL leave both state and key untouched; commit the already-visible text
 * (or call bronzecore_segment_flush) before passing the boundary/retrying.
 * On NO_SPACE no state or output changes, and the delta still reports both
 * deletion units and required insertion bytes (excluding the NUL). Pass
 * sufficient capacity to consume the key.
 *
 * The caller must own the previous visible suffix. Keep config, keymap,
 * dictionary and normalization mode stable until the run is committed.
 */
BronzeCoreSegmentEdit bronzecore_segment_edit(
    BronzeCoreSegmentState* state,
    const BronzeCoreKeymap* map,
    BronzeCoreConfig cfg,
    unsigned key,
    const BronzeCoreSegmentOptions* options,
    char* out,
    size_t capacity);

/**
 * Feed one key and describe the resulting edit.
 *
 * @param s Composition state.
 * @param map Rule map.
 * @param config Packed configuration.
 * @param key Key value, either ASCII or wrapped by BRONZECORE_ESCAPE().
 * @param out Output buffer of BRONZECORE_OUTPUT_CAPACITY bytes.
 * @param nfd Non-zero for NFD output, zero for NFC.
 * @return Edit delta. A nonzero boundary leaves the state unchanged.
 */
BronzeCoreEdit bronzecore_edit(BronzeCore* s,
                               const BronzeCoreKeymap* map,
                               BronzeCoreConfig config,
                               unsigned key,
                               char* out,
                               int nfd);

/**
 * Switch between the composed and explicit raw-key views.
 *
 * @param s Composition state.
 * @param raw Non-zero for the raw view.
 * @return 1 on success, 0 when the state came from an import or seed.
 */
int bronzecore_restore(BronzeCore* s, int raw);

/** Caller-owned stack of composition snapshots. */
typedef struct BronzeCoreHistory {
  BronzeCore* items; /**< Caller-owned state storage. */
  size_t count;      /**< Number of stored states. */
  size_t capacity;   /**< Capacity of items. */
} BronzeCoreHistory;

/**
 * Feed one key while recording states in a caller-owned history.
 *
 * @param s Composition state.
 * @param map Rule map.
 * @param config Packed configuration.
 * @param key Key value.
 * @param history Undo stack.
 * @return Same as bronzecore_key().
 */
int bronzecore_key_history(BronzeCore* s,
                           const BronzeCoreKeymap* map,
                           BronzeCoreConfig config,
                           unsigned key,
                           BronzeCoreHistory* history);

/**
 * Restore the most recent state from a caller-owned history.
 *
 * @param s Composition state.
 * @param history Undo stack.
 * @return 1 if a state was restored, 0 if the history is empty.
 */
int bronzecore_rollback(BronzeCore* s, BronzeCoreHistory* history);

/**
 * Adopt the longest valid Vietnamese suffix of UTF-8 text.
 *
 * The prefix remains owned by the caller.
 *
 * @param s Composition state.
 * @param config Packed configuration.
 * @param text NUL-terminated UTF-8 input.
 * @return Byte offset of the adopted suffix, or BRONZECORE_SIZE_MAX if none is
 * valid.
 */
size_t bronzecore_import_suffix(BronzeCore* s,
                                BronzeCoreConfig config,
                                const char* text);

/**
 * ASCII trigger index for keymaps with at most 255 rules.
 *
 * The sorted rule array must remain immutable and alive.
 */
typedef struct BronzeCoreKeyIndex {
  const BronzeCoreRule* rules; /**< Rules borrowed from the keymap. */
  BronzeCoreU8 start[129];     /**< Start offset per ASCII trigger. */
} BronzeCoreKeyIndex;

/**
 * Build an index over a keymap.
 *
 * @param index Index to populate.
 * @param map Source keymap, which must remain alive and unchanged.
 * @return 1 on success, 0 if the map is invalid or unsorted.
 */
int bronzecore_index(BronzeCoreKeyIndex* index, const BronzeCoreKeymap* map);

/**
 * Feed one key using a prebuilt index.
 *
 * @param s Composition state.
 * @param index Prebuilt index.
 * @param cfg Packed configuration.
 * @param key Key value.
 * @return Same as bronzecore_key().
 */
int bronzecore_key_indexed(BronzeCore* s,
                           const BronzeCoreKeyIndex* index,
                           BronzeCoreConfig cfg,
                           unsigned key);

/**
 * Feed one key and describe the edit using a prebuilt index.
 *
 * @param s Composition state.
 * @param index Prebuilt index.
 * @param cfg Packed configuration.
 * @param key Key value.
 * @param out Output buffer of BRONZECORE_OUTPUT_CAPACITY bytes.
 * @param nfd Non-zero for NFD output, zero for NFC.
 * @return Same as bronzecore_edit().
 */
BronzeCoreEdit bronzecore_edit_indexed(BronzeCore* s,
                                       const BronzeCoreKeyIndex* index,
                                       BronzeCoreConfig cfg,
                                       unsigned key,
                                       char* out,
                                       int nfd);

/** Indexed variant of bronzecore_edit_lexicon(). */
BronzeCoreLexicalEdit bronzecore_edit_lexicon_indexed(
    BronzeCore* s,
    const BronzeCoreKeyIndex* index,
    BronzeCoreConfig cfg,
    unsigned key,
    const BronzeCoreLexicon* lexicon,
    char* scratch,
    int nfd);

/**
 * Edit an owned surrounding suffix immediately before the cursor.
 *
 * `visible` is a non-null bounded UTF-8 span of at most 160 bytes; a
 * terminator is not required. The caller must revalidate focus, cursor,
 * selection and span before applying the edit, and must pass the exact app
 * text rather than a regenerated UTF-8 string. Buffers and state must not
 * overlap; `out` holds BRONZECORE_OUTPUT_CAPACITY bytes.
 *
 * @param s Composition state.
 * @param map Rule map.
 * @param cfg Packed configuration.
 * @param key Key value.
 * @param visible Existing app text immediately before the cursor.
 * @param visible_bytes Length of visible in bytes.
 * @param out Output buffer.
 * @param nfd Non-zero for NFD output, zero for NFC.
 * @param delta Receives the edit delta.
 * @return 1 if the suffix was verified, 0 on mismatch. On 0 the state and
 * delta are not usable; do not commit or delete based on the result.
 */
int bronzecore_edit_surrounding(BronzeCore* s,
                                const BronzeCoreKeymap* map,
                                BronzeCoreConfig cfg,
                                unsigned key,
                                const char* visible,
                                size_t visible_bytes,
                                char* out,
                                int nfd,
                                BronzeCoreEdit* delta);

/**
 * Indexed variant of bronzecore_edit_surrounding().
 *
 * @param s Composition state.
 * @param index Prebuilt index.
 * @param cfg Packed configuration.
 * @param key Key value.
 * @param visible Existing app text immediately before the cursor.
 * @param visible_bytes Length of visible in bytes.
 * @param out Output buffer.
 * @param nfd Non-zero for NFD output, zero for NFC.
 * @param delta Receives the edit delta.
 * @return Same as bronzecore_edit_surrounding().
 */
int bronzecore_edit_surrounding_indexed(BronzeCore* s,
                                        const BronzeCoreKeyIndex* index,
                                        BronzeCoreConfig cfg,
                                        unsigned key,
                                        const char* visible,
                                        size_t visible_bytes,
                                        char* out,
                                        int nfd,
                                        BronzeCoreEdit* delta);

/**
 * Caller-owned LIFO undo log.
 *
 * Start with used = 0 and reset used after external state changes.
 * A forward entry occupies 6 + 2 * changed cells bytes;
 * a backspace entry occupies sizeof(BronzeCore) + 1 bytes.
 */
typedef struct BronzeCoreUndoLog {
  BronzeCoreU8* bytes; /**< Caller-owned storage. */
  size_t used;         /**< Bytes currently used. */
  size_t capacity;     /**< Capacity of bytes. */
} BronzeCoreUndoLog;

/**
 * Feed one key while appending to a caller-owned undo log.
 *
 * @param s Composition state.
 * @param map Rule map.
 * @param cfg Packed configuration.
 * @param key Key value.
 * @param log Undo log.
 * @return Same as bronzecore_key().
 */
int bronzecore_key_log(BronzeCore* s,
                       const BronzeCoreKeymap* map,
                       BronzeCoreConfig cfg,
                       unsigned key,
                       BronzeCoreUndoLog* log);

/**
 * Undo the most recent entry in a caller-owned undo log.
 *
 * @param s Composition state.
 * @param log Undo log.
 * @return 1 if an entry was undone, 0 if the log is empty.
 */
int bronzecore_rollback_log(BronzeCore* s, BronzeCoreUndoLog* log);
#ifdef __cplusplus
}
#endif
#endif
