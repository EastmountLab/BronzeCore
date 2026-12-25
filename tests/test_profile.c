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

#define CHECK(expr)                                        \
  do {                                                     \
    if (!(expr)) {                                         \
      fprintf(stderr, "%d: %s failed\n", __LINE__, #expr); \
      exit(1);                                             \
    }                                                      \
  } while (0)

int main(void) {
  static const BronzeCoreRule source[] = {
      BRONZECORE_R('a', BRONZECORE_A, BRONZECORE_A_CIRC), BRONZECORE_T('s', 1),
      BRONZECORE_T('s', 2)};
  static const BronzeCoreU8 wire[] = {0x42, 0x43, 0x52, 0x50, 1,
                                      0x24, 0x41, 3,    0,    0x61,
                                      0x31, 0x73, 0x10, 0x73, 0x20};
  const BronzeCoreKeymap map = {source, 3};
  const BronzeCoreConfig cfg = 0x4124, poison = 0xfefe;
  BronzeCoreConfig decoded = poison;
  BronzeCoreRule output[] = {0xeeee, 0xeeee, 0xeeee};
  BronzeCoreU8 bytes[sizeof wire + 1];
  BronzeCoreProfileResult r;
  BronzeCoreKeymap roundtrip;
  BronzeCoreKeyIndex index;
  BronzeCore s = {0};
  char text[BRONZECORE_OUTPUT_CAPACITY];
  const BronzeCoreKeymap empty = {NULL, 0};
  size_t i;
  memset(bytes, 0xee, sizeof bytes);
  r = bronzecore_profile_serialize(cfg, &map, NULL, 0);
  CHECK(r.status == BRONZECORE_PROFILE_NO_SPACE && r.bytes == sizeof wire &&
        r.rule_count == 3);
  CHECK(
      bronzecore_profile_serialize(cfg, &map, bytes, sizeof wire - 1).status ==
      BRONZECORE_PROFILE_NO_SPACE);
  CHECK(
      bronzecore_profile_serialize(0x8003, &map, bytes, sizeof bytes).status ==
      BRONZECORE_PROFILE_INVALID);
  for (i = 0; i < sizeof bytes; ++i)
    CHECK(bytes[i] == 0xee);
  CHECK(bronzecore_profile_serialize(cfg, &map, bytes, sizeof bytes).status ==
        BRONZECORE_PROFILE_OK);
  CHECK(!memcmp(bytes, wire, sizeof wire) && bytes[sizeof wire] == 0xee);

  r = bronzecore_profile_deserialize(wire, sizeof wire, &decoded, output, 2);
  CHECK(r.status == BRONZECORE_PROFILE_NO_SPACE && r.bytes == sizeof wire &&
        r.rule_count == 3);
  for (i = 0; i < sizeof wire; ++i)
    CHECK(bronzecore_profile_deserialize(wire, i, &decoded, output, 3).status ==
          BRONZECORE_PROFILE_INVALID);
  CHECK(bronzecore_profile_deserialize(bytes, sizeof bytes, &decoded, output, 3)
            .status == BRONZECORE_PROFILE_INVALID);
  bytes[4] = 2;
  CHECK(bronzecore_profile_deserialize(bytes, sizeof wire, &decoded, output, 3)
            .status == BRONZECORE_PROFILE_UNSUPPORTED_VERSION);
  bytes[4] = 1;
  bytes[6] = 0x83;
  CHECK(bronzecore_profile_deserialize(bytes, sizeof wire, &decoded, output, 3)
            .status == BRONZECORE_PROFILE_INVALID);
  bytes[6] = wire[6];
  bytes[13] = 'a';
  CHECK(bronzecore_profile_deserialize(bytes, sizeof wire, &decoded, output, 3)
            .status == BRONZECORE_PROFILE_INVALID);
  bytes[13] = wire[13];
  bytes[14] = 0x60;
  CHECK(bronzecore_profile_deserialize(bytes, sizeof wire, &decoded, output, 3)
            .status == BRONZECORE_PROFILE_INVALID);
  CHECK(decoded == poison && output[0] == 0xeeee && output[1] == 0xeeee &&
        output[2] == 0xeeee);
  CHECK(bronzecore_profile_deserialize(wire, sizeof wire, &decoded, output, 3)
            .status == BRONZECORE_PROFILE_OK);
  CHECK(decoded == cfg && !memcmp(output, source, sizeof source));
  roundtrip.rules = output;
  roundtrip.count = 3;
  CHECK(bronzecore_index(&index, &roundtrip));
  CHECK(bronzecore_key_indexed(&s, &index, 0, 'a'));
  CHECK(bronzecore_key_indexed(&s, &index, 0, 's'));
  bc_tool_commit(&s, 0, text, 0);
  CHECK(!strcmp(text, "á"));

  r = bronzecore_profile_serialize(0, &empty, bytes, sizeof bytes);
  CHECK(r.status == BRONZECORE_PROFILE_OK && !r.rule_count &&
        r.bytes == BRONZECORE_PROFILE_HEADER_SIZE);
  CHECK(bronzecore_profile_deserialize(bytes, r.bytes, &decoded, NULL, 0)
                .status == BRONZECORE_PROFILE_OK &&
        decoded == 0);
  return 0;
}
