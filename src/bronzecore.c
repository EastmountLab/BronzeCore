/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
/* Vietnamese composer. All state is caller-owned; no heap allocation.
   c[] stores ASCII consonants/literals, or a vowel/đ ID + bit 7 for uppercase.
 */
#include "bronzecore.h"
#include "grammar.h"
#include "key_action.h"

#if defined(__GNUC__) || defined(__clang__)
#define NO_INLINE __attribute__((noinline))
#else
#define NO_INLINE
#endif

static unsigned vid(unsigned c) {
  unsigned id = c & 127;
  return id - 1 < 12 ? id : 0;
}
static unsigned letter(unsigned c) {
  unsigned k = (c | 32) - 'a';
  static const BronzeCoreU8 vowels[26] = {BRONZECORE_A,
                                          0,
                                          0,
                                          0,
                                          BRONZECORE_E,
                                          0,
                                          0,
                                          0,
                                          BRONZECORE_I,
                                          0,
                                          0,
                                          0,
                                          0,
                                          0,
                                          BRONZECORE_O,
                                          0,
                                          0,
                                          0,
                                          0,
                                          0,
                                          BRONZECORE_U,
                                          0,
                                          0,
                                          0,
                                          BRONZECORE_Y,
                                          0};
  unsigned v = k < 26 ? vowels[k] : 0;
  return v ? v | ((c & 32) ? 0 : 128) : c;
}
int bronzecore_config_valid(BronzeCoreConfig cfg) {
  /* Reject 11 in any of the five two-bit fields. */
  return !(cfg & (cfg >> 1) & 0x0951);
}

/* The regular groups of five tones consist of upper/lower codepoint pairs. */
static const BronzeCoreU16 plain[] = {0,    'A',   0x102, 0xc2, 'E',
                                      0xca, 'I',   'O',   0xd4, 0x1a0,
                                      'U',  0x1af, 'Y',   0x110};
static const BronzeCoreU16 acute[] = {0,      0xc1,   0x1eae, 0x1ea4, 0xc9,
                                      0x1ebe, 0xcd,   0xd3,   0x1ed0, 0x1eda,
                                      0xda,   0x1ee8, 0xdd};
static unsigned composed(unsigned c, unsigned tone) {
  unsigned v = c & 127;
  unsigned lower, u;
  if (v > BRONZECORE_D_STROKE || !v)
    return c;
  lower = !(c & 128);
  u = plain[v];
  if (tone && v != BRONZECORE_D_STROKE) {
    u = acute[v];
    if (u > 255)
      return u + 2 * (tone - 1) + lower;
    if (tone != 1) {
      switch (tone) {
        case 2:
          u = v == BRONZECORE_Y ? 0x1ef2 : u - 1;
          break;
        case 3:
          u = v == BRONZECORE_A   ? 0x1ea2
              : v == BRONZECORE_E ? 0x1eba
              : v == BRONZECORE_I ? 0x1ec8
              : v == BRONZECORE_O ? 0x1ece
              : v == BRONZECORE_U ? 0x1ee6
                                  : 0x1ef6;
          break;
        case 4:
          u = v == BRONZECORE_A   ? 0xc3
              : v == BRONZECORE_E ? 0x1ebc
              : v == BRONZECORE_I ? 0x128
              : v == BRONZECORE_O ? 0xd5
              : v == BRONZECORE_U ? 0x168
                                  : 0x1ef8;
          break;
        default:
          u = v == BRONZECORE_A   ? 0x1ea0
              : v == BRONZECORE_E ? 0x1eb8
              : v == BRONZECORE_I ? 0x1eca
              : v == BRONZECORE_O ? 0x1ecc
              : v == BRONZECORE_U ? 0x1ee4
                                  : 0x1ef4;
      }
    }
  }
  return u + (lower << (u < 256 ? 5 : 0));
}
static size_t put(char* out, unsigned u) {
  if (u < 128) {
    out[0] = (char)u;
    return 1;
  }
  if (u < 2048) {
    out[0] = (char)(0xc0 | (u >> 6));
    out[1] = (char)(0x80 | (u & 63));
    return 2;
  }
  out[0] = (char)(0xe0 | (u >> 12));
  out[1] = (char)(0x80 | ((u >> 6) & 63));
  out[2] = (char)(0x80 | (u & 63));
  return 3;
}
/* Low six bits of each U+03xx combining mark. All have lead byte 0xcc. */
static const BronzeCoreU8 shape[] = {0, 0, 6, 2, 0, 2, 0, 0, 2, 27, 0, 27, 0};
static const BronzeCoreU8 accent[] = {0, 1, 0, 9, 3, 35};
static const char ascii_base[] = " AAAEEIOOOUUY";
static size_t encode(char* out, unsigned c, unsigned tone, int nfd) {
  unsigned m, n = 1;
  unsigned v = c & 127;
  if (v > BRONZECORE_D_STROKE) {
    *out = (char)c;
    return 1;
  }
  if (!tone && plain[v] < 128 && v) {
    *out = (char)(plain[v] | ((c & 128) ? 0 : 32));
    return 1;
  }
  if (!nfd || !vid(v))
    return put(out, composed(c, tone));
  m = shape[v];
  out[0] = (char)(ascii_base[v] | ((c & 128) ? 0 : 32));
  /* Dot below (220) precedes breve/circumflex (230), follows horn (216). */
  if (tone == 5 && m != 27) {
    out[n++] = '\xcc';
    out[n++] = '\xa3';
    tone = 0;
  }
  if (m) {
    out[n++] = '\xcc';
    out[n++] = (char)(128 + m);
  }
  if (tone) {
    out[n++] = '\xcc';
    out[n++] = (char)(128 + accent[tone]);
  }
  return n;
}

static int has_vowel(const BronzeCore* s) {
  unsigned i;
  for (i = s->n; i; --i)
    if (vid(s->c[i - 1]))
      return 1;
  return 0;
}
static int glide(const BronzeCore* s, BronzeCoreConfig cfg) {
  return BRONZECORE_GET(cfg, BRONZECORE_GLIDE_SHIFT, 1) && s->n == 2 &&
         (s->c[0] | 32) == 'q' && vid(s->c[1]) == BRONZECORE_U;
}
/* Literal ASCII punctuation/digits can be stored by ESCAPE or undo, but
   they are not Vietnamese coda letters. */
static int syllable_letter(unsigned c) {
  c &= 127;
  return (c && c <= BRONZECORE_D_STROKE) || (c | 32) - 'a' < 26;
}
/* A position outside the word denotes absence of a rendered tone. */
enum { NONE = 255 };
static unsigned target(const BronzeCore* s, BronzeCoreConfig cfg) {
  unsigned first = NONE, second = NONE, preferred = NONE, count = 0, i;
  if (!s->tone || s->pending_key)
    return NONE;
  for (i = 0; i < s->n; ++i) {
    unsigned v = vid(s->c[i]);
    if (!v)
      continue;
    if (i == 1 && s->n > 2 && vid(s->c[2]) &&
        ((v == BRONZECORE_U && (s->c[0] | 32) == 'q') ||
         (v == BRONZECORE_I && (s->c[0] | 32) == 'g')))
      continue;
    if (count == 0)
      first = i;
    if (count == 1)
      second = i;
    ++count;
    if ((1u << v) & ((1u << BRONZECORE_A_BREVE) | (1u << BRONZECORE_A_CIRC) |
                     (1u << BRONZECORE_E_CIRC) | (1u << BRONZECORE_O_CIRC) |
                     (1u << BRONZECORE_O_HORN)))
      preferred = i;
  }
  if (preferred != NONE)
    return preferred;
  if (count >= 3)
    return second;
  if (count == 2) {
    unsigned a = vid(s->c[first]), b = vid(s->c[second]);
    if ((second + 1 < s->n && syllable_letter(s->c[second + 1])) ||
        (BRONZECORE_GET(cfg, BRONZECORE_STYLE_SHIFT, 1) == BRONZECORE_MODERN &&
         ((a == BRONZECORE_O && (b == BRONZECORE_A || b == BRONZECORE_E)) ||
          (a == BRONZECORE_U && b == BRONZECORE_Y))))
      return second;
  }
  return first;
}

/* Pack written onset/coda, and retain at most three distinct vowel slots.
   The grammar matches features, not a table keyed by a packed syllable. */
static int valid_span(const BronzeCore* s,
                      int strict,
                      unsigned tone,
                      unsigned n,
                      int probe,
                      int foreign_onset) {
  BronzeCoreU32 on = 0;
  unsigned pos = 0, tail = 0, a, b = 0, c = 0;
  if (!n || n > 8 || s->pending_key)
    return 0;
  for (; pos < n && !vid(s->c[pos]); ++pos) {
    unsigned c = s->c[pos] & 127;
    if (pos == 3 || (c != BRONZECORE_D_STROKE && (c | 32) - 'a' >= 26))
      return 0;
    on = (on << 8) | (c == BRONZECORE_D_STROKE ? c : c | 32);
  }
  if (pos == n)
    return 0;
  a = vid(s->c[pos++]);
  if (pos < n && (b = vid(s->c[pos])))
    ++pos;
  if (b && pos < n && (c = vid(s->c[pos])))
    ++pos;
  if (n - pos > 2)
    return 0;
  for (; pos < n; ++pos) {
    const unsigned end = (s->c[pos] & 127) | 32;
    if (end - 'a' >= 26)
      return 0;
    tail = (tail << 8) | end;
  }
  return grammar(on, a, b, c, tail, tone, strict, probe, foreign_onset);
}
static int valid(const BronzeCore* s,
                 BronzeCoreConfig cfg,
                 int strict,
                 unsigned tone) {
  return valid_span(s, strict, tone, s->n, GRAMMAR_SHAPE_PROBE,
                    BRONZECORE_GET(cfg, BRONZECORE_FOREIGN_ONSET_SHIFT, 1));
}
static int valid_word(const BronzeCore* s, BronzeCoreConfig cfg, int probe) {
  unsigned n = s->n;
  /* A lone Vietnamese vowel (marked or not) or barred d is valid text
     even when it cannot be a complete syllable under the grammar. */
  if (n == 1 && !s->pending_key) {
    unsigned c = s->c[0] & 127u;
    if (vid(c) || c == BRONZECORE_D_STROKE)
      return 1;
  }
  while (n && !syllable_letter(s->c[n - 1]))
    --n;
  return valid_span(
      s, BRONZECORE_GET(cfg, BRONZECORE_SPELL_SHIFT, 3) == BRONZECORE_STRICT,
      s->tone, n, probe, BRONZECORE_GET(cfg, BRONZECORE_FOREIGN_ONSET_SHIFT, 1));
}
int bronzecore_valid(const BronzeCore* s, BronzeCoreConfig cfg) {
  return valid_word(s, cfg, GRAMMAR_COMPLETE);
}

int bronzecore_index(BronzeCoreKeyIndex* index, const BronzeCoreKeymap* map) {
  size_t i;
  unsigned j = 0, k;
  if (!index || !map || map->count > 255 || (map->count && !map->rules))
    return 0;
  for (i = 0; i < map->count; ++i) {
    BronzeCoreRule rule = map->rules[i];
    k = rule & 255;
    if (k > 127 || (rule >> 8) == 15 || (i && (map->rules[i - 1] & 255) > k))
      return 0;
  }
  index->rules = map->rules;
  for (k = 0; k <= 128; ++k) {
    while (j < map->count && (map->rules[j] & 255) < k)
      ++j;
    index->start[k] = (BronzeCoreU8)j;
  }
  return 1;
}
static int restores_spelling(BronzeCoreConfig cfg) {
  return BRONZECORE_GET(cfg, BRONZECORE_RESTORE_SHIFT, 3) &&
         BRONZECORE_GET(cfg, BRONZECORE_SPELL_SHIFT, 3);
}

