/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#define main example_main
#include "example.c"
#undef main

static BronzeCoreKeyIndex index_map;
static size_t count_units(const char* text, size_t bytes, unsigned mode) {
  if (mode == BRONZECORE_BYTE)
    return bytes;
  size_t n = 0;
  for (size_t i = 0; i < bytes;) {
    unsigned char lead = (unsigned char)text[i++];
    unsigned cp = lead;
    if (lead >= 0xc0) {
      unsigned tails = lead >= 0xe0 ? 2 : 1;
      cp = lead & (tails == 2 ? 15 : 31);
      for (unsigned j = 0; j < tails; ++j) {
        assert(i < bytes && ((unsigned char)text[i] & 0xc0) == 0x80);
        cp = (cp << 6) | ((unsigned char)text[i++] & 63);
      }
    } else
      assert(lead < 128);
    if (mode != BRONZECORE_DELTA_GRAPHEME || !(cp >= 0x300 && cp <= 0x323))
      ++n;
  }
  return n;
}

static void apply_to_app(char* app,
                         size_t prefix,
                         unsigned unit,
                         BronzeCoreEdit edit,
                         const char* out) {
  assert(!edit.boundary);
  size_t len = strlen(app);
  size_t end = len;
  while (end >= prefix &&
         count_units(app + end, len - end, unit) != edit.delete_chars) {
    assert(end > prefix);
    do {
      --end;
    } while (end > prefix && ((unsigned char)app[end] & 0xc0) == 0x80);
  }
  assert(end >= prefix && strlen(out) == edit.insert_bytes);
  memcpy(app + end, out, edit.insert_bytes + 1);
}

static BronzeCoreEdit edit_key(BronzeCore* s,
                               int indexed,
                               BronzeCoreConfig cfg,
                               unsigned key,
                               char* out,
                               int nfd) {
  return indexed ? bronzecore_edit_indexed(s, &index_map, cfg, key, out, nfd)
                 : bronzecore_edit(s, &map, cfg, key, out, nfd);
}
static int around(BronzeCore* s,
                  int indexed,
                  BronzeCoreConfig cfg,
                  unsigned key,
                  const char* text,
                  size_t len,
                  char* out,
                  int nfd,
                  BronzeCoreEdit* e) {
  return indexed ? bronzecore_edit_surrounding_indexed(s, &index_map, cfg, key,
                                                       text, len, out, nfd, e)
                 : bronzecore_edit_surrounding(s, &map, cfg, key, text, len,
                                               out, nfd, e);
}

static void test_literal(int indexed,
                         unsigned unit,
                         int nfd,
                         unsigned restore,
                         unsigned bk) {
  BronzeCoreConfig cfg =
      BRONZECORE_CFG(unit, BRONZECORE_DELTA_SHIFT) |
      BRONZECORE_CFG(BRONZECORE_STRICT, BRONZECORE_SPELL_SHIFT) |
      BRONZECORE_CFG(restore, BRONZECORE_RESTORE_SHIFT) |
      BRONZECORE_CFG(bk, BRONZECORE_BACKSPACE_SHIFT);
  BronzeCore s = {0};
  char out[161], app[256] = "PREFIX|";
  const size_t prefix = strlen(app);
  const char* plain = nfd ? "cha\xcc\x80"
                            "o"
                          : "chào";
  const char* dot = nfd ? "cha\xcc\x80"
                          "o."
                        : "chào.";
  const char* literal = nfd ? "cha\xcc\x80"
                              "o.!"
                            : "chào.!";
  for (const char* p = "chaof"; *p; ++p)
    apply_to_app(app, prefix, unit, edit_key(&s, indexed, cfg, *p, out, nfd),
                 out);
  assert(!strcmp(app + prefix, plain));
  BronzeCoreEdit e =
      edit_key(&s, indexed, cfg, BRONZECORE_ESCAPE('.'), out, nfd);
  assert(!e.boundary && e.delete_chars == 0 && !strcmp(out, "."));
  apply_to_app(app, prefix, unit, e, out);
  assert(!strcmp(app + prefix, dot) && bronzecore_valid(&s, cfg));
  bronzecore_commit(&s, cfg, out, nfd);
  assert(!strcmp(out, dot));
  apply_to_app(app, prefix, unit,
               edit_key(&s, indexed, cfg, BRONZECORE_ESCAPE('!'), out, nfd),
               out);
  assert(!strcmp(app + prefix, literal));
  apply_to_app(app, prefix, unit, edit_key(&s, indexed, cfg, 8, out, nfd), out);
  assert(!strcmp(app + prefix, dot));
  apply_to_app(app, prefix, unit, edit_key(&s, indexed, cfg, 8, out, nfd), out);
  assert(!strcmp(app + prefix, plain));
  /* Without ESCAPE the same mapped punctuation still adds a tone. */
  apply_to_app(app, prefix, unit, edit_key(&s, indexed, cfg, '.', out, nfd),
               out);
  assert(!strcmp(app + prefix, nfd ? "cha\xcc\xa3"
                                     "o"
                                   : "chạo"));
  assert(!memcmp(app, "PREFIX|", prefix));
}

