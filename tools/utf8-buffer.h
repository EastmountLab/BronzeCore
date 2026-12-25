/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef BRONZECORE_TOOL_UTF8_BUFFER_H
#define BRONZECORE_TOOL_UTF8_BUFFER_H

#include "bronzecore.h"

/* Adapt the byte API to the NUL-terminated buffers used by tools and tests. */
static size_t bc_tool_utf8(const BronzeCore* s,
                           BronzeCoreConfig cfg,
                           char* out,
                           int nfd,
                           int commit) {
  BronzeCoreEncoder encoder = BRONZECORE_ENCODER_UTF8;
  BronzeCoreOutputResult r;
  if (nfd)
    encoder.options |= BRONZECORE_ENCODER_NFD;
  r = commit ? bronzecore_commit(s, cfg, &encoder, out,
                                 BRONZECORE_OUTPUT_CAPACITY - 1)
             : bronzecore_render(s, cfg, &encoder, out,
                                 BRONZECORE_OUTPUT_CAPACITY - 1);
  if (r.status != BRONZECORE_OUTPUT_OK)
    r.bytes = 0;
  out[r.bytes] = '\0';
  return r.bytes;
}
#define bc_tool_render(s, cfg, out, nfd) bc_tool_utf8(s, cfg, out, nfd, 0)
#define bc_tool_commit(s, cfg, out, nfd) bc_tool_utf8(s, cfg, out, nfd, 1)

#endif
