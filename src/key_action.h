/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef BRONZECORE_KEY_ACTION_H
#define BRONZECORE_KEY_ACTION_H

#include "bronzecore.h"

enum {
  BRONZECORE_ACTION_REWRITE = 1,
  BRONZECORE_ACTION_APPEND = 2,
  BRONZECORE_ACTION_LITERAL_UNDO = 3
};

/* Private action detail for live candidate scoring. Public key APIs return
   only success/failure, and edit APIs still return the same delta. */
#if (defined(__GNUC__) && __GNUC__ >= 4) || defined(__clang__)
__attribute__((visibility("hidden")))
#endif
int bronzecore_key_action(BronzeCore* s,
                          const BronzeCoreKeymap* map,
                          const BronzeCoreKeyIndex* index,
                          BronzeCoreConfig cfg,
                          unsigned key);

#if (defined(__GNUC__) && __GNUC__ >= 4) || defined(__clang__)
__attribute__((visibility("hidden")))
#endif
size_t bronzecore_render_text(const BronzeCore* s,
                              BronzeCoreConfig cfg,
                              char* out,
                              int nfd);

#endif
