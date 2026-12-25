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
static void check(BronzeCoreConfig cfg, const char* k, const char* w) {
  BronzeCore s = {0};
  char o[161];
  while (*k)
    assert(bronzecore_key(&s, &map, cfg, (unsigned char)*k++));
  bc_tool_render(&s, cfg, o, 0);
  assert(!strcmp(o, w));
}
int main(void) {
  unsigned unit;
  check(0, "hoaf", "hòa");
  check(BRONZECORE_CFG(BRONZECORE_MODERN, BRONZECORE_STYLE_SHIFT), "hoaf",
        "hoà");
  check(0, "khoer", "khỏe");
  check(BRONZECORE_CFG(BRONZECORE_MODERN, BRONZECORE_STYLE_SHIFT), "khoer",
        "khoẻ");
  check(0, "xuys", "xúy");
  check(BRONZECORE_CFG(BRONZECORE_MODERN, BRONZECORE_STYLE_SHIFT), "xuys",
        "xuý");
  check(0, "ass", "as");
  check(BRONZECORE_CFG(BRONZECORE_UNDO_OFF, BRONZECORE_UNDO_SHIFT), "ass", "á");
  check(BRONZECORE_CFG(BRONZECORE_SAME_ACTION, BRONZECORE_UNDO_SHIFT), "as1",
        "a1");
  check(0, "as1", "á");
  check(0, "tieengs\b", "tiêng");
  check(BRONZECORE_CFG(BRONZECORE_GRAPHEME, BRONZECORE_BACKSPACE_SHIFT),
        "tieengs\b", "tiến");
  check(
      BRONZECORE_CFG(BRONZECORE_PENDING_AFTER_ONSET, BRONZECORE_PENDING_SHIFT),
      "d2u", "dù");
  for (unit = 0; unit < 3; unit++) {
    BronzeCore s = {0};
    char o[161];
    BronzeCoreConfig cfg = BRONZECORE_CFG(unit, BRONZECORE_DELTA_SHIFT);
    BronzeCoreEdit e;
    assert(bronzecore_import(&s, cfg, "á"));
    e = bronzecore_edit(&s, &map, cfg, 'f', o, 1);
    assert(e.delete_chars == (unit == BRONZECORE_DELTA_GRAPHEME ? 1
                              : unit == BRONZECORE_BYTE         ? 2
                                                                : 1));
    assert(!strcmp(
        o, unit == BRONZECORE_DELTA_GRAPHEME ? "a\xcc\x80" : "\xcc\x80"));
  }
  assert(bronzecore_config_valid(
      BRONZECORE_CFG(BRONZECORE_IMMEDIATE, BRONZECORE_RESTORE_SHIFT)));
  assert(sizeof(BronzeCoreConfig) == 2);
  puts("config tests passed");
  return 0;
}
