/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bronzecore.h"
#include "keygen_search.h"

enum { PRESET_COUNT = 3 };
static const BronzeCoreKeymap* const presets[PRESET_COUNT] = {
    &BRONZECORE_TELEX, &BRONZECORE_VNI, &BRONZECORE_VIQR};
static const char* const preset_names[PRESET_COUNT] = {"telex", "vni", "viqr"};

static BronzeCoreConfig modern(void) {
  return BRONZECORE_CFG(BRONZECORE_MODERN, BRONZECORE_STYLE_SHIFT);
}

static int preset_id(const char* name) {
  int i;
  for (i = 0; i < PRESET_COUNT; ++i)
    if (!strcmp(name, preset_names[i]))
      return i;
  return -1;
}

/* File I/O and allocation belong to this host tool, never the library. */
static int read_file(const char* path, char** data, size_t* size) {
  FILE* f = fopen(path, "rb");
  long end;
  char* buf;
  size_t length;
  int ok;

  if (!f)
    return 0;
  if (fseek(f, 0, SEEK_END) || (end = ftell(f)) < 0 ||
      end > 16L * 1024L * 1024L || (unsigned long)end >= BRONZECORE_SIZE_MAX ||
      fseek(f, 0, SEEK_SET)) {
    fclose(f);
    return 0;
  }
  length = (size_t)end;
  buf = malloc(length + 1);
  if (!buf) {
    fclose(f);
    return 0;
  }
  ok = fread(buf, 1, length, f) == length;
  if (fclose(f))
    ok = 0;
  if (!ok) {
    free(buf);
    return 0;
  }
  buf[length] = 0;
  *data = buf;
  *size = length;
  return 1;
}

static int load_profile(const char* path,
                        BronzeCoreKeymap* map,
                        BronzeCoreRule** owned,
                        BronzeCoreConfig* cfg) {
  char* data;
  size_t bytes;
  BronzeCoreProfileResult p;
  const BronzeCoreU8* serialized;
  if (!read_file(path, &data, &bytes))
    return 0;
  serialized = (const BronzeCoreU8*)data;
  p = bronzecore_profile_deserialize(serialized, bytes, cfg, NULL, 0);
  if ((p.status != BRONZECORE_PROFILE_OK &&
       p.status != BRONZECORE_PROFILE_NO_SPACE) ||
      p.rule_count > BRONZECORE_SIZE_MAX / sizeof **owned) {
    free(data);
    return 0;
  }
  if (p.rule_count) {
    *owned = malloc(p.rule_count * sizeof **owned);
    if (!*owned) {
      free(data);
      return 0;
    }
    p = bronzecore_profile_deserialize(serialized, bytes, cfg, *owned,
                                       p.rule_count);
  }
  free(data);
  if (p.status != BRONZECORE_PROFILE_OK) {
    free(*owned);
    *owned = NULL;
    return 0;
  }
  map->rules = *owned;
  map->count = p.rule_count;
  return 1;
}

