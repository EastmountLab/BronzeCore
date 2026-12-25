/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include <assert.h>
#include <string.h>
#include "../tools/utf8-buffer.h"
#include "bronzecore.h"

#define CIRC "\xcc\x82"
#define BREVE "\xcc\x86"
#define HORN "\xcc\x9b"
#define ACUTE "\xcc\x81"
#define GRAVE "\xcc\x80"
#define HOOK "\xcc\x89"
#define TILDE "\xcc\x83"
#define DOT "\xcc\xa3"

static const struct {
  const char *nfc, *nfd;
} forms[] = {
    {"a", "a"},
    {"à", "a" GRAVE},
    {"ỳ", "y" GRAVE},
    {"ấ", "a" CIRC ACUTE},
    {"ầ", "a" CIRC GRAVE},
    {"ẩ", "a" CIRC HOOK},
    {"ẫ", "a" CIRC TILDE},
    {"ậ", "a" DOT CIRC},
    {"Ậ", "A" DOT CIRC},
    {"ặ", "a" DOT BREVE},
    {"Ắ", "A" BREVE ACUTE},
    {"ễ", "e" CIRC TILDE},
    {"Ệ", "E" DOT CIRC},
    {"ộ", "o" DOT CIRC},
    {"ờ", "o" HORN GRAVE},
    {"ợ", "o" HORN DOT},
    {"Ự", "U" HORN DOT},
    {"Đ", "Đ"},
    {"đ", "đ"},
    {"một", "mo" DOT CIRC "t"},
};

int main(void) {
  size_t i;
  for (i = 0; i < sizeof forms / sizeof *forms; ++i) {
    BronzeCore s = {0}, t = {0};
    char text[BRONZECORE_OUTPUT_CAPACITY];
    assert(bronzecore_import(&s, 0, forms[i].nfc));
    assert(bc_tool_render(&s, 0, text, 1) == strlen(forms[i].nfd));
    assert(strcmp(text, forms[i].nfd) == 0);
    assert(bronzecore_import(&t, 0, text));
    assert(bc_tool_render(&t, 0, text, 0) == strlen(forms[i].nfc));
    assert(strcmp(text, forms[i].nfc) == 0);
  }
  {
    static const BronzeCoreRule rules[] = {BRONZECORE_T('f', 2)};
    const BronzeCoreKeymap map = {rules, sizeof rules / sizeof *rules};
    const BronzeCoreConfig cfg =
        BRONZECORE_CFG(BRONZECORE_DELTA_GRAPHEME, BRONZECORE_DELTA_SHIFT);
    BronzeCore s = {0};
    char text[BRONZECORE_OUTPUT_CAPACITY];
    BronzeCoreEdit e;
    assert(bronzecore_import(&s, cfg, "â"));
    e = bronzecore_edit(&s, &map, cfg, 'f', text, 1);
    assert(!e.boundary && e.delete_chars == 1 && e.insert_bytes == 5);
    assert(strcmp(text, "a" CIRC GRAVE) == 0);
  }
  return 0;
}
