/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#define main example_main
#include "example.c"
#undef main
int main(void) {
  BronzeCoreKeyIndex idx;
  assert(bronzecore_index(&idx, &map));
  for (int nfd = 0; nfd < 2; ++nfd)
    for (unsigned unit = 0; unit < 3; ++unit) {
      BronzeCoreConfig cfg =
          BRONZECORE_CFG(BRONZECORE_GLIDE_PENDING, BRONZECORE_GLIDE_SHIFT) |
          BRONZECORE_PENDING_ANYWHERE |
          BRONZECORE_CFG(unit, BRONZECORE_DELTA_SHIFT);
      char text[161], out[161];
      BronzeCore s = {0};
      for (const char* k = "qu5jj"; *k; ++k)
        assert(bronzecore_key_indexed(&s, &idx, cfg, *k));
      bronzecore_render(&s, cfg, text, nfd);
      assert(!strcmp(text, "qu5jj"));
      BronzeCoreEdit e = bronzecore_edit_indexed(&s, &idx, cfg, 'u', out, nfd);
      assert(!e.boundary && e.delete_chars == 3 && !strcmp(out, "jju"));
      assert(bronzecore_restore(&s, 1));
      e = bronzecore_edit_indexed(&s, &idx, cfg, 8, out, nfd);
      assert(!e.boundary && e.delete_chars == 1 && !e.insert_bytes);
      assert(bronzecore_restore(&s, 0));
      s = (BronzeCore){0};
      assert(bronzecore_import(&s, cfg, "ưonưon"));
      assert(bronzecore_key_indexed(&s, &idx, cfg, 'b'));
      bronzecore_render(&s, cfg, text, 0);
      assert(!strcmp(text, "ươnươnb"));
      s = (BronzeCore){0};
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
      "edge tests passed; BronzeCore=%zu Rule=%zu Config=%zu KeyIndex=%zu "
      "UndoLog=%zu History=%zu\n",
      sizeof(BronzeCore), sizeof(BronzeCoreRule), sizeof(BronzeCoreConfig),
      sizeof(BronzeCoreKeyIndex), sizeof(BronzeCoreUndoLog),
      sizeof(BronzeCoreHistory));
}
