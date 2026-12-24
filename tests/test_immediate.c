/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "../tools/utf8-buffer.h"
#define main example_main
#include "example.c"
#undef main
static void expect_word(const BronzeCoreKeymap* keys,
                        BronzeCoreConfig cfg,
                        const char* input,
                        const char* expected) {
  BronzeCore state = {0};
  char out[BRONZECORE_OUTPUT_CAPACITY];
  while (*input)
    assert(bronzecore_key(&state, keys, cfg, *input++));
  bc_tool_render(&state, cfg, out, 0);
  assert(!strcmp(out, expected));
  bc_tool_commit(&state, cfg, out, 0);
  assert(!strcmp(out, expected));
}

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
  expect_word(&BRONZECORE_TELEX, c, "dd", "đ");
  expect_word(&BRONZECORE_TELEX, c, "DD", "Đ");
  expect_word(&BRONZECORE_VNI, c, "d9", "đ");
  expect_word(&BRONZECORE_TELEX, c, "class", "class");
  expect_word(&BRONZECORE_TELEX, c, "password", "password");
  expect_word(&BRONZECORE_TELEX, c, "press", "press");
  expect_word(&BRONZECORE_TELEX, c, "access", "access");
  expect_word(&BRONZECORE_TELEX, c, "assistant", "assistant");
  expect_word(&BRONZECORE_TELEX, c, "coffee", "coffee");
  expect_word(&BRONZECORE_TELEX, c, "ass", "as");
  expect_word(&BRONZECORE_TELEX, c, "aaa", "aa");
  expect_word(&BRONZECORE_TELEX, c, "ddawngj", "đặng");
  puts("immediate restoration passed");
  return 0;
}
