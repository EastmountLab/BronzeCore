/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bronzecore.h"

#define CHECK(x)                                                         \
  do {                                                                   \
    if (!(x)) {                                                          \
      fprintf(stderr, "%s:%d: %s failed\n", __FILE__, __LINE__, #x);      \
      exit(1);                                                           \
    }                                                                    \
  } while (0)

#define ARRAY_MAP(r) {r, sizeof(r) / sizeof((r)[0])}

static void expect(const BronzeCoreKeymap* map,
                   const char* keys,
                   const char* text,
                   int boundary) {
  BronzeCore linear = {0}, indexed = {0};
  BronzeCoreKeyIndex index;
  CHECK(bronzecore_index(&index, map));
  for (const char* p = keys; *p; ++p) {
    int consumed = !boundary || p[1] != 0;
    CHECK(bronzecore_key(&linear, map, 0, (unsigned char)*p) == consumed);
    CHECK(bronzecore_key_indexed(&indexed, &index, 0, (unsigned char)*p) ==
          consumed);
    CHECK(memcmp(&linear, &indexed, sizeof linear) == 0);
  }
  char actual[BRONZECORE_OUTPUT_CAPACITY];
  bronzecore_commit(&indexed, 0, actual, 0);
  if (strcmp(actual, text)) {
    fprintf(stderr, "%s: got '%s', expected '%s'\n", keys, actual, text);
    exit(1);
  }
}

int main(void) {
  expect(&BRONZECORE_TELEX, "duongdwf", "đường", 0);
  expect(&BRONZECORE_TELEX, "chaof.", "chào", 1);
  expect(&BRONZECORE_TELEX, "aasz", "â", 0);
  expect(&BRONZECORE_VNI, "d9uong72", "đường", 0);
  expect(&BRONZECORE_VNI, "a610", "â", 0);
  expect(&BRONZECORE_VIQR, "dduong+`", "đường", 0);
  expect(&BRONZECORE_VIQR, "a^'0", "â", 0);
  expect(&BRONZECORE_VIQR, "a.", "ạ", 0);
  expect(&BRONZECORE_VIQR, "a?", "ả", 0);

  const BronzeCoreKeymap defaults[] = {
      BRONZECORE_VIQR, BRONZECORE_TELEX, BRONZECORE_VNI};
  BronzeCoreRule merged[64] = {0}, conflicts[8] = {0};
  BronzeCoreMergeResult r =
      bronzecore_merge_rules(defaults, 3, NULL, 0, NULL, 0);
  CHECK(r.status == BRONZECORE_MERGE_NO_SPACE);
  CHECK(r.conflict_count == 0);
  CHECK(r.merged_count == BRONZECORE_TELEX.count + BRONZECORE_VNI.count +
                              BRONZECORE_VIQR.count - 2); /* 0, dd */
  r = bronzecore_merge_rules(defaults, 3, merged, 64, NULL, 0);
  CHECK(r.status == BRONZECORE_MERGE_OK && r.conflict_count == 0);
  const BronzeCoreKeymap hybrid = {merged, r.merged_count};
  expect(&hybrid, "duongd7`", "đường", 0);
  expect(&hybrid, "a^1z", "â", 0);
  expect(&hybrid, "aw'", "ắ", 0);

  static const BronzeCoreRule a[] = {
      BRONZECORE_T('#', 1), BRONZECORE_T('#', 1),
      BRONZECORE_R('#', BRONZECORE_E, BRONZECORE_E_CIRC),
      BRONZECORE_R('#', BRONZECORE_A, BRONZECORE_A_CIRC),
      BRONZECORE_R('#', BRONZECORE_O, BRONZECORE_O_CIRC)};
  static const BronzeCoreRule b[] = {
      BRONZECORE_T('#', 2),
      BRONZECORE_R('#', BRONZECORE_A, BRONZECORE_A_BREVE),
      BRONZECORE_T('!', 4)};
  /* Sort explicitly because '!' precedes '#'. */
  const BronzeCoreRule bs[] = {b[2], b[0], b[1]};
  const BronzeCoreKeymap maps[] = {ARRAY_MAP(a), ARRAY_MAP(bs), ARRAY_MAP(a)};
  merged[0] = conflicts[0] = 0xeeee;
  r = bronzecore_merge_rules(maps, 3, merged, 64, conflicts, 3);
  CHECK(r.status == BRONZECORE_MERGE_NO_SPACE &&
        r.merged_count == 3 && r.conflict_count == 4);
  CHECK(merged[0] == 0xeeee && conflicts[0] == 0xeeee);
  r = bronzecore_merge_rules(maps, 3, merged, 3, conflicts, 4);
  CHECK(r.status == BRONZECORE_MERGE_OK &&
        r.merged_count == 3 && r.conflict_count == 4);
  CHECK(merged[0] == b[2] && merged[1] == a[2] && merged[2] == a[4]);
  CHECK(conflicts[0] == a[0] && conflicts[1] == b[0] &&
        conflicts[2] == b[1] && conflicts[3] == a[3]);
  const BronzeCoreKeymap clean = {merged, r.merged_count};
  expect(&clean, "e#", "ê", 0);
  expect(&clean, "a#", "a", 1);

  const BronzeCoreKeymap unsorted = ARRAY_MAP(b);
  const BronzeCoreKeymap bad_pointer = {NULL, 1};
  const BronzeCoreRule malformed = BRONZECORE_T('!', 6);
  const BronzeCoreKeymap bad_rule = {&malformed, 1};
  CHECK(bronzecore_merge_rules(&unsorted, 1, NULL, 0, NULL, 0).status ==
        BRONZECORE_MERGE_INVALID);
  CHECK(bronzecore_merge_rules(&bad_pointer, 1, NULL, 0, NULL, 0).status ==
        BRONZECORE_MERGE_INVALID);
  CHECK(bronzecore_merge_rules(&bad_rule, 1, NULL, 0, NULL, 0).status ==
        BRONZECORE_MERGE_INVALID);
  CHECK(bronzecore_merge_rules(NULL, 0, NULL, 0, NULL, 0).status ==
        BRONZECORE_MERGE_OK);
}
