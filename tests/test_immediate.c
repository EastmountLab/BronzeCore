/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "../tools/utf8-buffer.h"
#define main example_main
#include "example.c"
#undef main
static void expect_word(const BronzeCoreKeymap* keys,
                        BronzeCoreConfig cfg,
                        const char* input,
                        const char* expected) {
  BronzeCore state = {0};
  const char* keys_typed = input;
  char out[BRONZECORE_OUTPUT_CAPACITY];
  while (*input)
    assert(bronzecore_key(&state, keys, cfg, *input++));
  bc_tool_render(&state, cfg, out, 0);
  if (strcmp(out, expected))
    fprintf(stderr, "%s: expected %s, got %s\n", keys_typed, expected, out);
  assert(!strcmp(out, expected));
  bc_tool_commit(&state, cfg, out, 0);
  if (strcmp(out, expected))
    fprintf(stderr, "%s: expected %s, got %s\n", keys_typed, expected, out);
  assert(!strcmp(out, expected));
}

static void expect_prefix(const BronzeCoreKeymap* keys,
                          BronzeCoreConfig cfg,
                          const char* input,
                          const char* continuation,
                          const char* prefix,
                          const char* word) {
  BronzeCore state = {0};
  BronzeCoreKeyIndex index;
  char out[BRONZECORE_OUTPUT_CAPACITY];
  const char* p = input;
  assert(bronzecore_index(&index, keys));
  while (*p)
    assert(bronzecore_key_indexed(&state, &index, cfg, *p++));
  bc_tool_render(&state, cfg, out, 0);
  if (strcmp(out, prefix))
    fprintf(stderr, "%s: expected prefix %s, got %s\n", input, prefix, out);
  assert(!strcmp(out, prefix));
  assert(!bronzecore_valid(&state, cfg));
  bc_tool_commit(&state, cfg, out, 0);
  assert(!strcmp(out, input));
  while (*continuation)
    assert(bronzecore_key_indexed(&state, &index, cfg, *continuation++));
  bc_tool_commit(&state, cfg, out, 0);
  assert(!strcmp(out, word));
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
  expect_word(&BRONZECORE_TELEX, c, "aa", "â");
  expect_word(&BRONZECORE_TELEX, c, "aw", "ă");
  expect_word(&BRONZECORE_TELEX, c, "AAJ", "Ậ");
  expect_word(&BRONZECORE_TELEX, c, "ee", "ê");
  expect_word(&BRONZECORE_TELEX, c, "oo", "ô");
  expect_word(&BRONZECORE_TELEX, c, "ow", "ơ");
  expect_word(&BRONZECORE_TELEX, c, "uw", "ư");
  expect_word(&BRONZECORE_VNI, c, "a8", "ă");
  expect_word(&BRONZECORE_VNI, c, "a6", "â");
  expect_word(&BRONZECORE_VIQR, c, "a(", "ă");
  expect_word(&BRONZECORE_VIQR, c, "a^", "â");
  expect_prefix(&BRONZECORE_VNI, c, "da69", "u", "đâ", "đâu");
  expect_prefix(&BRONZECORE_VNI, c, "da96", "u", "đâ", "đâu");
  expect_prefix(&BRONZECORE_TELEX, c, "ddaa", "u", "đâ", "đâu");
  expect_prefix(&BRONZECORE_TELEX, c, "taw", "ng", "tă", "tăng");
  expect_prefix(&BRONZECORE_TELEX, c, "tiee", "ngs", "tiê", "tiếng");
  expect_prefix(&BRONZECORE_TELEX, c, "cuoo", "ns", "cuô", "cuốn");
  expect_prefix(&BRONZECORE_TELEX, c, "tuow", "ng", "tươ", "tương");
  expect_prefix(&BRONZECORE_TELEX, c, "quoo", "cs", "quô", "quốc");
  expect_prefix(&BRONZECORE_TELEX, c, "hiees", "u", "hiế", "hiếu");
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
