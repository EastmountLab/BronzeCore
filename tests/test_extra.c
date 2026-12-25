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
static void eq(BronzeCore* s, const char* w) {
  char o[161];
  bc_tool_render(s, 0, o, 0);
  assert(!strcmp(o, w));
}
static void keys(BronzeCore* s, const char* k) {
  while (*k)
    assert(bronzecore_key(s, &map, 0, (unsigned char)*k++));
}
int main(void) {
  BronzeCore s = {0}, empty = {0};
  keys(&s, "aaa");
  eq(&s, "aa");
  s = empty;
  keys(&s, "ddd");
  eq(&s, "dd");
  s = empty;
  keys(&s, "a11");
  eq(&s, "a1");
  s = empty;
  keys(&s, "a66");
  eq(&s, "a6");
  s = empty;
  keys(&s, "a");
  assert(bronzecore_key(&s, &map, 0, BRONZECORE_ESCAPE('s')));
  eq(&s, "as");
  keys(&s, "\b");
  eq(&s, "a");
  assert(bronzecore_import(&s, 0, "đường"));
  eq(&s, "đường");
  keys(&s, "s");
  eq(&s, "đướng");
  keys(&s, "\b");
  eq(&s, "đường");
  assert(!bronzecore_import(&s, 0, "\xc0\x80"));
  eq(&s, "đường");
  printf("extra tests passed; state=%lu\n", (unsigned long)sizeof s);
  return 0;
}
