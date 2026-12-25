/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bronzecore.h"
#define CHECK(x)                                      \
  do {                                                \
    if (!(x)) {                                       \
      fprintf(stderr, "line %d: %s\n", __LINE__, #x); \
      exit(1);                                        \
    }                                                 \
  } while (0)

static int wordlist(void* opaque, const char* nfc, size_t bytes) {
  const char* const* words = opaque;
  for (; *words; ++words)
    if (strlen(*words) == bytes && !memcmp(*words, nfc, bytes))
      return 1;
  return -1;
}

static void expect(const BronzeCoreKeymap* map,
                   const char* keys,
                   const BronzeCoreSegmentOptions* options,
                   const char* expected,
                   size_t syllables,
                   BronzeCoreSegmentStatus status) {
  char text[256] = {0};
  BronzeCoreSegmentResult r =
      bronzecore_segment_keys(map, 0, keys, strlen(keys), options, NULL, 0);
  CHECK(r.status == BRONZECORE_SEGMENT_NO_SPACE);
  r = bronzecore_segment_keys(map, 0, keys, strlen(keys), options, text,
                              r.output_bytes + 1);
  if (strcmp(text, expected))
    fprintf(stderr, "%s -> %s (want %s)\n", keys, text, expected);
  CHECK(r.status == status && r.output_bytes == strlen(expected) &&
        r.syllables == syllables && !strcmp(text, expected));
}

static void live(const BronzeCoreKeymap* map,
                 const char* keys,
                 const BronzeCoreSegmentOptions* options,
                 const char* expected) {
  BronzeCoreSegmentState state = {0};
  char visible[BRONZECORE_SEGMENT_OUTPUT_CAPACITY] = {0};
  char delta[BRONZECORE_SEGMENT_OUTPUT_CAPACITY];
  size_t len = 0;
  const BronzeCoreConfig cfg =
      BRONZECORE_CFG(BRONZECORE_BYTE, BRONZECORE_DELTA_SHIFT);
  const char* p;
  BronzeCoreSegmentEdit end;
  BronzeCoreSegmentResult flushed;
  for (p = keys; *p; ++p) {
    BronzeCoreSegmentEdit r = bronzecore_segment_edit(
        &state, map, cfg, (unsigned char)*p, options, delta, sizeof delta);
    CHECK(r.key == BRONZECORE_SEGMENT_BUFFERED);
    CHECK(r.status == BRONZECORE_SEGMENT_OK ||
          r.status == BRONZECORE_SEGMENT_LITERAL);
    CHECK(!r.delta.boundary && len >= r.delta.delete_chars);
    len -= r.delta.delete_chars;
    memcpy(visible + len, delta, r.delta.insert_bytes + 1);
    len += r.delta.insert_bytes;
    CHECK(!strchr(visible, ' '));
  }
  if (strcmp(visible, expected))
    fprintf(stderr, "live %s -> %s (want %s)\n", keys, visible, expected);
  CHECK(!strcmp(visible, expected));
  end = bronzecore_segment_edit(&state, map, cfg, ' ', options, delta,
                                sizeof delta);
  CHECK(end.key == BRONZECORE_SEGMENT_BOUNDARY && end.delta.boundary);
  flushed =
      bronzecore_segment_flush(&state, map, cfg, options, delta, sizeof delta);
  CHECK((flushed.status == BRONZECORE_SEGMENT_OK ||
         flushed.status == BRONZECORE_SEGMENT_LITERAL) &&
        !strcmp(delta, expected) && !state.count);
}

int main(void) {
  const BronzeCoreKeymap* telex = &BRONZECORE_TELEX;
  static const char* phrase[] = {"gõ", "tiếng", "việt", NULL};
  static const char* ambiguous[] = {"a", "ban", "ab", "an", NULL};
  static const char* override[] = {"hừm", NULL};
  static const char dictionary_text[] = "hừm việt gõ tiếng";
  BronzeCoreSegmentOptions opts = {wordlist, phrase, NULL, 0}, direct;
  static const BronzeCoreSegmentState empty = {{0}, 0, {0}, 0, 0};
  BronzeCoreSegmentState state;
  char text[64] = {'!'};
  char saved = '!';
  const char* p;
  size_t n;
  BronzeCoreSegmentResult r;
  BronzeCoreSegmentEdit e;
  BronzeCoreDictionaryEntry entries[4], one_entry[1];
  BronzeCoreDictionaryResult parsed;
  BronzeCoreDictionary dictionary, one_dictionary;
  BronzeCoreSegmentOptions one_opts;
  expect(telex, "chaof", NULL, "chào", 1, BRONZECORE_SEGMENT_OK);
  expect(telex, "xinchao", NULL, "xinchao", 2, BRONZECORE_SEGMENT_OK);
  expect(telex, "goxtieengsvieetj", NULL, "gõtiếngviệt", 3,
         BRONZECORE_SEGMENT_OK);
  expect(telex, "qq", NULL, "qq", 0, BRONZECORE_SEGMENT_LITERAL);
  expect(telex, "", NULL, "", 0, BRONZECORE_SEGMENT_OK);
  expect(telex, "goxtieengsvieetj", &opts, "gõtiếngviệt", 3,
         BRONZECORE_SEGMENT_OK);
  opts.userdata = ambiguous;
  expect(telex, "aban", &opts, "aban", 0, BRONZECORE_SEGMENT_LITERAL);
  opts.userdata = override;
  expect(telex, "huwmf", &opts, "hừm", 1, BRONZECORE_SEGMENT_OK);
  opts.score = NULL;
  opts.nfd = 1;
  expect(telex, "aasm", &opts, "a\xcc\x82\xcc\x81m", 1, BRONZECORE_SEGMENT_OK);
  expect(&BRONZECORE_VNI, "xinchao2", NULL, "xinchào", 2,
         BRONZECORE_SEGMENT_OK);
  expect(&BRONZECORE_VIQR, "chao`", NULL, "chào", 1, BRONZECORE_SEGMENT_OK);

  state = empty;
  CHECK(bronzecore_segment_key(&state, telex, 0, 8) ==
        BRONZECORE_SEGMENT_BOUNDARY);
  for (p = "xinchaoq"; *p; ++p)
    CHECK(bronzecore_segment_key(&state, telex, 0, (unsigned char)*p) ==
          BRONZECORE_SEGMENT_BUFFERED);
  CHECK(bronzecore_segment_key(&state, telex, 0, 8) ==
        BRONZECORE_SEGMENT_BUFFERED);
  CHECK(bronzecore_segment_key(&state, telex, 0, '.') ==
        BRONZECORE_SEGMENT_BOUNDARY);
  r = bronzecore_segment_flush(&state, telex, 0, NULL, text, 2);
  CHECK(r.status == BRONZECORE_SEGMENT_NO_SPACE && text[0] == '!' &&
        state.count == 7);
  r = bronzecore_segment_flush(&state, telex, 0, NULL, text, sizeof text);
  CHECK(r.status == BRONZECORE_SEGMENT_OK && state.count == 0 &&
        !strcmp(text, "xinchao"));
  CHECK(bronzecore_segment_keys(telex, 0, "a b", 3, NULL, text, sizeof text)
            .status == BRONZECORE_SEGMENT_INVALID);
  for (n = 0; n < BRONZECORE_SEGMENT_MAX_KEYS; ++n)
    CHECK(bronzecore_segment_key(&state, telex, 0, 'a') ==
          BRONZECORE_SEGMENT_BUFFERED);
  CHECK(bronzecore_segment_key(&state, telex, 0, 'a') ==
        BRONZECORE_SEGMENT_FULL);
  CHECK(state.count == BRONZECORE_SEGMENT_MAX_KEYS);
  live(telex, "aa", NULL, "â");
  live(telex, "goxtieengsvieetj", NULL, "gõtiếngviệt");
  live(&BRONZECORE_VNI, "xinchao2", NULL, "xinchào");
  live(&BRONZECORE_VIQR, "xinchao`", NULL, "xinchào");
  live(telex, "goxtieengsvieetj", &opts,
       "go\xcc\x83tie\xcc\x82\xcc\x81ngvie\xcc\xa3\xcc\x82t");

  parsed = bronzecore_dictionary_load(dictionary_text,
                                      sizeof dictionary_text - 1, entries, 4);
  CHECK(parsed.status == BRONZECORE_DICTIONARY_OK && parsed.count == 4);
  dictionary.entries = entries;
  dictionary.count = parsed.count;
  direct.score = NULL;
  direct.userdata = NULL;
  direct.dictionary = &dictionary;
  direct.nfd = 0;
  expect(telex, "huwmf", &direct, "hừm", 1, BRONZECORE_SEGMENT_OK);
  live(telex, "huwmfgoxtieengsvieetj", &direct, "hừmgõtiếngviệt");

  parsed = bronzecore_dictionary_load("a", 1, one_entry, 1);
  CHECK(parsed.status == BRONZECORE_DICTIONARY_OK && parsed.count == 1);
  one_dictionary.entries = one_entry;
  one_dictionary.count = parsed.count;
  one_opts = direct;
  one_opts.dictionary = &one_dictionary;
  live(telex, "aa", &one_opts, "â");
  live(telex, "aaa", &one_opts, "aa");
  live(telex, "aaa", NULL, "aa");
  live(telex, "ass", &one_opts, "as");
  live(&BRONZECORE_VNI, "a66", &one_opts, "a6");
  live(&BRONZECORE_VIQR, "a^^", &one_opts, "a^");

  state = empty;
  e = bronzecore_segment_edit(&state, telex, 0, 'a', NULL, &saved, 1);
  CHECK(e.status == BRONZECORE_SEGMENT_NO_SPACE && !state.count &&
        saved == '!');
  e = bronzecore_segment_edit(&state, telex, 0, 'a', NULL, text, sizeof text);
  CHECK(e.status == BRONZECORE_SEGMENT_OK && state.count == 1 &&
        !strcmp(text, "a"));
  e = bronzecore_segment_edit(&state, telex, 0, 'a', NULL, &saved, 1);
  CHECK(e.status == BRONZECORE_SEGMENT_NO_SPACE && e.delta.delete_chars == 1 &&
        e.delta.insert_bytes == 2 && state.count == 1 && saved == '!');
  e = bronzecore_segment_edit(&state, telex, 0, 'a', NULL, text, sizeof text);
  CHECK(e.status == BRONZECORE_SEGMENT_OK && state.count == 2 &&
        e.delta.delete_chars == 1 && !strcmp(text, "â"));
  e = bronzecore_segment_edit(&state, telex, 0, 8, NULL, text, sizeof text);
  CHECK(e.status == BRONZECORE_SEGMENT_OK && state.count == 1 &&
        e.delta.delete_chars == 1 && !strcmp(text, "a"));
  return 0;
}
