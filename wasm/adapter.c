/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "../tools/utf8-buffer.h"
/* One composition per instance. All buffers have fixed size; the native
 * library is unchanged. Only the wasm adapter owns mutable static storage. */
#include "bronzecore.h"

enum { MAX_RULES = 255, PROFILE_CAPACITY = 9 + 2 * MAX_RULES };
static BronzeCore state;
static BronzeCoreConfig config;
static BronzeCoreRule rules[MAX_RULES], staged[MAX_RULES];
static BronzeCoreKeymap map = {
    bronzecore_telex_rules,
    sizeof bronzecore_telex_rules / sizeof bronzecore_telex_rules[0]};
static BronzeCoreKeyIndex index;
static char output[BRONZECORE_OUTPUT_CAPACITY];
static BronzeCoreU8 profile[PROFILE_CAPACITY];
static size_t output_bytes, delete_chars;

void bc_reset(void) {
  const BronzeCore empty = {0};
  state = empty;
  output[0] = '\0';
  output_bytes = 0;
  delete_chars = 0;
}

static void activate(size_t count) {
  bronze_memcpy(rules, staged, count * sizeof *rules);
  map.rules = rules;
  map.count = count;
  (void)bronzecore_index(&index, &map);
  bc_reset();
}

int bc_preset(unsigned preset) {
  const BronzeCoreKeymap* from;
  if (preset == 3) {
    BronzeCoreKeymap presets[3];
    BronzeCoreMergeResult result;
    presets[0] = BRONZECORE_TELEX;
    presets[1] = BRONZECORE_VNI;
    presets[2] = BRONZECORE_VIQR;
    result = bronzecore_merge_rules(presets, sizeof presets / sizeof presets[0],
                                    staged, MAX_RULES, NULL, 0);
    if (result.status != BRONZECORE_MERGE_OK || result.conflict_count)
      return 0;
    activate(result.merged_count);
    return 1;
  }
  switch (preset) {
    case 0:
      from = &BRONZECORE_TELEX;
      break;
    case 1:
      from = &BRONZECORE_VNI;
      break;
    case 2:
      from = &BRONZECORE_VIQR;
      break;
    default:
      return 0;
  }
  bronze_memcpy(staged, from->rules, from->count * sizeof *staged);
  activate(from->count);
  return 1;
}

const BronzeCoreRule* bc_rules_ptr(void) {
  return map.rules;
}
BronzeCoreRule* bc_rules_staging_ptr(void) {
  return staged;
}
size_t bc_rules_count(void) {
  return map.count;
}

int bc_set_rules(size_t count) {
  BronzeCoreKeymap candidate;
  if (count > MAX_RULES)
    return 0;
  candidate.rules = staged;
  candidate.count = count;
  /* Native profile validator checks the whole ordered rule set before any
   * active data is replaced. Query mode writes no destination bytes. */
  if (bronzecore_profile_serialize(config, &candidate, NULL, 0).status !=
      BRONZECORE_PROFILE_NO_SPACE)
    return 0;
  activate(count);
  return 1;
}

unsigned bc_config(void) {
  return config;
}

int bc_set_config(unsigned value) {
  if (value > BRONZECORE_U16_MAX ||
      !bronzecore_config_valid((BronzeCoreConfig)value))
    return 0;
  if (config != value) {
    config = (BronzeCoreConfig)value;
    bc_reset();
  }
  return 1;
}

static void ensure_index(void) {
  if (!index.rules)
    (void)bronzecore_index(&index, &map);
}

int bc_key(unsigned key) {
  ensure_index();
  output_bytes = 0;
  delete_chars = 0;
  return bronzecore_key_indexed(&state, &index, config, key);
}

int bc_edit(unsigned key, int nfd) {
  BronzeCoreEdit delta;
  ensure_index();
  delta = bronzecore_edit_indexed(&state, &index, config, key, output, nfd);
  output_bytes = delta.insert_bytes;
  delete_chars = delta.delete_chars;
  return delta.boundary;
}

size_t bc_delete_chars(void) {
  return delete_chars;
}
const char* bc_output_ptr(void) {
  return output;
}
size_t bc_output_bytes(void) {
  return output_bytes;
}

size_t bc_render(int nfd) {
  output_bytes = bc_tool_render(&state, config, output, nfd);
  delete_chars = 0;
  return output_bytes;
}

size_t bc_commit(int nfd) {
  output_bytes = bc_tool_commit(&state, config, output, nfd);
  delete_chars = 0;
  return output_bytes;
}

size_t bc_raw(void) {
  output_bytes = bronzecore_raw(&state, output);
  delete_chars = 0;
  return output_bytes;
}

BronzeCoreU8* bc_profile_ptr(void) {
  return profile;
}

size_t bc_profile_serialize(void) {
  BronzeCoreProfileResult result =
      bronzecore_profile_serialize(config, &map, profile, sizeof profile);
  return result.status == BRONZECORE_PROFILE_OK ? result.bytes : 0;
}

int bc_profile_deserialize(size_t bytes) {
  BronzeCoreConfig next;
  BronzeCoreProfileResult result;
  if (bytes > sizeof profile)
    return 0;
  result =
      bronzecore_profile_deserialize(profile, bytes, &next, staged, MAX_RULES);
  if (result.status != BRONZECORE_PROFILE_OK)
    return 0;
  config = next;
  activate(result.rule_count);
  return 1;
}
