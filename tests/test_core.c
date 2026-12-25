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
static void check(const char* keys,
                  const char* want,
                  int commit,
                  unsigned flags) {
  BronzeCore s = {0};
  char out[161];
  for (; *keys; keys++)
    assert(bronzecore_key(&s, &map, flags, (unsigned char)*keys));
  if (commit)
    bc_tool_commit(&s, flags, out, 0);
  else
    bc_tool_render(&s, flags, out, 0);
  assert(!strcmp(out, want));
}
int main(void) {
  check("duongdwf", "đường", 0, 0);
  check("ass", "as", 0, 0);
  check("tieengs\b", "tiêng", 0, 0);
  check("hello", "hello", 1,
        (BRONZECORE_CFG(BRONZECORE_ON_COMMIT, BRONZECORE_RESTORE_SHIFT) |
         BRONZECORE_CFG(BRONZECORE_STRICT, BRONZECORE_SPELL_SHIFT)));
  check("hoaf", "hòa", 0,
        BRONZECORE_CFG(BRONZECORE_TRADITIONAL, BRONZECORE_STYLE_SHIFT));
  check("duong972", "đường", 1,
        (BRONZECORE_CFG(BRONZECORE_ON_COMMIT, BRONZECORE_RESTORE_SHIFT) |
         BRONZECORE_CFG(BRONZECORE_STRICT, BRONZECORE_SPELL_SHIFT)));
  puts("6 core assertions passed");
  return 0;
}