/* Seed tones use three bits; keep a flag for length-preserving edits
   without changing caller-owned state or undo frame sizes. */
#define DIRECT_HISTORY 128u
static int raw_differs(const BronzeCore* s) {
  return s->raw_n != s->n || (s->seed_tone & DIRECT_HISTORY);
}
static int append_cell(BronzeCore* s, BronzeCoreConfig cfg, unsigned v) {
  if (s->n == 32)
    return 0;
  s->c[s->n++] = (BronzeCoreU8)v;
  if (s->pending_key && vid(v) && !glide(s, cfg))
    s->pending_key = 0;
  return BRONZECORE_ACTION_APPEND; /* No previous letter changed. */
}
static int append(BronzeCore* s, BronzeCoreConfig cfg, unsigned k) {
  return append_cell(s, cfg, letter(k));
}
static unsigned direct_cell(unsigned to, unsigned key) {
  if (to == BRONZECORE_DIRECT_UPPER_O_HORN)
    return BRONZECORE_O_HORN | 128u;
  if (to == BRONZECORE_DIRECT_UPPER_U_HORN)
    return BRONZECORE_U_HORN | 128u;
  return to | (key - 'A' < 26 ? 128u : 0u);
}
static unsigned direct_target(const BronzeCoreRule* rules, size_t lo,
                              size_t end) {
  size_t j;
  for (j = lo; j < end; ++j)
    if (((rules[j] >> 8) & 15) == 15)
      return rules[j] >> 12;
  return 0;
}
static int transform(BronzeCore* s,
                     BronzeCoreConfig cfg,
                     unsigned c,
                     const BronzeCoreRule* rules,
                     size_t lo,
                     size_t end,
                     const BronzeCoreKeymap* map,
                     const BronzeCoreKeyIndex* idx) {
  size_t j;
  int free_mark = BRONZECORE_GET(cfg, BRONZECORE_MARK_SHIFT, 1);
  unsigned undo = BRONZECORE_GET(cfg, BRONZECORE_UNDO_SHIFT, 3);
  int repeat =
      undo == BRONZECORE_SAME_ACTION ||
      (undo == BRONZECORE_SAME_KEY && s->raw_n && s->raw[s->raw_n - 1] == c);
  int sole = end - lo == 1;
  int empty = !s->n && !s->raw_n && !s->pending_key;
  int first_direct = s->n == 1 && s->raw_n == 1 &&
                     (s->seed_tone & DIRECT_HISTORY);
  unsigned direct = sole || empty || (repeat && first_direct)
                        ? direct_target(rules, lo, end)
                        : 0;
  if (direct) {
    unsigned cell = direct_cell(direct, c);
    if (s->n && s->raw_n && repeat && (s->seed_tone & DIRECT_HISTORY) &&
        (sole || first_direct)) {
      unsigned last = s->raw[s->raw_n - 1];
      unsigned key = last - 'A' < 26 ? last + 32 : last;
      unsigned prior = 0;
      size_t start = 0, stop = 0;
      const BronzeCoreRule* prior_rules = rules;
      if (last == c) {
        start = lo;
        stop = end;
        prior = direct;
      } else if (last < 128 && idx) {
        start = idx->start[key];
        stop = idx->start[key + 1];
        prior_rules = idx->rules;
      } else if (last < 128 && map) {
        size_t hi = map->count;
        prior_rules = map->rules;
        while (start < hi) {
          size_t mid = start + (hi - start) / 2;
          if ((prior_rules[mid] & 255) < key)
            start = mid + 1;
          else
            hi = mid;
        }
        stop = start;
        while (stop < map->count && (prior_rules[stop] & 255) == key)
          ++stop;
      }
      if (!prior)
        prior = direct_target(prior_rules, start, stop);
      if (prior && (stop - start == 1 || s->raw_n == 1) &&
          (direct_cell(prior, last) & 127u) == (cell & 127u) &&
          s->c[s->n - 1] == direct_cell(prior, last)) {
        s->c[s->n - 1] = (BronzeCoreU8)letter(c);
        return BRONZECORE_ACTION_LITERAL_UNDO;
      }
    }
    if (sole || empty) {
      if (!append_cell(s, cfg, cell))
        return 0;
      s->seed_tone |= DIRECT_HISTORY;
      return BRONZECORE_ACTION_REWRITE;
    }
  }
  for (j = lo; j < end; ++j) {
    unsigned from = (rules[j] >> 8) & 15, to = rules[j] >> 12;
    int pair, i;
    if (!from) {
      unsigned policy;
      if (to > 5)
        continue;
      if (!glide(s, cfg) && has_vowel(s)) {
        if (to && s->tone == to && s->raw_n && repeat) {
          if (!s->seed_n && restores_spelling(cfg) && !valid(s, cfg, 0, s->tone))
            return (c | 32) - 'a' < 26 ? append(s, cfg, c) : 0;
          if (s->n == 32)
            return 0;
          s->tone = 0;
          s->c[s->n++] = (BronzeCoreU8)letter(c);
          return BRONZECORE_ACTION_LITERAL_UNDO;
        }
        s->tone = (BronzeCoreU8)to;
        return BRONZECORE_ACTION_REWRITE;
      }
      policy = BRONZECORE_GET(cfg, BRONZECORE_PENDING_SHIFT, 3);
      if (to && !s->pending_key &&
          (policy == BRONZECORE_PENDING_ANYWHERE ||
           (policy == BRONZECORE_PENDING_AFTER_ONSET && s->n))) {
        s->pending_key = (BronzeCoreU8)c;
        s->pending_pos = s->n;
        s->tone = (BronzeCoreU8)to;
        return 1;
      }
      continue;
    }
    if (!to || to > 13 || from == 15)
      continue;
    pair = from == 14;
    if (pair)
      from = BRONZECORE_O;
    for (i = s->n - 1; i >= 0; --i) {
      unsigned old = s->c[i], upper = old & 128, prev;
      int spread, shared, doubled;
      if (from == BRONZECORE_D) {
        if ((old | 32) != 'd')
          continue;
        upper = (old & 32) ? 0 : 128;
      } else if ((old & 127) != from)
        continue;
      prev = pair && i ? vid(s->c[i - 1]) : 0;
      if (pair && prev != BRONZECORE_U && prev != BRONZECORE_U_HORN)
        continue;
      s->c[i] = (BronzeCoreU8)(upper | to);
      /* The u of qu belongs to the onset when a vowel follows. */
      spread = prev == BRONZECORE_U && !(i == 2 && (s->c[0] | 32) == 'q') &&
               (BRONZECORE_GET(cfg, BRONZECORE_NORM_SHIFT, 1) ||
                !valid(s, cfg, 1, 1));
      if (spread)
        s->c[i - 1] = (s->c[i - 1] & 128) | BRONZECORE_U_HORN;

      /* A repeated vowel may mean a new letter. A shared mark key
         may target different letters. Probe before accepting a
         nontrivial candidate, using a legal stop tone so the user
         can still type the actual tone later. Explicit single
         shape operators remain available for custom keymaps. */
      shared =
          end - lo > 1 && (to == BRONZECORE_A_BREVE ||
                           to == BRONZECORE_O_HORN || to == BRONZECORE_U_HORN);
      doubled = (to == BRONZECORE_A_CIRC || to == BRONZECORE_E_CIRC ||
                 to == BRONZECORE_O_CIRC) &&
                vid(letter(c)) == from;
      if (!free_mark && (shared || doubled) &&
          (i + 1 < s->n || (i && vid(s->c[i - 1]))) && !valid(s, cfg, 1, 1)) {
        int adjacent = i && vid(s->c[i - 1]) == from;
        /* A non-letter key dedicated to horns has no literal
           reading. Preserve explicit VNI / VIQR requests unless
           there is another target (uu) or a breve alternative. */
        if (!adjacent && (c | 32) - 'a' >= 26 && to != BRONZECORE_A_BREVE) {
          size_t k = lo;
          while (k < end && (rules[k] >> 12) != BRONZECORE_A_BREVE)
            ++k;
          if (k == end)
            return 1;
        }
        s->c[i] = (BronzeCoreU8)old;
        if (spread)
          s->c[i - 1] = (s->c[i - 1] & 128) | BRONZECORE_U;
        /* A doubled base can take a mark on its first letter
           (uu -> ưu). Do not jump across a different letter. */
        if (adjacent)
          continue;
        break;
      }
      return 1;
    }
  }
  if (repeat)
    for (j = lo; j < end; ++j) {
      unsigned f = (rules[j] >> 8) & 15, t = rules[j] >> 12;
      int i;
      if (!f || f == 15 || !t || t > 13)
        continue;
      for (i = s->n - 1; i >= 0; --i) {
        unsigned old = s->c[i];
        if ((old & 127) != t)
          continue;
        if (s->n == 32)
          return 0;
        if (f == 14) {
          if (!i || vid(s->c[i - 1]) != BRONZECORE_U_HORN)
            continue;
          s->c[i - 1] = (s->c[i - 1] & 128) | BRONZECORE_U;
          f = BRONZECORE_O;
        }
        s->c[i] = (BronzeCoreU8)(f == BRONZECORE_D ? (old & 128 ? 'D' : 'd')
                                                   : (old & 128) | f);
        s->c[s->n++] = (BronzeCoreU8)letter(c);
        return BRONZECORE_ACTION_LITERAL_UNDO;
      }
    }
  return (c | 32) - 'a' < 26 ? append(s, cfg, c) : 0;
}
/* Imported/escaped text can carry several unnormalized pairs at once. */
static int normalize(BronzeCore* s) {
  int changed = 0;
  unsigned i;
  for (i = 2; i < s->n; ++i) {
    unsigned a = s->c[i - 2] & 127, b, tail;
    if (a != BRONZECORE_U && a != BRONZECORE_U_HORN)
      continue;
    b = s->c[i - 1] & 127;
    tail = vid(s->c[i]);
    if (tail && tail != BRONZECORE_I && tail != BRONZECORE_U)
      continue;
    if (a == BRONZECORE_U_HORN && b == BRONZECORE_O) {
      s->c[i - 1] = (s->c[i - 1] & 128) | BRONZECORE_O_HORN;
      changed = 1;
    }
    if (a == BRONZECORE_U && b == BRONZECORE_O_HORN &&
        !(i == 3 && (s->c[0] | 32) == 'q')) {
      s->c[i - 2] = (s->c[i - 2] & 128) | BRONZECORE_U_HORN;
      changed = 1;
    }
  }
  return changed;
}
static int forward(BronzeCore* s,
                   const BronzeCoreKeymap* map,
                   const BronzeCoreKeyIndex* idx,
                   BronzeCoreConfig cfg,
                   unsigned c) {
  int action = BRONZECORE_ACTION_APPEND;
  if (c & 128) {
    unsigned k = c & 127;
    if (k < 32 || k == 127 || !append(s, cfg, k))
      return 0;
  } else {
    unsigned k = c - 'A' < 26 ? c + 32 : c;
    size_t lo = 0, end = 0;
    const BronzeCoreRule* rules = NULL;
    if (idx) {
      lo = idx->start[k];
      end = idx->start[k + 1];
      rules = idx->rules;
    } else if (map) {
      size_t hi = map->count;
      rules = map->rules;
      while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if ((rules[mid] & 255) < k)
          lo = mid + 1;
        else
          hi = mid;
      }
      end = lo;
      while (end < map->count && (rules[end] & 255) == k)
        ++end;
    }
    if (lo == end) {
      if (k - 'a' >= 26 || !append(s, cfg, c))
        return 0;
    } else {
      action = transform(s, cfg, c, rules, lo, end, map, idx);
      if (!action)
        return 0;
    }
    /* Skip normalization when every key was literal. */
    if (s->n >= 3 && (s->n != s->raw_n + 1 || s->seed_n ||
                       (s->seed_tone & DIRECT_HISTORY)) &&
        !BRONZECORE_GET(cfg, BRONZECORE_NORM_SHIFT, 1) && normalize(s) &&
        action == BRONZECORE_ACTION_APPEND)
      action = BRONZECORE_ACTION_REWRITE;
  }
  /* A repeat can deliberately show an escaped spelling. Once typing
     continues, resume restoring invalid words instead of swallowing keys. */
  s->literal_undo = action == BRONZECORE_ACTION_LITERAL_UNDO;
  s->raw[s->raw_n++] = (BronzeCoreU8)c;
  return action;
}

