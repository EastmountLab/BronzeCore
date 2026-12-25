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

enum { PRESETS = 3, COLUMNS = 4 };
enum { FOUND, NO_WITNESS, SEARCH_LIMIT, INVALID_WORD, STATUSES };
static const char* const preset_names[PRESETS] = {"telex", "vni", "viqr"};
static const BronzeCoreKeymap* const presets[PRESETS] = {
    &BRONZECORE_TELEX, &BRONZECORE_VNI, &BRONZECORE_VIQR};
static const char* const critical[] = {"chào",   "đường", "tiếng", "việt",
                                       "quốc",   "nghề",  "yêu",   "trường",
                                       "nguyễn", "hừm",   "ừm"};

typedef struct Replay {
  BronzeCore state;
  char view[BRONZECORE_OUTPUT_CAPACITY];
  size_t used;
} Replay;

static int read_file(const char* name, char** out, size_t* bytes) {
  FILE* f = fopen(name, "rb");
  long len;
  size_t n;
  int ok;
  char* data;
  if (!f)
    return 0;
  if (fseek(f, 0, SEEK_END) || (len = ftell(f)) < 0 || fseek(f, 0, SEEK_SET)) {
    fclose(f);
    return 0;
  }
  n = (size_t)len;
  if ((long)n != len || n == (size_t)-1) {
    fclose(f);
    return 0;
  }
  data = (char*)malloc(n + 1);
  if (!data) {
    fclose(f);
    return 0;
  }
  ok = fread(data, 1, n, f) == n;
  if (fclose(f) || !ok || memchr(data, 0, n)) {
    free(data);
    return 0;
  }
  data[n] = '\0';
  *out = data;
  *bytes = n;
  return 1;
}

static int split_row(char** cursor, char* end, char** fields) {
  char* start = *cursor;
  char* line_end;
  unsigned i;
  if (start >= end)
    return 0;
  line_end = (char*)memchr(start, '\n', (size_t)(end - start));
  if (!line_end || memchr(start, '\r', (size_t)(line_end - start)))
    return 0;
  for (i = 0; i + 1 < COLUMNS; ++i) {
    char* tab = (char*)memchr(start, '\t', (size_t)(line_end - start));
    if (!tab)
      return 0;
    fields[i] = start;
    *tab = '\0';
    start = tab + 1;
  }
  if (memchr(start, '\t', (size_t)(line_end - start)))
    return 0;
  fields[COLUMNS - 1] = start;
  *line_end = '\0';
  *cursor = line_end + 1;
  return 1;
}

static int status_of(const char* style, BronzeCoreConfig* cfg) {
  *cfg = BRONZECORE_CFG(BRONZECORE_BYTE, BRONZECORE_DELTA_SHIFT);
  if (!strcmp(style, "traditional"))
    return FOUND;
  if (!strcmp(style, "modern")) {
    *cfg |= BRONZECORE_CFG(BRONZECORE_MODERN, BRONZECORE_STYLE_SHIFT);
    return FOUND;
  }
  if (!strcmp(style, "none"))
    return NO_WITNESS;
  if (!strcmp(style, "limit"))
    return SEARCH_LIMIT;
  if (!strcmp(style, "invalid"))
    return INVALID_WORD;
  return -1;
}

static int replay_one(const char* keys,
                      const char* word,
                      unsigned preset,
                      const BronzeCoreKeyIndex* idx,
                      BronzeCoreConfig cfg,
                      int indexed,
                      int nfd) {
  Replay r;
  char insert[BRONZECORE_OUTPUT_CAPACITY];
  char expected[BRONZECORE_OUTPUT_CAPACITY];
  const unsigned char* p = (const unsigned char*)keys;
  char check[BRONZECORE_OUTPUT_CAPACITY];
  size_t expected_len = strlen(word);

  memset(&r, 0, sizeof r);
  if (nfd) {
    BronzeCore imported;
    if (!bronzecore_import(&imported, cfg, word))
      return 0;
    expected_len = bc_tool_render(&imported, cfg, expected, 1);
  } else {
    if (expected_len >= sizeof expected)
      return 0;
    memcpy(expected, word, expected_len + 1);
  }

  for (; *p; ++p) {
    BronzeCoreEdit edit;
    size_t keep;
    if (*p < 32 || *p > 126)
      return 0;
    if (indexed)
      edit = bronzecore_edit_indexed(&r.state, idx, cfg, *p, insert, nfd);
    else
      edit = bronzecore_edit(&r.state, presets[preset], cfg, *p, insert, nfd);
    if (edit.boundary || edit.delete_chars > r.used)
      return 0;
    keep = r.used - edit.delete_chars;
    if (edit.insert_bytes >= sizeof r.view - keep)
      return 0;
    memcpy(r.view + keep, insert, edit.insert_bytes);
    r.used = keep + edit.insert_bytes;
    r.view[r.used] = '\0';
    if (bc_tool_render(&r.state, cfg, check, nfd) != r.used ||
        memcmp(check, r.view, r.used + 1)) {
      fprintf(stderr, "delta mismatch at key %lu (%s, %s)\n",
              (unsigned long)(p - (const unsigned char*)keys + 1),
              indexed ? "indexed" : "linear", nfd ? "NFD" : "NFC");
      return 0;
    }
  }
  return r.used == expected_len && !memcmp(r.view, expected, r.used + 1) &&
         bc_tool_commit(&r.state, cfg, check, nfd) == expected_len &&
         !memcmp(check, expected, expected_len + 1);
}

