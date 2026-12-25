/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "key_action.h"

/** Score and next boundary of a candidate segmentation path. */
typedef struct SegmentPath {
  BronzeCoreU32 weight;
  BronzeCoreU16 next, parts, covered, unresolved, marks;
  BronzeCoreU8 undos, tied;
} SegmentPath;

static int segment_feed(BronzeCore* state,
                        const BronzeCoreKeymap* map,
                        const BronzeCoreKeyIndex* index,
                        BronzeCoreConfig cfg,
                        unsigned key) {
  return index ? bronzecore_key_indexed(state, index, cfg, key)
               : bronzecore_key(state, map, cfg, key);
}

static int segment_cmp(const SegmentPath* a, const SegmentPath* b) {
  if (!b->parts)
    return 1;
  /* Live candidates score consumed mark keystrokes before lexical coverage. */
  if (a->marks != b->marks)
    return a->marks > b->marks ? 1 : -1;
  /* Literal undo ranks before dictionary coverage and open tails. */
  if (a->undos != b->undos)
    return a->undos > b->undos ? 1 : -1;
  if (a->covered != b->covered)
    return a->covered > b->covered ? 1 : -1;
  if (a->unresolved != b->unresolved)
    return a->unresolved < b->unresolved ? 1 : -1;
  if (a->parts != b->parts)
    return a->parts < b->parts ? 1 : -1;
  if (a->weight != b->weight)
    return a->weight > b->weight ? 1 : -1;
  return 0;
}

static BronzeCoreSegmentResult segment(const BronzeCoreKeymap* map,
                                       BronzeCoreConfig cfg,
                                       const char* keys,
                                       size_t key_count,
                                       const BronzeCoreSegmentOptions* options,
                                       char* out,
                                       size_t capacity,
                                       int live) {
  BronzeCoreSegmentResult result = {BRONZECORE_SEGMENT_INVALID, 0, 0};
  BronzeCoreKeyIndex index;
  const BronzeCoreKeyIndex* fast = NULL;
  BronzeCoreConfig render_cfg, spell_cfg;
  SegmentPath paths[BRONZECORE_SEGMENT_MAX_KEYS + 1];
  const SegmentPath empty = {0};
  char buf[BRONZECORE_OUTPUT_CAPACITY];
  size_t i;
  unsigned emit;
  if ((key_count && !keys) || (capacity && !out) ||
      key_count > BRONZECORE_SEGMENT_MAX_KEYS || !bronzecore_config_valid(cfg))
    return result;
  for (i = 0; i < key_count; ++i) {
    unsigned key = (unsigned char)keys[i];
    if (key <= 32 || key >= 127)
      return result;
  }
  if (map && map->count <= 255) {
    if (!bronzecore_index(&index, map))
      return result;
    fast = &index;
  } else if (map) {
    unsigned previous = 0;
    if (!map->rules)
      return result;
    for (i = 0; i < map->count; ++i) {
      unsigned key = map->rules[i] & 255u;
      if (key < previous || key > 127 || (map->rules[i] >> 8) == 15)
        return result;
      previous = key;
    }
  }
  /* Candidate composition disables raw restoration. */
  render_cfg = (BronzeCoreConfig)(cfg & ~(3u << BRONZECORE_RESTORE_SHIFT));
  spell_cfg = cfg;
  if (!BRONZECORE_GET(cfg, BRONZECORE_SPELL_SHIFT, 3))
    spell_cfg |= BRONZECORE_CFG(BRONZECORE_STRICT, BRONZECORE_SPELL_SHIFT);
  for (i = 0; i <= key_count; ++i)
    paths[i] = empty;
  for (i = key_count; i != 0;) {
    BronzeCore state = {0};
    unsigned undos = 0;
    size_t j;
    --i;
    for (j = i; j < key_count; ++j) {
      unsigned last, score = 0;
      int letters, decision = 0, complete, cmp, action;
      unsigned key = (unsigned char)keys[j];
      SegmentPath path;
      size_t span;
      action = live ? bronzecore_key_action(&state, map, fast, render_cfg, key)
                    : segment_feed(&state, map, fast, render_cfg, key);
      if (!action)
        break;
      undos += action == BRONZECORE_ACTION_LITERAL_UNDO;
      if (j + 1 < key_count && !paths[j + 1].parts)
        continue;
      /* A repeated operator can become literal punctuation: do not
         consider it a completed syllable even if the grammar trims it. */
      last = state.n ? state.c[state.n - 1] & 127u : 0;
      letters = state.n && ((last >= 1 && last <= BRONZECORE_D_STROKE) ||
                            (last | 32u) - 'a' < 26u);
      if (letters && !state.pending_key && options &&
          (options->score || options->dictionary)) {
        size_t bytes = bronzecore_render_text(&state, render_cfg, buf, 0);
        if (options->score)
          decision = options->score(options->userdata, buf, bytes);
        if (decision > 0)
          score = (unsigned)decision;
        else if (!decision && options->dictionary)
          score = bronzecore_dictionary_find(options->dictionary, buf, bytes);
      }
      complete = letters && !state.pending_key &&
                 (score || (!decision && bronzecore_valid(&state, spell_cfg)));
      if (!complete && (!live || j + 1 != key_count))
        continue;
      path = paths[j + 1];
      path.next = (BronzeCoreU16)(j + 1);
      ++path.parts;
      span = j + 1 - i;
      if (!complete)
        path.unresolved = (BronzeCoreU16)span;
      if (live) {
        /* Do not split an explicit shape key into a new unmarked syllable
           while a tail is unfinished: aa must already show â. */
        size_t visible = state.n + !!state.pending_key;
        path.undos = (BronzeCoreU8)(path.undos + undos);
        if (span > visible)
          path.marks = (BronzeCoreU16)(path.marks + span - visible);
      }
      if (score > 0) {
        path.covered = (BronzeCoreU16)(path.covered + span);
        path.weight += (BronzeCoreU32)score > BRONZECORE_U16_MAX
                           ? BRONZECORE_U16_MAX
                           : (BronzeCoreU32)score;
      }
      cmp = segment_cmp(&path, &paths[i]);
      if (cmp > 0)
        paths[i] = path;
      else if (cmp == 0)
        paths[i].tied = 1;
    }
  }
  if (key_count && (!paths[0].parts || paths[0].tied)) {
    result.output_bytes = key_count;
    result.status = capacity > key_count ? BRONZECORE_SEGMENT_LITERAL
                                         : BRONZECORE_SEGMENT_NO_SPACE;
    if (capacity > key_count) {
      bronze_memcpy(out, keys, key_count);
      out[key_count] = 0;
    }
    return result;
  }
  result.syllables = paths[0].parts - !!paths[0].unresolved;
  /* Recompose only selected segments to query size and then emit. */
  for (emit = 0; emit < 2; ++emit) {
    size_t written = 0;
    for (i = 0; i < key_count;) {
      BronzeCore state = {0};
      size_t end = paths[i].next;
      size_t j, bytes;
      for (j = i; j < end; ++j)
        segment_feed(&state, map, fast, render_cfg, (unsigned char)keys[j]);
      bytes = bronzecore_render_text(&state, render_cfg, buf,
                                     options && options->nfd);
      if (emit)
        bronze_memcpy(out + written, buf, bytes);
      written += bytes;
      i = end;
    }
    result.output_bytes = written;
    if (!emit && capacity <= written) {
      result.status = BRONZECORE_SEGMENT_NO_SPACE;
      return result;
    }
    if (emit)
      out[written] = 0;
  }
  result.status = BRONZECORE_SEGMENT_OK;
  return result;
}