static int immediate(const BronzeCore* s, BronzeCoreConfig cfg) {
  return BRONZECORE_GET(cfg, BRONZECORE_RESTORE_SHIFT, 3) ==
             BRONZECORE_IMMEDIATE &&
         BRONZECORE_GET(cfg, BRONZECORE_SPELL_SHIFT, 3) && !s->seed_n &&
         !s->literal_undo && !s->pending_key &&
         !valid_word(s, cfg, GRAMMAR_LIVE_PREFIX);
}
static int raw_display(const BronzeCore* s, BronzeCoreConfig cfg) {
  /* Most transforms shorten the raw key sequence. Direct insertion is
     length-preserving but may still need spelling restoration. */
  return (s->raw_view && !s->seed_n) || (raw_differs(s) && immediate(s, cfg));
}
static void save_seed(BronzeCore* s) {
  bronze_memcpy(s->seed, s->c, s->n);
  s->seed_n = s->n;
  s->seed_tone = s->tone;
}
int bronzecore_delete_output(BronzeCore* s, BronzeCoreConfig cfg) {
  (void)cfg;
  if (s->pending_key && s->pending_pos == s->n) {
    s->pending_key = 0;
    s->tone = 0;
  } else if (s->n) {
    --s->n;
    if (s->tone && !has_vowel(s))
      s->tone = 0;
  } else
    return 0;
  if (s->pending_key) {
    unsigned pos = s->pending_pos > s->n ? s->n : s->pending_pos;
    bronze_memmove(s->c + pos + 1, s->c + pos, s->n - pos);
    s->c[pos] = (BronzeCoreU8)letter(s->pending_key);
    ++s->n;
    s->pending_key = 0;
    s->tone = 0;
  }
  save_seed(s);
  s->raw_n = 0;
  s->literal_undo = 0;
  return 1;
}
static NO_INLINE int backspace(BronzeCore* s,
                               const BronzeCoreKeymap* map,
                               const BronzeCoreKeyIndex* idx,
                               BronzeCoreConfig cfg) {
  unsigned i, n;
  BronzeCore tmp;
  if (BRONZECORE_GET(cfg, BRONZECORE_BACKSPACE_SHIFT, 1) && !s->raw_view &&
      !immediate(s, cfg))
    return bronzecore_delete_output(s, cfg);
  if (!s->raw_n) {
    if (s->n) {
      --s->n;
      s->seed_n = s->n;
      if (s->tone && !has_vowel(s))
        s->tone = 0;
      s->seed_tone = s->tone;
    }
    return 1;
  }
  if (!s->seed_n && !raw_differs(s)) {
    --s->n;
    --s->raw_n;
    s->pending_pos = 0;
    return 1;
  }
  n = s->raw_n - 1;
  /* Replay into a temporary state. Raw key storage is never shifted.
     Even a different keymap that rejects a replay leaves the caller intact. */
  tmp = *s;
  tmp.n = tmp.seed_n;
  tmp.tone = tmp.seed_tone & 7u;
  tmp.seed_tone = tmp.tone;
  bronze_memcpy(tmp.c, tmp.seed, tmp.n);
  tmp.raw_n = tmp.literal_undo = tmp.pending_key = tmp.pending_pos = 0;
  for (i = 0; i < n; ++i)
    if (!forward(&tmp, map, idx, cfg, s->raw[i]))
      return 0;
  *s = tmp;
  return 1;
}
static int apply(BronzeCore* s,
                 const BronzeCoreKeymap* map,
                 const BronzeCoreKeyIndex* idx,
                 BronzeCoreConfig cfg,
                 unsigned key) {
  if (!bronzecore_config_valid(cfg))
    return 0;
  if (key == 8)
    return backspace(s, map, idx, cfg);
  if (key > 255 || s->raw_view || s->raw_n >= sizeof s->raw)
    return 0;
  return forward(s, map, idx, cfg, key);
}
int bronzecore_key_action(BronzeCore* s,
                          const BronzeCoreKeymap* map,
                          const BronzeCoreKeyIndex* index,
                          BronzeCoreConfig cfg,
                          unsigned key) {
  return apply(s, map, index, cfg, key);
}
int bronzecore_key(BronzeCore* s,
                   const BronzeCoreKeymap* map,
                   BronzeCoreConfig cfg,
                   unsigned key) {
  return !!apply(s, map, NULL, cfg, key);
}
int bronzecore_key_indexed(BronzeCore* s,
                           const BronzeCoreKeyIndex* idx,
                           BronzeCoreConfig cfg,
                           unsigned key) {
  return !!apply(s, NULL, idx, cfg, key);
}

size_t bronzecore_raw(const BronzeCore* s, char* out) {
  unsigned i;
  for (i = 0; i < s->raw_n; ++i)
    out[i] = (char)(s->raw[i] & 127);
  out[s->raw_n] = 0;
  return s->raw_n;
}
static size_t render(const BronzeCore* s,
                     BronzeCoreConfig cfg,
                     char* out,
                     int nfd) {
  unsigned pos = target(s, cfg);
  size_t len = 0;
  unsigned i;
  for (i = 0; i < s->n; ++i) {
    if (s->pending_key && i == s->pending_pos)
      out[len++] = (char)s->pending_key;
    len += encode(out + len, s->c[i], i == pos ? s->tone : 0, nfd);
  }
  if (s->pending_key && s->pending_pos == s->n)
    out[len++] = (char)s->pending_key;
  out[len] = 0;
  return len;
}
size_t bronzecore_render_text(const BronzeCore* s,
                              BronzeCoreConfig cfg,
                              char* out,
                              int nfd) {
  return raw_display(s, cfg) ? bronzecore_raw(s, out)
                             : render(s, cfg, out, nfd);
}
static int commit_raw(const BronzeCore* s, BronzeCoreConfig cfg) {
  if (!s->seed_n && !raw_differs(s))
    return 1;
  if (s->raw_view)
    return raw_display(s, cfg);
  return !s->literal_undo && !s->seed_n &&
         restores_spelling(cfg) && !bronzecore_valid(s, cfg);
}
static size_t commit_text(const BronzeCore* s,
                          BronzeCoreConfig cfg,
                          char* out,
                          int nfd) {
  return commit_raw(s, cfg) ? bronzecore_raw(s, out) : render(s, cfg, out, nfd);
}

static int viqr_d(unsigned c) {
  return (c & 127) == BRONZECORE_D_STROKE || (c | 32) == 'd';
}
static size_t encode_viqr(BronzeCoreU8* out,
                          unsigned c,
                          unsigned tone,
                          unsigned left,
                          unsigned right) {
  static const char bases[] = " AAAEEIOOOUUY";
  static const char shapes[] = "  (^ ^  ^+ + ";
  static const char tones[] = {' ', 39, 96, '?', '~', '.'};
  const unsigned v = c & 127;
  size_t n = 0;
  if (v == BRONZECORE_D_STROKE) {
    out[0] = out[1] = (c & 128) ? 'D' : 'd';
    return 2;
  }
  if (!vid(c)) {
    if ((c && bronze_memchr("(^+'?~.\\", (int)c, 8)) || c == 96 ||
        (viqr_d(c) && (viqr_d(left) || viqr_d(right))))
      out[n++] = '\\';
    out[n++] = (BronzeCoreU8)c;
    return n;
  }
  out[n++] = (BronzeCoreU8)(bases[v] | ((c & 128) ? 0 : 32));
  if (shapes[v] != ' ')
    out[n++] = (BronzeCoreU8)shapes[v];
  if (tone)
    out[n++] = (BronzeCoreU8)tones[tone];
  return n;
}

static size_t encode_ref(BronzeCoreU8* out, unsigned scalar, unsigned base) {
  static const char hex[] = "0123456789ABCDEF";
  char digits[5];
  size_t n = 0, len = 0;
  if (scalar < 128 && scalar != '&' && scalar != '<' && scalar != '>' &&
      scalar != '"' && scalar != 39) {
    out[0] = (BronzeCoreU8)scalar;
    return 1;
  }
  out[n++] = '&';
  out[n++] = '#';
  if (base == 16)
    out[n++] = 'x';
  do {
    digits[len++] = hex[scalar % base];
    scalar /= base;
  } while (scalar);
  while (len)
    out[n++] = (BronzeCoreU8)digits[--len];
  out[n++] = ';';
  return n;
}

static size_t encode_c(BronzeCoreU8* out, unsigned scalar, int octal) {
  static const char hex[] = "0123456789ABCDEF";
  if (scalar >= 128 && !octal) {
    unsigned i;
    out[0] = '\\';
    out[1] = 'u';
    for (i = 0; i < 4; ++i)
      out[2 + i] = (BronzeCoreU8)hex[(scalar >> (12 - 4 * i)) & 15];
    return 6;
  }
  if (scalar < 128) {
    if (scalar == '\\' || scalar == '"' || scalar == '?') {
      out[0] = '\\';
      out[1] = (BronzeCoreU8)scalar;
      return 2;
    }
    if (scalar >= 32 && scalar < 127) {
      out[0] = (BronzeCoreU8)scalar;
      return 1;
    }
  }
  {
    char utf8[3];
    const size_t len = put(utf8, scalar);
    size_t i;
    for (i = 0; i < len; ++i) {
      const unsigned b = (unsigned char)utf8[i];
      out[4 * i] = '\\';
      out[4 * i + 1] = (BronzeCoreU8)('0' + (b >> 6));
      out[4 * i + 2] = (BronzeCoreU8)('0' + ((b >> 3) & 7));
      out[4 * i + 3] = (BronzeCoreU8)('0' + (b & 7));
    }
    return 4 * len;
  }
}

/* Vietnamese characters from RFC 1456 (VISCII) in letter-ID order. */
static const BronzeCoreU8 viscii[13][2][6] = {
    {{0x61, 0xe1, 0xe0, 0xe4, 0xe3, 0xd5},
     {0x41, 0xc1, 0xc0, 0xc4, 0xc3, 0x80}},
    {{0xe5, 0xa1, 0xa2, 0xc6, 0xc7, 0xa3},
     {0xc5, 0x81, 0x82, 0x02, 0x05, 0x83}},
    {{0xe2, 0xa4, 0xa5, 0xa6, 0xe7, 0xa7},
     {0xc2, 0x84, 0x85, 0x86, 0x06, 0x87}},
    {{0x65, 0xe9, 0xe8, 0xeb, 0xa8, 0xa9},
     {0x45, 0xc9, 0xc8, 0xcb, 0x88, 0x89}},
    {{0xea, 0xaa, 0xab, 0xac, 0xad, 0xae},
     {0xca, 0x8a, 0x8b, 0x8c, 0x8d, 0x8e}},
    {{0x69, 0xed, 0xec, 0xef, 0xee, 0xb8},
     {0x49, 0xcd, 0xcc, 0x9b, 0xce, 0x98}},
    {{0x6f, 0xf3, 0xf2, 0xf6, 0xf5, 0xf7},
     {0x4f, 0xd3, 0xd2, 0x99, 0xa0, 0x9a}},
    {{0xf4, 0xaf, 0xb0, 0xb1, 0xb2, 0xb5},
     {0xd4, 0x8f, 0x90, 0x91, 0x92, 0x93}},
    {{0xbd, 0xbe, 0xb6, 0xb7, 0xde, 0xfe},
     {0xb4, 0x95, 0x96, 0x97, 0xb3, 0x94}},
    {{0x75, 0xfa, 0xf9, 0xfc, 0xfb, 0xf8},
     {0x55, 0xda, 0xd9, 0x9c, 0x9d, 0x9e}},
    {{0xdf, 0xd1, 0xd7, 0xd8, 0xe6, 0xf1},
     {0xbf, 0xba, 0xbb, 0xbc, 0xff, 0xb9}},
    {{0x79, 0xfd, 0xcf, 0xd6, 0xdb, 0xdc},
     {0x59, 0xdd, 0x9f, 0x14, 0x19, 0x1e}},
    {{0xf0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0},
     {0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0}},
};
static size_t encode_viscii(BronzeCoreU8* out, unsigned c, unsigned tone) {
  const unsigned v = c & 127;
  if (v && v <= BRONZECORE_D_STROKE) {
    out[0] = viscii[v - 1][!!(c & 128)][tone];
    return 1;
  }
  if (c == 2 || c == 5 || c == 6 || c == 20 || c == 25 || c == 30)
    return 0;
  out[0] = (BronzeCoreU8)c;
  return 1;
}

