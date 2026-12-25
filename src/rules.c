/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "bronzecore.h"

/* Find the first rule at or after the requested trigger. */
static size_t first_rule(const BronzeCoreKeymap* map, unsigned key) {
  size_t lo = 0, hi = map->count;
  while (lo < hi) {
    size_t mid = lo + (hi - lo) / 2;
    if ((map->rules[mid] & 255u) < key)
      lo = mid + 1;
    else
      hi = mid;
  }
  return lo;
}

static BronzeCoreMergeResult collect(const BronzeCoreKeymap* maps,
                                     size_t map_count,
                                     BronzeCoreRule* merged,
                                     BronzeCoreRule* conflicts) {
  BronzeCoreMergeResult result = {BRONZECORE_MERGE_OK, 0, 0};
  unsigned key;
  for (key = 0; key < 128; ++key) {
    BronzeCoreU16 destinations[16] = {0};
    BronzeCoreU8 order[16];
    unsigned used = 0, j;
    size_t m;
    for (m = 0; m < map_count; ++m) {
      const BronzeCoreKeymap* map = &maps[m];
      size_t i = first_rule(map, key);
      for (; i < map->count && (map->rules[i] & 255u) == key; ++i) {
        unsigned from = (map->rules[i] >> 8) & 15u;
        unsigned to = map->rules[i] >> 12;
        if (!destinations[from])
          order[used++] = (BronzeCoreU8)from;
        destinations[from] |= (BronzeCoreU16)(1u << to);
      }
    }
    for (j = 0; j < used; ++j) {
      unsigned from = order[j], choices = destinations[from], to;
      int ambiguous = (choices & (choices - 1u)) != 0;
      for (to = 0; choices; ++to, choices >>= 1) {
        if (!(choices & 1u))
          continue;
        if (ambiguous) {
          if (conflicts)
            conflicts[result.conflict_count] = BRONZECORE_R(key, from, to);
          ++result.conflict_count;
        } else {
          if (merged)
            merged[result.merged_count] = BRONZECORE_R(key, from, to);
          ++result.merged_count;
        }
      }
    }
  }
  return result;
}

BronzeCoreMergeResult bronzecore_merge_rules(const BronzeCoreKeymap* maps,
                                             size_t map_count,
                                             BronzeCoreRule* merged,
                                             size_t merged_capacity,
                                             BronzeCoreRule* conflicts,
                                             size_t conflict_capacity) {
  BronzeCoreMergeResult invalid = {BRONZECORE_MERGE_INVALID, 0, 0};
  BronzeCoreMergeResult result;
  size_t m;
  if ((!maps && map_count) || (!merged && merged_capacity) ||
      (!conflicts && conflict_capacity))
    return invalid;

  for (m = 0; m < map_count; ++m) {
    const BronzeCoreKeymap* map = &maps[m];
    unsigned previous = 0;
    size_t i;
    if (map->count && !map->rules)
      return invalid;
    for (i = 0; i < map->count; ++i) {
      unsigned key = map->rules[i] & 255u;
      unsigned from = (map->rules[i] >> 8) & 15u;
      unsigned to = map->rules[i] >> 12;
      if (key < previous || key > 127 ||
          (from ? (!to || (from != 15 && to > 13)) : to > 5))
        return invalid;
      previous = key;
    }
  }

  result = collect(maps, map_count, NULL, NULL);
  if (result.merged_count > merged_capacity ||
      result.conflict_count > conflict_capacity) {
    result.status = BRONZECORE_MERGE_NO_SPACE;
    return result;
  }
  if (result.merged_count || result.conflict_count)
    return collect(maps, map_count, merged, conflicts);
  return result;
}
