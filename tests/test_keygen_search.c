/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include <stdio.h>
#include <string.h>
#include "../tools/utf8-buffer.h"
#include "keygen_search.h"

static int witness(const BronzeCoreKeymap* map,
                   BronzeCoreConfig cfg,
                   const char* input,
                   const char* expected) {
  BronzeCore s = {0};
  char keys[BRONZE_KEYGEN_CAPACITY], rendered[BRONZECORE_OUTPUT_CAPACITY];
  const char* p;
  if (bronze_keygen(map, cfg, input, keys) != BRONZE_KEYGEN_FOUND) {
    fprintf(stderr, "no witness for '%s'\n", input);
    return 0;
  }
  for (p = keys; *p; ++p)
    if (!bronzecore_key(&s, map, cfg, (unsigned char)*p))
      return 0;
  bc_tool_commit(&s, cfg, rendered, 0);
  if (strcmp(rendered, expected)) {
    fprintf(stderr, "'%s': '%s' produced '%s', expected '%s'\n", input, keys,
            rendered, expected);
    return 0;
  }
  return 1;
}

int main(void) {
  static const BronzeCoreRule rules[] = {
      BRONZECORE_R('!', BRONZECORE_E, BRONZECORE_A_CIRC), BRONZECORE_T('?', 1)};
  static const BronzeCoreKeymap custom = {rules,
                                          sizeof rules / sizeof rules[0]};
  static const BronzeCoreKeymap empty = {NULL, 0};
  char keys[BRONZE_KEYGEN_CAPACITY];
  BronzeCoreConfig modern =
      BRONZECORE_CFG(BRONZECORE_MODERN, BRONZECORE_STYLE_SHIFT);
  if (!witness(&custom, 0, "ấ", "ấ") ||
      bronze_keygen(&custom, 0, "ấ", keys) != BRONZE_KEYGEN_FOUND ||
      strcmp(keys, "e!?") || !witness(&BRONZECORE_TELEX, 0, "ĐƯỜNG", "ĐƯỜNG") ||
      !witness(&BRONZECORE_TELEX, 0,
               "hu\xcc\x9b\xcc\x80"
               "m",
               "hừm") ||
      !witness(&BRONZECORE_TELEX, modern, "thuỷ", "thuỷ") ||
      bronze_keygen(&BRONZECORE_TELEX, 0, "thuỷ", keys) != BRONZE_KEYGEN_NONE ||
      bronze_keygen(&empty, 0, "đ", keys) != BRONZE_KEYGEN_NONE ||
      bronze_keygen(&custom, 0, "a b", keys) != BRONZE_KEYGEN_INVALID)
    return 1;
  return 0;
}
