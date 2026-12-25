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

#define STRICT_CFG BRONZECORE_CFG(BRONZECORE_STRICT, BRONZECORE_SPELL_SHIFT)

#include "fixtures.h"
static int well_formed(const char* word) {
  BronzeCore s = {0};
  return bronzecore_import(&s, STRICT_CFG, word) &&
         bronzecore_valid(&s, STRICT_CFG);
}
static void compose(const char* keys, const char* out, int complete) {
  BronzeCore s = {0};
  char tmp[161];
  for (; *keys; keys++)
    assert(bronzecore_key(&s, &map, 0, (unsigned char)*keys));
  bc_tool_render(&s, 0, tmp, 0);
  if (strcmp(tmp, out) != 0)
    fprintf(stderr, "expected %s, got %s\n", out, tmp);
  assert(strcmp(tmp, out) == 0);
  assert(bronzecore_valid(&s, STRICT_CFG) == complete);
}
int main(void) {
  BronzeCore s = {0};
  char decomposed[161];
  size_t i;
  for (i = 0; i < sizeof good / sizeof *good; i++) {
    if (!well_formed(good[i]))
      fprintf(stderr, "false reject: %s\n", good[i]);
    assert(well_formed(good[i]));
    assert(bronzecore_import(&s, STRICT_CFG, good[i]));
    bc_tool_render(&s, STRICT_CFG, decomposed, 1);
    assert(well_formed(decomposed));
  }
  for (i = 0; i < sizeof bad / sizeof *bad; i++) {
    if (well_formed(bad[i]))
      fprintf(stderr, "false accept: %s\n", bad[i]);
    assert(!well_formed(bad[i]));
  }
  compose("quoocs", "quốc", 1);
  compose("gieengs", "giếng", 1);
  compose("quaw", "quă", 0);
  compose("thuowr", "thuở", 1);
  compose("quuws", "quứ", 0);
  compose("tiee", "tiê", 0);
  printf(
      "%lu positive in NFC/NFD, %lu structural negatives, 6 incremental "
      "cases\n",
      (unsigned long)(sizeof good / sizeof *good),
      (unsigned long)(sizeof bad / sizeof *bad));
  return 0;
}
