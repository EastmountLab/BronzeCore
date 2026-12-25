/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../tools/utf8-buffer.h"
#include "bronzecore.h"

#define CHECK(x)                                                     \
  do {                                                               \
    if (!(x)) {                                                      \
      fprintf(stderr, "%s:%d: %s failed\n", __FILE__, __LINE__, #x); \
      exit(1);                                                       \
    }                                                                \
  } while (0)

#define ARRAY_MAP(r) {r, sizeof(r) / sizeof((r)[0])}

static void expect(const BronzeCoreKeymap* map,
                   const char* keys,
                   const char* text,
                   int boundary) {
  BronzeCore linear = {0}, indexed = {0};
  BronzeCoreKeyIndex index;
  char actual[BRONZECORE_OUTPUT_CAPACITY];
  const char* p;
  CHECK(bronzecore_index(&index, map));
  for (p = keys; *p; ++p) {
    int consumed = !boundary || p[1] != 0;
    CHECK(bronzecore_key(&linear, map, 0, (unsigned char)*p) == consumed);
    CHECK(bronzecore_key_indexed(&indexed, &index, 0, (unsigned char)*p) ==
          consumed);
    CHECK(memcmp(&linear, &indexed, sizeof linear) == 0);
  }
  bc_tool_commit(&indexed, 0, actual, 0);
  if (strcmp(actual, text)) {
    fprintf(stderr, "%s: got '%s', expected '%s'\n", keys, actual, text);
    exit(1);
  }
}

static void direct_rules(void) {
  static const BronzeCoreRule rules[] = {
      BRONZECORE_DIRECT('[', BRONZECORE_O_HORN),
      BRONZECORE_DIRECT(']', BRONZECORE_U_HORN),
      BRONZECORE_R('w', BRONZECORE_U, BRONZECORE_U_HORN),
      BRONZECORE_DIRECT('w', BRONZECORE_U_HORN),
      BRONZECORE_DIRECT('{', BRONZECORE_DIRECT_UPPER_O_HORN),
      BRONZECORE_DIRECT('}', BRONZECORE_DIRECT_UPPER_U_HORN)};
  static const BronzeCoreKeymap map = ARRAY_MAP(rules);
  BronzeCore s = {0};
  BronzeCore previous;
  BronzeCoreU8 undo[64];
  BronzeCoreUndoLog log;
  BronzeCoreSegmentState segment = {0};
  BronzeCoreConfig same_action =
      BRONZECORE_CFG(BRONZECORE_SAME_ACTION, BRONZECORE_UNDO_SHIFT);
  BronzeCoreRule decoded[sizeof rules / sizeof rules[0]];
  BronzeCoreU8 profile[64];
  BronzeCoreProfileResult serialized;
  char text[BRONZECORE_OUTPUT_CAPACITY];
  expect(&map, "[", "ơ", 0);
  expect(&map, "m[", "mơ", 0);
  expect(&map, "m[[", "m[", 0);
  expect(&map, "]]", "]", 0);
  expect(&map, "{", "Ơ", 0);
  expect(&map, "}", "Ư", 0);
  expect(&map, "W", "Ư", 0);
  expect(&map, "w", "ư", 0);
  expect(&map, "ww", "w", 0);
  expect(&map, "uw", "ư", 0);
  expect(&map, "uww", "uw", 0);
  expect(&map, "tw", "tw", 0);
  expect(&map, "w.", "ư", 1);
  CHECK(bronzecore_key(&s, &map, 0, '['));
  CHECK(bronzecore_key(&s, &map, 0, '['));
  CHECK(bronzecore_key(&s, &map, 0, 8));
  bc_tool_commit(&s, 0, text, 0);
  CHECK(!strcmp(text, "ơ"));
  CHECK(bronzecore_raw(&s, text) == 1 && !strcmp(text, "["));
  CHECK(bronzecore_segment_keys(&map, 0, "m[", 2, NULL, text,
                               sizeof text).status == BRONZECORE_SEGMENT_OK);
  CHECK(!strcmp(text, "mơ"));
  CHECK(bronzecore_segment_key(&segment, &map, 0, '[') ==
        BRONZECORE_SEGMENT_BUFFERED);
  CHECK(bronzecore_segment_key(&segment, &map, 0, '[') ==
        BRONZECORE_SEGMENT_BUFFERED);
  CHECK(bronzecore_segment_flush(&segment, &map, 0, NULL, text,
                                sizeof text).status == BRONZECORE_SEGMENT_OK);
  CHECK(!strcmp(text, "["));
  memset(&s, 0, sizeof s);
  previous = s;
  log.bytes = undo;
  log.capacity = sizeof undo;
  log.used = 0;
  CHECK(bronzecore_key_log(&s, &map, 0, '[', &log));
  CHECK(bronzecore_rollback_log(&s, &log));
  CHECK(!memcmp(&s, &previous, sizeof s));
  CHECK(bronzecore_key(&s, &map, same_action, 'w'));
  CHECK(bronzecore_key(&s, &map, same_action, ']'));
  bc_tool_commit(&s, same_action, text, 0);
  CHECK(!strcmp(text, "]"));
  serialized = bronzecore_profile_serialize(0, &map, profile, sizeof profile);
  CHECK(serialized.status == BRONZECORE_PROFILE_OK);
  CHECK(bronzecore_profile_deserialize(profile, serialized.bytes, NULL,
                                       decoded, map.count).status ==
        BRONZECORE_PROFILE_OK);
  CHECK(!memcmp(rules, decoded, sizeof rules));
}

int main(void) {
  BronzeCoreKeymap defaults[3];
  BronzeCoreRule merged[64] = {0}, conflicts[8] = {0};
  BronzeCoreMergeResult r;
  static const BronzeCoreRule a[] = {
      BRONZECORE_T('#', 1), BRONZECORE_T('#', 1),
      BRONZECORE_R('#', BRONZECORE_E, BRONZECORE_E_CIRC),
      BRONZECORE_R('#', BRONZECORE_A, BRONZECORE_A_CIRC),
      BRONZECORE_R('#', BRONZECORE_O, BRONZECORE_O_CIRC)};
  static const BronzeCoreRule b[] = {
      BRONZECORE_T('#', 2), BRONZECORE_R('#', BRONZECORE_A, BRONZECORE_A_BREVE),
      BRONZECORE_T('!', 4)};
  BronzeCoreRule bs[3];
  BronzeCoreKeymap maps[3], hybrid, clean;
  static const BronzeCoreKeymap unsorted = ARRAY_MAP(b);
  static const BronzeCoreKeymap bad_pointer = {NULL, 1};
  static const BronzeCoreRule malformed = BRONZECORE_T('!', 6);
  static const BronzeCoreKeymap bad_rule = {&malformed, 1};

  direct_rules();
  expect(&BRONZECORE_TELEX, "duongdwf", "đường", 0);
  expect(&BRONZECORE_TELEX, "chaof.", "chào", 1);
  expect(&BRONZECORE_TELEX, "aasz", "â", 0);
  expect(&BRONZECORE_VNI, "d9uong72", "đường", 0);
  expect(&BRONZECORE_VNI, "a610", "â", 0);
  expect(&BRONZECORE_VIQR, "dduong+`", "đường", 0);
  expect(&BRONZECORE_VIQR, "a^'0", "â", 0);
  expect(&BRONZECORE_VIQR, "a.", "ạ", 0);
  expect(&BRONZECORE_VIQR, "a?", "ả", 0);

  defaults[0] = BRONZECORE_VIQR;
  defaults[1] = BRONZECORE_TELEX;
  defaults[2] = BRONZECORE_VNI;
  r = bronzecore_merge_rules(defaults, 3, NULL, 0, NULL, 0);
  CHECK(r.status == BRONZECORE_MERGE_NO_SPACE);
  CHECK(r.conflict_count == 0);
  CHECK(r.merged_count == BRONZECORE_TELEX.count + BRONZECORE_VNI.count +
                              BRONZECORE_VIQR.count - 2); /* 0, dd */
  r = bronzecore_merge_rules(defaults, 3, merged, 64, NULL, 0);
  CHECK(r.status == BRONZECORE_MERGE_OK && r.conflict_count == 0);
  hybrid.rules = merged;
  hybrid.count = r.merged_count;
  expect(&hybrid, "duongd7`", "đường", 0);
  expect(&hybrid, "a^1z", "â", 0);
  expect(&hybrid, "aw'", "ắ", 0);

  /* Sort explicitly because '!' precedes '#'. */
  bs[0] = b[2];
  bs[1] = b[0];
  bs[2] = b[1];
  maps[0].rules = a;
  maps[0].count = sizeof a / sizeof a[0];
  maps[1].rules = bs;
  maps[1].count = sizeof bs / sizeof bs[0];
  maps[2] = maps[0];
  merged[0] = conflicts[0] = 0xeeee;
  r = bronzecore_merge_rules(maps, 3, merged, 64, conflicts, 3);
  CHECK(r.status == BRONZECORE_MERGE_NO_SPACE && r.merged_count == 3 &&
        r.conflict_count == 4);
  CHECK(merged[0] == 0xeeee && conflicts[0] == 0xeeee);
  r = bronzecore_merge_rules(maps, 3, merged, 3, conflicts, 4);
  CHECK(r.status == BRONZECORE_MERGE_OK && r.merged_count == 3 &&
        r.conflict_count == 4);
  CHECK(merged[0] == b[2] && merged[1] == a[2] && merged[2] == a[4]);
  CHECK(conflicts[0] == a[0] && conflicts[1] == b[0] && conflicts[2] == b[1] &&
        conflicts[3] == a[3]);
  clean.rules = merged;
  clean.count = r.merged_count;
  expect(&clean, "e#", "ê", 0);
  expect(&clean, "a#", "a", 1);

  CHECK(bronzecore_merge_rules(&unsorted, 1, NULL, 0, NULL, 0).status ==
        BRONZECORE_MERGE_INVALID);
  CHECK(bronzecore_merge_rules(&bad_pointer, 1, NULL, 0, NULL, 0).status ==
        BRONZECORE_MERGE_INVALID);
  CHECK(bronzecore_merge_rules(&bad_rule, 1, NULL, 0, NULL, 0).status ==
        BRONZECORE_MERGE_INVALID);
  CHECK(bronzecore_merge_rules(NULL, 0, NULL, 0, NULL, 0).status ==
        BRONZECORE_MERGE_OK);
  return 0;
}
