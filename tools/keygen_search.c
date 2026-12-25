/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "keygen_search.h"
#include <string.h>
#include "utf8-buffer.h"

#define WORK_LIMIT 250000UL

enum { KINDS = 15, BASE_D = 14, CACHE_SIZE = 512 };

typedef struct Visit {
  BronzeCoreU8 epoch, n, tone, pending, pos, previous, undo, steps;
  BronzeCoreU8 cells[32];
} Visit;

typedef struct Search {
  const BronzeCoreKeymap* map;
  BronzeCoreConfig cfg;
  BronzeCore wanted;
  BronzeCoreKeyIndex index;
  int indexed;
  char target[BRONZECORE_OUTPUT_CAPACITY];
  char path[BRONZE_KEYGEN_CAPACITY];
  BronzeCoreU8 reach[KINDS][KINDS];
  BronzeCoreU8 triggers[128];
  unsigned trigger_count, epoch;
  unsigned long work;
  Visit visited[CACHE_SIZE];
} Search;

static unsigned kind(unsigned c) {
  if ((c & 127u) <= BRONZECORE_D_STROKE)
    return c & 127u;
  return (c | 32u) == 'd' ? BASE_D : 0;
}

static unsigned upper(unsigned c) {
  if ((c & 127u) <= BRONZECORE_D_STROKE)
    return c >> 7;
  return c >= 'A' && c <= 'Z';
}

/* Key for the unmarked representative of an internal letter. Other possible
   starting points for a custom transform are enumerated from the rule graph. */
static unsigned base_key(unsigned c) {
  unsigned k = kind(c), key;
  switch (k) {
    case BRONZECORE_A:
    case BRONZECORE_A_BREVE:
    case BRONZECORE_A_CIRC:
      key = 'a';
      break;
    case BRONZECORE_E:
    case BRONZECORE_E_CIRC:
      key = 'e';
      break;
    case BRONZECORE_I:
      key = 'i';
      break;
    case BRONZECORE_O:
    case BRONZECORE_O_CIRC:
    case BRONZECORE_O_HORN:
      key = 'o';
      break;
    case BRONZECORE_U:
    case BRONZECORE_U_HORN:
      key = 'u';
      break;
    case BRONZECORE_Y:
      key = 'y';
      break;
    case BRONZECORE_D_STROKE:
    case BASE_D:
      key = 'd';
      break;
    default:
      return c;
  }
  return upper(c) ? key - 32u : key;
}

static void edge(Search* x, unsigned from, unsigned to, int undo) {
  x->reach[from][to] = 1;
  if (undo)
    x->reach[to][from] = 1;
}

static int build_plan(Search* x) {
  unsigned i, j, k, previous = 0;
  size_t r;
  int undo =
      BRONZECORE_GET(x->cfg, BRONZECORE_UNDO_SHIFT, 3) != BRONZECORE_UNDO_OFF;
  if (!x->map || (x->map->count && !x->map->rules))
    return 0;
  for (i = 0; i < KINDS; ++i)
    x->reach[i][i] = 1;
  for (r = 0; r < x->map->count; ++r) {
    unsigned rule = x->map->rules[r], key = rule & 255u;
    unsigned from = (rule >> 8) & 15u, to = rule >> 12;
    if (key > 127 || (r && key < previous))
      return 0;
    if ((!r || previous != key) && key >= 32 && key < 127 &&
        !(key >= 'A' && key <= 'Z'))
      x->triggers[x->trigger_count++] = (BronzeCoreU8)key;
    previous = key;
    if (!from || from == 15 || !to || to > BRONZECORE_D_STROKE)
      continue;
    if (from == 14) {
      edge(x, BRONZECORE_O, to, undo);
      edge(x, BRONZECORE_U, BRONZECORE_U_HORN, undo);
    } else
      edge(x, from == BRONZECORE_D ? BASE_D : from, to, undo);
  }
  if (!BRONZECORE_GET(x->cfg, BRONZECORE_NORM_SHIFT, 1)) {
    edge(x, BRONZECORE_O, BRONZECORE_O_HORN, 0);
    edge(x, BRONZECORE_U, BRONZECORE_U_HORN, 0);
  }
  for (k = 0; k < KINDS; ++k)
    for (i = 0; i < KINDS; ++i)
      for (j = 0; j < KINDS; ++j)
        if (x->reach[i][k] && x->reach[k][j])
          x->reach[i][j] = 1;
  x->indexed = bronzecore_index(&x->index, x->map);
  return 1;
}

