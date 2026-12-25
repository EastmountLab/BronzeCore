/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "bronzecore.h"

enum { PROFILE_VERSION = 1, PROFILE_CONFIG = 5, PROFILE_COUNT = 7 };
static const BronzeCoreU8 magic[4] = {0x42, 0x43, 0x52, 0x50};

static BronzeCoreU16 read_u16(const BronzeCoreU8* p) {
  return (BronzeCoreU16)((BronzeCoreU16)p[0] | ((BronzeCoreU16)p[1] << 8));
}

static void write_u16(BronzeCoreU8* p, BronzeCoreU16 value) {
  p[0] = (BronzeCoreU8)value;
  p[1] = (BronzeCoreU8)(value >> 8);
}

static int rule_valid(BronzeCoreRule rule, unsigned* previous) {
  unsigned key = rule & 255u, from = (rule >> 8) & 15u, to = rule >> 12;
  if (key < *previous || key > 127 ||
      (from ? (!to || (from != 15 && to > 13)) : to > 5))
    return 0;
  *previous = key;
  return 1;
}

static size_t profile_size(size_t count) {
  if ((size_t)(BronzeCoreU16)count != count)
    return 0;
  if (count > (BRONZECORE_SIZE_MAX - BRONZECORE_PROFILE_HEADER_SIZE) / 2)
    return 0;
  return BRONZECORE_PROFILE_HEADER_SIZE + count * 2;
}

static BronzeCoreProfileResult profile_result(BronzeCoreProfileStatus status,
                                              size_t bytes,
                                              size_t count) {
  BronzeCoreProfileResult result;
  result.status = status;
  result.bytes = bytes;
  result.rule_count = count;
  return result;
}

BronzeCoreProfileResult bronzecore_profile_serialize(
    BronzeCoreConfig cfg,
    const BronzeCoreKeymap* map,
    BronzeCoreU8* bytes,
    size_t capacity) {
  const BronzeCoreProfileResult invalid = {BRONZECORE_PROFILE_INVALID, 0, 0};
  size_t size, i;
  unsigned previous = 0;
  if (!map || (map->count && !map->rules) || (!bytes && capacity) ||
      !bronzecore_config_valid(cfg))
    return invalid;
  size = profile_size(map->count);
  if (!size)
    return invalid;
  for (i = 0; i < map->count; ++i)
    if (!rule_valid(map->rules[i], &previous))
      return invalid;
  if (capacity < size)
    return profile_result(BRONZECORE_PROFILE_NO_SPACE, size, map->count);

  bronze_memcpy(bytes, magic, sizeof magic);
  bytes[4] = PROFILE_VERSION;
  write_u16(bytes + PROFILE_CONFIG, cfg);
  write_u16(bytes + PROFILE_COUNT, (BronzeCoreU16)map->count);
  for (i = 0; i < map->count; ++i)
    write_u16(bytes + BRONZECORE_PROFILE_HEADER_SIZE + 2 * i, map->rules[i]);
  return profile_result(BRONZECORE_PROFILE_OK, size, map->count);
}

BronzeCoreProfileResult bronzecore_profile_deserialize(
    const BronzeCoreU8* bytes,
    size_t length,
    BronzeCoreConfig* config,
    BronzeCoreRule* rules,
    size_t rule_capacity) {
  const BronzeCoreProfileResult invalid = {BRONZECORE_PROFILE_INVALID, 0, 0};
  BronzeCoreConfig cfg;
  size_t count, size, i;
  const BronzeCoreU8* raw;
  unsigned previous = 0;
  if (!bytes || length < 5 || (!rules && rule_capacity) ||
      bronze_memcmp(bytes, magic, sizeof magic))
    return invalid;
  if (bytes[4] != PROFILE_VERSION)
    return profile_result(BRONZECORE_PROFILE_UNSUPPORTED_VERSION, 0, 0);
  if (length < BRONZECORE_PROFILE_HEADER_SIZE)
    return invalid;
  cfg = read_u16(bytes + PROFILE_CONFIG);
  count = read_u16(bytes + PROFILE_COUNT);
  size = profile_size(count);
  if (!size || length != size || !bronzecore_config_valid(cfg))
    return invalid;
  raw = bytes + BRONZECORE_PROFILE_HEADER_SIZE;
  for (i = 0; i < count; ++i)
    if (!rule_valid(read_u16(raw + 2 * i), &previous))
      return invalid;
  if (rule_capacity < count)
    return profile_result(BRONZECORE_PROFILE_NO_SPACE, size, count);

  for (i = 0; i < count; ++i)
    rules[i] = read_u16(raw + 2 * i);
  if (config)
    *config = cfg;
  return profile_result(BRONZECORE_PROFILE_OK, size, count);
}
