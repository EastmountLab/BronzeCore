/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef BRONZE_KEYGEN_SEARCH_H
#define BRONZE_KEYGEN_SEARCH_H
#include <bronzecore.h>

enum BronzeKeygenStatus {
  BRONZE_KEYGEN_NONE = 0,
  BRONZE_KEYGEN_FOUND = 1,
  BRONZE_KEYGEN_LIMIT = -1,
  BRONZE_KEYGEN_INVALID = -2
};

#define BRONZE_KEYGEN_CAPACITY 65

/* Find one shortest witness within the configured printable-key search.
 * Verify the committed spelling in NFC/NFD, not merely the preedit.
 * LIMIT indicates a work cap, not an impossibility proof. */
int bronze_keygen(const BronzeCoreKeymap* map,
                  BronzeCoreConfig cfg,
                  const char* target,
                  char out[BRONZE_KEYGEN_CAPACITY]);
#endif
