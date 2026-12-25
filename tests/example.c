/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../tools/utf8-buffer.h"
#include "bronzecore.h"
#include "example_map.h"
int main(void) {
  const char* in[] = {"tieengs", "tie6ng1",  "tie^ng'",
                      "tie6ngs", "d9uowng2", "Dduowngf"};
  const char* expected[] = {"tiếng", "tiếng", "tiếng",
                            "tiếng", "đường", "Đường"};
  size_t i;
  for (i = 0; i < sizeof in / sizeof *in; i++) {
    BronzeCore s = {0};
    char out[161];
    const char* p;
    for (p = in[i]; *p; p++)
      assert(bronzecore_key(&s, &map, 0, *p));
    bc_tool_render(&s, 0, out, 0);
    printf("%s -> %s\n", in[i], out);
    assert(!strcmp(out, expected[i]));
  }
  printf("state=%lu rule=%lu map=%lu\n", (unsigned long)sizeof(BronzeCore),
         (unsigned long)sizeof(BronzeCoreRule),
         (unsigned long)sizeof(BronzeCoreKeymap));
  return 0;
}