static int compatible(const Search* x, unsigned from, unsigned to) {
  unsigned a, b;
  if (from == to)
    return 1;
  a = kind(from);
  b = kind(to);
  return a && b && upper(from) == upper(to) && x->reach[a][b];
}

/* Normalize each input grapheme independently, preserving where its tone
   appeared. Importing an entire word would otherwise erase tone positions. */
static int target_nfd(const char* word, BronzeCoreConfig cfg, char* target) {
  const unsigned char* p = (const unsigned char*)word;
  size_t used = 0;
  while (*p) {
    BronzeCore letter_state = {0};
    char one[16], result[BRONZECORE_OUTPUT_CAPACITY];
    const unsigned char* start = p++;
    size_t len, added;
    while ((*p & 192u) == 128u)
      ++p;
    while (*p == 0xccu && (p[1] & 192u) == 128u)
      p += 2;
    len = (size_t)(p - start);
    if (len >= sizeof one)
      return 0;
    bronze_memcpy(one, start, len);
    one[len] = 0;
    if (!bronzecore_import(&letter_state, cfg, one) || letter_state.n != 1)
      return 0;
    added = bc_tool_render(&letter_state, cfg, result, 1);
    if (added >= BRONZECORE_OUTPUT_CAPACITY - used)
      return 0;
    bronze_memcpy(target + used, result, added);
    used += added;
  }
  target[used] = 0;
  return 1;
}

static int equivalent(const Search* x, const BronzeCore* state) {
  char actual[BRONZECORE_OUTPUT_CAPACITY];
  bc_tool_commit(state, x->cfg, actual, 1);
  return strcmp(actual, x->target) == 0;
}

static int step(Search* x, BronzeCore* state, unsigned key) {
  if (x->indexed)
    return bronzecore_key_indexed(state, &x->index, x->cfg, key);
  return bronzecore_key(state, x->map, x->cfg, key);
}

/* Exact memo check; collisions only reduce reuse. If an ASCII word is ever
   produced by raw restore, directly replaying that word also produces it
   and has already been checked. For a non-ASCII target, raw history is
   relevant only through length, previous key, and the engine's undo flag. */
static int seen(Search* x, const BronzeCore* s, unsigned left) {
  unsigned previous = s->raw_n ? s->raw[s->raw_n - 1] : 0;
  BronzeCoreU32 h = s->n + 33u * s->tone;
  Visit* e;
  unsigned i;
  h = h * 31u + previous;
  h = h * 31u + s->pending_key;
  h = h * 31u + s->pending_pos;
  h = h * 31u + s->literal_undo;
  h = h * 31u + left;
  for (i = 0; i < s->n; ++i)
    h = h * 31u + s->c[i];
  e = &x->visited[h % CACHE_SIZE];
  if (e->epoch == x->epoch && e->n == s->n && e->tone == s->tone &&
      e->pending == s->pending_key && e->pos == s->pending_pos &&
      e->previous == previous && e->undo == s->literal_undo &&
      e->steps == left && !bronze_memcmp(e->cells, s->c, s->n))
    return 1;
  e->epoch = x->epoch;
  e->n = s->n;
  e->tone = s->tone;
  e->pending = s->pending_key;
  e->pos = s->pending_pos;
  e->previous = previous;
  e->undo = s->literal_undo;
  e->steps = left;
  bronze_memcpy(e->cells, s->c, s->n);
  return 0;
}

static void candidate(BronzeCoreU8* keys,
                      unsigned* count,
                      BronzeCoreU8 used[128],
                      unsigned key) {
  if (key < 128 && !used[key]) {
    used[key] = 1;
    keys[(*count)++] = (BronzeCoreU8)key;
  }
}

