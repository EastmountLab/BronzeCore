/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef BRONZECORE_H_INCLUDED
#define BRONZECORE_H_INCLUDED
#include <stddef.h> /* size_t in the public API and struct fields */
#include <stdint.h> /* uint8_t, uint16_t, and SIZE_MAX */
#ifdef __cplusplus
extern "C" {
#endif
/* Memory/string primitives used by the runtime. Each function checks its
   own macro (e.g. -Dbronze_memcpy=my_memcpy); when undefined it defaults
   to <string.h>, otherwise the external function is declared. */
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
typedef uint16_t BronzeCoreConfig;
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
 * and scalar delta units.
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
  BRONZECORE_GLIDE_SHIFT = 13
};

/**
 * Tone placement style for open oa / oe / uy syllables.
 *
 * BRONZECORE_TRADITIONAL gives hòa, khỏe, thủy (default);
 * BRONZECORE_MODERN gives hoà, khoẻ, thuỷ.
 *
 * BRONZECORE_KEYSTROKE and BRONZECORE_GRAPHEME select the units used by
 * edit deltas.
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
 * Zero-initialize before use. The fields are engine-owned: copy the whole
 * object to snapshot it, and zero it to reset composition. Do not access
 * one state concurrently from multiple threads.
 */
typedef struct BronzeCore {
  uint8_t c[32], n, tone, pending_key, pending_pos, raw[64], raw_n, seed[32],
      seed_n, seed_tone, literal_undo, raw_view;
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
 * source 13 the letter d.
 */
typedef uint16_t BronzeCoreRule;

/**
 * Build a rule from a trigger key and source/destination values.
 *
 * @param k ASCII trigger key.
 * @param a Source character or tone selector.
 * @param b Destination character.
 */
#define BRONZECORE_R(k, a, b)                             \
  ((BronzeCoreRule)((uint8_t)(k) | ((unsigned)(a) << 8) | \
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
 * Rule counts returned by bronzecore_merge_rules().
 *
 * Counts are in rules, not bytes.
 */
typedef struct BronzeCoreMergeResult {
  BronzeCoreMergeStatus status;
  size_t merged_count;    ///< Unique, unambiguous rules.
  size_t conflict_count;  ///< All distinct candidates in conflicting groups.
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
 * Test whether the current composition is structurally valid.
 *
 * @param s Composition state.
 * @param config Packed configuration.
 * @return 1 if valid, 0 otherwise.
 */
int bronzecore_valid(const BronzeCore* s, BronzeCoreConfig config);

/**
 * Write the committed word as NUL-terminated UTF-8.
 *
 * Each output buffer must hold BRONZECORE_OUTPUT_CAPACITY bytes.
 *
 * @param s Composition state.
 * @param config Packed configuration.
 * @param out Output buffer.
 * @param nfd Non-zero for NFD output, zero for NFC.
 * @return Bytes written, excluding the terminating NUL.
 */
size_t bronzecore_commit(const BronzeCore* s,
                         BronzeCoreConfig config,
                         char* out,
                         int nfd);

/**
 * Write the raw keystroke view as NUL-terminated UTF-8.
 *
 * @param s Composition state.
 * @param out Output buffer of BRONZECORE_OUTPUT_CAPACITY bytes.
 * @return Bytes written, excluding the terminating NUL.
 */
size_t bronzecore_raw(const BronzeCore* s, char* out);

/**
 * Write the currently visible text as NUL-terminated UTF-8.
 *
 * @param s Composition state.
 * @param config Packed configuration.
 * @param out Output buffer of BRONZECORE_OUTPUT_CAPACITY bytes.
 * @param nfd Non-zero for NFD output, zero for NFC.
 * @return Bytes written, excluding the terminating NUL.
 */
size_t bronzecore_render(const BronzeCore* s,
                         BronzeCoreConfig config,
                         char* out,
                         int nfd);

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
  size_t delete_chars;  ///< Units to delete, in the configured unit.
  size_t insert_bytes;  ///< UTF-8 bytes to insert.
  int boundary;         ///< Non-zero when the state boundary was reached.
} BronzeCoreEdit;

/**
 * Feed one key and describe the resulting edit.
 *
 * @param s Composition state.
 * @param map Rule map.
 * @param config Packed configuration.
 * @param key Key value, either ASCII or wrapped by BRONZECORE_ESCAPE().
 * @param out Output buffer of BRONZECORE_OUTPUT_CAPACITY bytes.
 * @param nfd Non-zero for NFD output, zero for NFC.
 * @return Edit delta; a non-zero boundary leaves the state unchanged so the
 * caller can commit and retry.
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

/**
 * Caller-owned optional undo stack.
 *
 * Storage is supplied by the caller; the engine never allocates heap or
 * keeps hidden persistent memory.
 */
typedef struct BronzeCoreHistory {
  BronzeCore* items;  ///< Caller-owned state storage.
  size_t count;       ///< Number of stored states.
  size_t capacity;    ///< Capacity of items.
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
 * @return Byte offset of the adopted suffix, or SIZE_MAX if none is valid.
 */
size_t bronzecore_import_suffix(BronzeCore* s,
                                BronzeCoreConfig config,
                                const char* text);

/**
 * Optional shared ASCII index over an immutable keymap.
 *
 * Rules must be sorted, immutable and live as long as the index. Maps with
 * more than 255 rules must use the unindexed API.
 */
typedef struct BronzeCoreKeyIndex {
  const BronzeCoreRule* rules;  ///< Rules borrowed from the keymap.
  uint8_t start[129];           ///< Start offset per ASCII trigger.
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

/**
 * Edit an owned surrounding suffix immediately before the cursor.
 *
 * `visible` is a non-null bounded UTF-8 span of at most 160 bytes; a
 * terminator is not required. The caller must revalidate focus, cursor,
 * selection and span before applying the edit, and must pass the exact app
 * text rather than bronzecore_render() output. Buffers and state must not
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
 * Used for one uninterrupted stream of bronzecore_key_log() and
 * bronzecore_rollback_log(). The caller supplies storage, starts with
 * used = 0, and clears it on external changes. A forward entry needs
 * 6 + 2 * changed cells bytes; a backspace entry needs
 * sizeof(BronzeCore) + 1 bytes.
 */
typedef struct BronzeCoreUndoLog {
  uint8_t* bytes;   ///< Caller-owned storage.
  size_t used;      ///< Bytes currently used.
  size_t capacity;  ///< Capacity of bytes.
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
