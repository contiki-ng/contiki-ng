/*
 * Copyright (c) 2027, Varun Agarwal.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of the copyright holder nor the names of its
 *    contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE
 * COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
 * STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED
 * OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/**
 * \file
 *         Unit tests for the LwM2M JSON string writer.
 */

#include "contiki.h"
#include "unit-test.h"
#include "lwm2m-json.h"

#include <stdio.h>
#include <string.h>

PROCESS(run_tests, "LwM2M JSON string writer unit tests");
AUTOSTART_PROCESSES(&run_tests);

static uint8_t buffer[128];
/*---------------------------------------------------------------------------*/
static bool
write_matches(const char *input, size_t input_len,
              const char *expected, size_t expected_len)
{
  static lwm2m_context_t ctx;
  size_t len;

  memset(&ctx, 0, sizeof(ctx));
  memset(buffer, 0, sizeof(buffer));

  len = lwm2m_json_writer.write_string(&ctx, buffer, sizeof(buffer),
                                       input, input_len);

  if(len != expected_len || memcmp(buffer, expected, expected_len) != 0) {
    printf("Got (%u) \"%.*s\"\n", (unsigned)len, (int)len, buffer);
    printf("Expected (%u) \"%.*s\"\n", (unsigned)expected_len,
           (int)expected_len, expected);
    return false;
  }
  return true;
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(test_control_character,
                   "Control characters are escaped as JSON unicode escapes");
UNIT_TEST(test_control_character)
{
  static const char input[] = { 'a', 0x01, 'b' };
  static const char expected[] = "{\"n\":\"0\",\"sv\":\"a\\u0001b\"}";

  UNIT_TEST_BEGIN();

  UNIT_TEST_ASSERT(write_matches(input, sizeof(input),
                                 expected, sizeof(expected) - 1));

  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(test_quotes_and_backslash,
                   "Quotes and backslashes are escaped");
UNIT_TEST(test_quotes_and_backslash)
{
  static const char input[] = "a\"b\\c";
  static const char expected[] = "{\"n\":\"0\",\"sv\":\"a\\\"b\\\\c\"}";

  UNIT_TEST_BEGIN();

  UNIT_TEST_ASSERT(write_matches(input, sizeof(input) - 1,
                                 expected, sizeof(expected) - 1));

  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
UNIT_TEST_REGISTER(test_utf8,
                   "Non-ASCII UTF-8 bytes are written unchanged");
UNIT_TEST(test_utf8)
{
  static const char input[] = "caf\xc3\xa9";
  static const char expected[] = "{\"n\":\"0\",\"sv\":\"caf\xc3\xa9\"}";

  UNIT_TEST_BEGIN();

  UNIT_TEST_ASSERT(write_matches(input, sizeof(input) - 1,
                                 expected, sizeof(expected) - 1));

  UNIT_TEST_END();
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(run_tests, ev, data)
{
  PROCESS_BEGIN();

  printf("Run unit-test\n");
  printf("---\n");

  UNIT_TEST_RUN(test_control_character);
  UNIT_TEST_RUN(test_quotes_and_backslash);
  UNIT_TEST_RUN(test_utf8);

  if(!UNIT_TEST_PASSED(test_control_character)
     || !UNIT_TEST_PASSED(test_quotes_and_backslash)
     || !UNIT_TEST_PASSED(test_utf8)) {
    printf("=check-me= FAILED\n");
    printf("---\n");
  }

  printf("=check-me= DONE\n");
  printf("---\n");

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