static int search(Search* x, const BronzeCore* s, unsigned left) {
  static const char fallback_base[] = "adeiouy";
  static const BronzeCoreU8 fallback_ids[] = {
      BRONZECORE_A, BASE_D,       BRONZECORE_E, BRONZECORE_I,
      BRONZECORE_O, BRONZECORE_U, BRONZECORE_Y};
  BronzeCoreU8 keys[128], used[128] = {0};
  unsigned i, count = 0, missing = x->wanted.n - s->n;
  if (!missing && equivalent(x, s)) {
    x->path[s->raw_n] = 0;
    return BRONZE_KEYGEN_FOUND;
  }
  if (missing > left || !left || seen(x, s, left))
    return BRONZE_KEYGEN_NONE;
  if (missing) {
    unsigned desired = x->wanted.c[s->n], k = kind(desired);
    candidate(keys, &count, used, base_key(desired));
    for (i = 0; k && i < sizeof fallback_ids; ++i)
      if (x->reach[fallback_ids[i]][k])
        candidate(keys, &count, used,
                  (unsigned char)fallback_base[i] - (upper(desired) ? 32u : 0));
  }
  for (i = 0; i < x->trigger_count; ++i)
    candidate(keys, &count, used, x->triggers[i]);
  for (i = 0; i < x->trigger_count; ++i)
    if (x->triggers[i] >= 'a' && x->triggers[i] <= 'z')
      candidate(keys, &count, used, x->triggers[i] - 32u);
  for (i = 0; i < count; ++i) {
    BronzeCore next = *s;
    unsigned j;
    int result;
    if (x->work++ >= WORK_LIMIT)
      return BRONZE_KEYGEN_LIMIT;
    if (!step(x, &next, keys[i]) || next.n > x->wanted.n)
      continue;
    for (j = 0; j < next.n; ++j)
      if (!compatible(x, next.c[j], x->wanted.c[j]))
        break;
    if (j != next.n)
      continue;
    x->path[s->raw_n] = (char)keys[i];
    result = search(x, &next, left - 1);
    if (result != BRONZE_KEYGEN_NONE)
      return result;
  }
  return BRONZE_KEYGEN_NONE;
}

int bronze_keygen(const BronzeCoreKeymap* map,
                  BronzeCoreConfig cfg,
                  const char* target,
                  char out[BRONZE_KEYGEN_CAPACITY]) {
  Search x;
  BronzeCore initial = {0};
  char canonical[BRONZECORE_OUTPUT_CAPACITY];
  const unsigned char* p;
  unsigned depth;
  if (!out)
    return BRONZE_KEYGEN_INVALID;
  out[0] = 0;
  if (!target || !*target || !bronzecore_config_valid(cfg))
    return BRONZE_KEYGEN_INVALID;
  memset(&x, 0, sizeof x);
  x.map = map;
  x.cfg = cfg;
  if (!bronzecore_import(&x.wanted, cfg, target) ||
      !target_nfd(target, cfg, x.target) || !build_plan(&x))
    return BRONZE_KEYGEN_INVALID;
  bc_tool_render(&x.wanted, cfg, canonical, 1);
  if (strcmp(canonical, x.target))
    return BRONZE_KEYGEN_NONE;
  /* Literal text, including words restored by spelling policy, is already
     shortest: a single key cannot append more than one letter. */
  if (bronze_strlen(target) == x.wanted.n) {
    BronzeCore literal = {0};
    for (p = (const unsigned char*)target; *p; ++p)
      if (!step(&x, &literal, *p))
        break;
    if (!*p && equivalent(&x, &literal)) {
      bronze_memcpy(out, target, x.wanted.n + 1);
      return BRONZE_KEYGEN_FOUND;
    }
  }
  for (depth = x.wanted.n; depth < BRONZE_KEYGEN_CAPACITY; ++depth) {
    int result;
    x.epoch = depth;
    result = search(&x, &initial, depth);
    if (result == BRONZE_KEYGEN_FOUND)
      bronze_memcpy(out, x.path, bronze_strlen(x.path) + 1);
    if (result != BRONZE_KEYGEN_NONE)
      return result;
  }
  return BRONZE_KEYGEN_NONE;
}
