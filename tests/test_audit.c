/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../tools/utf8-buffer.h"
#include "example_map.h"
typedef struct {
  const char *in, *classic, *modern;
} Case;
#define BOTH(in, word) {in, word, word}
static const Case cases[] = {
    BOTH("hoawcj", "hoặc"),    BOTH("hoawngf", "hoằng"),
    BOTH("quawpj", "quặp"),    BOTH("oawm", "oăm"),
    BOTH("khoaw", "khoă"),     BOTH("thoawn", "thoăn"),
    BOTH("khoeo", "khoeo"),    BOTH("xeoo", "xeoo"),
    BOTH("toeor", "toẻo"),     BOTH("ngoeor", "ngoẻo"),
    BOTH("lala", "lala"),      {"hoaf", "hòa", "hoà"},
    {"khoer", "khỏe", "khoẻ"}, {"xuys", "xúy", "xuý"},
    {"thuyr", "thủy", "thuỷ"}, {"HOAF", "HÒA", "HOÀ"},
    {"KHOER", "KHỎE", "KHOẺ"}, BOTH("hoangf", "hoàng"),
    BOTH("quas", "quá"),       BOTH("quys", "quý"),
    BOTH("hoacwj", "hoặc"),    BOTH("hoajcw", "hoặc"),
    BOTH("hoangfw", "hoằng"),  BOTH("quapwj", "quặp"),
    BOTH("quajpw", "quặp"),    BOTH("hoanwf", "hoằn"),
    BOTH("quawts", "quắt"),    BOTH("quawngj", "quặng"),
    BOTH("HOAWCJ", "HOẶC"),    BOTH("QUAWPJ", "QUẶP"),
    BOTH("kHoEo", "kHoEo"),    BOTH("TOEOR", "TOẺO"),
    BOTH("muaw", "mưa"),       BOTH("duaw", "dưa"),
    BOTH("chuaw", "chưa"),     BOTH("uaw", "ưa"),
    BOTH("nguoiwf", "người"),  BOTH("nguwowif", "người"),
    BOTH("duongdwf", "đường"), BOTH("thuowr", "thuở"),
    BOTH("quowr", "quở"),      BOTH("tuoiw", "tươi"),
    BOTH("dana", "dân"),       BOTH("daua", "dâu"),
    BOTH("chieue", "chiêu"),   BOTH("tiengse", "tiếng"),
    BOTH("chuoiso", "chuối"),  BOTH("cuoiso", "cuối"),
    BOTH("cuuws", "cứu"),      BOTH("cuu7s", "cứu"),
    BOTH("cuu+s", "cứu"),      BOTH("huuwx", "hữu"),
    BOTH("huowu", "hươu"),     BOTH("khuowus", "khướu"),
    BOTH("quuws", "quứ"),      BOTH("xooongs", "xoóng"),
    BOTH("maia", "maia"),      BOTH("oao", "oao"),
    BOTH("oaww", "oaw"),       BOTH("quaww", "quaw"),
    BOTH("hoa8c5", "hoặc"),    BOTH("hoa(c.", "hoặc"),
    BOTH("qua8p5", "quặp"),    BOTH("hoaw\bwcj", "hoặc"),
    BOTH("khoeo\bo", "khoeo"), BOTH("xEoo\bo", "xEoo"),
    BOTH("oaw\bwm", "oăm"),    BOTH("quawp\b\bw", "quă")};
