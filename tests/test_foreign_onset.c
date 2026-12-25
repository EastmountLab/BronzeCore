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

#define CHECK(x)                                 \
  do {                                           \
    if (!(x)) {                                  \
      fprintf(stderr, "%d: %s\n", __LINE__, #x); \
      exit(1);                                   \
    }                                            \
  } while (0)

static void expect(const BronzeCoreKeymap* map,
                   BronzeCoreConfig cfg,
                   const char* keys,
                   const char* expected,
                   int valid) {
  BronzeCore a = {0}, b = {0};
  BronzeCoreKeyIndex index;
  const char* p;
  char out[BRONZECORE_OUTPUT_CAPACITY];
  CHECK(bronzecore_index(&index, map));
  for (p = keys; *p; ++p) {
    CHECK(bronzecore_key(&a, map, cfg, (unsigned char)*p));
    CHECK(bronzecore_key_indexed(&b, &index, cfg, (unsigned char)*p));
    CHECK(!memcmp(&a, &b, sizeof a));
  }
  CHECK(bronzecore_valid(&a, cfg) == valid);
  bc_tool_commit(&a, cfg, out, 0);
  if (strcmp(out, expected))
    fprintf(stderr, "%s: %s != %s\n", keys, out, expected);
  CHECK(!strcmp(out, expected));
}

int main(void) {
  const BronzeCoreConfig strict =
      BRONZECORE_CFG(BRONZECORE_STRICT, BRONZECORE_SPELL_SHIFT) |
      BRONZECORE_CFG(BRONZECORE_ON_COMMIT, BRONZECORE_RESTORE_SHIFT);
  const BronzeCoreConfig foreign =
      strict | BRONZECORE_CFG(BRONZECORE_FOREIGN_ONSET_ON,
                              BRONZECORE_FOREIGN_ONSET_SHIFT);
  BronzeCoreRule rules[64];
  BronzeCoreU8 bytes[137];
  BronzeCoreConfig decoded = 0;
  BronzeCoreProfileResult p;
  BronzeCoreU32 cfg, count = 0;

  CHECK(foreign == 0x8060u);
  CHECK(bronzecore_config_valid(foreign));
  for (cfg = 0; cfg < 65536UL; ++cfg)
    count += bronzecore_config_valid((BronzeCoreConfig)cfg);
  CHECK(count == 15552UL);
  expect(&BRONZECORE_TELEX, strict, "zuif", "zuif", 0);
  expect(&BRONZECORE_TELEX, foreign, "zuif", "zùi", 1);
  expect(&BRONZECORE_TELEX, foreign, "jaf", "jà", 1);
  expect(&BRONZECORE_TELEX, foreign, "WaF", "Wà", 1);
  expect(&BRONZECORE_TELEX, foreign, "feens", "fến", 1);
  expect(&BRONZECORE_TELEX, foreign, "fenes", "fến", 1);
  expect(&BRONZECORE_TELEX, foreign, "fuongwf", "fường", 1);
  expect(&BRONZECORE_TELEX,
         foreign | BRONZECORE_CFG(BRONZECORE_PENDING_ANYWHERE,
                                  BRONZECORE_PENDING_SHIFT),
         "fa", "à", 1);
  expect(&BRONZECORE_TELEX, foreign, "faps", "fáp", 1);
  expect(&BRONZECORE_TELEX, foreign, "fapf", "fapf", 0);
  expect(&BRONZECORE_TELEX, foreign, "frafs", "frafs", 0);
  expect(&BRONZECORE_VNI, foreign, "af1", "af1", 0);
  expect(&BRONZECORE_VNI, foreign, "fuo7ng2", "fường", 1);
  expect(&BRONZECORE_VIQR, foreign, "fa'", "fá", 1);
  expect(&BRONZECORE_TELEX, foreign, "tieengs", "tiếng", 1);
  expect(&BRONZECORE_TELEX, foreign, "asf", "à", 1);
  expect(&BRONZECORE_TELEX, foreign, "asfz", "a", 1);
  p = bronzecore_profile_serialize(foreign, &BRONZECORE_TELEX, bytes,
                                   sizeof bytes);
  CHECK(p.status == BRONZECORE_PROFILE_OK);
  CHECK(bytes[5] == 0x60 && bytes[6] == 0x80);
  CHECK(bronzecore_profile_deserialize(bytes, p.bytes, &decoded, rules, 64)
            .status == BRONZECORE_PROFILE_OK);
  CHECK(decoded == foreign);
  return 0;
}
