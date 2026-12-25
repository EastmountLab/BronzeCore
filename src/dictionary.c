/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "bronzecore.h"

static int white(unsigned c) {
  return c == ' ' || (c >= 9 && c <= 13);
}

static int word_valid(const char* word, size_t bytes) {
  size_t i;
  if (!word || !bytes)
    return 0;
  for (i = 0; i < bytes;) {
    unsigned lead = (unsigned char)word[i++];
    unsigned rest, second;
    if (lead < 0x80) {
      if (lead <= 32 || lead == 127)
        return 0;
      continue;
    }
    if (lead >= 0xc2 && lead <= 0xdf)
      rest = 1;
    else if (lead >= 0xe0 && lead <= 0xef)
      rest = 2;
    else if (lead >= 0xf0 && lead <= 0xf4)
      rest = 3;
    else
      return 0;
    if (bytes - i < rest)
      return 0;
    second = (unsigned char)word[i];
    if ((lead == 0xe0 && second < 0xa0) || (lead == 0xed && second > 0x9f) ||
        (lead == 0xf0 && second < 0x90) || (lead == 0xf4 && second > 0x8f))
      return 0;
    do {
      if (((unsigned char)word[i++] & 0xc0) != 0x80)
        return 0;
    } while (--rest);
  }
  return 1;
}

static int compare(const BronzeCoreDictionaryEntry* a,
                   const char* word,
                   size_t bytes) {
  size_t common = a->bytes < bytes ? a->bytes : bytes;
  int cmp = bronze_memcmp(a->word, word, common);
  return cmp ? cmp : (a->bytes > bytes) - (a->bytes < bytes);
}

static int entry_compare(const BronzeCoreDictionaryEntry* a,
                         const BronzeCoreDictionaryEntry* b) {
  return compare(a, b->word, b->bytes);
}

int bronzecore_dictionary_valid(const BronzeCoreDictionary* dictionary) {
  size_t i;
  if (!dictionary)
    return 1;
  if (dictionary->count && !dictionary->entries)
    return 0;
  for (i = 0; i < dictionary->count; ++i) {
    const BronzeCoreDictionaryEntry* e = &dictionary->entries[i];
    if (!e->weight || !word_valid(e->word, e->bytes) ||
        (i && entry_compare(e - 1, e) >= 0))
      return 0;
  }
  return 1;
}

unsigned bronzecore_dictionary_find(const BronzeCoreDictionary* dictionary,
                                    const char* nfc,
                                    size_t bytes) {
  size_t lo = 0, hi;
  if (!dictionary || !dictionary->entries || !nfc || !bytes ||
      bytes > BRONZECORE_U16_MAX)
    return 0;
  hi = dictionary->count;
  while (lo < hi) {
    size_t mid = lo + (hi - lo) / 2;
    const BronzeCoreDictionaryEntry* e = &dictionary->entries[mid];
    int cmp = compare(e, nfc, bytes);
    if (cmp < 0)
      lo = mid + 1;
    else if (cmp > 0)
      hi = mid;
    else
      return e->weight;
  }
  return 0;
}

static void swap(BronzeCoreDictionaryEntry* a, BronzeCoreDictionaryEntry* b) {
  BronzeCoreDictionaryEntry tmp = *a;
  *a = *b;
  *b = tmp;
}

static void sift(BronzeCoreDictionaryEntry* entries,
                 size_t count,
                 size_t root) {
  while (root < count / 2) {
    size_t child = 2 * root + 1;
    if (child + 1 < count &&
        entry_compare(entries + child, entries + child + 1) < 0)
      ++child;
    if (entry_compare(entries + root, entries + child) >= 0)
      break;
    swap(entries + root, entries + child);
    root = child;
  }
}

static size_t next(const char* text,
                   size_t bytes,
                   size_t* offset,
                   const char** word) {
  size_t i = *offset, begin;
  while (i < bytes && white((unsigned char)text[i]))
    ++i;
  if (i == bytes)
    return 0;
  begin = i;
  while (i < bytes && !white((unsigned char)text[i]))
    ++i;
  *offset = i;
  *word = text + begin;
  return i - begin;
}

BronzeCoreDictionaryResult bronzecore_dictionary_load(
    const char* text,
    size_t bytes,
    BronzeCoreDictionaryEntry* entries,
    size_t capacity) {
  BronzeCoreDictionaryResult invalid = {BRONZECORE_DICTIONARY_INVALID, 0, 0};
  BronzeCoreDictionaryResult result = {BRONZECORE_DICTIONARY_OK, 0, 0};
  size_t start, i, count = 0, len, k, root, tail;
  const char* word = NULL;
  if ((!text && bytes) || (!entries && capacity))
    return invalid;
  start = bytes >= 3 && !bronze_memcmp(text, "\xef\xbb\xbf", 3) ? 3 : 0;
  i = start;
  while ((len = next(text, bytes, &i, &word))) {
    if (len > BRONZECORE_U16_MAX || !word_valid(word, len))
      return invalid;
    ++count;
  }
  result.required = count;
  if (count > capacity) {
    result.status = BRONZECORE_DICTIONARY_NO_SPACE;
    return result;
  }
  i = start;
  for (k = 0; k < count; ++k) {
    len = next(text, bytes, &i, &word);
    entries[k].word = word;
    entries[k].bytes = (BronzeCoreU16)len;
    entries[k].weight = 1;
  }
  for (root = count / 2; root != 0;)
    sift(entries, count, --root);
  for (tail = count; tail > 1;) {
    swap(entries, entries + --tail);
    sift(entries, tail, 0);
  }
  for (k = 0; k < count; ++k)
    if (!result.count || entry_compare(&entries[result.count - 1], &entries[k]))
      entries[result.count++] = entries[k];
  return result;
}