static int generate_corpus(const char* input, const char* output) {
  FILE* dest;
  char* data;
  size_t bytes, i;
  BronzeCoreDictionaryResult dict;
  BronzeCoreDictionaryEntry* entries = NULL;
  size_t found[PRESET_COUNT] = {0}, capped[PRESET_COUNT] = {0};
  int ok = 1;

  if (!strcmp(input, output) || !read_file(input, &data, &bytes)) {
    fprintf(stderr, "keygen: cannot read dictionary %s\n", input);
    return 1;
  }
  dict = bronzecore_dictionary_load(data, bytes, NULL, 0);
  if (dict.status != BRONZECORE_DICTIONARY_NO_SPACE ||
      dict.required > BRONZECORE_SIZE_MAX / sizeof *entries ||
      !(entries = malloc(dict.required * sizeof *entries))) {
    fprintf(stderr, "keygen: empty or invalid dictionary: %s\n", input);
    free(data);
    return 1;
  }
  dict = bronzecore_dictionary_load(data, bytes, entries, dict.required);
  if (dict.status != BRONZECORE_DICTIONARY_OK) {
    fprintf(stderr, "keygen: dictionary parse failed: %s\n", input);
    free(entries);
    free(data);
    return 1;
  }
  dest = fopen(output, "wb");
  if (!dest) {
    perror(output);
    free(entries);
    free(data);
    return 1;
  }
  for (i = 0; i < dict.count && ok; ++i) {
    int p;
    char word[BRONZECORE_OUTPUT_CAPACITY];
    const BronzeCoreDictionaryEntry* e = &entries[i];
    int fits = e->bytes < sizeof word;
    if (fits) {
      memcpy(word, e->word, e->bytes);
      word[e->bytes] = 0;
    }
    for (p = 0; p < PRESET_COUNT; ++p) {
      const char* style = "invalid";
      char keys[65] = {0};
      if (fits) {
        int first = bronze_keygen(presets[p], 0, word, keys);
        int second = BRONZE_KEYGEN_NONE;
        if (first == BRONZE_KEYGEN_FOUND) {
          style = "traditional";
        } else {
          second = bronze_keygen(presets[p], modern(), word, keys);
          if (second == BRONZE_KEYGEN_FOUND)
            style = "modern";
        }
        if (first == BRONZE_KEYGEN_FOUND || second == BRONZE_KEYGEN_FOUND) {
          ++found[p];
        } else {
          keys[0] = 0;
          if (first == BRONZE_KEYGEN_LIMIT || second == BRONZE_KEYGEN_LIMIT) {
            style = "limit";
            ++capped[p];
          } else if (first != BRONZE_KEYGEN_INVALID &&
                     second != BRONZE_KEYGEN_INVALID) {
            style = "none";
          }
        }
      }
      if (fprintf(dest, "%s\t%s\t", preset_names[p], style) < 0 ||
          fwrite(e->word, 1, e->bytes, dest) != e->bytes ||
          fprintf(dest, "\t%s\n", keys) < 0) {
        ok = 0;
        break;
      }
    }
  }
  if (fclose(dest))
    ok = 0;
  if (!ok) {
    (void)remove(output);
  } else {
    int p;
    for (p = 0; p < PRESET_COUNT; ++p)
      fprintf(stderr, "%s: %lu/%lu verified; %lu search limits\n",
              preset_names[p], (unsigned long)found[p],
              (unsigned long)dict.count, (unsigned long)capped[p]);
  }
  free(entries);
  free(data);
  return ok ? 0 : 1;
}

static int usage(const char* program) {
  fprintf(
      stderr,
      "usage: %s [--keymap telex|vni|viqr | --profile FILE] [--modern] WORD\n"
      "       %s --corpus DICTIONARY OUTPUT.tsv\n",
      program, program);
  return 2;
}

int main(int argc, char** argv) {
  int i, id = 0, chosen = 0, use_modern = 0, status;
  const char* word = NULL;
  const char* profile = NULL;
  const BronzeCoreKeymap* map;
  BronzeCoreKeymap custom;
  BronzeCoreRule* owned = NULL;
  BronzeCoreConfig cfg = 0;
  char keys[65];

  if (argc == 4 && !strcmp(argv[1], "--corpus"))
    return generate_corpus(argv[2], argv[3]);

  for (i = 1; i < argc; ++i) {
    const char* arg = argv[i];
    if (!strcmp(arg, "--keymap") && i + 1 < argc && !profile && !chosen) {
      id = preset_id(argv[++i]);
      if (id < 0)
        return usage(argv[0]);
      chosen = 1;
    } else if (!strcmp(arg, "--profile") && i + 1 < argc && !profile &&
               !chosen) {
      profile = argv[++i];
    } else if (!strcmp(arg, "--modern")) {
      use_modern = 1;
    } else if (arg[0] != '-' && !word) {
      word = arg;
    } else {
      return usage(argv[0]);
    }
  }
  if (!word || (profile && use_modern))
    return usage(argv[0]);
  map = presets[id];
  if (profile) {
    if (!load_profile(profile, &custom, &owned, &cfg)) {
      fprintf(stderr, "keygen: invalid profile: %s\n", profile);
      return 2;
    }
    map = &custom;
  } else if (use_modern) {
    cfg = modern();
  }
  status = bronze_keygen(map, cfg, word, keys);
  free(owned);
  if (status == BRONZE_KEYGEN_FOUND)
    return puts(keys) == EOF ? 1 : 0;
  fprintf(stderr, "keygen: %s: %s\n", word,
          status == BRONZE_KEYGEN_LIMIT     ? "search limit reached"
          : status == BRONZE_KEYGEN_INVALID ? "unsupported input or keymap"
                                            : "no verified sequence found");
  return 1;
}
