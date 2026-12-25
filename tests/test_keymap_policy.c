/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../tools/utf8-buffer.h"
#include "example_map.h"

#define MAP(name)                        \
  static const BronzeCoreKeymap name = { \
      name##_rules, sizeof name##_rules / sizeof *name##_rules}
static const BronzeCoreRule telex_rules[] = {
    BRONZECORE_R('a', BRONZECORE_A, BRONZECORE_A_CIRC),
    BRONZECORE_T('f', 2),
    BRONZECORE_T('s', 1),
    BRONZECORE_T('z', 0),
};
static const BronzeCoreRule vni_rules[] = {
    BRONZECORE_T('0', 0),
    BRONZECORE_T('1', 1),
    BRONZECORE_R('6', BRONZECORE_A, BRONZECORE_A_CIRC),
};
static const BronzeCoreRule viqr_rules[] = {
    BRONZECORE_T('\'', 1),
    BRONZECORE_T('0', 0),
    BRONZECORE_R('^', BRONZECORE_A, BRONZECORE_A_CIRC),
};
static const BronzeCoreRule shape_first_rules[] = {
    BRONZECORE_R('#', BRONZECORE_A, BRONZECORE_A_CIRC),
    BRONZECORE_T('#', 1),
};
static const BronzeCoreRule tone_first_rules[] = {
    BRONZECORE_T('#', 1),
    BRONZECORE_R('#', BRONZECORE_A, BRONZECORE_A_CIRC),
};
MAP(telex);
MAP(vni);
MAP(viqr);
MAP(shape_first);
MAP(tone_first);
#undef MAP

static void expect(const BronzeCoreKeymap* m,
                   const char* keys,
                   const char* expected,
                   int boundary) {
  BronzeCoreKeyIndex index;
  BronzeCore linear = {0}, indexed = {0};
  char out[BRONZECORE_OUTPUT_CAPACITY];
  const char* p;
  assert(bronzecore_index(&index, m));
  for (p = keys; *p; ++p) {
    unsigned k = (unsigned char)*p;
    const int consumed = !boundary || p[1] != 0;
    assert(bronzecore_key(&linear, m, 0, k) == consumed);
    assert(bronzecore_key_indexed(&indexed, &index, 0, k) == consumed);
    assert(memcmp(&linear, &indexed, sizeof linear) == 0);
  }
  assert(bc_tool_commit(&indexed, 0, out, 0) == strlen(expected));
  if (strcmp(out, expected))
    fprintf(stderr, "%s: got %s, expected %s\n", keys, out, expected);
  assert(strcmp(out, expected) == 0);
}

int main(void) {
  expect(&map, "hocjs", "hóc", 0);
  expect(&map, "chaof.", "chạo", 0);
  expect(&telex, "chaof.", "chào", 1);
  expect(&telex, "aasz", "â", 0);
  expect(&vni, "a610", "â", 0);
  expect(&viqr, "a^'0", "â", 0);
  expect(&shape_first, "a#", "â", 0);
  expect(&tone_first, "a#", "á", 0);
  return 0;
}