static void test_surround(int indexed, unsigned unit, int nfd) {
  BronzeCoreConfig cfg = BRONZECORE_CFG(unit, BRONZECORE_DELTA_SHIFT);
  const char* original = nfd ? "thuy\xcc\x80" : "thuỳ";
  const char* want = nfd ? "thu\xcc\x81"
                           "y"
                         : "thúy";
  const char* prefix = "A|";
  char out[161], app[256];
  snprintf(app, sizeof app, "%s%s", prefix, original);
  BronzeCore s = {0};
  BronzeCoreEdit e;
  size_t off = bronzecore_import_suffix(&s, cfg, app);
  assert(off == 2);
  assert(around(&s, indexed, cfg, 's', app + off, strlen(app + off), out, nfd,
                &e));
  assert(!e.boundary &&
         e.delete_chars == count_units(original, strlen(original), unit));
  apply_to_app(app, off, unit, e, out);
  assert(!strcmp(app + off, want) && !memcmp(app, prefix, off));

  /* Current exact text can use the incremental planner again. */
  BronzeCore mirror = s;
  char diff_out[161];
  BronzeCoreEdit diff = edit_key(&mirror, indexed, cfg, 'z', diff_out, nfd);
  assert(around(&s, indexed, cfg, 'z', app + off, strlen(app + off), out, nfd,
                &e));
  assert(!e.boundary && e.delete_chars == diff.delete_chars &&
         e.insert_bytes == diff.insert_bytes && !strcmp(out, diff_out) &&
         !memcmp(&mirror, &s, sizeof s));
  apply_to_app(app, off, unit, e, out);
  assert(!strcmp(app, "A|thuy"));

  /* Stale snapshot distinct from a real boundary, even after import. */
  assert(bronzecore_import(&s, cfg, original));
  BronzeCore before = s;
  assert(!around(&s, indexed, cfg, 's', "thay", 4, out, nfd, &e));
  assert(!*out && e.boundary && !e.delete_chars && !e.insert_bytes &&
         !memcmp(&s, &before, sizeof s));
  assert(!around(&s, indexed, cfg, 's', "thuy\0junk", 9, out, nfd, &e));
  assert(!memcmp(&s, &before, sizeof s));
  assert(
      around(&s, indexed, cfg, ' ', original, strlen(original), out, nfd, &e));
  assert(!*out && e.boundary && !memcmp(&s, &before, sizeof s));

  /* Accept a span without a NUL terminator, even if source and target
     normalization differ and the source has two combining marks. */
  const char decomposed[] = {'a', (char)0xcc, (char)0x82, (char)0xcc,
                             (char)0x81};
  assert(bronzecore_import(&s, cfg, "ấ"));
  assert(
      around(&s, indexed, cfg, 'f', decomposed, sizeof decomposed, out, 0, &e));
  assert(!e.boundary &&
         e.delete_chars == count_units(decomposed, sizeof decomposed, unit));
  assert(!strcmp(out, "ầ"));
}
int main(void) {
  assert(bronzecore_index(&index_map, &map));
  for (int indexed = 0; indexed <= 1; ++indexed)
    for (unsigned unit = BRONZECORE_SCALAR; unit <= BRONZECORE_DELTA_GRAPHEME;
         ++unit)
      for (int nfd = 0; nfd <= 1; ++nfd) {
        for (unsigned restore = BRONZECORE_RESTORE_OFF;
             restore <= BRONZECORE_IMMEDIATE; ++restore)
          for (unsigned bk = BRONZECORE_KEYSTROKE; bk <= BRONZECORE_GRAPHEME;
               ++bk)
            test_literal(indexed, unit, nfd, restore, bk);
        test_surround(indexed, unit, nfd);
      }
  puts("72 literal/config cases and 12 surrounding/config cases passed");
  return 0;
}