/* Windows-1258 uses a shaped base followed by a combining tone byte.
   See Microsoft's CP1258.TXT mapping published by the Unicode Consortium. */
static size_t encode_cp1258(BronzeCoreU8* out, unsigned c, unsigned tone) {
  static const BronzeCoreU8 base[13][2] = {
      {0x61, 0x41}, {0xe3, 0xc3}, {0xe2, 0xc2}, {0x65, 0x45}, {0xea, 0xca},
      {0x69, 0x49}, {0x6f, 0x4f}, {0xf4, 0xd4}, {0xf5, 0xd5}, {0x75, 0x55},
      {0xfd, 0xdd}, {0x79, 0x59}, {0xf0, 0xd0},
  };
  static const BronzeCoreU8 mark[] = {0x00, 0xec, 0xcc, 0xd2, 0xde, 0xf2};
  const unsigned v = c & 127;
  if (!v || v > BRONZECORE_D_STROKE) {
    out[0] = (BronzeCoreU8)c;
    return 1;
  }
  out[0] = base[v - 1][!!(c & 128)];
  if (!tone || v == BRONZECORE_D_STROKE)
    return 1;
  out[1] = mark[tone];
  return 2;
}

/* ABC glyph bytes from VietUnicode's historical charset chart. These six
   base glyphs are the uppercase variants present in the single font map.
   Accented uppercase vowels would require a separate uppercase font run. */
static size_t encode_tcvn3(BronzeCoreU8* out, unsigned c, unsigned tone) {
  static const BronzeCoreU8 lower[13][6] = {
      {0x61, 0xb8, 0xb5, 0xb6, 0xb7, 0xb9},
      {0xa8, 0xbe, 0xbb, 0xbc, 0xbd, 0xc6},
      {0xa9, 0xca, 0xc7, 0xc8, 0xc9, 0xcb},
      {0x65, 0xd0, 0xcc, 0xce, 0xcf, 0xd1},
      {0xaa, 0xd5, 0xd2, 0xd3, 0xd4, 0xd6},
      {0x69, 0xdd, 0xd7, 0xd8, 0xdc, 0xde},
      {0x6f, 0xe3, 0xdf, 0xe1, 0xe2, 0xe4},
      {0xab, 0xe8, 0xe5, 0xe6, 0xe7, 0xe9},
      {0xac, 0xed, 0xea, 0xeb, 0xec, 0xee},
      {0x75, 0xf3, 0xef, 0xf1, 0xf2, 0xf4},
      {0xad, 0xf8, 0xf5, 0xf6, 0xf7, 0xf9},
      {0x79, 0xfd, 0xfa, 0xfb, 0xfc, 0xfe},
      {0xae, 0xae, 0xae, 0xae, 0xae, 0xae},
  };
  static const BronzeCoreU8 upper[] = {'A',  0xa1, 0xa2, 'E',  0xa3, 'I', 'O',
                                       0xa4, 0xa5, 'U',  0xa6, 'Y',  0xa7};
  const unsigned v = c & 127;
  if (!v || v > BRONZECORE_D_STROKE) {
    out[0] = (BronzeCoreU8)c;
    return 1;
  }
  if (c & 128) {
    if (tone && v != BRONZECORE_D_STROKE)
      return 0;
    out[0] = upper[v - 1];
  } else {
    out[0] = lower[v - 1][tone];
  }
  return 1;
}

static size_t encode_vps(BronzeCoreU8* out, unsigned c, unsigned tone) {
  static const BronzeCoreU8 vps[13][2][6] = {
      {{0x61, 0xe1, 0xe0, 0xe4, 0xe3, 0xe5},
       {0x41, 0xc1, 0x80, 0x81, 0x82, 0x02}},
      {{0xe6, 0xa1, 0xa2, 0xa3, 0xa4, 0xa5},
       {0x88, 0x8d, 0x8e, 0x8f, 0xf0, 0x04}},
      {{0xe2, 0xc3, 0xc0, 0xc4, 0xc5, 0xc6},
       {0xc2, 0x83, 0x84, 0x85, 0x1c, 0x03}},
      {{0x65, 0xe9, 0xe8, 0xc8, 0xeb, 0xcb},
       {0x45, 0xc9, 0xd7, 0xde, 0xfe, 0x05}},
      {{0xea, 0x89, 0x8a, 0x8b, 0xcd, 0x8c},
       {0xca, 0x90, 0x93, 0x94, 0x95, 0x06}},
      {{0x69, 0xed, 0xec, 0xcc, 0xef, 0xce},
       {0x49, 0xb4, 0xb5, 0xb7, 0xb8, 0x10}},
      {{0x6f, 0xf3, 0xf2, 0xd5, 0xf5, 0x86},
       {0x4f, 0xb9, 0xbc, 0xbd, 0xbe, 0x11}},
      {{0xf4, 0xd3, 0xd2, 0xb0, 0x87, 0xb6},
       {0xd4, 0x96, 0x97, 0x98, 0x99, 0x12}},
      {{0xd6, 0xa7, 0xa9, 0xaa, 0xab, 0xae},
       {0xf7, 0x9d, 0x9e, 0x9f, 0xa6, 0x13}},
      {{0x75, 0xfa, 0xf9, 0xfb, 0xdb, 0xf8},
       {0x55, 0xda, 0xa8, 0xd1, 0xac, 0x14}},
      {{0xdc, 0xd9, 0xd8, 0xba, 0xbb, 0xbf},
       {0xd0, 0xad, 0xaf, 0xb1, 0x1d, 0x15}},
      {{0x79, 0x9a, 0xff, 0x9b, 0xcf, 0x9c},
       {0x59, 0xdd, 0xb2, 0xfd, 0xb3, 0x19}},
      {{0xc7, 0xc7, 0xc7, 0xc7, 0xc7, 0xc7},
       {0xf1, 0xf1, 0xf1, 0xf1, 0xf1, 0xf1}},
  };
  const unsigned v = c & 127;
  if (v && v <= BRONZECORE_D_STROKE) {
    out[0] = vps[v - 1][!!(c & 128)][tone];
  } else {
    if ((c >= 2 && c <= 6) || (c >= 16 && c <= 21) || c == 25 || c == 28 ||
        c == 29)
      return 0;
    out[0] = (BronzeCoreU8)c;
  }
  return 1;
}

/* VNI Windows factors into a base byte and one of three tone sequences.
   Horns are part of the base; i and ỵ use dedicated single bytes.
   The uppercase byte is exactly 0x20 below each lowercase glyph byte. */
static size_t encode_vni(BronzeCoreU8* out, unsigned c, unsigned tone) {
  static const BronzeCoreU8 base[] = {'a', 'a',  'a', 'e',  'e', 'i', 'o',
                                      'o', 0xf4, 'u', 0xf6, 'y', 0xf1};
  static const BronzeCoreU8 marks[3][6] = {
      {0, 0xf9, 0xf8, 0xfb, 0xf5, 0xef},
      {0xea, 0xe9, 0xe8, 0xfa, 0xfc, 0xeb},
      {0xe2, 0xe1, 0xe0, 0xe5, 0xe3, 0xe4}};
  static const BronzeCoreU8 i_marks[] = {'i', 0xed, 0xec, 0xe6, 0xf3, 0xf2};
  const unsigned v = c & 127, upper = (c & 128) >> 2;
  unsigned group, suffix;
  if (!v || v > BRONZECORE_D_STROKE) {
    out[0] = (BronzeCoreU8)c;
    return 1;
  }
  if (v == BRONZECORE_I || (v == BRONZECORE_Y && tone == 5)) {
    out[0] = (BronzeCoreU8)((v == BRONZECORE_I ? i_marks[tone] : 0xee) - upper);
    return 1;
  }
  out[0] = (BronzeCoreU8)(base[v - 1] - upper);
  if (v == BRONZECORE_D_STROKE)
    return 1;
  group = v == BRONZECORE_A_BREVE
              ? 1
              : (v == BRONZECORE_A_CIRC || v == BRONZECORE_E_CIRC ||
                         v == BRONZECORE_O_CIRC
                     ? 2
                     : 0);
  suffix = marks[group][tone];
  if (!suffix)
    return 1;
  out[1] = (BronzeCoreU8)(suffix - upper);
  return 2;
}

/* Historical byte assignments checked against the UniKey converter.
   The single-byte encodings use runs of tones plus a few displaced slots;
   the double-byte encodings combine one base with a shared mark range. */
static size_t encode_bkhcm1(BronzeCoreU8* out, unsigned c, unsigned tone) {
  static const BronzeCoreU8 lower_first[] = {
      0xbe, 0xd7, 0xdd, 0xc3, 0xe3, 0xc8, 0xcd, 0xe9, 0xef, 0xd2, 0xf5, 0xfb};
  static const BronzeCoreU8 upper_first[] = {0x80, 0x99, 0x9f, 0x85, 0xa5, 0x8a,
                                             0x8f, 0xab, 0xb1, 0x94, 0xb7, 0};
  static const BronzeCoreU8 upper_y[] = {'{', '^', 96, '|'};
  const unsigned v = c & 127, upper = !!(c & 128);
  if (!v || v > BRONZECORE_D_STROKE) {
    /* Those ASCII slots are reassigned in BKHCM1. */
    if (c && (bronze_memchr("^{}|~", (int)c, 5) || c == 96))
      return 0;
    out[0] = (BronzeCoreU8)c;
  } else if (v == BRONZECORE_D_STROKE) {
    out[0] = upper ? '}' : 0xbd;
  } else if (!tone && !shape[v]) {
    out[0] = (BronzeCoreU8)(plain[v] | (upper ? 0 : 32));
  } else if (upper && v == BRONZECORE_Y) {
    if (tone == 5)
      return 0; /* Assigned the same byte as uppercase I with dot below. */
    out[0] = upper_y[tone - 1];
  } else if (upper && v == BRONZECORE_A_BREVE && tone == 5) {
    return 0; /* Assigned the same byte as uppercase U with dot below. */
  } else if (upper && v == BRONZECORE_A_CIRC && tone == 1) {
    out[0] = '~';
  } else {
    out[0] = (BronzeCoreU8)((upper ? upper_first : lower_first)[v - 1] + tone -
                            !shape[v]);
  }
  return 1;
}

