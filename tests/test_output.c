/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "bronzecore.h"

#include <stdio.h>
#include <stdlib.h>

#define CHECK(test)                                      \
  do {                                                   \
    if (!(test)) {                                       \
      fprintf(stderr, "line %d: %s\n", __LINE__, #test); \
      return 1;                                          \
    }                                                    \
  } while (0)

static size_t custom(void* data,
                     unsigned symbol,
                     unsigned upper,
                     unsigned tone,
                     BronzeCoreU8* out) {
  if (!data || symbol != BRONZECORE_A_CIRC)
    return 0;
  out[0] = (BronzeCoreU8)symbol;
  out[1] = (BronzeCoreU8)upper;
  out[2] = (BronzeCoreU8)tone;
  return 3;
}

static int expect(const BronzeCore* s,
                  BronzeCoreOutputFormat format,
                  unsigned options,
                  const char* bytes,
                  size_t n) {
  BronzeCoreEncoder encoder = BRONZECORE_ENCODER_UTF8;
  char out[128];
  BronzeCoreOutputResult r;
  encoder.format = format;
  encoder.options = options;
  r = bronzecore_render(s, 0, &encoder, NULL, 0);
  if (r.status != BRONZECORE_OUTPUT_NO_SPACE || r.bytes != n)
    return 0;
  out[0] = 'X';
  r = bronzecore_render(s, 0, &encoder, out, n - 1);
  if (r.status != BRONZECORE_OUTPUT_NO_SPACE || r.bytes != n || out[0] != 'X')
    return 0;
  memset(out, 'X', sizeof out);
  r = bronzecore_render(s, 0, &encoder, out, n);
  return r.status == BRONZECORE_OUTPUT_OK && r.bytes == n &&
         memcmp(out, bytes, n) == 0 && out[n] == 'X';
}
#define EXPECT(format, literal) \
  CHECK(expect(&s, format, 0, literal, sizeof(literal) - 1))

int main(void) {
  BronzeCore s = {0};
  BronzeCoreEncoder encoder = {BRONZECORE_OUTPUT_CUSTOM, 0, custom, NULL};
  BronzeCoreOutputResult result;
  char out[64];
  BronzeCoreConfig strict =
      BRONZECORE_CFG(BRONZECORE_STRICT, BRONZECORE_SPELL_SHIFT) |
      BRONZECORE_CFG(BRONZECORE_ON_COMMIT, BRONZECORE_RESTORE_SHIFT);

  result = bronzecore_commit(&s, 0, NULL, NULL, 0);
  CHECK(result.status == BRONZECORE_OUTPUT_OK && result.bytes == 0);
  CHECK(bronzecore_import(&s, 0, "ấ"));
  memset(out, 'X', sizeof out);
  result = bronzecore_commit(&s, 0, &BRONZECORE_ENCODER_UTF8, out, sizeof out);
  CHECK(result.status == BRONZECORE_OUTPUT_OK && result.bytes == 3);
  CHECK(memcmp(out, "\xE1\xBA\xA5", 3) == 0 && out[3] == 'X');
  encoder = BRONZECORE_ENCODER_UTF8;
  encoder.options |= BRONZECORE_ENCODER_NFD;
  result = bronzecore_commit(&s, 0, &encoder, out, sizeof out);
  CHECK(result.status == BRONZECORE_OUTPUT_OK && result.bytes == 5 &&
        memcmp(out, "a\xCC\x82\xCC\x81", 5) == 0 && out[5] == 'X');
  CHECK(BRONZECORE_ENCODER_UTF8.options == 0);
  encoder = BRONZECORE_ENCODER_TCVN3;
  encoder.options = BRONZECORE_ENCODER_NFD;
  CHECK(bronzecore_commit(&s, 0, &encoder, out, sizeof out).status ==
        BRONZECORE_OUTPUT_INVALID);
  encoder = BRONZECORE_ENCODER_UTF8;
  encoder.options = 2;
  CHECK(bronzecore_render(&s, 0, &encoder, out, sizeof out).status ==
        BRONZECORE_OUTPUT_INVALID);
  encoder.options = 0;
  EXPECT(BRONZECORE_OUTPUT_UTF8, "\xE1\xBA\xA5");
  CHECK(expect(&s, BRONZECORE_OUTPUT_UTF8, BRONZECORE_ENCODER_NFD,
               "a\xCC\x82\xCC\x81", 5));
  CHECK(expect(&s, BRONZECORE_OUTPUT_UTF16_LE, BRONZECORE_ENCODER_NFD,
               "a\0\x02\x03\x01\x03", 6));
  CHECK(expect(&s, BRONZECORE_OUTPUT_UTF16_BE, BRONZECORE_ENCODER_NFD,
               "\0a\x03\x02\x03\x01", 6));
  CHECK(expect(&s, BRONZECORE_OUTPUT_UTF32_LE, BRONZECORE_ENCODER_NFD,
               "a\0\0\0\x02\x03\0\0\x01\x03\0\0", 12));
  CHECK(expect(&s, BRONZECORE_OUTPUT_UTF32_BE, BRONZECORE_ENCODER_NFD,
               "\0\0\0a\0\0\x03\x02\0\0\x03\x01", 12));
  EXPECT(BRONZECORE_OUTPUT_UTF16_LE, "\xA5\x1E");
  EXPECT(BRONZECORE_OUTPUT_UTF16_BE, "\x1E\xA5");
  EXPECT(BRONZECORE_OUTPUT_UTF32_LE, "\xA5\x1E\0\0");
  EXPECT(BRONZECORE_OUTPUT_UTF32_BE, "\0\0\x1E\xA5");
  EXPECT(BRONZECORE_OUTPUT_VIQR, "a^'");
  EXPECT(BRONZECORE_OUTPUT_VISCII, "\xA4");
  EXPECT(BRONZECORE_OUTPUT_TCVN3, "\xCA");
  EXPECT(BRONZECORE_OUTPUT_VNI_WINDOWS, "a\xE1");
  EXPECT(BRONZECORE_OUTPUT_VPS, "\xC3");
  EXPECT(BRONZECORE_OUTPUT_BKHCM1, "\xDE");
  EXPECT(BRONZECORE_OUTPUT_BKHCM2, "\xEA\xEB");
  EXPECT(BRONZECORE_OUTPUT_VIETWARE_FULL, "\xCA");
  EXPECT(BRONZECORE_OUTPUT_VIETWARE_X, "\xE1\xFA");
  EXPECT(BRONZECORE_OUTPUT_WINDOWS_1258, "\xE2\xEC");
  EXPECT(BRONZECORE_OUTPUT_NCR_DECIMAL, "&#7845;");
  EXPECT(BRONZECORE_OUTPUT_NCR_HEX, "&#x1EA5;");
  EXPECT(BRONZECORE_OUTPUT_C_UNICODE, "\\u1EA5");
  EXPECT(BRONZECORE_OUTPUT_C_UTF8_OCTAL, "\\341\\272\\245");
  CHECK(bronzecore_import(&s, 0, "Ấ"));
  EXPECT(BRONZECORE_OUTPUT_VNI_WINDOWS, "A\xC1");
  EXPECT(BRONZECORE_OUTPUT_VPS, "\x83");
  encoder.format = BRONZECORE_OUTPUT_TCVN3;
  CHECK(bronzecore_render(&s, 0, &encoder, out, sizeof out).status ==
        BRONZECORE_OUTPUT_UNREPRESENTABLE);
  encoder.format = BRONZECORE_OUTPUT_CUSTOM;
  encoder.glyph = custom;
  encoder.userdata = &s;
  result = bronzecore_render(&s, 0, &encoder, out, sizeof out);
  CHECK(result.status == BRONZECORE_OUTPUT_OK && result.bytes == 3 &&
        out[0] == BRONZECORE_A_CIRC && out[1] == 1 && out[2] == 1);
  encoder.userdata = NULL;
  out[0] = 'X';
  result = bronzecore_render(&s, 0, &encoder, out, sizeof out);
  CHECK(result.status == BRONZECORE_OUTPUT_UNREPRESENTABLE && !result.bytes &&
        out[0] == 'X');
  encoder.glyph = NULL;
  CHECK(bronzecore_render(&s, 0, &encoder, out, sizeof out).status ==
        BRONZECORE_OUTPUT_INVALID);
  encoder.format = (BronzeCoreOutputFormat)99;
  CHECK(bronzecore_render(&s, 0, &encoder, out, sizeof out).status ==
        BRONZECORE_OUTPUT_INVALID);

  memset(&s, 0, sizeof s);
  CHECK(bronzecore_key(&s, &BRONZECORE_TELEX, strict, 'a'));
  CHECK(bronzecore_key(&s, &BRONZECORE_TELEX, strict, 's'));
  CHECK(bronzecore_key(&s, &BRONZECORE_TELEX, strict, 'k'));
  EXPECT(BRONZECORE_OUTPUT_UTF16_LE, "\xE1\0k\0");
  encoder.format = BRONZECORE_OUTPUT_UTF16_LE;
  result = bronzecore_commit(&s, strict, &encoder, out, sizeof out);
  CHECK(result.status == BRONZECORE_OUTPUT_OK && result.bytes == 6 &&
        memcmp(out, "a\0s\0k\0", 6) == 0);
  CHECK(bronzecore_import(&s, 0, "Ệ"));
  EXPECT(BRONZECORE_OUTPUT_BKHCM2, "\xCF\xE5");
  CHECK(bronzecore_import(&s, 0, "ẹ"));
  EXPECT(BRONZECORE_OUTPUT_VIETWARE_FULL, "\xD1");
  CHECK(bronzecore_import(&s, 0, "Ỵ"));
  encoder.format = BRONZECORE_OUTPUT_BKHCM1;
  CHECK(bronzecore_render(&s, 0, &encoder, out, sizeof out).status ==
        BRONZECORE_OUTPUT_UNREPRESENTABLE);
  CHECK(bronzecore_import(&s, 0, "đ"));
  EXPECT(BRONZECORE_OUTPUT_VIQR, "dd");
  CHECK(bronzecore_import(&s, 0, "Đ"));
  EXPECT(BRONZECORE_OUTPUT_VIQR, "DD");
  memset(&s, 0, sizeof s);
  CHECK(bronzecore_key(&s, &BRONZECORE_TELEX, 0, BRONZECORE_ESCAPE('?')));
  EXPECT(BRONZECORE_OUTPUT_VIQR, "\\?");
  return 0;
}
