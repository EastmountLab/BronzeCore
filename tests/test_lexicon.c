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

static BronzeCore feed(const char* keys, BronzeCoreConfig cfg) {
  BronzeCore s = {0};
  for (; *keys; ++keys)
    CHECK(bronzecore_key(&s, &BRONZECORE_TELEX, cfg, (unsigned char)*keys));
  return s;
}

int main(void) {
  static const char long_text[] =
      "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"
      "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"
      "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
  static const BronzeCoreMacro macros[] = {
      {"chaof", "Hi!", NULL, BRONZECORE_MACRO_AUTO | BRONZECORE_MACRO_RAW},
      {"dc", "được",
       "đu\xCC\x9B"
       "o\xCC\x9B\xCC\xA3"
       "c",
       BRONZECORE_MACRO_EXPLICIT},
      {"drop", "", NULL, BRONZECORE_MACRO_AUTO},
      {"td", long_text, NULL, BRONZECORE_MACRO_AUTO}};
  static const char* const accepted[] = {"hừm", "ừm"};
  const BronzeCoreLexicon lexicon = {macros, 4, accepted, 2, NULL};
  const BronzeCoreConfig strict =
      BRONZECORE_CFG(BRONZECORE_STRICT, BRONZECORE_SPELL_SHIFT) |
      BRONZECORE_CFG(BRONZECORE_ON_COMMIT, BRONZECORE_RESTORE_SHIFT);
  char scratch[BRONZECORE_OUTPUT_CAPACITY];
  const BronzeCoreConfig grapheme =
      BRONZECORE_CFG(BRONZECORE_DELTA_GRAPHEME, BRONZECORE_DELTA_SHIFT);
  const BronzeCoreConfig bytes =
      BRONZECORE_CFG(BRONZECORE_BYTE, BRONZECORE_DELTA_SHIFT);
  BronzeCore s = feed("huwmf", strict), snapshot;
  BronzeCoreText text;
  BronzeCoreLexicalEdit e;
  BronzeCoreKeyIndex index;
  static const char separators[] = {'\v', '\f'};
  size_t i;
  CHECK(!bronzecore_valid(&s, strict));
  CHECK(bronzecore_valid_lexicon(&s, strict, &lexicon));
  bc_tool_commit(&s, strict, scratch, 0);
  CHECK(strcmp(scratch, "huwmf") == 0);
  text = bronzecore_commit_lexicon(&s, strict, &lexicon, scratch, 0);
  CHECK(!text.expanded && strcmp(text.text, "hừm") == 0);
  s = feed("uwmf", strict);
  text = bronzecore_commit_lexicon(&s, strict, &lexicon, scratch, 1);
  CHECK(!text.expanded && strcmp(text.text, "u\xCC\x9B\xCC\x80m") == 0);
  s = feed("huwms", strict);
  CHECK(!bronzecore_valid_lexicon(&s, strict, &lexicon));
  text = bronzecore_commit_lexicon(&s, strict, &lexicon, scratch, 0);
  CHECK(strcmp(text.text, "huwms") == 0);

  s = feed("td", 0);
  snapshot = s;
  e = bronzecore_edit_lexicon(&s, &BRONZECORE_TELEX, 0, ' ', &lexicon, scratch,
                              0);
  CHECK(e.delta.boundary && !e.consumed && e.expanded &&
        e.delta.delete_chars == 2 &&
        e.delta.insert_bytes == sizeof long_text - 1 && e.text == long_text &&
        memcmp(&s, &snapshot, sizeof s) == 0);
  s = feed("chaof", 0);
  e = bronzecore_edit_lexicon(&s, &BRONZECORE_TELEX, grapheme, '.', &lexicon,
                              scratch, 1);
  CHECK(e.delta.boundary && e.delta.delete_chars == 4 && e.expanded &&
        strcmp(e.text, "Hi!") == 0);
  e = bronzecore_edit_lexicon(&s, &BRONZECORE_TELEX, 0, ' ', &lexicon, scratch,
                              1);
  CHECK(e.delta.delete_chars == 5 && e.delta.insert_bytes == 3);
  e = bronzecore_edit_lexicon(&s, &BRONZECORE_TELEX, bytes, ' ', &lexicon,
                              scratch, 1);
  CHECK(e.delta.delete_chars == 6 && e.delta.insert_bytes == 3);
  CHECK(bronzecore_restore(&s, 1));
  text = bronzecore_commit_lexicon(&s, 0, &lexicon, scratch, 0);
  CHECK(!text.expanded && strcmp(text.text, "chaof") == 0);

  CHECK(bronzecore_index(&index, &BRONZECORE_TELEX));
  s = feed("dc", 0);
  e = bronzecore_edit_lexicon_indexed(&s, &index, 0, ' ', &lexicon, scratch, 0);
  CHECK(!e.expanded && e.delta.boundary && !e.consumed &&
        !e.delta.insert_bytes);
  e = bronzecore_edit_lexicon_indexed(&s, &index, 0, BRONZECORE_MACRO_TRIGGER,
                                      &lexicon, scratch, 1);
  CHECK(e.expanded && e.delta.boundary && e.consumed &&
        e.delta.delete_chars == 2 && e.text == macros[1].nfd);
  s = feed("abc", 0);
  e = bronzecore_edit_lexicon(&s, &BRONZECORE_TELEX, 0,
                              BRONZECORE_MACRO_TRIGGER, &lexicon, scratch, 0);
  CHECK(!e.expanded && !e.delta.boundary && !e.consumed);

  s = feed("drop", 0);
  e = bronzecore_edit_lexicon(&s, &BRONZECORE_TELEX, 0, ' ', &lexicon, scratch,
                              0);
  CHECK(e.expanded && e.delta.boundary && e.delta.delete_chars == 4 &&
        e.delta.insert_bytes == 0);
  s = feed("huwms", strict);
  e = bronzecore_edit_lexicon(&s, &BRONZECORE_TELEX, strict, ' ', &lexicon,
                              scratch, 0);
  CHECK(!e.expanded && e.delta.boundary && strcmp(e.text, "huwms") == 0);

  for (i = 0; i < sizeof separators; ++i) {
    s = feed("td", 0);
    snapshot = s;
    e = bronzecore_edit_lexicon(&s, &BRONZECORE_TELEX, 0, separators[i],
                                &lexicon, scratch, 0);
    CHECK(e.expanded && e.delta.boundary && !e.consumed &&
          e.delta.delete_chars == 2 &&
          e.delta.insert_bytes == sizeof long_text - 1 && e.text == long_text &&
          memcmp(&s, &snapshot, sizeof s) == 0);
  }
  return 0;
}