static size_t encode_vietware_full(BronzeCoreU8* out,
                                   unsigned c,
                                   unsigned tone) {
  static const BronzeCoreU8 lower_base[] = {
      'a', 0x9f, 0xa1, 'e', 0xa3, 'i', 'o', 0xa4, 0xa5, 'u', 0xa7, 'y', 0xa2};
  static const BronzeCoreU8 upper_base[] = {
      'A', 0x96, 0x97, 'E', 0x99, 'I', 'O', 0x9a, 0x9b, 'U', 0x9c, 'Y', 0x98};
  static const BronzeCoreU8 grave[] = {0xaa, 0xc2, 0xc7, 0xcc, 0xd2, 0xd8,
                                       0xdf, 0xe4, 0xe9, 0xee, 0xf4, 0xf9};
  const unsigned v = c & 127, upper = !!(c & 128);
  if (!v || v > BRONZECORE_D_STROKE) {
    out[0] = (BronzeCoreU8)c;
  } else if (!tone || v == BRONZECORE_D_STROKE) {
    out[0] = (upper ? upper_base : lower_base)[v - 1];
  } else if (upper) {
    return 0; /* Uppercase toned vowels reuse lowercase font slots. */
  } else if (v == BRONZECORE_A) {
    static const BronzeCoreU8 a[] = {0xc0, 0xaa, 0xb6, 0xba, 0xc1};
    out[0] = a[tone - 1];
  } else {
    const unsigned offset = tone == 1 ? (v == BRONZECORE_U ? 4 : 3)
                            : tone == 5
                                ? (v == BRONZECORE_Y                        ? 6
                                   : v == BRONZECORE_U || v == BRONZECORE_E ? 5
                                                                            : 4)
                            : tone == 4 && v == BRONZECORE_U ? 3
                                                             : tone - 2;
    out[0] = (BronzeCoreU8)(grave[v - 1] + offset);
  }
  return 1;
}

static size_t encode_bkhcm2(BronzeCoreU8* out, unsigned c, unsigned tone) {
  static const BronzeCoreU8 base[] = {'a',  0xf9, 0xea, 'e',  0xef, 'i', 'o',
                                      0xf6, 0xfa, 'u',  0xfb, 'y',  0xe0};
  const unsigned v = c & 127, upper = (c & 128) >> 2;
  unsigned anchor;
  if (!v || v > BRONZECORE_D_STROKE) {
    out[0] = (BronzeCoreU8)c;
    return 1;
  }
  out[0] = (BronzeCoreU8)(base[v - 1] - upper);
  if (!tone || v == BRONZECORE_D_STROKE)
    return 1;
  if (v == BRONZECORE_I) {
    out[0] = (BronzeCoreU8)(0xf0 + tone - upper);
    return 1;
  }
  anchor = v == BRONZECORE_A_BREVE ? 0xe6 : shape[v] == 2 ? 0xeb : 0xe1;
  /* BKHCM2 assigns uppercase Ệ the unshifted dot byte. */
  out[1] = (BronzeCoreU8)((tone == 5 ? 0xe5 : anchor + tone - 1) -
                          (v == BRONZECORE_E_CIRC && tone == 5 ? 0 : upper));
  return 2;
}

static size_t encode_vietware_x(BronzeCoreU8* out, unsigned c, unsigned tone) {
  static const BronzeCoreU8 base[] = {'a',  0xe0, 0xe1, 'e',  0xe3, 'i', 'o',
                                      0xe4, 0xe5, 'u',  0xe6, 'y',  0xe2};
  static const BronzeCoreU8 marks[3][4] = {{0xef, 0xec, 0xed, 0xee},
                                           {0xf5, 0xf2, 0xf3, 0xf4},
                                           {0xfa, 0xf6, 0xf8, 0xf9}};
  static const BronzeCoreU8 i_marks[] = {0xea, 0xe7, 0xe8, 0xe9, 0xeb};
  const unsigned v = c & 127, upper = (c & 128) >> 2;
  unsigned suffix;
  if (!v || v > BRONZECORE_D_STROKE) {
    out[0] = (BronzeCoreU8)c;
    return 1;
  }
  out[0] = (BronzeCoreU8)(base[v - 1] - upper);
  if (!tone || v == BRONZECORE_D_STROKE)
    return 1;
  if (v == BRONZECORE_I) {
    out[0] = (BronzeCoreU8)(i_marks[tone - 1] - upper);
    return 1;
  }
  suffix = tone == 5 ? (v == BRONZECORE_Y                             ? 0xf1
                        : v >= BRONZECORE_O && v <= BRONZECORE_O_HORN ? 0xfc
                                                                      : 0xfb)
                     : marks[v == BRONZECORE_A_BREVE ? 1
                             : shape[v] == 2         ? 2
                                                     : 0][tone - 1];
  out[1] = (BronzeCoreU8)(suffix - upper);
  return 2;
}

#define BC_ENCODER(name)                                \
  const BronzeCoreEncoder BRONZECORE_ENCODER_##name = { \
      BRONZECORE_OUTPUT_##name, 0, NULL, NULL}
BC_ENCODER(UTF8);
BC_ENCODER(UTF16_LE);
BC_ENCODER(UTF16_BE);
BC_ENCODER(UTF32_LE);
BC_ENCODER(UTF32_BE);
BC_ENCODER(VIQR);
BC_ENCODER(VISCII);
BC_ENCODER(WINDOWS_1258);
BC_ENCODER(TCVN3);
BC_ENCODER(VNI_WINDOWS);
BC_ENCODER(VPS);
BC_ENCODER(BKHCM1);
BC_ENCODER(BKHCM2);
BC_ENCODER(VIETWARE_FULL);
BC_ENCODER(VIETWARE_X);
BC_ENCODER(NCR_DECIMAL);
BC_ENCODER(NCR_HEX);
BC_ENCODER(C_UNICODE);
BC_ENCODER(C_UTF8_OCTAL);
BC_ENCODER(XKB_COMPOSE);
#undef BC_ENCODER

static size_t wide_codepoints(unsigned* out,
                              unsigned c,
                              unsigned tone,
                              int nfd) {
  const unsigned v = c & 127;
  unsigned mark;
  size_t len = 1;
  if (!nfd || !vid(c)) {
    out[0] = composed(c, tone);
    return 1;
  }
  mark = shape[v];
  out[0] = (unsigned)(ascii_base[v] | ((c & 128) ? 0 : 32));
  if (tone == 5 && mark != 27) {
    out[len++] = 0x323;
    tone = 0;
  }
  if (mark)
    out[len++] = 0x300 + mark;
  if (tone)
    out[len++] = 0x300 + accent[tone];
  return len;
}

static size_t output_glyph(const BronzeCoreEncoder* encoder,
                           BronzeCoreU8* out,
                           unsigned c,
                           unsigned tone,
                           unsigned left,
                           unsigned right) {
  switch (encoder->format) {
    case BRONZECORE_OUTPUT_VIQR:
      return encode_viqr(out, c, tone, left, right);
    case BRONZECORE_OUTPUT_VISCII:
      return encode_viscii(out, c, tone);
    case BRONZECORE_OUTPUT_WINDOWS_1258:
      return encode_cp1258(out, c, tone);
    case BRONZECORE_OUTPUT_TCVN3:
      return encode_tcvn3(out, c, tone);
    case BRONZECORE_OUTPUT_VNI_WINDOWS:
      return encode_vni(out, c, tone);
    case BRONZECORE_OUTPUT_VPS:
      return encode_vps(out, c, tone);
    case BRONZECORE_OUTPUT_BKHCM1:
      return encode_bkhcm1(out, c, tone);
    case BRONZECORE_OUTPUT_BKHCM2:
      return encode_bkhcm2(out, c, tone);
    case BRONZECORE_OUTPUT_VIETWARE_FULL:
      return encode_vietware_full(out, c, tone);
    case BRONZECORE_OUTPUT_VIETWARE_X:
      return encode_vietware_x(out, c, tone);
    case BRONZECORE_OUTPUT_NCR_DECIMAL:
    case BRONZECORE_OUTPUT_NCR_HEX:
      return encode_ref(out, composed(c, tone),
                        encoder->format == BRONZECORE_OUTPUT_NCR_HEX ? 16 : 10);
    case BRONZECORE_OUTPUT_C_UNICODE:
    case BRONZECORE_OUTPUT_C_UTF8_OCTAL:
      return encode_c(out, composed(c, tone),
                      encoder->format == BRONZECORE_OUTPUT_C_UTF8_OCTAL);
    case BRONZECORE_OUTPUT_CUSTOM:
      return encoder->glyph(encoder->userdata, c & 127, !!(c & 128), tone, out);
    default: {
      unsigned scalars[3], i, width, big;
      size_t j, len;
      len = wide_codepoints(scalars, c, tone,
                            encoder->options & BRONZECORE_ENCODER_NFD);
      width = encoder->format == BRONZECORE_OUTPUT_UTF16_LE ||
                      encoder->format == BRONZECORE_OUTPUT_UTF16_BE
                  ? 2
                  : 4;
      big = encoder->format == BRONZECORE_OUTPUT_UTF16_BE ||
            encoder->format == BRONZECORE_OUTPUT_UTF32_BE;
      for (j = 0; j < len; ++j) {
        BronzeCoreU32 scalar = scalars[j];
        for (i = 0; i < width; ++i) {
          out[width * j + (big ? width - 1 - i : i)] = (BronzeCoreU8)scalar;
          scalar >>= 8;
        }
      }
      return width * len;
    }
  }
}
static unsigned output_symbol(const BronzeCore* s, int raw, unsigned i) {
  if (raw)
    return s->raw[i] & 127;
  if (s->pending_key && i >= s->pending_pos) {
    if (i == s->pending_pos)
      return s->pending_key;
    --i;
  }
  return s->c[i];
}
static unsigned output_tone_position(const BronzeCore* s,
                                     BronzeCoreConfig cfg,
                                     int raw) {
  unsigned pos;
  if (raw)
    return (unsigned)sizeof s->raw;
  pos = target(s, cfg);
  return pos + (s->pending_key && pos >= s->pending_pos);
}
static BronzeCoreOutputResult copy_output(void* out,
                                          size_t capacity,
                                          const void* bytes,
                                          size_t count) {
  BronzeCoreOutputResult result;
  result.bytes = count;
  result.status =
      capacity >= count ? BRONZECORE_OUTPUT_OK : BRONZECORE_OUTPUT_NO_SPACE;
  if (result.status == BRONZECORE_OUTPUT_OK && count)
    bronze_memcpy(out, bytes, count);
  return result;
}

static NO_INLINE BronzeCoreOutputResult
encode_other(const BronzeCore* s,
             BronzeCoreConfig cfg,
             const BronzeCoreEncoder* encoder,
             void* out,
             size_t capacity,
             int commit) {
  BronzeCoreU8 scratch[sizeof s->raw * BRONZECORE_ENCODE_GLYPH_CAPACITY];
  BronzeCoreOutputResult result = {BRONZECORE_OUTPUT_UNREPRESENTABLE, 0};
  unsigned i, left = 0;
  const int raw = commit ? commit_raw(s, cfg) : raw_display(s, cfg);
  const unsigned count = raw ? s->raw_n : (unsigned)s->n + !!s->pending_key;
  const unsigned pos = output_tone_position(s, cfg, raw);
  for (i = 0; i < count; ++i) {
    const unsigned c = output_symbol(s, raw, i);
    const unsigned right = i + 1 < count ? output_symbol(s, raw, i + 1) : 0;
    const size_t width = output_glyph(encoder, scratch + result.bytes, c,
                                      i == pos ? s->tone : 0, left, right);
    if (!width || width > BRONZECORE_ENCODE_GLYPH_CAPACITY) {
      result.status = BRONZECORE_OUTPUT_UNREPRESENTABLE;
      result.bytes = 0;
      return result;
    }
    result.bytes += width;
    left = c;
  }
  return copy_output(out, capacity, scratch, result.bytes);
}

