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
int main(void) {
  BronzeCore s = {0}, old;
  char o[161];
  BronzeCoreEdit e = bronzecore_edit(&s, &map, 0, 'a', o, 0);
  assert(!e.delete_chars && !strcmp(o, "a"));
  e = bronzecore_edit(&s, &map, 0, 's', o, 0);
  assert(e.delete_chars == 1 && !strcmp(o, "á"));
  e = bronzecore_edit(&s, &map, 0, 'f', o, 0);
  assert(e.delete_chars == 1 && !strcmp(o, "à"));
  old = s;
  e = bronzecore_edit(&s, &map, 0, ' ', o, 0);
  assert(e.boundary && !memcmp(&old, &s, sizeof s));
  assert(bronzecore_import(&s, 0, "tiếng"));
  assert(bronzecore_delete_output(&s, 0));
  bc_tool_render(&s, 0, o, 0);
  assert(!strcmp(o, "tiến"));
  puts("5 edit assertions passed");
  return 0;
}
