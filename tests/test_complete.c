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
static void eq(BronzeCore* s, BronzeCoreConfig c, const char* w) {
  char o[161];
  bc_tool_render(s, c, o, 0);
  assert(!strcmp(o, w));
}
int main(void) {
  BronzeCore s = {0}, empty = {0}, slots[4];
  BronzeCoreHistory h = {0};
  const char* k = "Windows";
  BronzeCoreConfig c =
      BRONZECORE_CFG(BRONZECORE_PENDING_AFTER_ONSET, BRONZECORE_PENDING_SHIFT) |
      BRONZECORE_CFG(BRONZECORE_GLIDE_PENDING, BRONZECORE_GLIDE_SHIFT);
  h.items = slots;
  h.capacity = 4;
  assert(bronzecore_key(&s, &map, c, 'q'));
  assert(bronzecore_key(&s, &map, c, 'u'));
  assert(bronzecore_key(&s, &map, c, 's'));
  eq(&s, c, "qus");
  assert(bronzecore_key(&s, &map, c, 'a'));
  eq(&s, c, "quá");
  bronzecore_restore(&s, 1);
  eq(&s, c, "qusa");
  assert(bronzecore_key(&s, &map, c, 8));
  eq(&s, c, "qus");
  bronzecore_restore(&s, 0);
  eq(&s, c, "qus");
  s = empty;
  assert(bronzecore_key_history(&s, &map, 0, 'a', &h));
  assert(bronzecore_key_history(&s, &map, 0, 's', &h));
  eq(&s, 0, "á");
  assert(bronzecore_rollback(&s, &h));
  eq(&s, 0, "a");
  assert(bronzecore_import_suffix(
             &s, BRONZECORE_CFG(BRONZECORE_STRICT, BRONZECORE_SPELL_SHIFT),
             "hello đường") == 6);
  eq(&s, 0, "đường");
  s = empty;
  c = BRONZECORE_CFG(BRONZECORE_STRICT, BRONZECORE_SPELL_SHIFT) |
      BRONZECORE_CFG(BRONZECORE_IMMEDIATE, BRONZECORE_RESTORE_SHIFT) |
      BRONZECORE_CFG(BRONZECORE_GRAPHEME, BRONZECORE_BACKSPACE_SHIFT);
  while (*k)
    assert(bronzecore_key(&s, &map, c, *k++));
  eq(&s, c, "Windows");
  assert(bronzecore_key(&s, &map, c, 8));
  eq(&s, c, "Window");
  puts("new feature tests passed");
  return 0;
}