static void write_keysym_le(BronzeCoreU8* out, BronzeCoreU32 keysym) {
  out[0] = (BronzeCoreU8)keysym;
  out[1] = (BronzeCoreU8)(keysym >> 8);
  out[2] = (BronzeCoreU8)(keysym >> 16);
  out[3] = (BronzeCoreU8)(keysym >> 24);
}

static NO_INLINE BronzeCoreOutputResult
output_xkb_compose(const BronzeCore* s,
                   BronzeCoreConfig cfg,
                   int compose_all,
                   void* out,
                   size_t capacity,
                   int commit) {
  /* Standard XKB keysyms, independent of the installed keyboard layout. */
  static const BronzeCoreU32 vowels[][2] = {
      {'a', 'A'}, {0x1e3, 0x1c3}, {0xe2, 0xc2}, {'e', 'E'},
      {0xea, 0xca}, {'i', 'I'}, {'o', 'O'}, {0xf4, 0xd4},
      {0x010001a1UL, 0x010001a0UL}, {'u', 'U'},
      {0x010001b0UL, 0x010001afUL}, {'y', 'Y'}};
  static const BronzeCoreU16 dead[] = {0, 0xfe51, 0xfe50, 0xfe61, 0xfe53,
                                     0xfe60};
  /* Each glyph, including raw ASCII in COMPOSE_ALL, uses up to three keysyms. */
  BronzeCoreU8 scratch[(sizeof s->c + 1 > sizeof s->raw
                           ? sizeof s->c + 1
                           : sizeof s->raw) *
                      BRONZECORE_XKB_COMPOSE_BYTES_PER_SYMBOL];
  BronzeCoreOutputResult failed = {BRONZECORE_OUTPUT_UNREPRESENTABLE, 0};
  const int raw = commit ? commit_raw(s, cfg) : raw_display(s, cfg);
  const unsigned count = raw ? s->raw_n : (unsigned)s->n + !!s->pending_key;
  const size_t required =
      (size_t)count * BRONZECORE_XKB_COMPOSE_BYTES_PER_SYMBOL;
  size_t n = 0;
  unsigned i, pos;
  if (compose_all && capacity < required) {
    failed.status = BRONZECORE_OUTPUT_NO_SPACE;
    failed.bytes = required;
    return failed;
  }
  pos = output_tone_position(s, cfg, raw);
  for (i = 0; i < count; ++i) {
    const unsigned c = output_symbol(s, raw, i);
    const unsigned id = c & 127;
    const size_t first = n;
    BronzeCoreU32 base;
    if (!raw && id >= BRONZECORE_A && id <= BRONZECORE_Y) {
      if (i == pos && s->tone) {
        write_keysym_le(scratch + n, dead[s->tone]);
        n += 4;
      }
      base = vowels[id - BRONZECORE_A][c >> 7];
    } else if (!raw && id == BRONZECORE_D_STROKE) {
      write_keysym_le(scratch + n, 0xff20);
      write_keysym_le(scratch + n + 4, '-');
      n += 8;
      base = c & 128 ? 'D' : 'd';
    } else {
      if (c < 32 || c > 126)
        return failed;
      base = c;
    }
    if (compose_all && n == first) {
      write_keysym_le(scratch + n, 0xff20); /* Multi_key */
      write_keysym_le(scratch + n + 4, 0xffc9); /* F12 */
      n += 8;
    }
    write_keysym_le(scratch + n, base);
    n += 4;
  }
  return copy_output(out, capacity, scratch, n);
}

static BronzeCoreOutputResult output_bytes(const BronzeCore* s,
                                           BronzeCoreConfig cfg,
                                           const BronzeCoreEncoder* encoder,
                                           void* out,
                                           size_t capacity,
                                           int commit) {
  BronzeCoreOutputResult invalid = {BRONZECORE_OUTPUT_INVALID, 0};
  unsigned allowed_options;
  if (!encoder)
    encoder = &BRONZECORE_ENCODER_UTF8;
  allowed_options = encoder->format == BRONZECORE_OUTPUT_XKB_COMPOSE
                        ? BRONZECORE_ENCODER_COMPOSE_ALL
                        : (unsigned)encoder->format <= BRONZECORE_OUTPUT_UTF32_BE
                              ? BRONZECORE_ENCODER_NFD
                              : 0;
  if (!s || (!out && capacity) || !bronzecore_config_valid(cfg) ||
      s->n > sizeof s->c || s->raw_n > sizeof s->raw || s->tone > 5 ||
      (unsigned)encoder->format > BRONZECORE_OUTPUT_XKB_COMPOSE ||
      (encoder->options & ~allowed_options) ||
      (encoder->format == BRONZECORE_OUTPUT_CUSTOM && !encoder->glyph))
    return invalid;
  if (encoder->format == BRONZECORE_OUTPUT_UTF8) {
    char scratch[BRONZECORE_OUTPUT_CAPACITY];
    size_t count;
    const int nfd = !!(encoder->options & BRONZECORE_ENCODER_NFD);
    count = commit ? commit_text(s, cfg, scratch, nfd)
                   : bronzecore_render_text(s, cfg, scratch, nfd);
    return copy_output(out, capacity, scratch, count);
  }
  if (encoder->format == BRONZECORE_OUTPUT_XKB_COMPOSE)
    return output_xkb_compose(s, cfg, !!encoder->options, out, capacity,
                              commit);
  return encode_other(s, cfg, encoder, out, capacity, commit);
}

BronzeCoreOutputResult bronzecore_render(const BronzeCore* s,
                                         BronzeCoreConfig cfg,
                                         const BronzeCoreEncoder* encoder,
                                         void* out,
                                         size_t capacity) {
  return output_bytes(s, cfg, encoder, out, capacity, 0);
}
BronzeCoreOutputResult bronzecore_commit(const BronzeCore* s,
                                         BronzeCoreConfig cfg,
                                         const BronzeCoreEncoder* encoder,
                                         void* out,
                                         size_t capacity) {
  return output_bytes(s, cfg, encoder, out, capacity, 1);
}

/* Exact byte order; no locale, allocation or libc string comparison. */
static int lexical_cmp(const char* left, const char* right) {
  const unsigned char* a = (const unsigned char*)left;
  const unsigned char* b = (const unsigned char*)right;
  while (*a && *a == *b) {
    ++a;
    ++b;
  }
  return (int)*a - (int)*b;
}

static const BronzeCoreMacro* macro_lookup(const BronzeCoreLexicon* lexicon,
                                           const char* trigger,
                                           unsigned mode,
                                           unsigned raw) {
  size_t lo = 0, hi = lexicon->macro_count;
  while (lo < hi) {
    size_t mid = lo + (hi - lo) / 2;
    const BronzeCoreMacro* macro = &lexicon->macros[mid];
    int cmp = lexical_cmp(trigger, macro->trigger);
    if (!cmp)
      return (macro->flags & mode) &&
                     (macro->flags & BRONZECORE_MACRO_RAW) == raw
                 ? macro
                 : NULL;
    if (cmp < 0)
      hi = mid;
    else
      lo = mid + 1;
  }
  return NULL;
}

static int accepts(const BronzeCoreLexicon* lexicon, const char* nfc) {
  size_t lo = 0, hi = lexicon->accepted_count;
  while (lo < hi) {
    size_t mid = lo + (hi - lo) / 2;
    int cmp = lexical_cmp(nfc, lexicon->accepted[mid]);
    if (!cmp)
      return 1;
    if (cmp < 0)
      hi = mid;
    else
      lo = mid + 1;
  }
  return bronzecore_dictionary_find(lexicon->dictionary, nfc,
                                    bronze_strlen(nfc)) != 0;
}

int bronzecore_valid_lexicon(const BronzeCore* s,
                             BronzeCoreConfig cfg,
                             const BronzeCoreLexicon* lexicon) {
  char nfc[BRONZECORE_OUTPUT_CAPACITY];
  if (!bronzecore_config_valid(cfg))
    return 0;
  if (bronzecore_valid(s, cfg))
    return 1;
  if (!lexicon || (!lexicon->accepted_count && !lexicon->dictionary) ||
      s->raw_view || s->pending_key)
    return 0;
  return render(s, cfg, nfc, 0) && accepts(lexicon, nfc);
}

static BronzeCoreText make_text(const char* text, size_t bytes, int expanded) {
  BronzeCoreText result;
  result.text = text;
  result.bytes = bytes;
  result.expanded = expanded;
  return result;
}

static BronzeCoreText lexical_commit(const BronzeCore* s,
                                     BronzeCoreConfig cfg,
                                     const BronzeCoreLexicon* lexicon,
                                     char* scratch,
                                     int nfd,
                                     unsigned mode) {
  if (lexicon && (s->n || s->raw_n) && !s->raw_view) {
    char nfc[BRONZECORE_OUTPUT_CAPACITY];
    int has_nfc = 0;
    if (lexicon->macro_count) {
      const BronzeCoreMacro* macro = NULL;
      if (!s->pending_key) {
        has_nfc = render(s, cfg, nfc, 0) != 0;
        if (has_nfc)
          macro = macro_lookup(lexicon, nfc, mode, 0);
      }
      if (!macro && !s->seed_n && s->raw_n) {
        bronzecore_raw(s, scratch);
        macro = macro_lookup(lexicon, scratch, mode, BRONZECORE_MACRO_RAW);
      }
      if (macro) {
        const char* text = nfd && macro->nfd ? macro->nfd : macro->replacement;
        return make_text(text, bronze_strlen(text), 1);
      }
    }
    if (mode == BRONZECORE_MACRO_AUTO &&
        (lexicon->accepted_count || lexicon->dictionary) && !s->seed_n &&
        !s->pending_key && !s->literal_undo && raw_differs(s) &&
        BRONZECORE_GET(cfg, BRONZECORE_RESTORE_SHIFT, 3) &&
        BRONZECORE_GET(cfg, BRONZECORE_SPELL_SHIFT, 3)) {
      if (!has_nfc)
        has_nfc = render(s, cfg, nfc, 0) != 0;
      if (has_nfc && accepts(lexicon, nfc)) {
        size_t bytes;
        if (nfd)
          return make_text(scratch, render(s, cfg, scratch, 1), 0);
        bytes = bronze_strlen(nfc);
        bronze_memcpy(scratch, nfc, bytes + 1);
        return make_text(scratch, bytes, 0);
      }
    }
  }
  if (mode == BRONZECORE_MACRO_EXPLICIT) {
    *scratch = 0;
    return make_text(scratch, 0, 0);
  }
  return make_text(scratch, commit_text(s, cfg, scratch, nfd), 0);
}

BronzeCoreText bronzecore_commit_lexicon(const BronzeCore* s,
                                         BronzeCoreConfig cfg,
                                         const BronzeCoreLexicon* lexicon,
                                         char* scratch,
                                         int nfd) {
  return lexical_commit(s, cfg, lexicon, scratch, nfd, BRONZECORE_MACRO_AUTO);
}

/* Compare visible letters before expansion. A pending ASCII trigger counts
   as one letter. Raw view may have up to 64 letters, including literals. */
static void project(BronzeCoreU8* out,
                    const BronzeCore* s,
                    int raw,
                    unsigned count) {
  if (raw) {
    unsigned i;
    for (i = 0; i < count; ++i)
      out[i] = (BronzeCoreU8)letter(s->raw[i] & 127);
  } else {
    unsigned p = s->pending_pos;
    bronze_memcpy(out, s->c, p);
    out[p] = (BronzeCoreU8)letter(s->pending_key);
    bronze_memcpy(out + p + 1, s->c + p, s->n - p);
  }
}
static unsigned units(unsigned c, unsigned tone, unsigned unit, int nfd) {
  unsigned u;
  if (nfd && vid(c))
    return 1 + ((tone != 0) + (shape[c & 127] != 0)) *
                   (1 + (unit == BRONZECORE_BYTE));
  if (unit != BRONZECORE_BYTE)
    return 1;
  u = composed(c, tone);
  return 1 + (u >= 128) + (u >= 2048);
}
static BronzeCoreEdit make_edit(size_t deleted, size_t inserted, int boundary) {
  BronzeCoreEdit result;
  result.delete_chars = deleted;
  result.insert_bytes = inserted;
  result.boundary = boundary;
  return result;
}

