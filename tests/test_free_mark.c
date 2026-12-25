/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../tools/utf8-buffer.h"
#include "bronzecore.h"

#define CHECK(x)                                                     \
  do {                                                               \
    if (!(x)) {                                                      \
      fprintf(stderr, "%s:%d: %s failed\n", __FILE__, __LINE__, #x); \
      exit(1);                                                       \
    }                                                                \
  } while (0)

static void expect(BronzeCoreConfig cfg,
                   const char* keys,
                   const char* rendered,
                   const char* committed,
                   int nfd,
                   int valid) {
  char out[BRONZECORE_OUTPUT_CAPACITY];
  const char* p;
  BronzeCore linear = {0}, indexed = {0};
  BronzeCoreKeyIndex index;
  CHECK(bronzecore_index(&index, &BRONZECORE_TELEX));
  for (p = keys; *p; ++p) {
    unsigned key = (unsigned char)*p;
    CHECK(bronzecore_key(&linear, &BRONZECORE_TELEX, cfg, key));
    CHECK(bronzecore_key_indexed(&indexed, &index, cfg, key));
    CHECK(memcmp(&linear, &indexed, sizeof linear) == 0);
  }
  CHECK(bc_tool_render(&indexed, cfg, out, nfd) == strlen(rendered));
  CHECK(strcmp(out, rendered) == 0);
  CHECK(bc_tool_commit(&indexed, cfg, out, nfd) == strlen(committed));
  CHECK(strcmp(out, committed) == 0);
  if (bronzecore_valid(&indexed, cfg) != valid)
    fprintf(stderr, "unexpected strict validity for %s: %d\n", keys, !valid);
  CHECK(bronzecore_valid(&indexed, cfg) == valid);
}

int main(void) {
  const BronzeCoreConfig strict =
      BRONZECORE_CFG(BRONZECORE_STRICT, BRONZECORE_SPELL_SHIFT);
  const BronzeCoreConfig free_mark =
      BRONZECORE_CFG(BRONZECORE_MARK_FREE, BRONZECORE_MARK_SHIFT);
  const BronzeCoreConfig restore =
      BRONZECORE_CFG(BRONZECORE_ON_COMMIT, BRONZECORE_RESTORE_SHIFT);

  CHECK(bronzecore_config_valid(free_mark | strict | restore));
  CHECK(bronzecore_config_valid(free_mark | 0x8000u));
  CHECK(!bronzecore_config_valid(free_mark |
                                 BRONZECORE_CFG(3, BRONZECORE_RESTORE_SHIFT)));

  expect(strict, "iaa", "iaa", "iaa", 0, 0);
  expect(strict | free_mark, "iaa", "iâ", "iâ", 0, 0);
  expect(strict | free_mark, "iaas", "iấ", "iấ", 0, 0);
  expect(strict | free_mark, "iaas", "ia\xcc\x82\xcc\x81", "ia\xcc\x82\xcc\x81",
         1, 0);
  expect(strict | free_mark | restore, "iaa", "iâ", "iaa", 0, 0);
  expect(strict | free_mark | restore, "hoaf", "hòa", "hòa", 0, 1);
  expect(strict, "oaw", "oă", "oă", 0, 0);
  expect(strict | free_mark, "oaw", "ơa", "ơa", 0, 0);
  expect(strict | free_mark, "iaaa", "iaa", "iaa", 0, 0);
  expect(strict | free_mark, "iaa\b", "ia", "ia", 0, 1);
  expect(strict | free_mark, "z", "z", "z", 0, 0);
  expect(
      strict | free_mark |
          BRONZECORE_CFG(BRONZECORE_PENDING_ANYWHERE, BRONZECORE_PENDING_SHIFT),
      "sa", "á", "á", 0, 1);
  return 0;
}
