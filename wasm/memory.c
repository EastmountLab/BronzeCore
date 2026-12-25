/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
/* Freestanding wasm32 memory primitives. No memory imports or allocator. */
#include <stddef.h>

void* memcpy(void* dst, const void* src, size_t count) {
  unsigned char* d = (unsigned char*)dst;
  const unsigned char* s = (const unsigned char*)src;
  size_t i;
  for (i = 0; i < count; ++i)
    d[i] = s[i];
  return dst;
}

void* memmove(void* dst, const void* src, size_t count) {
  unsigned char* d = (unsigned char*)dst;
  const unsigned char* s = (const unsigned char*)src;
  size_t i;
  /* wasm32 has a single flat address space and 32-bit unsigned long. */
  if ((unsigned long)d <= (unsigned long)s) {
    for (i = 0; i < count; ++i)
      d[i] = s[i];
  } else {
    while (count) {
      --count;
      d[count] = s[count];
    }
  }
  return dst;
}

void* memset(void* dst, int byte, size_t count) {
  unsigned char* d = (unsigned char*)dst;
  size_t i;
  for (i = 0; i < count; ++i)
    d[i] = (unsigned char)byte;
  return dst;
}

int memcmp(const void* a, const void* b, size_t count) {
  const unsigned char* x = (const unsigned char*)a;
  const unsigned char* y = (const unsigned char*)b;
  size_t i;
  for (i = 0; i < count; ++i)
    if (x[i] != y[i])
      return (int)x[i] - (int)y[i];
  return 0;
}

void* memchr(const void* src, int byte, size_t count) {
  const unsigned char* s = (const unsigned char*)src;
  size_t i;
  for (i = 0; i < count; ++i)
    if (s[i] == (unsigned char)byte)
      return (void*)(s + i);
  return NULL;
}

size_t strlen(const char* s) {
  size_t n = 0;
  while (s[n])
    ++n;
  return n;
}