static BronzeCoreEdit edit(BronzeCore* s,
                           const BronzeCoreKeymap* map,
                           const BronzeCoreKeyIndex* idx,
                           BronzeCoreConfig cfg,
                           unsigned key,
                           char* out,
                           int nfd) {
  const BronzeCoreU8* next;
  int action, nr;
  unsigned b, nt, np, unit, limit, p, i;
  size_t del, n = 0;
  BronzeCoreU8 old[64], extra[64];
  int raw = raw_display(s, cfg), pending = s->pending_key;
  unsigned a = raw ? s->raw_n : s->n + !!s->pending_key;
  unsigned ot = raw ? 0 : s->tone, op = ot ? target(s, cfg) : NONE;
  if (!raw) {
    if (pending)
      project(old, s, 0, a);
    else
      bronze_memcpy(old, s->c, sizeof s->c);
  }
  action = apply(s, map, idx, cfg, key);
  if (!action) {
    *out = 0;
    return make_edit(0, 0, 1);
  }
  /* The common append needs neither a prefix scan nor UTF-8 encoding.
     A pending literal may outlive its tone. Immediate view may switch. */
  if (action == BRONZECORE_ACTION_APPEND && !ot && !pending && !raw &&
      (BRONZECORE_GET(cfg, BRONZECORE_RESTORE_SHIFT, 3) !=
           BRONZECORE_IMMEDIATE ||
       !raw_differs(s) || s->seed_n)) {
    out[0] = (char)(key & 127);
    out[1] = 0;
    return make_edit(0, 1, 0);
  }
  next = s->c;
  nr = raw_display(s, cfg);
  /* If invalid spelling or manual restoration exposes raw text both
     before and after, raw keys only ever gain or lose a trailing byte. */
  if (raw && nr) {
    unsigned add = s->raw_n > a;
    if (add)
      out[0] = (char)(s->raw[a] & 127);
    out[add] = 0;
    return make_edit(a > s->raw_n ? a - s->raw_n : 0, add, 0);
  }
  /* Old raw bytes survive append, replay and deletion. Only a transition
     from raw to composed requires materializing this prefix. */
  if (raw)
    project(old, s, 1, a);
  b = nr ? s->raw_n : s->n + !!s->pending_key;
  nt = nr ? 0 : s->tone;
  np = nt ? target(s, cfg) : NONE;
  if (nr || s->pending_key) {
    project(extra, s, nr, b);
    next = extra;
  }
  unit = BRONZECORE_GET(cfg, BRONZECORE_DELTA_SHIFT, 3);
  limit = a < b ? a : b;
  if (op != np || ot != nt) {
    if (op < limit)
      limit = op;
    if (np < limit)
      limit = np;
  }
  p = 0;
  while (p < limit && old[p] == next[p])
    ++p;
  del = a - p;
  if (unit == BRONZECORE_BYTE || (nfd && unit == BRONZECORE_SCALAR)) {
    del = 0;
    for (i = p; i < a; ++i)
      del += units(old[i], i == op ? ot : 0, unit, nfd);
  }
  /* A scalar/byte delta can retain the common base and first mark.
     Only the first changed Vietnamese grapheme can share those scalars. */
  if (nfd && unit != BRONZECORE_DELTA_GRAPHEME && p < a && p < b) {
    char x[5], y[5];
    size_t l = encode(x, old[p], p == op ? ot : 0, 1),
           r = encode(y, next[p], p == np ? nt : 0, 1);
    size_t j = 0;
    while (j < l && j < r && x[j] == y[j])
      ++j;
    if (j && j < l && ((unsigned char)x[j] & 192) == 128)
      --j;
    del -= unit == BRONZECORE_BYTE ? j : (j + 1) / 2;
    n = r - j;
    bronze_memcpy(out, y + j, n);
    ++p;
  }
  for (i = p; i < b; ++i)
    n += encode(out + n, next[i], i == np ? nt : 0, nfd);
  out[n] = 0;
  return make_edit(del, n, 0);
}
static BronzeCoreLexicalEdit make_lexical_edit(BronzeCoreEdit delta,
                                               const char* text,
                                               int expanded,
                                               int consumed) {
  BronzeCoreLexicalEdit result;
  result.delta = delta;
  result.text = text;
  result.expanded = expanded;
  result.consumed = consumed;
  return result;
}

static NO_INLINE BronzeCoreLexicalEdit
lexical_boundary(const BronzeCore* s,
                 BronzeCoreConfig cfg,
                 const BronzeCoreLexicon* lexicon,
                 char* scratch,
                 int nfd,
                 int explicit_trigger) {
  char current[BRONZECORE_OUTPUT_CAPACITY];
  size_t bytes, deleted;
  unsigned unit;
  BronzeCoreText next = lexical_commit(
      s, cfg, lexicon, scratch, nfd,
      explicit_trigger ? BRONZECORE_MACRO_EXPLICIT : BRONZECORE_MACRO_AUTO);
  if (explicit_trigger && !next.expanded)
    return make_lexical_edit(make_edit(0, 0, 0), scratch, 0, 0);

  bytes = bronzecore_render_text(s, cfg, current, nfd);
  if (bytes == next.bytes && !bronze_memcmp(current, next.text, bytes)) {
    *scratch = 0;
    return make_lexical_edit(make_edit(0, 0, 1), scratch, next.expanded,
                             explicit_trigger);
  }

  deleted = bytes;
  unit = BRONZECORE_GET(cfg, BRONZECORE_DELTA_SHIFT, 3);
  if (unit != BRONZECORE_BYTE) {
    size_t i;
    deleted = 0;
    for (i = 0; i < bytes; ++i) {
      unsigned c = (unsigned char)current[i];
      if ((c & 192) != 128 && (unit != BRONZECORE_DELTA_GRAPHEME || c != 0xcc))
        ++deleted;
    }
  }
  return make_lexical_edit(make_edit(deleted, next.bytes, 1), next.text,
                           next.expanded, explicit_trigger);
}

static BronzeCoreLexicalEdit edit_lexicon(BronzeCore* s,
                                          const BronzeCoreKeymap* map,
                                          const BronzeCoreKeyIndex* index,
                                          BronzeCoreConfig cfg,
                                          unsigned key,
                                          const BronzeCoreLexicon* lexicon,
                                          char* scratch,
                                          int nfd) {
  BronzeCoreEdit delta;
  if (key == BRONZECORE_MACRO_TRIGGER) {
    if (!bronzecore_config_valid(cfg)) {
      *scratch = 0;
      return make_lexical_edit(make_edit(0, 0, 0), scratch, 0, 0);
    }
    return lexical_boundary(s, cfg, lexicon, scratch, nfd, 1);
  }
  delta = edit(s, map, index, cfg, key, scratch, nfd);
  if (delta.boundary &&
      ((key >= 9 && key <= 13) ||
       (key >= 32 && key < 127 && (key | 32u) - 'a' >= 26)) &&
      bronzecore_config_valid(cfg))
    return lexical_boundary(s, cfg, lexicon, scratch, nfd, 0);
  return make_lexical_edit(delta, scratch, 0, !delta.boundary);
}

BronzeCoreLexicalEdit bronzecore_edit_lexicon(BronzeCore* s,
                                              const BronzeCoreKeymap* map,
                                              BronzeCoreConfig cfg,
                                              unsigned key,
                                              const BronzeCoreLexicon* lexicon,
                                              char* scratch,
                                              int nfd) {
  return edit_lexicon(s, map, NULL, cfg, key, lexicon, scratch, nfd);
}

BronzeCoreLexicalEdit bronzecore_edit_lexicon_indexed(
    BronzeCore* s,
    const BronzeCoreKeyIndex* index,
    BronzeCoreConfig cfg,
    unsigned key,
    const BronzeCoreLexicon* lexicon,
    char* scratch,
    int nfd) {
  return edit_lexicon(s, NULL, index, cfg, key, lexicon, scratch, nfd);
}

BronzeCoreEdit bronzecore_edit(BronzeCore* s,
                               const BronzeCoreKeymap* map,
                               BronzeCoreConfig cfg,
                               unsigned k,
                               char* out,
                               int nfd) {
  return edit(s, map, NULL, cfg, k, out, nfd);
}
BronzeCoreEdit bronzecore_edit_indexed(BronzeCore* s,
                                       const BronzeCoreKeyIndex* idx,
                                       BronzeCoreConfig cfg,
                                       unsigned k,
                                       char* out,
                                       int nfd) {
  return edit(s, NULL, idx, cfg, k, out, nfd);
}

/* Inverse of composed(). U+1EA0..U+1EF9 consists entirely of pairs.
   The six shape groups are regular. Latin-1 and a few pairs are sparse. */
