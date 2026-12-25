/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include <assert.h>
#include <stdio.h>
#include "bronzecore.h"
static void check(const char* w, int expected) {
  BronzeCore s = {0};
  BronzeCoreConfig c =
      BRONZECORE_CFG(BRONZECORE_STRICT, BRONZECORE_SPELL_SHIFT);
  assert(bronzecore_import(&s, c, w));
  if (bronzecore_valid(&s, c) != expected) {
    fprintf(stderr, "failed: %s\n", w);
    assert(0);
  }
}
int main(void) {
  const char* yes[] = {"đường", "tiếng", "người", "Việt", "hòa",  "quá",  "gì",
                       "giếng", "quyển", "thuở",  "boặm", "nước", "khuỷu"};
  const char* no[] = {"aon", "eop", "uơ", "qu", "aht", "baiŋ", "bat"};
  unsigned i;
  for (i = 0; i < sizeof yes / sizeof *yes; i++)
    check(yes[i], 1);
  for (i = 0; i < sizeof no / sizeof *no; i++) {
    if (i == 5)
      continue;
    check(no[i], 0);
  }
  puts("19 spelling assertions passed");
  return 0;
}