BronzeCoreSegmentResult bronzecore_segment_keys(
    const BronzeCoreKeymap* map,
    BronzeCoreConfig cfg,
    const char* keys,
    size_t key_count,
    const BronzeCoreSegmentOptions* options,
    char* out,
    size_t capacity) {
  return segment(map, cfg, keys, key_count, options, out, capacity, 0);
}

static BronzeCoreConfig free_cfg(BronzeCoreConfig cfg) {
  return cfg | BRONZECORE_CFG(BRONZECORE_MARK_FREE, BRONZECORE_MARK_SHIFT);
}

BronzeCoreSegmentKeyStatus bronzecore_segment_key(BronzeCoreSegmentState* state,
                                                  const BronzeCoreKeymap* map,
                                                  BronzeCoreConfig cfg,
                                                  unsigned key) {
  if (!state || state->count > BRONZECORE_SEGMENT_MAX_KEYS || key > 255 ||
      (map && map->count && !map->rules) || !bronzecore_config_valid(cfg))
    return BRONZECORE_SEGMENT_KEY_INVALID;
  if (key == 8 && state->count) {
    --state->count;
    state->visible_valid = 0;
    return BRONZECORE_SEGMENT_BUFFERED;
  }
  if (key <= 32 || key >= 127)
    return BRONZECORE_SEGMENT_BOUNDARY;
  if ((key | 32u) - 'a' >= 26u) {
    if (!state->count) {
      BronzeCore initial = {0};
      if (!bronzecore_key(&initial, map, cfg, key))
        return BRONZECORE_SEGMENT_BOUNDARY;
    } else {
      size_t lo = 0, hi = map ? map->count : 0;
      while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if ((map->rules[mid] & 255u) < key)
          lo = mid + 1;
        else
          hi = mid;
      }
      if (!map || lo == map->count || (map->rules[lo] & 255u) != key)
        return BRONZECORE_SEGMENT_BOUNDARY;
    }
  }
  if (state->count == BRONZECORE_SEGMENT_MAX_KEYS)
    return BRONZECORE_SEGMENT_FULL;
  state->keys[state->count++] = (char)key;
  state->visible_valid = 0;
  return BRONZECORE_SEGMENT_BUFFERED;
}

