/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../tools/utf8-buffer.h"
#include "example_map.h"
int main(void) {
  BronzeCoreKeyIndex idx;
  int nfd;
  unsigned unit;
  assert(bronzecore_index(&idx, &map));
  for (nfd = 0; nfd < 2; ++nfd)
    for (unit = 0; unit < 3; ++unit) {
      BronzeCoreConfig cfg =
          BRONZECORE_CFG(BRONZECORE_GLIDE_PENDING, BRONZECORE_GLIDE_SHIFT) |
          BRONZECORE_PENDING_ANYWHERE |
          BRONZECORE_CFG(unit, BRONZECORE_DELTA_SHIFT);
      char text[161], out[161];
      BronzeCore s = {0}, empty = {0};
      BronzeCoreEdit e;
      const char* k;
      for (k = "qu5jj"; *k; ++k)
        assert(bronzecore_key_indexed(&s, &idx, cfg, *k));
      bc_tool_render(&s, cfg, text, nfd);
      assert(!strcmp(text, "qu5jj"));
      e = bronzecore_edit_indexed(&s, &idx, cfg, 'u', out, nfd);
      assert(!e.boundary && e.delete_chars == 3 && !strcmp(out, "jju"));
      assert(bronzecore_restore(&s, 1));
      e = bronzecore_edit_indexed(&s, &idx, cfg, 8, out, nfd);
      assert(!e.boundary && e.delete_chars == 1 && !e.insert_bytes);
      assert(bronzecore_restore(&s, 0));
      s = empty;
      assert(bronzecore_import(&s, cfg, "ưonưon"));
      assert(bronzecore_key_indexed(&s, &idx, cfg, 'b'));
      bc_tool_render(&s, cfg, text, 0);
      assert(!strcmp(text, "ươnươnb"));
      s = empty;
      assert(bronzecore_import(&s, cfg, "ậ"));
      e = bronzecore_edit_indexed(&s, &idx, cfg, 's', out, 1);
      assert(e.delete_chars == (unit == BRONZECORE_BYTE             ? 4
                                : unit == BRONZECORE_DELTA_GRAPHEME ? 1
                                                                    : 2));
      assert(!strcmp(out, unit == BRONZECORE_DELTA_GRAPHEME
                              ? "a\xcc\x82\xcc\x81"
                              : "\xcc\x82\xcc\x81"));
    }
  printf(
      "edge tests passed; BronzeCore=%lu Rule=%lu Config=%lu KeyIndex=%lu "
      "UndoLog=%lu History=%lu\n",
      (unsigned long)sizeof(BronzeCore), (unsigned long)sizeof(BronzeCoreRule),
      (unsigned long)sizeof(BronzeCoreConfig),
      (unsigned long)sizeof(BronzeCoreKeyIndex),
      (unsigned long)sizeof(BronzeCoreUndoLog),
      (unsigned long)sizeof(BronzeCoreHistory));
  return 0;
}