static int decode(unsigned u, unsigned* cell, unsigned* tone) {
  unsigned upper = 0, v = 0, t = 0;
  if (u >= 0x1ea0 && u <= 0x1ef9) {
    unsigned p = (u - 0x1ea0) >> 1;
    upper = (~u & 1) << 7;
    if (p < 2) {
      v = BRONZECORE_A;
      t = p ? 3 : 5;
    } else if (p < 7) {
      v = BRONZECORE_A_CIRC;
      t = p - 1;
    } else if (p < 12) {
      v = BRONZECORE_A_BREVE;
      t = p - 6;
    } else if (p < 15) {
      v = BRONZECORE_E;
      t = p == 12 ? 5 : p - 10;
    } else if (p < 20) {
      v = BRONZECORE_E_CIRC;
      t = p - 14;
    } else if (p < 22) {
      v = BRONZECORE_I;
      t = p == 20 ? 3 : 5;
    } else if (p < 24) {
      v = BRONZECORE_O;
      t = p == 22 ? 5 : 3;
    } else if (p < 29) {
      v = BRONZECORE_O_CIRC;
      t = p - 23;
    } else if (p < 34) {
      v = BRONZECORE_O_HORN;
      t = p - 28;
    } else if (p < 36) {
      v = BRONZECORE_U;
      t = p == 34 ? 5 : 3;
    } else if (p < 41) {
      v = BRONZECORE_U_HORN;
      t = p - 35;
    } else {
      v = BRONZECORE_Y;
      t = p == 41 ? 2 : p == 42 ? 5 : p - 40;
    }
  } else if (u >= 0xc0 && u <= 0xff) {
    upper = (~u & 32) << 2;
    switch (u & 31) {
      case 0:
        v = BRONZECORE_A;
        t = 2;
        break;
      case 1:
        v = BRONZECORE_A;
        t = 1;
        break;
      case 2:
        v = BRONZECORE_A_CIRC;
        break;
      case 3:
        v = BRONZECORE_A;
        t = 4;
        break;
      case 8:
        v = BRONZECORE_E;
        t = 2;
        break;
      case 9:
        v = BRONZECORE_E;
        t = 1;
        break;
      case 10:
        v = BRONZECORE_E_CIRC;
        break;
      case 12:
        v = BRONZECORE_I;
        t = 2;
        break;
      case 13:
        v = BRONZECORE_I;
        t = 1;
        break;
      case 18:
        v = BRONZECORE_O;
        t = 2;
        break;
      case 19:
        v = BRONZECORE_O;
        t = 1;
        break;
      case 20:
        v = BRONZECORE_O_CIRC;
        break;
      case 21:
        v = BRONZECORE_O;
        t = 4;
        break;
      case 25:
        v = BRONZECORE_U;
        t = 2;
        break;
      case 26:
        v = BRONZECORE_U;
        t = 1;
        break;
      case 29:
        v = BRONZECORE_Y;
        t = 1;
        break;
      default:
        return 0;
    }
  } else {
    upper = (~u & 1) << 7;
    switch (u) {
      case 0x102:
      case 0x103:
        v = BRONZECORE_A_BREVE;
        break;
      case 0x110:
      case 0x111:
        v = BRONZECORE_D_STROKE;
        break;
      case 0x128:
      case 0x129:
        v = BRONZECORE_I;
        t = 4;
        break;
      case 0x168:
      case 0x169:
        v = BRONZECORE_U;
        t = 4;
        break;
      case 0x1a0:
      case 0x1a1:
        v = BRONZECORE_O_HORN;
        break;
      case 0x1af:
      case 0x1b0:
        v = BRONZECORE_U_HORN;
        upper ^= 128;
        break;
      default:
        return 0;
    }
  }
  *cell = v | upper;
  *tone = t;
  return 1;
}
static int combine(BronzeCore* x, unsigned u) {
  BronzeCoreU8* last;
  unsigned v, next = 0, mark;
  if (!x->n)
    return 0;
  last = &x->c[x->n - 1];
  v = vid(*last);
  if (!v)
    return 0;
  mark = u == 0x301   ? 1
         : u == 0x300 ? 2
         : u == 0x309 ? 3
         : u == 0x303 ? 4
         : u == 0x323 ? 5
                      : 0;
  if (mark) {
    if (x->tone)
      return 0;
    x->tone = (BronzeCoreU8)mark;
    return 1;
  }
  if (u == 0x302)
    next = v == BRONZECORE_A   ? BRONZECORE_A_CIRC
           : v == BRONZECORE_E ? BRONZECORE_E_CIRC
           : v == BRONZECORE_O ? BRONZECORE_O_CIRC
                               : 0;
  if (u == 0x306 && v == BRONZECORE_A)
    next = BRONZECORE_A_BREVE;
  if (u == 0x31b)
    next = v == BRONZECORE_O   ? BRONZECORE_O_HORN
           : v == BRONZECORE_U ? BRONZECORE_U_HORN
                               : 0;
  if (!next)
    return 0;
  *last = (BronzeCoreU8)((*last & 128) | next);
  return 1;
}
/* Transactional import. Only the supported Vietnamese repertoire is valid. */
int bronzecore_import(BronzeCore* s, BronzeCoreConfig cfg, const char* text) {
  static const BronzeCore empty = {{0}, 0, 0, 0, 0, {0}, 0, {0}, 0, 0, 0, 0};
  BronzeCore x;
  const unsigned char* p = (const unsigned char*)text;
  if (!bronzecore_config_valid(cfg))
    return 0;
  x = empty;
  while (*p) {
    unsigned u = *p++, cell, tone;
    if (u < 128) {
      if ((u | 32) - 'a' >= 26 || x.n == 32)
        return 0;
      x.c[x.n++] = (BronzeCoreU8)letter(u);
      continue;
    }
    if (u < 0xc2 || u > 0xef || (*p & 192) != 128)
      return 0;
    if (u < 0xe0)
      u = ((u & 31) << 6) | (*p++ & 63);
    else {
      u = ((u & 15) << 6) | (*p++ & 63);
      if ((*p & 192) != 128)
        return 0;
      u = (u << 6) | (*p++ & 63);
      if (u < 2048)
        return 0;
    }
    if (u >= 0x300 && u <= 0x323) {
      if (!combine(&x, u))
        return 0;
      continue;
    }
    if (x.n == 32 || !decode(u, &cell, &tone) || (tone && x.tone))
      return 0;
    if (tone)
      x.tone = (BronzeCoreU8)tone;
    x.c[x.n++] = (BronzeCoreU8)cell;
  }
  save_seed(&x);
  *s = x;
  return 1;
}
/* Match the app-visible suffix before deriving any deletion. The usual
   path delegates to the original edit planner once the bytes agree. */
static int edit_surrounding(BronzeCore* s,
                            const BronzeCoreKeymap* map,
                            const BronzeCoreKeyIndex* idx,
                            BronzeCoreConfig cfg,
                            unsigned key,
                            const char* visible,
                            size_t visible_bytes,
                            char* out,
                            int nfd,
                            BronzeCoreEdit* delta) {
  char expected[161];
  size_t expected_bytes, removed, inserted;
  unsigned unit;
  BronzeCore actual;
  *out = 0;
  *delta = make_edit(0, 0, 1);
  if (!bronzecore_config_valid(cfg) || !visible || visible_bytes > 160)
    return 0;

  expected_bytes = bronzecore_render_text(s, cfg, expected, nfd);
  if (expected_bytes == visible_bytes &&
      !bronze_memcmp(expected, visible, visible_bytes)) {
    *delta = edit(s, map, idx, cfg, key, out, nfd);
    return 1;
  }

  /* A seeded composition with no raw history can represent matching text
     imported with a different tone position or Unicode representation. */
  if (!s->seed_n || s->seed_n != s->n || s->seed_tone != s->tone || s->raw_n ||
      s->pending_key || bronze_memcmp(s->seed, s->c, s->n) ||
      bronze_memchr(visible, 0, visible_bytes))
    return 0;
  bronze_memcpy(expected, visible, visible_bytes);
  expected[visible_bytes] = 0;
  if (!bronzecore_import(&actual, cfg, expected) || actual.n != s->n ||
      actual.tone != s->tone || bronze_memcmp(actual.c, s->c, s->n))
    return 0;

  if (!apply(s, map, idx, cfg, key))
    return 1;
  removed = visible_bytes;
  unit = BRONZECORE_GET(cfg, BRONZECORE_DELTA_SHIFT, 3);
  if (unit != BRONZECORE_BYTE) {
    size_t i;
    removed = 0;
    /* The accepted import contains only Vietnamese letters and their
       U+0300-range combining marks (UTF-8 lead byte 0xCC). */
    for (i = 0; i < visible_bytes; ++i) {
      unsigned c = (unsigned char)visible[i];
      if ((c & 192) != 128 && (unit != BRONZECORE_DELTA_GRAPHEME || c != 0xcc))
        ++removed;
    }
  }
  inserted = bronzecore_render_text(s, cfg, out, nfd);
  *delta = make_edit(removed, inserted, 0);
  return 1;
}
int bronzecore_edit_surrounding(BronzeCore* s,
                                const BronzeCoreKeymap* map,
                                BronzeCoreConfig cfg,
                                unsigned key,
                                const char* visible,
                                size_t visible_bytes,
                                char* out,
                                int nfd,
                                BronzeCoreEdit* delta) {
  return edit_surrounding(s, map, NULL, cfg, key, visible, visible_bytes, out,
                          nfd, delta);
}
int bronzecore_edit_surrounding_indexed(BronzeCore* s,
                                        const BronzeCoreKeyIndex* idx,
                                        BronzeCoreConfig cfg,
                                        unsigned key,
                                        const char* visible,
                                        size_t visible_bytes,
                                        char* out,
                                        int nfd,
                                        BronzeCoreEdit* delta) {
  return edit_surrounding(s, NULL, idx, cfg, key, visible, visible_bytes, out,
                          nfd, delta);
}
size_t bronzecore_import_suffix(BronzeCore* s,
                                BronzeCoreConfig cfg,
                                const char* text) {
  size_t n = bronze_strlen(text), start = n, i;
  /* At most 8 base letters, 3 shapes and one tone in a valid syllable.
     Ignore malformed bytes before the suffix, as in the original API. */
  unsigned leads = 0;
  while (start && n - start < 160) {
    unsigned c = (unsigned char)text[start - 1];
    if (c < 128 && (c | 32) - 'a' >= 26)
      break;
    if ((c & 192) != 128 && ++leads > 12)
      break;
    --start;
  }
  for (i = start; i < n; ++i) {
    BronzeCore tmp;
    if (((unsigned char)text[i] & 192) == 128)
      continue;
    if (bronzecore_import(&tmp, cfg, text + i) && bronzecore_valid(&tmp, cfg)) {
      *s = tmp;
      return i;
    }
  }
  return BRONZECORE_SIZE_MAX;
}

int bronzecore_restore(BronzeCore* s, int raw) {
  if (s->seed_n)
    return 0;
  s->raw_view = !!raw;
  return 1;
}
int bronzecore_key_history(BronzeCore* s,
                           const BronzeCoreKeymap* map,
                           BronzeCoreConfig cfg,
                           unsigned key,
                           BronzeCoreHistory* h) {
  if (!h || h->count >= h->capacity || !h->items)
    return 0;
  h->items[h->count] = *s;
  if (!bronzecore_key(s, map, cfg, key))
    return 0;
  ++h->count;
  return 1;
}
int bronzecore_rollback(BronzeCore* s, BronzeCoreHistory* h) {
  if (!h || !h->count || !h->items)
    return 0;
  *s = h->items[--h->count];
  return 1;
}

/* Optional reversible history. Store overwritten slots too, including tails
   beyond the current length, so rollback restores all 137 state bytes. */
int bronzecore_key_log(BronzeCore* s,
                       const BronzeCoreKeymap* map,
                       BronzeCoreConfig cfg,
                       unsigned key,
                       BronzeCoreUndoLog* log) {
  size_t left, n = 0;
  BronzeCore prev;
  BronzeCoreU8* p;
  if (!log || !log->bytes || log->used > log->capacity)
    return 0;
  left = log->capacity - log->used;
  if (left < (key == 8 ? sizeof(BronzeCore) + 1 : 6))
    return 0;
  prev = *s;
  if (!bronzecore_key(s, map, cfg, key))
    return 0;
  p = log->bytes + log->used;
  if (key == 8) {
    bronze_memcpy(p, &prev, sizeof prev);
    n = sizeof prev;
  } else {
    unsigned i;
    p[n++] = prev.raw[prev.raw_n];
    p[n++] = (BronzeCoreU8)(prev.n | (prev.literal_undo << 7));
    p[n++] = (BronzeCoreU8)(prev.tone | (prev.seed_tone & DIRECT_HISTORY));
    p[n++] = prev.pending_key;
    p[n++] = prev.pending_pos;
    for (i = 0; i < s->n; ++i) {
      if (s->c[i] == prev.c[i])
        continue;
      if (n + 3 > left) {
        *s = prev;
        return 0;
      }
      p[n++] = (BronzeCoreU8)i;
      p[n++] = prev.c[i];
    }
  }
  p[n] = (BronzeCoreU8)n;
  log->used += n + 1;
  return 1;
}
int bronzecore_rollback_log(BronzeCore* s, BronzeCoreUndoLog* log) {
  size_t n;
  const BronzeCoreU8* p;
  if (!log || !log->bytes || !log->used || log->used > log->capacity)
    return 0;
  n = log->bytes[log->used - 1];
  if (n >= log->used)
    return 0;
  p = log->bytes + log->used - n - 1;
  if (n == sizeof(BronzeCore))
    bronze_memcpy(s, p, n);
  else {
    size_t i;
    if (n < 5 || n > 69 || !(n & 1) || !s->raw_n || (p[1] & 127) > 32)
      return 0;
    for (i = 5; i < n; i += 2)
      if (p[i] >= 32)
        return 0;
    s->raw[--s->raw_n] = p[0];
    s->n = p[1] & 127;
    s->literal_undo = p[1] >> 7;
    s->tone = p[2] & 7u;
    s->seed_tone = (BronzeCoreU8)((s->seed_tone & 7u) | (p[2] & DIRECT_HISTORY));
    s->pending_key = p[3];
    s->pending_pos = p[4];
    for (i = 5; i < n; i += 2)
      s->c[p[i]] = p[i + 1];
  }
  log->used -= n + 1;
  return 1;
}