static int is_critical(const char* word) {
  size_t i;
  for (i = 0; i < sizeof critical / sizeof critical[0]; ++i)
    if (!strcmp(word, critical[i]))
      return 1;
  return 0;
}

static int run(const char* fixture_path,
               const char* dictionary_path,
               unsigned minimum) {
  char* dictionary = NULL;
  char* fixture = NULL;
  BronzeCoreDictionaryEntry* entries = NULL;
  BronzeCoreDictionaryResult loaded;
  BronzeCoreKeyIndex idx[PRESETS];
  size_t counts[PRESETS][STATUSES] = {{0}};
  size_t bytes, fixture_bytes, i;
  char* cursor;
  char* end;
  unsigned preset;
  int ok = 0;

  if (!read_file(dictionary_path, &dictionary, &bytes) ||
      !read_file(fixture_path, &fixture, &fixture_bytes)) {
    fprintf(stderr, "could not read corpus files\n");
    goto done;
  }
  loaded = bronzecore_dictionary_load(dictionary, bytes, NULL, 0);
  if (loaded.status != BRONZECORE_DICTIONARY_NO_SPACE || !loaded.required ||
      loaded.required > (size_t)-1 / sizeof *entries) {
    fprintf(stderr, "invalid or empty corpus dictionary\n");
    goto done;
  }
  entries =
      (BronzeCoreDictionaryEntry*)malloc(loaded.required * sizeof *entries);
  if (!entries)
    goto done;
  loaded =
      bronzecore_dictionary_load(dictionary, bytes, entries, loaded.required);
  if (loaded.status != BRONZECORE_DICTIONARY_OK || !loaded.count)
    goto done;
  for (preset = 0; preset < PRESETS; ++preset)
    if (!bronzecore_index(&idx[preset], presets[preset]))
      goto done;

  cursor = fixture;
  end = fixture + fixture_bytes;
  for (i = 0; i < loaded.count; ++i) {
    for (preset = 0; preset < PRESETS; ++preset) {
      char* fields[COLUMNS];
      BronzeCoreConfig cfg;
      int status, indexed, nfd;
      if (!split_row(&cursor, end, fields) ||
          strcmp(fields[0], preset_names[preset]) ||
          strlen(fields[2]) != entries[i].bytes ||
          memcmp(fields[2], entries[i].word, entries[i].bytes)) {
        fprintf(stderr, "invalid or missing row %lu/%s; expected '%.*s'\n",
                (unsigned long)(i + 1), preset_names[preset],
                (int)entries[i].bytes, entries[i].word);
        goto done;
      }
      status = status_of(fields[1], &cfg);
      if (status < 0 || (status == FOUND) != (fields[3][0] != '\0')) {
        fprintf(stderr, "malformed witness: %s %s %s\n", fields[0], fields[1],
                fields[2]);
        goto done;
      }
      ++counts[preset][status];
      if (status != FOUND) {
        if (!is_critical(fields[2]))
          continue;
        fprintf(stderr, "missing critical witness: %s %s (%s)\n", fields[0],
                fields[2], fields[1]);
        goto done;
      }
      for (indexed = 0; indexed < 2; ++indexed)
        for (nfd = 0; nfd < 2; ++nfd)
          if (!replay_one(fields[3], fields[2], preset, &idx[preset], cfg,
                          indexed, nfd)) {
            fprintf(stderr, "bad witness: %s %s '%s' -> '%s' (%s %s)\n",
                    fields[0], fields[1], fields[3], fields[2],
                    indexed ? "indexed" : "linear", nfd ? "NFD" : "NFC");
            goto done;
          }
    }
  }
  if (cursor != end) {
    fprintf(stderr, "unexpected extra rows after %lu words\n",
            (unsigned long)loaded.count);
    goto done;
  }
  ok = 1;
  for (preset = 0; preset < PRESETS; ++preset) {
    double percent =
        100.0 * (double)counts[preset][FOUND] / (double)loaded.count;
    printf("%s: %lu/%lu (%.2f%%), none=%lu limit=%lu invalid=%lu\n",
           preset_names[preset], (unsigned long)counts[preset][FOUND],
           (unsigned long)loaded.count, percent,
           (unsigned long)counts[preset][NO_WITNESS],
           (unsigned long)counts[preset][SEARCH_LIMIT],
           (unsigned long)counts[preset][INVALID_WORD]);
    if (percent < minimum) {
      fprintf(stderr, "%s below minimum coverage %u%%\n", preset_names[preset],
              minimum);
      ok = 0;
    }
  }

done:
  free(fixture);
  free(dictionary);
  free(entries);
  return ok;
}

int main(int argc, char** argv) {
  unsigned minimum = 0;
  if (argc == 4) {
    const char* p = argv[3];
    if (!*p)
      return 2;
    for (; *p; ++p) {
      if (*p < '0' || *p > '9')
        return 2;
      minimum = minimum * 10u + (unsigned)(*p - '0');
      if (minimum > 100)
        return 2;
    }
  } else if (argc != 3) {
    fprintf(stderr, "usage: %s FIXTURE.tsv DICTIONARY.txt [minimum%%]\n",
            argv[0]);
    return 2;
  }
  return run(argv[1], argv[2], minimum) ? 0 : 1;
}
