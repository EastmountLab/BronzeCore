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

int main(void) {
  const char input[] =
      "\xef\xbb\xbf"
      "đường\r\nchào hừm\tanh\nan\nchào\n";
  BronzeCoreDictionaryEntry entries[6] = {{"sentinel", 8, 99}};
  BronzeCoreDictionaryResult r =
      bronzecore_dictionary_load(input, sizeof input - 1, NULL, 0);
  BronzeCoreDictionary dict, custom;
  BronzeCoreDictionaryEntry weighted[] = {{"an", 2, 42},
                                          {"anh", 3, BRONZECORE_U16_MAX}};
  const char* malformed[] = {"ok \xc0\x80", "ok \xed\xa0\x80",
                             "ok \xf4\x90\x80\x80", "ok \xe2\x82"};
  const BronzeCoreConfig cfg =
      BRONZECORE_CFG(BRONZECORE_STRICT, BRONZECORE_SPELL_SHIFT) |
      BRONZECORE_CFG(BRONZECORE_ON_COMMIT, BRONZECORE_RESTORE_SHIFT);
  BronzeCore s = {0};
  BronzeCoreLexicon lexicon = {0};
  char text[BRONZECORE_OUTPUT_CAPACITY];
  BronzeCoreText result;
  size_t i;
  const char* p;
  CHECK(r.status == BRONZECORE_DICTIONARY_NO_SPACE && r.required == 6);
  r = bronzecore_dictionary_load(input, sizeof input - 1, entries, 5);
  CHECK(r.status == BRONZECORE_DICTIONARY_NO_SPACE && entries[0].weight == 99);
  r = bronzecore_dictionary_load(input, sizeof input - 1, entries, 6);
  CHECK(r.status == BRONZECORE_DICTIONARY_OK && r.required == 6 &&
        r.count == 5);
  dict.entries = entries;
  dict.count = r.count;
  CHECK(bronzecore_dictionary_valid(&dict));
  CHECK(entries[0].bytes == 2 && !memcmp(entries[0].word, "an", 2));
  CHECK(bronzecore_dictionary_find(&dict, "an", 2) == 1);
  CHECK(bronzecore_dictionary_find(&dict, "anh", 3) == 1);
  CHECK(bronzecore_dictionary_find(&dict, "chào!", strlen("chào!")) == 0);
  CHECK(bronzecore_dictionary_find(&dict, "hừm", strlen("hừm")) == 1);
  CHECK(bronzecore_dictionary_find(&dict, "đường", strlen("đường")) == 1);
  CHECK(bronzecore_dictionary_find(&dict, "Chào", strlen("Chào")) == 0);
  CHECK(bronzecore_dictionary_find(NULL, "an", 2) == 0);
  CHECK(bronzecore_dictionary_valid(NULL));
  custom.entries = weighted;
  custom.count = 2;
  CHECK(bronzecore_dictionary_valid(&custom));
  CHECK(bronzecore_dictionary_find(&custom, "anh", 3) == BRONZECORE_U16_MAX);
  weighted[1].word = "an";
  weighted[1].bytes = 2;
  CHECK(!bronzecore_dictionary_valid(&custom));
  weighted[1].word = "aaa";
  weighted[1].bytes = 3;
  CHECK(!bronzecore_dictionary_valid(&custom));
  for (i = 0; i < sizeof malformed / sizeof malformed[0]; ++i) {
    entries[0].weight = 99;
    r = bronzecore_dictionary_load(malformed[i], strlen(malformed[i]), entries,
                                   6);
    CHECK(r.status == BRONZECORE_DICTIONARY_INVALID && entries[0].weight == 99);
  }
  r = bronzecore_dictionary_load("a\0b", 3, entries, 6);
  CHECK(r.status == BRONZECORE_DICTIONARY_INVALID);
  r = bronzecore_dictionary_load(NULL, 0, NULL, 0);
  CHECK(r.status == BRONZECORE_DICTIONARY_OK && !r.count && !r.required);

  lexicon.dictionary = &dict;
  for (p = "huwmf"; *p; ++p)
    CHECK(bronzecore_key(&s, &BRONZECORE_TELEX, cfg, (unsigned char)*p));
  CHECK(!bronzecore_valid(&s, cfg));
  CHECK(bronzecore_valid_lexicon(&s, cfg, &lexicon));
  result = bronzecore_commit_lexicon(&s, cfg, &lexicon, text, 0);
  CHECK(!strcmp(result.text, "hừm"));
  return 0;
}
