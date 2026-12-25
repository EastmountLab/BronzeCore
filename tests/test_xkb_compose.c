/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "bronzecore.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr)                                                             \
  do {                                                                          \
    if (!(expr)) {                                                              \
      fprintf(stderr, "line %d: %s\n", __LINE__, #expr);                         \
      return 1;                                                                 \
    }                                                                           \
  } while (0)

static BronzeCoreU32 read_le(const BronzeCoreU8* bytes) {
  return (BronzeCoreU32)bytes[0] | ((BronzeCoreU32)bytes[1] << 8) |
         ((BronzeCoreU32)bytes[2] << 16) | ((BronzeCoreU32)bytes[3] << 24);
}

static int match_options(const BronzeCore* s,
                         unsigned options,
                         BronzeCoreConfig cfg,
                         int commit,
                         const BronzeCoreU32* keys,
                         size_t count,
                         size_t symbols) {
  BronzeCoreEncoder enc = BRONZECORE_ENCODER_XKB_COMPOSE;
  BronzeCoreU8 out[128];
  BronzeCoreOutputResult (*run)(const BronzeCore*, BronzeCoreConfig,
                                const BronzeCoreEncoder*, void*, size_t) =
      commit ? bronzecore_commit : bronzecore_render;
  const size_t bytes = 4 * count;
  const size_t capacity = options & BRONZECORE_ENCODER_COMPOSE_ALL
                              ? symbols * BRONZECORE_XKB_COMPOSE_BYTES_PER_SYMBOL
                              : bytes;
  BronzeCoreOutputResult r;
  size_t i;
  enc.options = options;
  r = run(s, cfg, &enc, NULL, 0);
  CHECK(r.status == (capacity ? BRONZECORE_OUTPUT_NO_SPACE : BRONZECORE_OUTPUT_OK));
  CHECK(r.bytes == capacity);
  memset(out, 'X', sizeof out);
  if (capacity) {
    r = run(s, cfg, &enc, out, capacity - 1);
    CHECK(r.status == BRONZECORE_OUTPUT_NO_SPACE && r.bytes == capacity);
    for (i = 0; i < sizeof out; ++i)
      CHECK(out[i] == 'X');
  }
  r = run(s, cfg, &enc, out, capacity);
  CHECK(r.status == BRONZECORE_OUTPUT_OK && r.bytes == bytes);
  for (i = 0; i < count; ++i)
    CHECK(read_le(out + 4 * i) == keys[i]);
  for (i = bytes; i < sizeof out; ++i)
    CHECK(out[i] == 'X');
  return 0;
}

static int match(const BronzeCore* s,
                 BronzeCoreConfig cfg,
                 int commit,
                 const BronzeCoreU32* keys,
                 size_t count) {
  return match_options(s, 0, cfg, commit, keys, count, 0);
}

