/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "../tools/utf8-buffer.h"
#define main example_main
#include "example.c"
#undef main
int main(void) {
  BronzeCoreConfig c =
      BRONZECORE_CFG(BRONZECORE_STRICT, BRONZECORE_SPELL_SHIFT) |
      BRONZECORE_CFG(BRONZECORE_IMMEDIATE, BRONZECORE_RESTORE_SHIFT);
  BronzeCore s = {0}, empty = {0};
  BronzeCoreEdit e;
  char o[161];
  const char* k = "Windows";
  while (*k)
    assert(bronzecore_key(&s, &map, c, *k++));
  bc_tool_render(&s, c, o, 0);
  assert(!strcmp(o, "Windows"));
  assert(bronzecore_key(&s, &map, c, 8));
  bc_tool_render(&s, c, o, 0);
  assert(!strcmp(o, "Window"));
  s = empty;
  k = "bat";
  while (*k)
    assert(bronzecore_key(&s, &map, c, *k++));
  bc_tool_render(&s, c, o, 0);
  assert(!strcmp(o, "bat"));
  e = bronzecore_edit(&s, &map, c, 's', o, 0);
  assert(!e.boundary && e.delete_chars == 2 && !strcmp(o, "át"));
  puts("immediate restoration passed");
  return 0;
}