static unsigned checks;
static size_t trim(const char* out, size_t len, unsigned unit, size_t del) {
  while (del && len) {
    unsigned c = (unsigned char)out[--len];
    if (unit == BRONZECORE_BYTE ||
        ((c & 192) != 128 && (unit != BRONZECORE_DELTA_GRAPHEME || c != 0xcc)))
      --del;
  }
  assert(!del);
  return len;
}
static void one(const Case* t, const BronzeCoreKeymap* km) {
  unsigned style, unit, restore;
  int nfd;
  BronzeCoreKeyIndex idx;
  assert(bronzecore_index(&idx, km));
  for (style = 0; style < 2; style++)
    for (nfd = 0; nfd < 2; nfd++)
      for (unit = 0; unit < 3; unit++)
        for (restore = 0; restore < 3; restore++) {
          BronzeCoreConfig c =
              BRONZECORE_CFG(style, BRONZECORE_STYLE_SHIFT) |
              BRONZECORE_CFG(unit, BRONZECORE_DELTA_SHIFT) |
              BRONZECORE_CFG(restore, BRONZECORE_RESTORE_SHIFT);
          BronzeCore a = {0}, b = {0}, z = {0};
          char x[161], y[161], got[161] = "", want[161];
          size_t len = 0;
          const char* target = style ? t->modern : t->classic;
          const char *restore_keys = NULL, *show, *final;
          const unsigned char* p;
          if (restore)
            c |= BRONZECORE_CFG(BRONZECORE_STRICT, BRONZECORE_SPELL_SHIFT);
          for (p = (const unsigned char*)t->in; *p; p++) {
            BronzeCoreEdit e = bronzecore_edit(&a, km, c, *p, x, nfd),
                           f = bronzecore_edit_indexed(&b, &idx, c, *p, y, nfd);
            assert(!e.boundary && !f.boundary &&
                   e.insert_bytes == f.insert_bytes &&
                   e.delete_chars == f.delete_chars && !strcmp(x, y) &&
                   !memcmp(&a, &b, sizeof a));
            len = trim(got, len, unit, e.delete_chars);
            assert(len + e.insert_bytes < sizeof got);
            memcpy(got + len, x, e.insert_bytes + 1);
            len += e.insert_bytes;
            bc_tool_render(&a, c, x, nfd);
            assert(!strcmp(x, got));
          }
          /* New independent grammar treats these as incomplete/exploratory
             spellings. Transform still follows keymap when restore is off. */
          if (!strcmp(t->in, "khoaw"))
            restore_keys = "khoaw";
          if (!strcmp(t->in, "quuws"))
            restore_keys = "quuws";
          if (!strcmp(t->in, "quawp\b\bw"))
            restore_keys = "quaw";
          if (nfd) {
            assert(bronzecore_import(&z, c, target));
            bc_tool_render(&z, c, want, 1);
          } else
            strcpy(want, target);
          /* khoă and quă may still take a coda; quư cannot. */
          show = restore == BRONZECORE_IMMEDIATE && restore_keys &&
                         !strcmp(t->in, "quuws")
                     ? restore_keys
                     : want;
          final = restore != BRONZECORE_RESTORE_OFF && restore_keys
                      ? restore_keys
                      : want;
          bc_tool_commit(&a, c, x, nfd);
          if (strcmp(show, got) || strcmp(final, x)) {
            fprintf(stderr, "%s cfg=%u nfd=%d expect=%s/%s got=%s/%s\n", t->in,
                    c, nfd, show, final, got, x);
            abort();
          }
          ++checks;
        }
}
int main(void) {
  unsigned i;
  static const BronzeCoreRule sorted[] = {
      BRONZECORE_T('!', 5), BRONZECORE_H('#'),
      BRONZECORE_R('#', BRONZECORE_O, BRONZECORE_O_HORN),
      BRONZECORE_R('#', BRONZECORE_U, BRONZECORE_U_HORN),
      BRONZECORE_R('#', BRONZECORE_A, BRONZECORE_A_BREVE)};
  const BronzeCoreKeymap alt = {sorted, 5};
  static const Case alt_cases[] = {BOTH("hoa#c!", "hoặc"),
                                   BOTH("qua#p!", "quặp"), BOTH("mua#", "mưa")};
  /* A single explicit mark is still literal keymap policy. */
  static const BronzeCoreRule direct[] = {
      BRONZECORE_R('#', BRONZECORE_O, BRONZECORE_O_HORN)};
  BronzeCore s = {0};
  char out[161];
  const BronzeCoreKeymap direct_map = {direct, 1};
  for (i = 0; i < sizeof cases / sizeof *cases; i++)
    one(&cases[i], &map);
  for (i = 0; i < sizeof alt_cases / sizeof *alt_cases; i++)
    one(&alt_cases[i], &alt);
  assert(bronzecore_import(&s, 0, "oa") &&
         bronzecore_key(&s, &direct_map, 0, '#'));
  bc_tool_render(&s, 0, out, 0);
  assert(!strcmp(out, "ơa"));
  assert(bronzecore_import(&s, 0, "hoa") && bronzecore_key(&s, &map, 0, 'w'));
  bc_tool_render(&s, 0, out, 0);
  assert(!strcmp(out, "hoă"));
  assert(bronzecore_key(&s, &map, 0, 8));
  bc_tool_render(&s, 0, out, 0);
  assert(!strcmp(out, "hoa"));
  printf("audit matrix %u passed, explicit keymap and imported suffix passed\n",
         checks);
  return 0;
}