int main(void) {
  static const BronzeCoreU32 compound[] = {
      0xfe51, 0xe2, 0xff20, '-', 'D'};
  static const BronzeCoreU32 horn[] = {0xfe60, 0x010001b0UL};
  static const BronzeCoreU32 breve[] = {0xfe53, 0x1c3};
  static const BronzeCoreU32 tone_grave[] = {0xfe50, 'a'};
  static const BronzeCoreU32 tone_hook[] = {0xfe61, 'a'};
  static const BronzeCoreU32 raw[] = {'a', 's', 'k'};
  static const BronzeCoreU32 preview[] = {0xfe51, 'a', 'k'};
  static const BronzeCoreU32 pending[] = {'s'};
  static const BronzeCoreU32 full[] = {
      0xff20, 0xffc9, 'b', 0xfe51, 0xe2, 0xff20, 0xffc9, 'n'};
  static const BronzeCoreU32 full_raw[] = {
      0xff20, 0xffc9, 'a', 0xff20, 0xffc9, 's', 0xff20, 0xffc9, 'k'};
  static const BronzeCoreU32 full_shape[] = {0xff20, 0xffc9, 0x010001a1UL};
  BronzeCore s = {0};
  BronzeCoreU8 out[64];
  BronzeCoreEncoder invalid = BRONZECORE_ENCODER_XKB_COMPOSE;
  BronzeCoreOutputResult r;
  const BronzeCoreConfig strict =
      BRONZECORE_CFG(BRONZECORE_STRICT, BRONZECORE_SPELL_SHIFT) |
      BRONZECORE_CFG(BRONZECORE_ON_COMMIT, BRONZECORE_RESTORE_SHIFT);
  const BronzeCoreConfig pending_cfg =
      BRONZECORE_CFG(BRONZECORE_PENDING_ANYWHERE, BRONZECORE_PENDING_SHIFT);
  CHECK(match(&s, 0, 1, NULL, 0) == 0);
  CHECK(match_options(&s, BRONZECORE_ENCODER_COMPOSE_ALL, 0, 1, NULL, 0, 0) == 0);
  CHECK(bronzecore_import(&s, 0, "ấĐ"));
  /* Import carries one tone per syllable; validate the longer byte stream
   * with one untoned suffix and both output entry points. */
  CHECK(match(&s, 0, 0, compound, 5) == 0);
  CHECK(match(&s, 0, 1, compound, 5) == 0);
  CHECK(bronzecore_import(&s, 0, "ự"));
  CHECK(match(&s, 0, 1, horn, 2) == 0);
  CHECK(bronzecore_import(&s, 0, "Ẵ"));
  CHECK(match(&s, 0, 1, breve, 2) == 0);
  CHECK(bronzecore_import(&s, 0, "à"));
  CHECK(match(&s, 0, 1, tone_grave, 2) == 0);
  CHECK(bronzecore_import(&s, 0, "ả"));
  CHECK(match(&s, 0, 1, tone_hook, 2) == 0);
  memset(&s, 0, sizeof s);
  CHECK(bronzecore_key(&s, &BRONZECORE_TELEX, strict, 'a'));
  CHECK(bronzecore_key(&s, &BRONZECORE_TELEX, strict, 's'));
  CHECK(bronzecore_key(&s, &BRONZECORE_TELEX, strict, 'k'));
  CHECK(match(&s, strict, 0, preview, 3) == 0);
  CHECK(match(&s, strict, 1, raw, 3) == 0);
  CHECK(match_options(&s, BRONZECORE_ENCODER_COMPOSE_ALL, strict, 1,
                      full_raw, 9, 3) == 0);
  CHECK(bronzecore_import(&s, 0, "bấn"));
  CHECK(match_options(&s, BRONZECORE_ENCODER_COMPOSE_ALL, 0, 1, full, 8, 3) == 0);
  CHECK(match_options(&s, BRONZECORE_ENCODER_COMPOSE_ALL, 0, 0, full, 8, 3) == 0);
  CHECK(bronzecore_import(&s, 0, "ơ"));
  CHECK(match_options(&s, BRONZECORE_ENCODER_COMPOSE_ALL, 0, 0,
                      full_shape, 3, 1) == 0);
  memset(&s, 0, sizeof s);
  CHECK(bronzecore_key(&s, &BRONZECORE_TELEX, pending_cfg, 's'));
  CHECK(match(&s, pending_cfg, 0, pending, 1) == 0);
  {
    static const BronzeCoreU32 full_pending[] = {0xff20, 0xffc9, 's'};
    CHECK(match_options(&s, BRONZECORE_ENCODER_COMPOSE_ALL, pending_cfg, 0,
                        full_pending, 3, 1) == 0);
  }

  memset(&s, 0, sizeof s);
  CHECK(bronzecore_key(&s, &BRONZECORE_TELEX, 0, BRONZECORE_ESCAPE('?')));
  {
    static const BronzeCoreU32 punctuation[] = {'?'};
    CHECK(match(&s, 0, 1, punctuation, 1) == 0);
  }
  s.raw[0] = 1;
  s.raw_n = s.n = 1;
  memset(out, 'X', sizeof out);
  r = bronzecore_commit(&s, 0, &BRONZECORE_ENCODER_XKB_COMPOSE, out, sizeof out);
  CHECK(r.status == BRONZECORE_OUTPUT_UNREPRESENTABLE && r.bytes == 0 && out[0] == 'X');

  {
    BronzeCore max_raw = {0};
    BronzeCoreEncoder all = BRONZECORE_ENCODER_XKB_COMPOSE;
    BronzeCoreU8 dst[sizeof max_raw.raw * BRONZECORE_XKB_COMPOSE_BYTES_PER_SYMBOL + 1];
    size_t i;
    all.options = BRONZECORE_ENCODER_COMPOSE_ALL;
    memset(max_raw.raw, '?', sizeof max_raw.raw);
    max_raw.raw_n = sizeof max_raw.raw;
    max_raw.raw_view = 1;
    memset(dst, 'X', sizeof dst);
    r = bronzecore_commit(&max_raw, 0, &all, dst, sizeof dst - 2);
    CHECK(r.status == BRONZECORE_OUTPUT_NO_SPACE && r.bytes == sizeof dst - 1);
    for (i = 0; i < sizeof dst; ++i)
      CHECK(dst[i] == 'X');
    r = bronzecore_commit(&max_raw, 0, &all, dst, sizeof dst - 1);
    CHECK(r.status == BRONZECORE_OUTPUT_OK && r.bytes == sizeof dst - 1);
    for (i = 0; i < r.bytes; i += BRONZECORE_XKB_COMPOSE_BYTES_PER_SYMBOL) {
      CHECK(read_le(dst + i) == 0xff20);
      CHECK(read_le(dst + i + 4) == 0xffc9);
      CHECK(read_le(dst + i + 8) == '?');
    }
    CHECK(dst[i] == 'X');
    max_raw.raw[sizeof max_raw.raw - 1] = 1;
    memset(dst, 'X', sizeof dst);
    r = bronzecore_commit(&max_raw, 0, &all, dst, sizeof dst - 1);
    CHECK(r.status == BRONZECORE_OUTPUT_UNREPRESENTABLE && r.bytes == 0);
    for (i = 0; i < sizeof dst; ++i)
      CHECK(dst[i] == 'X');
  }

  invalid.options = BRONZECORE_ENCODER_NFD;
  memset(out, 'X', sizeof out);
  r = bronzecore_commit(&s, 0, &invalid, out, sizeof out);
  CHECK(r.status == BRONZECORE_OUTPUT_INVALID && r.bytes == 0 && out[0] == 'X');
  invalid = BRONZECORE_ENCODER_UTF8;
  invalid.options = BRONZECORE_ENCODER_COMPOSE_ALL;
  CHECK(bronzecore_commit(&s, 0, &invalid, out, sizeof out).status ==
        BRONZECORE_OUTPUT_INVALID);
  return 0;
}
