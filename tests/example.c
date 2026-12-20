/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "bronzecore.h"
#include "example_map.h"
int main(void) {
  const char* in[] = {"tieengs", "tie6ng1",  "tie^ng'",
                      "tie6ngs", "d9uowng2", "Dduowngf"};
  const char* expected[] = {"tiếng", "tiếng", "tiếng",
                            "tiếng", "đường", "Đường"};
  for (size_t i = 0; i < sizeof in / sizeof *in; i++) {
    BronzeCore s = {0};
    char out[161];
    for (const char* p = in[i]; *p; p++)
      assert(bronzecore_key(&s, &map, 0, *p));
    bronzecore_render(&s, 0, out, 0);
    printf("%s -> %s\n", in[i], out);
    assert(!strcmp(out, expected[i]));
  }
  printf("state=%zu rule=%zu map=%zu\n", sizeof(BronzeCore),
         sizeof(BronzeCoreRule), sizeof(BronzeCoreKeymap));
  return 0;
}