BronzeCoreSegmentResult bronzecore_segment_flush(
    BronzeCoreSegmentState* state,
    const BronzeCoreKeymap* map,
    BronzeCoreConfig cfg,
    const BronzeCoreSegmentOptions* options,
    char* out,
    size_t capacity) {
  BronzeCoreSegmentResult result = {BRONZECORE_SEGMENT_INVALID, 0, 0};
  if (!state)
    return result;
  result = segment(map, free_cfg(cfg), state->keys, state->count, options, out,
                   capacity, 1);
  if (result.status == BRONZECORE_SEGMENT_OK ||
      result.status == BRONZECORE_SEGMENT_LITERAL) {
    state->count = 0;
    state->visible_valid = 0;
  }
  return result;
}

/* Rendered data contains only Vietnamese cells and ASCII. The two-byte
   sequences starting with 0xcc are its NFD combining marks. */
static size_t cluster_end(const char* s, size_t len, size_t at) {
  ++at;
  while (at < len && ((unsigned char)s[at] & 192u) == 128u)
    ++at;
  while (at + 1 < len && (unsigned char)s[at] == 0xcc)
    at += 2;
  return at;
}

static size_t common_prefix(const char* a,
                            size_t alen,
                            const char* b,
                            size_t blen) {
  size_t pos = 0;
  while (pos < alen && pos < blen) {
    size_t ae = cluster_end(a, alen, pos), be = cluster_end(b, blen, pos);
    if (ae != be || bronze_memcmp(a + pos, b + pos, ae - pos))
      break;
    pos = ae;
  }
  return pos;
}

static size_t delete_units(const char* s, size_t bytes, unsigned unit) {
  size_t count = 0, i;
  if (unit == BRONZECORE_BYTE)
    return bytes;
  for (i = 0; i < bytes; ++i) {
    unsigned c = (unsigned char)s[i];
    if ((c & 192u) != 128u && (unit != BRONZECORE_DELTA_GRAPHEME || c != 0xcc))
      ++count;
  }
  return count;
}

BronzeCoreSegmentEdit bronzecore_segment_edit(
    BronzeCoreSegmentState* state,
    const BronzeCoreKeymap* map,
    BronzeCoreConfig cfg,
    unsigned key,
    const BronzeCoreSegmentOptions* options,
    char* out,
    size_t capacity) {
  BronzeCoreSegmentEdit result = {
      BRONZECORE_SEGMENT_KEY_INVALID, BRONZECORE_SEGMENT_INVALID, {0, 0, 0}};
  BronzeCoreSegmentState next;
  BronzeCoreSegmentResult nr;
  const char* prev;
  size_t prev_bytes, prefix;
  char prev_buf[BRONZECORE_SEGMENT_OUTPUT_CAPACITY];
  if (!state || (capacity && !out) ||
      (state->visible_valid && state->visible_bytes >= sizeof state->visible))
    return result;

  cfg = free_cfg(cfg);
  if (state->count > sizeof next.keys)
    return result;
  next.count = state->count;
  next.visible_valid = 0;
  bronze_memcpy(next.keys, state->keys, state->count);
  result.key = bronzecore_segment_key(&next, map, cfg, key);
  if (result.key != BRONZECORE_SEGMENT_BUFFERED) {
    if (result.key != BRONZECORE_SEGMENT_KEY_INVALID) {
      result.status = BRONZECORE_SEGMENT_OK;
      result.delta.boundary = 1;
    }
    return result;
  }

  nr = segment(map, cfg, next.keys, next.count, options, next.visible,
               sizeof next.visible, 1);
  result.status = nr.status;
  if (nr.status != BRONZECORE_SEGMENT_OK &&
      nr.status != BRONZECORE_SEGMENT_LITERAL)
    return result;

  prev = state->visible;
  prev_bytes = state->visible_bytes;
  if (!state->visible_valid) {
    BronzeCoreSegmentResult pr = segment(map, cfg, state->keys, state->count,
                                         options, prev_buf, sizeof prev_buf, 1);
    if (pr.status != BRONZECORE_SEGMENT_OK &&
        pr.status != BRONZECORE_SEGMENT_LITERAL) {
      result.status = pr.status;
      return result;
    }
    prev = prev_buf;
    prev_bytes = pr.output_bytes;
  }
  prefix = common_prefix(prev, prev_bytes, next.visible, nr.output_bytes);
  result.delta.insert_bytes = nr.output_bytes - prefix;
  result.delta.delete_chars =
      delete_units(prev + prefix, prev_bytes - prefix,
                   BRONZECORE_GET(cfg, BRONZECORE_DELTA_SHIFT, 3));
  if (capacity <= result.delta.insert_bytes) {
    result.status = BRONZECORE_SEGMENT_NO_SPACE;
    return result;
  }

  bronze_memcpy(out, next.visible + prefix, result.delta.insert_bytes + 1);
  state->count = next.count;
  bronze_memcpy(state->keys, next.keys, next.count);
  state->visible_bytes = nr.output_bytes;
  bronze_memcpy(state->visible, next.visible, nr.output_bytes + 1);
  state->visible_valid = 1;
  return result;
}
